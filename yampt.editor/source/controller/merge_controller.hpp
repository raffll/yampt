#pragma once

#include "../model/edit_log.hpp"
#include "../model/view_tree_model.hpp"
#include "../patcher/patch_builder.hpp"
#include <scanner/dialogue_arranger.hpp>
#include <scanner/merge_patch_ops.hpp>
#include <scanner/merge_patch_store.hpp>
#include <functional>
#include <map>
#include <set>
#include <string>

class plugin_session_t;
class record_view_t;
class nav_tree_view_t;
struct editor_settings_t;
class QModelIndex;

class merge_controller_t
{
public:
	using log_fn_t = std::function<void(const std::string &)>;
	using refresh_fn_t = std::function<void()>;
	using lock_changed_fn_t = std::function<void(const std::string & rec_type, const std::string & record_id)>;
	using progress_fn_t = std::function<void(int done, int total)>;
	using phase_fn_t = std::function<void(const std::string & label)>;

	merge_controller_t(
	    plugin_session_t & session,
	    record_view_t & record_view,
	    nav_tree_view_t & nav_view,
	    const editor_settings_t & settings,
	    log_fn_t log_fn);

	void set_refresh_callback(refresh_fn_t refresh_fn);
	void set_lock_changed_callback(lock_changed_fn_t lock_changed_fn);
	void set_progress_callback(progress_fn_t progress_fn);
	void set_phase_callback(phase_fn_t phase_fn);

	bool create_merged_patch();
	void load_existing_merged_patch();
	void create_new_plugin(const std::string & filename);
	void set_active_plugin(int plugin_idx);
	std::string resolve_output_directory() const;

	void copy_whole_record(int plugin_idx, const std::string & rec_type, const std::string & record_id);
	void copy_cell_record(
	    int plugin_idx,
	    const std::string & rec_type,
	    const std::string & record_id,
	    const QModelIndex & clicked_index,
	    int clicked_col);
	void copy_sub_record(
	    int plugin_idx,
	    const std::string & rec_type,
	    const std::string & record_id,
	    const std::string & sub_type,
	    int binary_idx);
	void copy_group(int plugin_idx, const std::string & rec_type, const std::string & record_id, int group_row_idx);
	// Empty when this record may be copied. Otherwise why every copy action on it is refused: a CELL with a broken
	// placed reference in any loaded plugin (plugin_scan_t::record_broken_reason). The context menus grey the copy
	// actions out with this text.
	std::string copy_refusal(const std::string & rec_type, const std::string & record_id);
	void copy_field(
	    int plugin_idx,
	    const std::string & rec_type,
	    const std::string & record_id,
	    const std::string & sub_type,
	    size_t sub_size,
	    int binary_idx,
	    int field_idx);

	struct copy_bit_params_t
	{
		int plugin_idx = -1;
		std::string rec_type;
		std::string record_id;
		merge_patch_ops_t::bit_patch_params_t bit;
	};

	void copy_bit(const copy_bit_params_t & params);

	void remove_sub_record(
	    const std::string & rec_type,
	    const std::string & record_id,
	    int binary_idx,
	    const std::string & removed_type);
	void remove_group(
	    const std::string & rec_type,
	    const std::string & record_id,
	    view_tree_model_t::binary_range_t range);

	void remove_record_from_active(const std::string & rec_type, const std::string & record_id);

	void toggle_active_lock(const merge_lock_t & lock);
	bool is_active_locked(const merge_lock_t & lock) const;

	void save_active_plugin();

	// Automation (yEditor --dump-state): the regenerate question is answered Yes and nothing is written to disk.
	void set_automation_mode(bool enabled);
	std::string merged_patch_locks_path() const;
	void clear_copy_sources();
	void sync_active_locks();
	void persist_active_locks();

private:
	bool confirm_merged_patch_regeneration(int merged_idx);
	void activate_merged_patch_target(int merged_idx);
	void rebuild_merged_patch_conflicts();
	int create_merge_records();
	void reapply_locks();
	std::string capture_locked_content(const merge_lock_t & lock) const;
	std::string resolve_active_output_path() const;
	std::string output_dir_relative_for_source() const;
	bool save_active_to_file(
	    const std::string & output_path,
	    const std::string & author,
	    const std::string & description);
	bool save_loaded_plugin_to_file(const std::string & output_path);
	bool is_editor_created_plugin(const std::string & filename) const;
	void fill_patch_builder_from_active();
	void log_dialogue_arrangement(const dialogue_arranger::arrange_result_t & arranged);
	// Logs the refusal and returns true when copy_refusal is not empty.
	bool refuse_blocked_copy(const std::string & rec_type, const std::string & record_id);
	void note_copy_source(int plugin_idx);
	std::vector<patch_builder_t::master_entry_t> collect_copy_source_masters() const;
	patch_builder_t::master_entry_t master_entry_for_plugin(int plugin_idx) const;
	void refresh_after_active_edit(const std::string & rec_type, const std::string & record_id);
	void relock_after_edit(const std::string & rec_type, const std::string & record_id);
	std::string finalize_record_content(const std::string & rec_type, const std::string & content) const;

	std::string read_source_content(int plugin_idx, const std::string & rec_type, const std::string & record_id);
	std::string ensure_active_record(
	    int plugin_idx,
	    const std::string & rec_type,
	    const std::string & record_id,
	    const std::string & source_content);
	int find_plugin_column(int plugin_idx) const;
	int find_merged_patch_index() const;
	void save_merged_patch_locks() const;
	void load_merged_patch_locks();
	std::vector<patch_builder_t::master_entry_t> build_master_list() const;

	plugin_session_t & m_session;
	record_view_t & m_record_view;
	nav_tree_view_t & m_nav_view;
	const editor_settings_t & m_settings;
	bool m_automation_mode = false;
	log_fn_t m_log;
	refresh_fn_t m_refresh;
	lock_changed_fn_t m_lock_changed;
	progress_fn_t m_progress;
	phase_fn_t m_phase;
	std::map<std::string, std::set<std::string>> m_copy_sources;
};
