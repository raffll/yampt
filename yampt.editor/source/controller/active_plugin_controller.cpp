#include "active_plugin_controller.hpp"
#include "../session/merged_patch_name.hpp"
#include "../session/plugin_session.hpp"
#include "merge_locks_file.hpp"
#include "plugin_saver.hpp"
#include <utility/app_logger.hpp>
#include <filesystem>

active_plugin_controller_t::active_plugin_controller_t(
    plugin_session_t & session,
    plugin_saver_t & saver,
    log_fn_t log_fn)
    : m_session(session)
    , m_saver(saver)
    , m_log(std::move(log_fn))
{}

void active_plugin_controller_t::set_refresh_callback(refresh_fn_t refresh_fn)
{
	m_refresh = std::move(refresh_fn);
}

void active_plugin_controller_t::set_navigation_rebuild_callback(refresh_fn_t rebuild_fn)
{
	m_navigation_rebuild = std::move(rebuild_fn);
}

void active_plugin_controller_t::refresh_views()
{
	if (m_refresh)
		m_refresh();
	else if (m_navigation_rebuild)
		m_navigation_rebuild();
}

static void stamp_current_modified_time(const std::string & path)
{
	std::error_code error_code;
	std::filesystem::last_write_time(path, std::filesystem::file_time_type::clock::now(), error_code);
	if (error_code)
		app_logger_t::add_log("[warning] could not set modified time on \"" + path + "\"\r\n");
}

void active_plugin_controller_t::create_new_plugin(const std::string & filename)
{
	if (filename.empty())
		return;

	m_session.register_created_plugin(filename);
	m_session.scan().set_active_plugin(filename);
	m_session.scan().set_active_locks({});

	m_saver.save_active_plugin();

	const auto saved_path = m_saver.resolve_active_output_path();
	if (!saved_path.empty())
	{
		stamp_current_modified_time(saved_path);
		m_session.scan().reload_active_plugin(saved_path);
	}

	m_session.rebuild_conflicts();
	refresh_views();
	m_log("[info] created new plugin: " + filename);
}

void active_plugin_controller_t::set_active_plugin(int plugin_idx)
{
	if (plugin_idx < 0 || plugin_idx >= static_cast<int>(m_session.scan().plugin_count()))
		return;

	if (m_session.scan().is_active_plugin(plugin_idx))
		return;

	m_session.scan().set_active_from_loaded(plugin_idx);

	if (m_session.scan().plugin_filename(plugin_idx) == merged_patch::filename)
		load_merged_patch_locks();
	else
		m_session.scan().set_active_locks({});

	m_session.rebuild_conflicts();
	refresh_views();
	m_log("[info] set active plugin: " + m_session.scan().plugin_filename(plugin_idx));
}

void active_plugin_controller_t::activate_merged_patch_target(int merged_idx)
{
	m_session.register_created_plugin(std::string(merged_patch::filename));

	if (merged_idx >= 0)
		m_session.scan().set_active_from_loaded(merged_idx);
	else
		m_session.scan().set_active_plugin(std::string(merged_patch::filename));

	load_merged_patch_locks();
}

void active_plugin_controller_t::load_existing_merged_patch()
{
	const auto path = m_saver.resolve_active_output_path();
	if (path.empty())
		return;

	if (!std::filesystem::exists(path))
	{
		m_log("[warning] merged patch not found: " + path);
		return;
	}

	if (m_session.scan().has_active())
		return;

	auto merge_filename = std::filesystem::path(path).filename().string();

	for (int i = 0; i < static_cast<int>(m_session.scan().plugin_count()); ++i)
	{
		if (m_session.scan().plugin_filename(i) == merge_filename)
		{
			m_session.scan().set_active_from_loaded(i);
			load_merged_patch_locks();
			m_session.rebuild_conflicts();
			m_log("[info] tagged existing plugin as merge: " + merge_filename);
			return;
		}
	}

	try
	{
		if (!m_session.scan().load_plugin(path))
		{
			m_log("[error] cannot load merged patch (not a TES3 file): " + path);
			return;
		}

		const int loaded_idx = static_cast<int>(m_session.scan().plugin_count()) - 1;
		m_session.scan().set_active_from_loaded(loaded_idx);
		load_merged_patch_locks();
		m_session.rebuild_conflicts();
		m_log("[info] loaded existing merged patch: " + path);
	}
	catch (const std::exception & error)
	{
		m_log("[error] cannot load merged patch: " + std::string(error.what()));
	}
}

int active_plugin_controller_t::find_merged_patch_index() const
{
	const auto & scan = m_session.scan();
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
	{
		if (scan.plugin_filename(i) == merged_patch::filename)
			return i;
	}

	return -1;
}

void active_plugin_controller_t::sync_active_locks()
{
	const int active_idx = m_session.scan().active_plugin_index();
	if (active_idx >= 0 && m_session.scan().plugin_filename(active_idx) == merged_patch::filename)
		load_merged_patch_locks();
	else
		m_session.scan().set_active_locks({});
}

std::string active_plugin_controller_t::merged_patch_locks_path() const
{
	return merge_locks_file::path_in_directory(m_saver.resolve_output_directory());
}

void active_plugin_controller_t::persist_active_locks() const
{
	merge_locks_file::save(merged_patch_locks_path(), m_session.scan().active_locks());
}

void active_plugin_controller_t::load_merged_patch_locks()
{
	m_session.scan().set_active_locks(merge_locks_file::load(merged_patch_locks_path()));
}
