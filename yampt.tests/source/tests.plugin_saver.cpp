#include "editor_plugin_folder.hpp"
#include <catch2/catch_all.hpp>
#include <controller/editor_settings.hpp>
#include <controller/plugin_saver.hpp>
#include <session/plugin_session.hpp>
#include <filesystem>
#include <string>
#include <vector>
#include <QDir>

using editor_plugin_folder::contains_line_starting_with;
using editor_plugin_folder::make_activator;
using editor_plugin_folder::read_file_bytes;
using editor_plugin_folder::scoped_folder_t;

namespace {
struct saver_fixture_t
{
	explicit saver_fixture_t(const std::string & folder_name)
	    : folder(folder_name)
	    , saver(session, settings, [this](const std::string & message) { logs.push_back(message); })
	{
		saver.set_navigation_rebuild_callback([this]() { ++navigation_rebuilds; });
		session.load_from_folder({ folder.write_plugin("source.esp", "source_sign") }, folder.folder_path().string());
	}

	scoped_folder_t folder;
	plugin_session_t session;
	editor_settings_t settings;
	std::vector<std::string> logs;
	int navigation_rebuilds = 0;
	plugin_saver_t saver;
};
} // namespace

TEST_CASE("plugin_saver_t::save_active_plugin, merged patch is written with the merged patch description", "[i][qt]")
{
	saver_fixture_t fixture("saver_merged_patch");
	auto & scan = fixture.session.scan();
	fixture.session.register_created_plugin("Merged Patch.esp");
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ACTI", "merged_sign", make_activator("merged_sign"));

	fixture.saver.save_active_plugin();

	const auto output_path = fixture.folder.file_path("Merged Patch.esp");
	REQUIRE(std::filesystem::exists(output_path));
	const auto bytes = read_file_bytes(output_path);
	REQUIRE(bytes.find("Auto-generated merged patch") != std::string::npos);
	REQUIRE(bytes.find("merged_sign") != std::string::npos);
	REQUIRE(contains_line_starting_with(fixture.logs, "[info] saved "));
	REQUIRE_FALSE(contains_line_starting_with(fixture.logs, "[error]"));
}

TEST_CASE("plugin_saver_t::save_active_plugin, editor created plugin is written with the editor description", "[i][qt]")
{
	saver_fixture_t fixture("saver_created_plugin");
	auto & scan = fixture.session.scan();
	fixture.session.register_created_plugin("Mine.esp");
	scan.set_active_plugin("Mine.esp");
	scan.copy_record_to_active_raw("ACTI", "mine_sign", make_activator("mine_sign"));

	fixture.saver.save_active_plugin();

	const auto bytes = read_file_bytes(fixture.folder.file_path("Mine.esp"));
	REQUIRE(bytes.find("Created with yEditor") != std::string::npos);
	REQUIRE(bytes.find("mine_sign") != std::string::npos);
	REQUIRE(contains_line_starting_with(fixture.logs, "[info] saved "));
}

TEST_CASE("plugin_saver_t::save_active_plugin, loaded plugin is rewritten in place with its new record", "[i][qt]")
{
	saver_fixture_t fixture("saver_loaded_plugin");
	auto & scan = fixture.session.scan();
	scan.set_active_from_loaded(0);
	scan.copy_record_to_active_raw("ACTI", "extra_sign", make_activator("extra_sign"));

	fixture.saver.save_active_plugin();

	const auto bytes = read_file_bytes(fixture.folder.file_path("source.esp"));
	REQUIRE(bytes.find("source_sign") != std::string::npos);
	REQUIRE(bytes.find("extra_sign") != std::string::npos);
	REQUIRE(contains_line_starting_with(fixture.logs, "[info] saved "));
	REQUIRE_FALSE(contains_line_starting_with(fixture.logs, "[error]"));
}

TEST_CASE("plugin_saver_t::save_active_plugin, automation mode writes nothing", "[i][qt]")
{
	saver_fixture_t fixture("saver_automation");
	fixture.session.register_created_plugin("Merged Patch.esp");
	fixture.session.scan().set_active_plugin("Merged Patch.esp");
	fixture.saver.set_automation_mode(true);

	fixture.saver.save_active_plugin();

	REQUIRE_FALSE(std::filesystem::exists(fixture.folder.file_path("Merged Patch.esp")));
	REQUIRE(
	    fixture.logs ==
	    std::vector<std::string> { "[info] automation: merged patch kept in memory, not written to disk" });
}

TEST_CASE("plugin_saver_t::save_active_plugin, no output directory logs an error", "[i][qt]")
{
	plugin_session_t session;
	editor_settings_t settings;
	std::vector<std::string> logs;
	plugin_saver_t saver(session, settings, [&logs](const std::string & message) { logs.push_back(message); });
	session.scan().set_active_plugin("Merged Patch.esp");

	saver.save_active_plugin();

	REQUIRE(
	    logs ==
	    std::vector<std::string> { "[error] cannot save active plugin: output path is empty (load_base_path=)" });
}

TEST_CASE("plugin_saver_t::save_active_plugin, navigation rebuilds only when the header record is new", "[i][qt]")
{
	saver_fixture_t fixture("saver_navigation");
	fixture.session.register_created_plugin("Mine.esp");
	fixture.session.scan().set_active_plugin("Mine.esp");

	fixture.saver.save_active_plugin();
	REQUIRE(fixture.navigation_rebuilds == 1);

	fixture.saver.save_active_plugin();
	REQUIRE(fixture.navigation_rebuilds == 1);
}

TEST_CASE("plugin_saver_t::resolve_output_directory, joins the load folder and the folder output setting", "[i][qt]")
{
	saver_fixture_t fixture("saver_output_directory");
	fixture.settings.output_dir_folder = "out";

	const auto expected = QDir::cleanPath(QString::fromStdString((fixture.folder.folder_path() / "out").string()));

	REQUIRE(fixture.saver.resolve_output_directory() == expected.toStdString());
}

TEST_CASE("plugin_saver_t::resolve_active_output_path, created plugin goes to the output directory", "[i][qt]")
{
	saver_fixture_t fixture("saver_active_output_path");
	fixture.session.register_created_plugin("Mine.esp");
	fixture.session.scan().set_active_plugin("Mine.esp");

	const auto expected = QDir(QString::fromStdString(fixture.saver.resolve_output_directory())).filePath("Mine.esp");

	REQUIRE(fixture.saver.resolve_active_output_path() == expected.toStdString());
}
