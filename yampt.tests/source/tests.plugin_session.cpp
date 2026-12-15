#include <catch2/catch_all.hpp>
#include <patcher/patch_builder.hpp>
#include <rapidcheck/catch.h>
#include <session/plugin_session.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <rapidcheck.h>
#include <string>
#include <vector>
#include <QSignalSpy>

namespace {

std::string make_sub_record(const std::string & sub_id, const std::string & content)
{
	std::string result;
	result += sub_id;
	const auto size_val = static_cast<uint32_t>(content.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += content;
	return result;
}

std::string make_record(const std::string & rec_id, const std::string & sub_records)
{
	std::string header;
	header += rec_id;
	const auto body_size = static_cast<uint32_t>(sub_records.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + sub_records;
}

std::string make_tes3_header_record()
{
	return make_record("TES3", make_sub_record("HEDR", std::string(300, '\0')));
}

std::string make_activator_plugin_body(const std::string & record_id)
{
	const auto subs = make_sub_record("NAME", record_id + std::string(1, '\0')) +
	                  make_sub_record("FNAM", std::string("Signpost\0", 9));
	return make_tes3_header_record() + make_record("ACTI", subs);
}

std::string write_synthetic_plugin(const std::filesystem::path & dir, const std::string & filename)
{
	const auto path = (dir / filename).string();
	std::ofstream file(path, std::ios::binary);
	const auto body = make_activator_plugin_body("yampt_session_acti");
	file.write(body.data(), body.size());
	return path;
}

rc::Gen<std::string> gen_plugin_name()
{
	return rc::gen::exec([]()
	{
		const auto length = *rc::gen::inRange(3, 12);
		std::string name;
		name.reserve(length + 4);
		for (int index = 0; index < length; ++index)
			name += *rc::gen::inRange('a', 'z');

		name += ".esp";
		return name;
	});
}

rc::Gen<std::set<std::string>> gen_plugin_set()
{
	return rc::gen::container<std::set<std::string>>(gen_plugin_name());
}

} // namespace

TEST_CASE("plugin_session_t::save, persistence round-trip", "[pbt]")
{
	rc::prop(
	    "patch plugins survive save/restore cycle",
	    []()
	{
		const auto patch = *gen_plugin_set();

		namespace fs = std::filesystem;
		const auto temp_path = fs::temp_directory_path() / "yampt_pbt_session.ini";
		const auto ini_path = QString::fromStdString(temp_path.string());

		plugin_session_t original;
		original.set_patch_plugins(patch);
		original.save_session_state(ini_path);

		plugin_session_t restored;
		restored.restore_session_state(ini_path);

		std::error_code remove_error;
		fs::remove(temp_path, remove_error);

		RC_ASSERT(restored.stored_patch_plugins() == patch);
	});
}

TEST_CASE("plugin_session_t::load_source, none by default", "[u][qt]")
{
	plugin_session_t session;
	REQUIRE(session.load_source() == plugin_session_t::load_source_t::none);
	REQUIRE(session.load_base_path().empty());
}

TEST_CASE("plugin_session_t::scan, empty before load", "[u][qt]")
{
	plugin_session_t session;
	REQUIRE(session.scan().plugin_count() == 0);
}

TEST_CASE("plugin_session_t::unload_all, resets state", "[u][qt]")
{
	plugin_session_t session;
	session.set_patch_plugins({ "test.esp" });
	session.unload_all();

	REQUIRE(session.load_source() == plugin_session_t::load_source_t::none);
	REQUIRE(session.load_base_path().empty());
	REQUIRE(session.scan().plugin_count() == 0);
}

TEST_CASE("plugin_session_t::patch_plugins, round-trip", "[u][qt]")
{
	plugin_session_t session;
	std::set<std::string> patch = { "patch_one.esp", "patch_two.esp" };
	session.set_patch_plugins(patch);

	REQUIRE(session.stored_patch_plugins() == patch);
}

TEST_CASE("plugin_session_t::patch_builder, accessible and empty", "[u][qt]")
{
	plugin_session_t session;
	REQUIRE_FALSE(session.patch_builder().has_records());
	REQUIRE(session.patch_builder().record_count() == 0);
}

TEST_CASE("plugin_session_t::load_from_folder, unloads previous folder before loading", "[u][qt]")
{
	namespace fs = std::filesystem;

	const auto folder_a = fs::temp_directory_path() / "yampt_session_reload_a";
	const auto folder_b = fs::temp_directory_path() / "yampt_session_reload_b";
	fs::create_directories(folder_a);
	fs::create_directories(folder_b);

	const auto path_a1 = write_synthetic_plugin(folder_a, "reload_a1.esm");
	const auto path_a2 = write_synthetic_plugin(folder_a, "reload_a2.esp");
	const auto path_b1 = write_synthetic_plugin(folder_b, "reload_b1.esm");

	plugin_session_t session;
	QSignalSpy unload_spy(&session, &plugin_session_t::plugins_unloaded);
	REQUIRE(unload_spy.isValid());

	session.load_from_folder({ path_a1, path_a2 }, folder_a.string());
	REQUIRE(session.scan().plugin_count() == 2);
	REQUIRE(unload_spy.count() == 0);

	session.load_from_folder({ path_b1 }, folder_b.string());
	REQUIRE(unload_spy.count() == 1);
	REQUIRE(session.scan().plugin_count() == 1);
	REQUIRE(session.scan().plugin_filename(0) == "reload_b1.esm");
	REQUIRE(session.load_base_path() == folder_b.string());

	std::error_code remove_error;
	fs::remove_all(folder_a, remove_error);
	fs::remove_all(folder_b, remove_error);
}

TEST_CASE("plugin_session_t::patch_plugins, empty while guard patch is hidden", "[u][qt]")
{
	plugin_session_t session;
	session.set_patch_plugins({ "Patch for Purists.esm" });

	REQUIRE(session.stored_patch_plugins().size() == 1);
	if (!plugin_session_t::guard_patch_enabled)
		CHECK(session.patch_plugins().empty());
}

namespace {

// A minimal MO2 install under a temp folder: ModOrganizer.ini, one profile, one enabled mod, overwrite and game Data.
struct mo2_fixture_t
{
	std::filesystem::path root;
	std::filesystem::path profile;
	std::filesystem::path mod;
	std::filesystem::path overwrite;
	std::filesystem::path data;

	explicit mo2_fixture_t(const std::string & name)
	    : root(std::filesystem::temp_directory_path() / name)
	    , profile(root / "profiles" / "Default")
	    , mod(root / "mods" / "ModA")
	    , overwrite(root / "overwrite")
	    , data(root / "game" / "Data Files")
	{
		namespace fs = std::filesystem;
		std::error_code error;
		fs::remove_all(root, error);
		for (const auto & dir : { profile, mod, overwrite, data })
			fs::create_directories(dir);

		std::ofstream ini(root / "ModOrganizer.ini");
		ini << "[General]\ngamePath=" << (root / "game").generic_string() << "\n";
		std::ofstream modlist(profile / "modlist.txt");
		modlist << "+ModA\n";
		write_synthetic_plugin(data, "Morrowind.esm");
	}

	~mo2_fixture_t()
	{
		std::error_code error;
		std::filesystem::remove_all(root, error);
	}

	void write_load_order(const std::vector<std::string> & names) const
	{
		std::ofstream load_order(profile / "loadorder.txt");
		for (const auto & name : names)
			load_order << name << "\n";
	}
};

std::vector<std::string> loaded_filenames(const plugin_scan_t & scan)
{
	std::vector<std::string> names;
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
		names.push_back(scan.plugin_filename(i));
	return names;
}

} // namespace

TEST_CASE("plugin_session_t::load_from_mo2_profile, merged patch in a mod folder is loaded from there", "[u][qt]")
{
	const mo2_fixture_t mo2("yampt_session_mo2_mod");
	write_synthetic_plugin(mo2.mod, "Other.esp");
	write_synthetic_plugin(mo2.mod, "Merged Patch.esp");
	mo2.write_load_order({ "Morrowind.esm", "Merged Patch.esp", "Other.esp" });

	plugin_session_t session;
	session.load_from_mo2_profile(QString::fromStdString(mo2.profile.generic_string()));

	const auto & scan = session.scan();
	REQUIRE(loaded_filenames(scan) == std::vector<std::string> { "Morrowind.esm", "Merged Patch.esp", "Other.esp" });
	REQUIRE(scan.active_plugin_index() == 1);
	CHECK(std::filesystem::path(scan.plugin_path(1)) == mo2.mod / "Merged Patch.esp");
	CHECK(scan.shadowed_copies("Merged Patch.esp").empty());
}

TEST_CASE(
    "plugin_session_t::load_from_mo2_profile, overwrite copy of the merged patch wins over the mod folder",
    "[u][qt]")
{
	const mo2_fixture_t mo2("yampt_session_mo2_overwrite");
	write_synthetic_plugin(mo2.mod, "Merged Patch.esp");
	write_synthetic_plugin(mo2.overwrite, "Merged Patch.esp");
	mo2.write_load_order({ "Morrowind.esm", "Merged Patch.esp" });

	plugin_session_t session;
	session.load_from_mo2_profile(QString::fromStdString(mo2.profile.generic_string()));

	const auto & scan = session.scan();
	REQUIRE(loaded_filenames(scan) == std::vector<std::string> { "Morrowind.esm", "Merged Patch.esp" });
	CHECK(std::filesystem::path(scan.plugin_path(1)) == mo2.overwrite / "Merged Patch.esp");
	const auto & skipped = scan.shadowed_copies("Merged Patch.esp");
	REQUIRE(skipped.size() == 1);
	CHECK(std::filesystem::path(skipped.front()) == mo2.mod / "Merged Patch.esp");
}

TEST_CASE("plugin_session_t::game_plugin_copy, MO2 picks overwrite over the mod folder", "[u][qt]")
{
const mo2_fixture_t mo2("yampt_session_mo2_game_copy");
write_synthetic_plugin(mo2.mod, "Merged Patch.esp");
mo2.write_load_order({ "Morrowind.esm", "Merged Patch.esp" });

plugin_session_t session;
session.load_from_mo2_profile(QString::fromStdString(mo2.profile.generic_string()));
CHECK(std::filesystem::path(session.game_plugin_copy("Merged Patch.esp")) == mo2.mod / "Merged Patch.esp");

write_synthetic_plugin(mo2.overwrite, "Merged Patch.esp");
CHECK(std::filesystem::path(session.game_plugin_copy("Merged Patch.esp")) == mo2.overwrite / "Merged Patch.esp");
CHECK(session.game_plugin_copy("Missing.esp").empty());
}
