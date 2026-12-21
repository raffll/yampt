#pragma once

#include "../patcher/patch_builder.hpp"
#include "copy_sources.hpp"
#include <scanner/dialogue_arranger.hpp>
#include <functional>
#include <string>
#include <vector>

class plugin_session_t;
struct editor_settings_t;

class plugin_saver_t
{
public:
	using log_fn_t = std::function<void(const std::string &)>;
	using navigation_rebuild_fn_t = std::function<void()>;

	struct header_text_t
	{
		std::string author;
		std::string description;
	};

	plugin_saver_t(plugin_session_t & session, const editor_settings_t & settings, log_fn_t log_fn);

	void set_navigation_rebuild_callback(navigation_rebuild_fn_t rebuild_fn);

	// Automation (yEditor --dump-state): nothing is written to disk.
	void set_automation_mode(bool enabled);

	void save_active_plugin();
	std::string resolve_output_directory() const;
	std::string resolve_active_output_path() const;

	void note_copy_source(int plugin_idx);
	void clear_copy_sources();

private:
	bool save_active_to_file(const std::string & output_path, const header_text_t & header_text);
	bool save_loaded_plugin_to_file(const std::string & output_path);
	bool is_editor_created_plugin(const std::string & filename) const;
	void fill_patch_builder_from_active();
	void log_dialogue_arrangement(const dialogue_arranger::arrange_result_t & arranged);
	void recompute_header_conflict(const std::string & merge_filename);
	std::vector<patch_builder_t::master_entry_t> build_master_list() const;

	plugin_session_t & m_session;
	const editor_settings_t & m_settings;
	log_fn_t m_log;
	navigation_rebuild_fn_t m_navigation_rebuild;
	bool m_automation_mode = false;
	copy_sources_t m_copy_sources;
};
