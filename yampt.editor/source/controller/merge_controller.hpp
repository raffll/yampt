#pragma once

#include "../model/edit_log.hpp"
#include "../model/view_tree_model.hpp"
#include <scanner/merge_patch_ops.hpp>
#include <scanner/merge_patch_store.hpp>
#include <functional>
#include <string>

class active_plugin_controller_t;
class plugin_saver_t;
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

	struct dependencies_t
	{
		plugin_session_t & session;
		record_view_t & record_view;
		nav_tree_view_t & nav_view;
		const editor_settings_t & settings;
		plugin_saver_t & saver;
		active_plugin_controller_t & active_plugin;
	};

	merge_controller_t(const dependencies_t & dependencies, log_fn_t log_fn);

	void set_refresh_callback(refresh_fn_t refresh_fn);
	void set_lock_changed_callback(lock_changed_fn_t lock_changed_fn);
	void set_progress_callback(progress_fn_t progress_fn);
	void set_phase_callback(phase_fn_t phase_fn);

	bool create_merged_patch();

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

	// Automation (yEditor --dump-state): the regenerate question is answered Yes and nothing is written to disk.
	void set_automation_mode(bool enabled);

private:
	bool confirm_merged_patch_regeneration(int merged_idx);
	void rebuild_merged_patch_conflicts();
	int create_merge_records();
	std::string capture_locked_content(const merge_lock_t & lock) const;
	// Logs the refusal and returns true when copy_refusal is not empty.
	bool refuse_blocked_copy(const std::string & rec_type, const std::string & record_id);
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

	plugin_session_t & m_session;
	record_view_t & m_record_view;
	nav_tree_view_t & m_nav_view;
	const editor_settings_t & m_settings;
	plugin_saver_t & m_saver;
	active_plugin_controller_t & m_active_plugin;
	bool m_automation_mode = false;
	log_fn_t m_log;
	refresh_fn_t m_refresh;
	lock_changed_fn_t m_lock_changed;
	progress_fn_t m_progress;
	phase_fn_t m_phase;
};
