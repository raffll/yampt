#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/copy_sources.hpp>
#include <controller/editor_settings.hpp>
#include <controller/save_target.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result = type;
	const auto size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	return result + data;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header = rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + subs;
}

std::string write_plugin(const std::string & filename, const std::string & record_id)
{
	const auto path = (test_temp::dir() / filename).string();
	const auto body =
	    make_record("TES3", make_sub("HEDR", std::string(300, '\0'))) +
	    make_record("ACTI", make_sub("NAME", record_id + '\0') + make_sub("FNAM", std::string("Signpost\0", 9)));
	std::ofstream file(path, std::ios::binary);
	file.write(body.data(), static_cast<std::streamsize>(body.size()));
	return path;
}

std::vector<std::string> master_filenames(const std::vector<patch_builder_t::master_entry_t> & masters)
{
	std::vector<std::string> filenames;
	for (const auto & master : masters)
		filenames.push_back(master.filename);

	return filenames;
}

} // namespace

TEST_CASE("save_target::relative_output_directory, picks the setting of the load source", "[u]")
{
	editor_settings_t settings;
	settings.output_dir_folder = "from_folder";
	settings.output_dir_mo2 = "from_mo2";
	settings.output_dir_openmw = "from_openmw";

	using source_t = plugin_session_t::load_source_t;
	REQUIRE(save_target::relative_output_directory(source_t::mo2_profile, settings) == "from_mo2");
	REQUIRE(save_target::relative_output_directory(source_t::openmw_cfg, settings) == "from_openmw");
	REQUIRE(save_target::relative_output_directory(source_t::folder, settings) == "from_folder");
	REQUIRE(save_target::relative_output_directory(source_t::none, settings) == "from_folder");
}

TEST_CASE("save_target::output_directory, empty base path gives empty directory", "[u]")
{
	REQUIRE(save_target::output_directory("", "data").empty());
}

TEST_CASE("save_target::output_directory, empty relative directory is the cleaned base path", "[u]")
{
	REQUIRE(save_target::output_directory("/base/profile/", "") == "/base/profile");
}

TEST_CASE("save_target::output_directory, relative directory resolves against the base path", "[u]")
{
	REQUIRE(save_target::output_directory("/base/profile", "../../overwrite") == "/overwrite");
	REQUIRE(save_target::output_directory("/base/openmw", "data") == "/base/openmw/data");
}

TEST_CASE("save_target::output_path, no active plugin uses the merged patch name", "[i]")
{
	plugin_scan_t scan;

	REQUIRE(save_target::output_path(scan, "/out") == "/out/Merged Patch.esp");
	REQUIRE(save_target::output_path(scan, "").empty());
}

TEST_CASE("save_target::output_path, created active plugin goes to the output directory", "[i]")
{
	plugin_scan_t scan;
	scan.set_active_plugin("My Plugin.esp");

	REQUIRE(save_target::output_path(scan, "/out") == "/out/My Plugin.esp");
	REQUIRE(save_target::output_path(scan, "").empty());
}

TEST_CASE("save_target::output_path, loaded active plugin is saved back to its own path", "[i]")
{
	const auto path = write_plugin("yampt_target_loaded.esp", "target_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(path));
	scan.set_active_from_loaded(0);

	REQUIRE(save_target::output_path(scan, "/out") == scan.plugin_path(0));
	REQUIRE(save_target::output_path(scan, "") == scan.plugin_path(0));

	std::filesystem::remove(path);
}

TEST_CASE("save_target::master_entry_for_plugin, reports the file size", "[i]")
{
	const auto path = write_plugin("yampt_target_size.esp", "size_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(path));

	const auto master = save_target::master_entry_for_plugin(scan, 0);

	REQUIRE(master.filename == "yampt_target_size.esp");
	REQUIRE(master.file_size == std::filesystem::file_size(path));

	std::filesystem::remove(path);
}

TEST_CASE("save_target::master_entry_for_plugin, missing file gives size zero", "[i]")
{
	const auto path = write_plugin("yampt_target_gone.esp", "gone_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(path));
	std::filesystem::remove(path);

	const auto master = save_target::master_entry_for_plugin(scan, 0);

	REQUIRE(master.filename == "yampt_target_gone.esp");
	REQUIRE(master.file_size == 0);
}

TEST_CASE("save_target::master_list, lists the plugins whose records the active plugin holds", "[i]")
{
	const auto first_path = write_plugin("yampt_masters_a.esm", "shared_acti");
	const auto second_path = write_plugin("yampt_masters_b.esp", "shared_acti");
	const auto unrelated_path = write_plugin("yampt_masters_c.esp", "other_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(first_path));
	REQUIRE(scan.load_plugin(second_path));
	REQUIRE(scan.load_plugin(unrelated_path));
	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();
	const auto * second_content = scan.find("ACTI", "shared_acti");
	REQUIRE(second_content != nullptr);
	scan.copy_record_to_active(1, second_content->versions.back().record_index);
	scan.recompute_single_conflict("ACTI", "shared_acti");

	const auto masters = save_target::master_list(scan, merge_exclusions_t {});

	REQUIRE(master_filenames(masters) == std::vector<std::string> { "yampt_masters_a.esm", "yampt_masters_b.esp" });

	std::filesystem::remove(first_path);
	std::filesystem::remove(second_path);
	std::filesystem::remove(unrelated_path);
}

TEST_CASE("copy_sources_t::masters, lists the plugins noted for the active plugin", "[i]")
{
	const auto first_path = write_plugin("yampt_copy_a.esm", "copy_acti");
	const auto second_path = write_plugin("yampt_copy_b.esp", "copy_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(first_path));
	REQUIRE(scan.load_plugin(second_path));
	scan.set_active_from_loaded(1);

	copy_sources_t sources;
	sources.note(scan, 0);
	sources.note(scan, 1);

	const auto masters = sources.masters(scan);
	REQUIRE(masters.size() == 1);
	REQUIRE(masters[0].filename == "yampt_copy_a.esm");
	REQUIRE(masters[0].file_size == std::filesystem::file_size(first_path));

	std::filesystem::remove(first_path);
	std::filesystem::remove(second_path);
}

TEST_CASE("copy_sources_t::masters, sources of another active plugin are not listed", "[i]")
{
	const auto first_path = write_plugin("yampt_copy_c.esm", "copy_acti");
	const auto second_path = write_plugin("yampt_copy_d.esp", "copy_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(first_path));
	REQUIRE(scan.load_plugin(second_path));
	scan.set_active_from_loaded(1);

	copy_sources_t sources;
	sources.note(scan, 0);
	scan.set_active_from_loaded(0);

	REQUIRE(sources.masters(scan).empty());

	std::filesystem::remove(first_path);
	std::filesystem::remove(second_path);
}

TEST_CASE("copy_sources_t::note, nothing is recorded without an active plugin", "[i]")
{
	const auto path = write_plugin("yampt_copy_e.esm", "copy_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(path));

	const auto second_path = write_plugin("yampt_copy_h.esp", "copy_acti");
	REQUIRE(scan.load_plugin(second_path));

	copy_sources_t sources;
	sources.note(scan, 0);
	scan.set_active_from_loaded(1);

	REQUIRE(sources.masters(scan).empty());

	std::filesystem::remove(path);
	std::filesystem::remove(second_path);
}

TEST_CASE("copy_sources_t::clear, forgets every noted source", "[i]")
{
	const auto first_path = write_plugin("yampt_copy_f.esm", "copy_acti");
	const auto second_path = write_plugin("yampt_copy_g.esp", "copy_acti");
	plugin_scan_t scan;
	REQUIRE(scan.load_plugin(first_path));
	REQUIRE(scan.load_plugin(second_path));
	scan.set_active_from_loaded(1);

	copy_sources_t sources;
	sources.note(scan, 0);
	sources.clear();

	REQUIRE(sources.masters(scan).empty());

	std::filesystem::remove(first_path);
	std::filesystem::remove(second_path);
}
