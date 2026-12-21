#include "editor_plugin_folder.hpp"
#include <catch2/catch_all.hpp>
#include <controller/active_plugin_controller.hpp>
#include <controller/editor_settings.hpp>
#include <controller/merge_locks_file.hpp>
#include <controller/plugin_saver.hpp>
#include <session/plugin_session.hpp>
#include <filesystem>
#include <string>
#include <vector>

using editor_plugin_folder::contains_line_starting_with;
using editor_plugin_folder::scoped_folder_t;

namespace {
merge_lock_t make_whole_record_lock(const std::string & record_id)
{
	merge_lock_t lock;
	lock.rec_type = "ACTI";
	lock.record_id = record_id;
	lock.scope = lock_scope_t::whole_record;
	lock.frozen_content = "frozen";
	return lock;
}

struct controller_fixture_t
{
	explicit controller_fixture_t(const std::string & folder_name)
	    : folder(folder_name)
	    , saver(session, settings, [this](const std::string & message) { logs.push_back(message); })
	    , controller(session, saver, [this](const std::string & message) { logs.push_back(message); })
	{
		controller.set_refresh_callback([this]() { ++refresh_count; });
	}

	void load(const std::vector<std::string> & filenames)
	{
		std::vector<std::string> paths;
		for (const auto & filename : filenames)
			paths.push_back(folder.write_plugin(filename, filename + "_sign"));

		session.load_from_folder(paths, folder.folder_path().string());
	}

	void write_locks(const std::vector<merge_lock_t> & locks)
	{
		merge_locks_file::save(controller.merged_patch_locks_path(), locks);
	}

	scoped_folder_t folder;
	plugin_session_t session;
	editor_settings_t settings;
	std::vector<std::string> logs;
	int refresh_count = 0;
	plugin_saver_t saver;
	active_plugin_controller_t controller;
};
} // namespace

TEST_CASE("active_plugin_controller_t::set_active_plugin, index out of range changes nothing", "[i][qt]")
{
	controller_fixture_t fixture("active_out_of_range");
	fixture.load({ "first.esp" });

	fixture.controller.set_active_plugin(-1);
	fixture.controller.set_active_plugin(1);

	REQUIRE_FALSE(fixture.session.scan().has_active());
	REQUIRE(fixture.logs.empty());
	REQUIRE(fixture.refresh_count == 0);
}

TEST_CASE("active_plugin_controller_t::set_active_plugin, already active plugin changes nothing", "[i][qt]")
{
	controller_fixture_t fixture("active_already_active");
	fixture.load({ "first.esp", "second.esp" });
	fixture.controller.set_active_plugin(1);
	const auto log_count = fixture.logs.size();

	fixture.controller.set_active_plugin(1);

	REQUIRE(fixture.logs.size() == log_count);
	REQUIRE(fixture.refresh_count == 1);
}

TEST_CASE("active_plugin_controller_t::set_active_plugin, ordinary plugin becomes active with empty locks", "[i][qt]")
{
	controller_fixture_t fixture("active_ordinary_plugin");
	fixture.load({ "first.esp", "second.esp" });
	fixture.session.scan().add_active_lock(make_whole_record_lock("stale"));

	fixture.controller.set_active_plugin(1);

	REQUIRE(fixture.session.scan().is_active_plugin(1));
	REQUIRE(fixture.session.scan().active_locks().empty());
	REQUIRE(fixture.refresh_count == 1);
	REQUIRE(fixture.logs.back() == "[info] set active plugin: second.esp");
}

TEST_CASE(
    "active_plugin_controller_t::set_active_plugin, merged patch becomes active with locks from its file",
    "[i][qt]")
{
	controller_fixture_t fixture("active_merged_patch_locks");
	fixture.load({ "Merged Patch.esp", "first.esp" });
	fixture.controller.set_active_plugin(1);
	fixture.write_locks({ make_whole_record_lock("kept") });

	fixture.controller.set_active_plugin(0);

	REQUIRE(fixture.session.scan().is_active_plugin(0));
	REQUIRE(fixture.session.scan().active_locks().size() == 1);
	REQUIRE(fixture.session.scan().active_locks()[0].record_id == "kept");
	REQUIRE(fixture.logs.back() == "[info] set active plugin: Merged Patch.esp");
}

TEST_CASE(
    "active_plugin_controller_t::set_active_plugin, falls back to navigation rebuild without a refresh callback",
    "[i][qt]")
{
	plugin_session_t session;
	editor_settings_t settings;
	std::vector<std::string> logs;
	plugin_saver_t saver(session, settings, [&logs](const std::string & message) { logs.push_back(message); });
	active_plugin_controller_t controller(
	    session, saver, [&logs](const std::string & message) { logs.push_back(message); });
	int rebuilds = 0;
	controller.set_navigation_rebuild_callback([&rebuilds]() { ++rebuilds; });
	scoped_folder_t folder("active_navigation_rebuild");
	session.load_from_folder({ folder.write_plugin("first.esp", "first_sign") }, folder.folder_path().string());

	controller.set_active_plugin(0);

	REQUIRE(rebuilds == 1);
}

TEST_CASE(
    "active_plugin_controller_t::create_new_plugin, writes the plugin and makes it active with empty locks",
    "[i][qt]")
{
	controller_fixture_t fixture("active_create_new_plugin");
	fixture.load({ "first.esp" });
	fixture.session.scan().add_active_lock(make_whole_record_lock("stale"));

	fixture.controller.create_new_plugin("Mine.esp");

	const auto & scan = fixture.session.scan();
	REQUIRE(std::filesystem::exists(fixture.folder.file_path("Mine.esp")));
	REQUIRE(fixture.session.created_plugins().count("Mine.esp") == 1);
	REQUIRE(scan.plugin_filename(scan.active_plugin_index()) == "Mine.esp");
	REQUIRE(scan.active_locks().empty());
	REQUIRE(fixture.refresh_count == 1);
	REQUIRE(fixture.logs.back() == "[info] created new plugin: Mine.esp");
}

TEST_CASE("active_plugin_controller_t::create_new_plugin, empty file name changes nothing", "[i][qt]")
{
	controller_fixture_t fixture("active_create_empty_name");
	fixture.load({ "first.esp" });
	const auto log_count = fixture.logs.size();

	fixture.controller.create_new_plugin("");

	REQUIRE_FALSE(fixture.session.scan().has_active());
	REQUIRE(fixture.logs.size() == log_count);
	REQUIRE(fixture.refresh_count == 0);
}

TEST_CASE("active_plugin_controller_t::load_existing_merged_patch, missing file logs a warning", "[i][qt]")
{
	controller_fixture_t fixture("active_load_missing");
	fixture.load({ "first.esp" });

	fixture.controller.load_existing_merged_patch();

	REQUIRE(contains_line_starting_with(fixture.logs, "[warning] merged patch not found: "));
	REQUIRE_FALSE(fixture.session.scan().has_active());
}

TEST_CASE("active_plugin_controller_t::load_existing_merged_patch, loads the file and takes its locks", "[i][qt]")
{
	controller_fixture_t fixture("active_load_existing");
	fixture.load({ "first.esp" });
	fixture.folder.write_plugin("Merged Patch.esp", "merged_sign");
	fixture.write_locks({ make_whole_record_lock("kept") });

	fixture.controller.load_existing_merged_patch();

	const auto & scan = fixture.session.scan();
	REQUIRE(scan.plugin_filename(scan.active_plugin_index()) == "Merged Patch.esp");
	REQUIRE(scan.active_locks().size() == 1);
	REQUIRE(contains_line_starting_with(fixture.logs, "[info] loaded existing merged patch: "));
}

TEST_CASE("active_plugin_controller_t::load_existing_merged_patch, keeps an already active plugin", "[i][qt]")
{
	controller_fixture_t fixture("active_load_keeps_active");
	fixture.load({ "first.esp" });
	fixture.session.scan().set_active_from_loaded(0);
	fixture.folder.write_plugin("Merged Patch.esp", "merged_sign");

	fixture.controller.load_existing_merged_patch();

	REQUIRE(fixture.session.scan().is_active_plugin(0));
	REQUIRE(fixture.session.scan().plugin_count() == 1);
}

TEST_CASE(
    "active_plugin_controller_t::sync_active_locks, merged patch loads locks and other plugins clear them",
    "[i][qt]")
{
	controller_fixture_t fixture("active_sync_locks");
	fixture.load({ "Merged Patch.esp", "first.esp" });
	fixture.write_locks({ make_whole_record_lock("kept") });

	fixture.controller.sync_active_locks();
	REQUIRE(fixture.session.scan().active_locks().size() == 1);

	fixture.session.scan().set_active_from_loaded(1);
	fixture.controller.sync_active_locks();
	REQUIRE(fixture.session.scan().active_locks().empty());
}

TEST_CASE("active_plugin_controller_t::persist_active_locks, writes the active locks to the locks file", "[i][qt]")
{
	controller_fixture_t fixture("active_persist_locks");
	fixture.load({ "Merged Patch.esp" });
	fixture.session.scan().add_active_lock(make_whole_record_lock("saved"));

	fixture.controller.persist_active_locks();

	const auto stored = merge_locks_file::load(fixture.controller.merged_patch_locks_path());
	REQUIRE(stored.size() == 1);
	REQUIRE(stored[0].record_id == "saved");
}

TEST_CASE("active_plugin_controller_t::merged_patch_locks_path, sits next to the merged patch", "[i][qt]")
{
	controller_fixture_t fixture("active_locks_path");
	fixture.load({ "first.esp" });

	const auto expected = merge_locks_file::path_in_directory(fixture.saver.resolve_output_directory());

	REQUIRE(fixture.controller.merged_patch_locks_path() == expected);
	REQUIRE_FALSE(expected.empty());
}

TEST_CASE("active_plugin_controller_t::find_merged_patch_index, finds the merged patch or reports none", "[i][qt]")
{
	controller_fixture_t fixture("active_find_merged");
	fixture.load({ "first.esp", "Merged Patch.esp" });
	REQUIRE(fixture.controller.find_merged_patch_index() == 1);

	controller_fixture_t without_merged("active_find_merged_none");
	without_merged.load({ "first.esp" });
	REQUIRE(without_merged.controller.find_merged_patch_index() == -1);
}

TEST_CASE(
    "active_plugin_controller_t::activate_merged_patch_target, new merged patch is created active with its locks",
    "[i][qt]")
{
	controller_fixture_t fixture("active_activate_new");
	fixture.load({ "first.esp" });
	fixture.write_locks({ make_whole_record_lock("kept") });

	fixture.controller.activate_merged_patch_target(-1);

	const auto & scan = fixture.session.scan();
	REQUIRE(fixture.session.created_plugins().count("Merged Patch.esp") == 1);
	REQUIRE(scan.plugin_filename(scan.active_plugin_index()) == "Merged Patch.esp");
	REQUIRE(scan.active_locks().size() == 1);
}

TEST_CASE("active_plugin_controller_t::activate_merged_patch_target, loaded merged patch becomes active", "[i][qt]")
{
	controller_fixture_t fixture("active_activate_loaded");
	fixture.load({ "first.esp", "Merged Patch.esp" });

	fixture.controller.activate_merged_patch_target(1);

	REQUIRE(fixture.session.scan().is_active_plugin(1));
	REQUIRE(fixture.session.created_plugins().count("Merged Patch.esp") == 1);
}
