#pragma once

#include <functional>
#include <string>

class plugin_saver_t;
class plugin_session_t;

class active_plugin_controller_t
{
public:
	using log_fn_t = std::function<void(const std::string &)>;
	using refresh_fn_t = std::function<void()>;

	active_plugin_controller_t(plugin_session_t & session, plugin_saver_t & saver, log_fn_t log_fn);

	void set_refresh_callback(refresh_fn_t refresh_fn);
	void set_navigation_rebuild_callback(refresh_fn_t rebuild_fn);

	void create_new_plugin(const std::string & filename);
	void set_active_plugin(int plugin_idx);
	void load_existing_merged_patch();
	void activate_merged_patch_target(int merged_idx);
	int find_merged_patch_index() const;

	void sync_active_locks();
	void persist_active_locks() const;
	void load_merged_patch_locks();
	std::string merged_patch_locks_path() const;

private:
	void refresh_views();

	plugin_session_t & m_session;
	plugin_saver_t & m_saver;
	log_fn_t m_log;
	refresh_fn_t m_refresh;
	refresh_fn_t m_navigation_rebuild;
};
