#include "merge_controller.hpp"
#include "../patcher/patch_builder.hpp"
#include "../session/merged_patch_name.hpp"
#include "../session/plugin_session.hpp"
#include "../view/nav_tree_view.hpp"
#include "../view/record_view.hpp"
#include "active_plugin_controller.hpp"
#include "copy_refusal.hpp"
#include "editor_settings.hpp"
#include "merge_locks_reapply.hpp"
#include "plugin_saver.hpp"
#include <scanner/auto_merge.hpp>
#include <scanner/merge_patch_ops.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
#include <utility/record_behavior.hpp>
#include <utility/string_utils.hpp>
#include <set>
#include <QCoreApplication>
#include <QMessageBox>

merge_controller_t::merge_controller_t(const dependencies_t & dependencies, log_fn_t log_fn)
    : m_session(dependencies.session)
    , m_record_view(dependencies.record_view)
    , m_nav_view(dependencies.nav_view)
    , m_settings(dependencies.settings)
    , m_saver(dependencies.saver)
    , m_active_plugin(dependencies.active_plugin)
    , m_log(std::move(log_fn))
{}

void merge_controller_t::set_refresh_callback(refresh_fn_t refresh_fn)
{
	m_refresh = std::move(refresh_fn);
}

void merge_controller_t::set_lock_changed_callback(lock_changed_fn_t lock_changed_fn)
{
	m_lock_changed = std::move(lock_changed_fn);
}

void merge_controller_t::set_progress_callback(progress_fn_t progress_fn)
{
	m_progress = std::move(progress_fn);
}

void merge_controller_t::set_phase_callback(phase_fn_t phase_fn)
{
	m_phase = std::move(phase_fn);
}

bool merge_controller_t::confirm_merged_patch_regeneration(int merged_idx)
{
	if (m_automation_mode)
		return true;

	const bool merged_exists =
	    merged_idx >= 0 ||
	    (m_session.scan().has_active() &&
	     m_session.scan().plugin_filename(m_session.scan().active_plugin_index()) == merged_patch::filename);

	if (!merged_exists)
		return true;

	const auto answer = QMessageBox::question(
	    nullptr,
	    QCoreApplication::translate("yEditor", "Regenerate Merged Patch"),
	    QCoreApplication::translate(
	        "yEditor", "This will regenerate the merged patch and discard manual changes. Continue?"),
	    QMessageBox::Yes | QMessageBox::No,
	    QMessageBox::No);

	return answer == QMessageBox::Yes;
}

void merge_controller_t::rebuild_merged_patch_conflicts()
{
	if (m_phase)
		m_phase(QCoreApplication::translate("yEditor", "Computing conflicts...").toStdString());

	if (m_progress)
		m_progress(0, 1);

	m_session.rebuild_conflicts([this](size_t done, size_t total)
	{
		if (m_progress)
			m_progress(static_cast<int>(done), static_cast<int>(total));
	});

	m_nav_view.rebuild_preserving_state();
}

bool merge_controller_t::create_merged_patch()
{
	if (m_session.scan().plugin_count() < 1)
	{
		m_log("[error] no plugins loaded");
		return false;
	}

	const int merged_idx = m_active_plugin.find_merged_patch_index();
	if (!confirm_merged_patch_regeneration(merged_idx))
		return false;

	m_active_plugin.activate_merged_patch_target(merged_idx);

	if (m_phase)
		m_phase(QCoreApplication::translate("yEditor", "Merging records...").toStdString());

	create_merge_records();
	rebuild_merged_patch_conflicts();

	m_log("[info] merged patch record count: " + std::to_string(m_session.scan().active_record_count()));
	m_saver.save_active_plugin();
	return true;
}

void merge_controller_t::copy_whole_record(int plugin_idx, const std::string & rec_type, const std::string & record_id)
{
	if (refuse_blocked_copy(rec_type, record_id))
		return;

	const auto * entry = m_session.scan().find(rec_type, record_id);
	if (!entry)
	{
		m_log("[warning] copy_whole_record: no conflict entry for " + rec_type + ":" + record_id);
		return;
	}

	bool copied = false;
	for (const auto & version : entry->versions)
	{
		if (version.plugin_idx != plugin_idx)
			continue;

		m_session.scan().copy_record_to_active(plugin_idx, version.record_index);
		copied = true;
		break;
	}

	if (!copied)
	{
		m_log(
		    "[warning] copy_whole_record: plugin " + std::to_string(plugin_idx) + " has no version of " + rec_type +
		    ":" + record_id);
		return;
	}

	m_log("[info] copied record to active plugin (" + rec_type + ":" + record_id + ")");
	m_saver.note_copy_source(plugin_idx);
	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

bool merge_controller_t::refuse_blocked_copy(const std::string & rec_type, const std::string & record_id)
{
	const auto refusal = copy_refusal(rec_type, record_id);
	if (refusal.empty())
		return false;

	m_log(copy_refusal::log_line(record_id, refusal));
	return true;
}

std::string merge_controller_t::copy_refusal(const std::string & rec_type, const std::string & record_id)
{
	return m_session.scan().record_broken_reason(rec_type, record_id);
}

void merge_controller_t::copy_cell_record(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id,
    const QModelIndex & clicked_index,
    int clicked_col)
{
	if (refuse_blocked_copy(rec_type, record_id))
		return;

	const auto source_content = read_source_content(plugin_idx, rec_type, record_id);
	if (source_content.empty())
	{
		m_log(
		    "[warning] copy_cell_record: empty source content for " + rec_type + ":" + record_id + " in plugin " +
		    std::to_string(plugin_idx));
		return;
	}

	auto partition = sub_record_merge_t::partition_cell(source_content);

	uint32_t selected_frmr = 0;
	bool found_frmr = false;

	QModelIndex walk = clicked_index;
	while (walk.isValid())
	{
		const auto * walk_node = m_record_view.model()->node_from_index(walk);
		if (walk_node && walk_node->type == "FRMR" && walk_node->size == 0)
		{
			if (clicked_col >= 0 && clicked_col < static_cast<int>(walk_node->values.size()) &&
			    !walk_node->values[clicked_col].empty())
			{
				try
				{
					selected_frmr = static_cast<uint32_t>(std::stoul(walk_node->values[clicked_col]));
					found_frmr = true;
				}
				catch (const std::exception & error)
				{
					m_log("[error] invalid FRMR index: " + std::string(error.what()));
				}
			}

			break;
		}

		walk = walk.parent();
	}

	sub_record_sequence_t output = partition.header;

	if (found_frmr)
	{
		for (const auto & group : partition.groups)
		{
			if (group.frmr_index != selected_frmr)
				continue;

			output.insert(output.end(), group.sub_records.begin(), group.sub_records.end());
			break;
		}
	}

	const auto result = m_session.scan().localize_cell_refs_to_active(
	    plugin_idx, sub_record_merge_t::reconstruct_record(source_content, output), {});
	m_session.scan().copy_record_to_active_raw(rec_type, record_id, result);
	m_log("[info] copied CELL record to active plugin (" + record_id + ")");
	m_saver.note_copy_source(plugin_idx);

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::copy_sub_record(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & sub_type,
    int binary_idx)
{
	if (refuse_blocked_copy(rec_type, record_id))
		return;

	const auto source_content = read_source_content(plugin_idx, rec_type, record_id);
	if (source_content.empty())
	{
		m_log(
		    "[warning] copy_sub_record: empty source content for " + rec_type + ":" + record_id + " in plugin " +
		    std::to_string(plugin_idx));
		return;
	}

	const auto merge_content = ensure_active_record(plugin_idx, rec_type, record_id, source_content);
	if (merge_content.empty())
	{
		m_log("[warning] copy_sub_record: could not ensure active record for " + rec_type + ":" + record_id);
		return;
	}

	const auto result = m_session.scan().patch_sub_record_from_plugin(
	    plugin_idx, { merge_content, source_content, sub_type, binary_idx });
	if (!result.success)
	{
		m_log(
		    "[warning] copy_sub_record: patch failed for " + sub_type + " (binary_idx=" + std::to_string(binary_idx) +
		    ") in " + rec_type + ":" + record_id);
		return;
	}

	m_session.scan().copy_record_to_active_raw(rec_type, record_id, finalize_record_content(rec_type, result.content));
	m_log(
	    "[info] copied " + sub_type + " from " + m_session.scan().plugin_filename(plugin_idx) + " to active plugin (" +
	    rec_type + ":" + record_id + ")");
	m_saver.note_copy_source(plugin_idx);

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::copy_group(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id,
    int group_row_idx)
{
	if (refuse_blocked_copy(rec_type, record_id))
		return;

	const auto source_content = read_source_content(plugin_idx, rec_type, record_id);
	if (source_content.empty())
	{
		m_log(
		    "[warning] copy_group: empty source content for " + rec_type + ":" + record_id + " in plugin " +
		    std::to_string(plugin_idx));
		return;
	}

	const auto merge_content = ensure_active_record(plugin_idx, rec_type, record_id, source_content);
	if (merge_content.empty())
	{
		m_log("[warning] copy_group: could not ensure active record for " + rec_type + ":" + record_id);
		return;
	}

	const int column = find_plugin_column(plugin_idx);
	const auto & visible = m_record_view.model()->rows();
	if (group_row_idx < 0 || group_row_idx >= static_cast<int>(visible.size()))
	{
		m_log(
		    "[warning] copy_group: group_row_idx " + std::to_string(group_row_idx) +
		    " out of range (visible=" + std::to_string(visible.size()) + ")");
		return;
	}

	const auto & group_row = visible[group_row_idx];

	if (column < 0 || column >= static_cast<int>(group_row.binary_ranges.size()))
	{
		m_log("[warning] copy_group: column " + std::to_string(column) + " out of range for group binary ranges");
		return;
	}

	const auto & source_range = group_row.binary_ranges[column];
	if (source_range.start < 0)
	{
		m_log("[error] copy_group: no binary range for column " + std::to_string(column));
		return;
	}

	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);
	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);

	if (source_range.end_pos > static_cast<int>(source_subs.size()))
	{
		m_log("[error] copy_group: range exceeds source sub-records");
		return;
	}

	sub_record_sequence_t source_group(
	    source_subs.begin() + source_range.start, source_subs.begin() + source_range.end_pos);

	if (rec_type == "CELL")
	{
		const auto localized = m_session.scan().localize_cell_refs_to_active(
		    plugin_idx, sub_record_merge_t::reconstruct_record(source_content, source_group), {});
		source_group = sub_record_merge_t::parse_sub_records(localized);
	}

	merge_subs.insert(merge_subs.end(), source_group.begin(), source_group.end());

	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	m_session.scan().copy_record_to_active_raw(rec_type, record_id, finalize_record_content(rec_type, patched));
	m_log(
	    "[info] copied group \"" + group_row.label + "\" from " + m_session.scan().plugin_filename(plugin_idx) +
	    " to active plugin (" + rec_type + ":" + record_id + ")");
	m_saver.note_copy_source(plugin_idx);

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::copy_field(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & sub_type,
    size_t sub_size,
    int binary_idx,
    int field_idx)
{
	if (refuse_blocked_copy(rec_type, record_id))
		return;

	const auto source_content = read_source_content(plugin_idx, rec_type, record_id);
	if (source_content.empty())
	{
		m_log(
		    "[warning] copy_field: empty source content for " + rec_type + ":" + record_id + " in plugin " +
		    std::to_string(plugin_idx));
		return;
	}

	const auto merge_content = ensure_active_record(plugin_idx, rec_type, record_id, source_content);
	if (merge_content.empty())
	{
		m_log("[warning] copy_field: could not ensure active record for " + rec_type + ":" + record_id);
		return;
	}

	plugin_scan_t::field_copy_t copy;
	copy.sub_record = { merge_content, source_content, sub_type, binary_idx };
	copy.record_type = rec_type;
	copy.sub_size = sub_size;
	copy.field_idx = field_idx;
	const auto result = m_session.scan().patch_field_from_plugin(plugin_idx, copy);
	if (!result.success)
	{
		m_log(
		    "[warning] copy_field: patch failed for " + sub_type + " field_idx=" + std::to_string(field_idx) +
		    " (binary_idx=" + std::to_string(binary_idx) + ") in " + rec_type + ":" + record_id);
		return;
	}

	m_session.scan().copy_record_to_active_raw(rec_type, record_id, result.content);
	m_log(
	    "[info] copied field " + result.description + " of " + sub_type + " from " +
	    m_session.scan().plugin_filename(plugin_idx) + " to active plugin (" + rec_type + ":" + record_id + ")");
	m_saver.note_copy_source(plugin_idx);

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::copy_bit(const copy_bit_params_t & params)
{
	if (refuse_blocked_copy(params.rec_type, params.record_id))
		return;

	const auto source_content = read_source_content(params.plugin_idx, params.rec_type, params.record_id);
	if (source_content.empty())
	{
		m_log("[warning] copy_bit: empty source content for " + params.rec_type + ":" + params.record_id);
		return;
	}

	const auto merge_content =
	    ensure_active_record(params.plugin_idx, params.rec_type, params.record_id, source_content);
	if (merge_content.empty())
	{
		m_log("[warning] copy_bit: could not ensure active record for " + params.rec_type + ":" + params.record_id);
		return;
	}

	const auto result = merge_patch_ops_t::patch_bit(merge_content, source_content, params.bit);
	if (!result.success)
	{
		m_log(
		    "[warning] copy_bit: patch failed for " + params.bit.sub_type +
		    " bit=" + std::to_string(params.bit.bit_index) + " in " + params.rec_type + ":" + params.record_id);
		return;
	}

	m_session.scan().copy_record_to_active_raw(params.rec_type, params.record_id, result.content);
	m_log(
	    "[info] copied bit " + result.description + " of " + params.bit.sub_type + " from " +
	    m_session.scan().plugin_filename(params.plugin_idx) + " to active plugin (" + params.rec_type + ":" +
	    params.record_id + ")");
	m_saver.note_copy_source(params.plugin_idx);

	refresh_after_active_edit(params.rec_type, params.record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::remove_sub_record(
    const std::string & rec_type,
    const std::string & record_id,
    int binary_idx,
    const std::string & removed_type)
{
	const auto * entry = m_session.scan().find(rec_type, record_id);
	if (!entry)
	{
		m_log("[warning] remove_sub_record: no conflict entry for " + rec_type + ":" + record_id);
		return;
	}

	std::string merge_content;
	for (const auto & version : entry->versions)
	{
		if (!m_session.scan().is_active_plugin(version.plugin_idx))
			continue;

		merge_content = m_session.scan().read_record_content(version.plugin_idx, version.record_index);
		break;
	}

	if (merge_content.empty())
	{
		m_log("[warning] remove_sub_record: no merge content for " + rec_type + ":" + record_id);
		return;
	}

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	if (binary_idx >= static_cast<int>(merge_subs.size()))
	{
		m_log(
		    "[warning] remove_sub_record: binary_idx " + std::to_string(binary_idx) + " out of range (" +
		    std::to_string(merge_subs.size()) + ") in " + rec_type + ":" + record_id);
		return;
	}

	merge_subs.erase(merge_subs.begin() + binary_idx);

	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	m_session.scan().copy_record_to_active_raw(rec_type, record_id, finalize_record_content(rec_type, patched));
	m_log("[info] removed " + removed_type + " from active plugin (" + rec_type + ":" + record_id + ")");

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::remove_group(
    const std::string & rec_type,
    const std::string & record_id,
    view_tree_model_t::binary_range_t range)
{
	const auto * entry = m_session.scan().find(rec_type, record_id);
	if (!entry)
	{
		m_log("[warning] remove_group: no conflict entry for " + rec_type + ":" + record_id);
		return;
	}

	std::string merge_content;
	for (const auto & version : entry->versions)
	{
		if (!m_session.scan().is_active_plugin(version.plugin_idx))
			continue;

		merge_content = m_session.scan().read_record_content(version.plugin_idx, version.record_index);
		break;
	}

	if (merge_content.empty())
	{
		m_log("[warning] remove_group: no merge content for " + rec_type + ":" + record_id);
		return;
	}

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	if (range.end_pos > static_cast<int>(merge_subs.size()))
	{
		m_log(
		    "[warning] remove_group: range end " + std::to_string(range.end_pos) + " out of range (" +
		    std::to_string(merge_subs.size()) + ") in " + rec_type + ":" + record_id);
		return;
	}

	merge_subs.erase(merge_subs.begin() + range.start, merge_subs.begin() + range.end_pos);

	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	m_session.scan().copy_record_to_active_raw(rec_type, record_id, finalize_record_content(rec_type, patched));
	m_log("[info] removed group from active plugin (" + rec_type + ":" + record_id + ")");

	refresh_after_active_edit(rec_type, record_id);
	m_saver.save_active_plugin();
}

void merge_controller_t::remove_record_from_active(const std::string & rec_type, const std::string & record_id)
{
	m_session.scan().remove_from_active(rec_type, record_id);
	m_session.rebuild_conflicts();

	if (m_refresh)
		m_refresh();
	else
		m_nav_view.rebuild_preserving_state();

	m_saver.save_active_plugin();
	m_log("[info] removed " + rec_type + ":" + record_id + " from active plugin");
}

bool merge_controller_t::is_active_locked(const merge_lock_t & lock) const
{
	return m_session.scan().has_active_lock(lock);
}

void merge_controller_t::relock_after_edit(const std::string & rec_type, const std::string & record_id)
{
	const auto existing_locks = m_session.scan().active_locks_for(rec_type, record_id);
	if (existing_locks.empty())
		return;

	m_session.scan().resync_locks_to_active(rec_type, record_id);

	m_active_plugin.persist_active_locks();
	m_log("[info] re-locked " + rec_type + ":" + record_id + " to edited value");
}

std::string merge_controller_t::capture_locked_content(const merge_lock_t & lock) const
{
	return merge_locks_reapply::capture_content(m_session.scan(), lock);
}

void merge_controller_t::toggle_active_lock(const merge_lock_t & lock)
{
	if (m_session.scan().has_active_lock(lock))
	{
		m_session.scan().remove_active_lock(lock);
		m_log("[info] unlocked " + lock.rec_type + ":" + lock.record_id + " in merged patch");
	}
	else
	{
		auto stored = lock;
		stored.frozen_content = capture_locked_content(lock);
		if (stored.frozen_content.empty())
		{
			m_log("[warning] cannot lock " + lock.rec_type + ":" + lock.record_id + ": not in merged patch");
			return;
		}

		if (stored.scope == lock_scope_t::group)
			stored.group_members =
			    sub_record_merge_t::group_members_in_range(stored.frozen_content, stored.group_start, stored.group_end);

		m_session.scan().add_active_lock(stored);
		m_log("[info] locked " + lock.rec_type + ":" + lock.record_id + " in merged patch");
		app_logger_t::add_log(
		    "[debug] lock scope " + std::to_string(static_cast<int>(stored.scope)) + " sub \"" + stored.sub_type +
		        "\" field " + std::to_string(stored.field_index) + " bit " + std::to_string(stored.bit_index) + ", " +
		        std::to_string(m_session.scan().active_locks().size()) + " locks\n",
		    true);
	}

	m_active_plugin.persist_active_locks();

	if (m_lock_changed)
		m_lock_changed(lock.rec_type, lock.record_id);
}

int merge_controller_t::create_merge_records()
{
	merge_config_t config;
	config.patch_plugins = m_session.patch_plugins();
	config.exclusions.set_rules(merge_exclusions_t::parse(m_settings.merge_excludes));
	config.fog_fix_enabled = m_settings.merge_fog_fix_enabled;
	config.summon_fix_enabled = m_settings.merge_summon_fix_enabled;
	config.cell_name_fix_enabled = m_settings.merge_cell_name_fix_enabled;
	app_logger_t::add_log(
	    "[debug] auto-merge: " + std::to_string(config.exclusions.rules().size()) + " exclusion rules, " +
	        std::to_string(config.patch_plugins.size()) + " guard patches, " +
	        std::to_string(m_session.scan().active_locks().size()) + " locks\n",
	    true);

	auto_merge_t merge(m_session.scan());
	merge.set_config(config);
	if (m_progress)
		merge.set_progress_callback(m_progress);
	const auto counters = merge.execute();

	merge_locks_reapply::reapply(m_session.scan());

	for (const auto & entry : merge.log_entries())
		m_log(entry.message);

	return counters.three_way + counters.lists + counters.fixes;
}

void merge_controller_t::set_automation_mode(bool enabled)
{
	m_automation_mode = enabled;
}

std::string merge_controller_t::finalize_record_content(const std::string & rec_type, const std::string & content) const
{
	return sub_record_merge_t::recompute_leveled_indx(rec_type, content);
}

void merge_controller_t::refresh_after_active_edit(const std::string & rec_type, const std::string & record_id)
{
	relock_after_edit(rec_type, record_id);

	m_session.scan().recompute_single_conflict(rec_type, record_id);

	if (m_refresh)
	{
		m_refresh();
		return;
	}

	m_nav_view.refresh_colors();

	const auto * updated = m_session.scan().find(rec_type, record_id);
	if (!updated)
		return;

	m_record_view.display_record(m_session.scan(), *updated);
}

std::string merge_controller_t::read_source_content(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id)
{
	const auto * entry = m_session.scan().find(rec_type, record_id);
	if (!entry)
		return {};

	for (const auto & version : entry->versions)
	{
		if (version.plugin_idx == plugin_idx)
			return m_session.scan().read_record_content(plugin_idx, version.record_index);
	}

	return {};
}

std::string merge_controller_t::ensure_active_record(
    int plugin_idx,
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & source_content)
{
	(void)plugin_idx;
	const auto * merge_content_ptr = m_session.scan().find_active_content(rec_type, record_id);
	if (merge_content_ptr)
		return *merge_content_ptr;

	const auto header_only = sub_record_merge_t::reconstruct_record(source_content, {});
	if (header_only.empty())
		return {};

	m_session.scan().copy_record_to_active_raw(rec_type, record_id, header_only);
	return header_only;
}

int merge_controller_t::find_plugin_column(int plugin_idx) const
{
	const auto & indices = m_record_view.model()->column_plugin_indices();
	for (int column = 0; column < static_cast<int>(indices.size()); ++column)
	{
		if (indices[column] == plugin_idx)
			return column;
	}

	return -1;
}
