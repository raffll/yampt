#include "view_context_menu.hpp"
#include "../session/merged_patch_name.hpp"
#include "../session/plugin_session.hpp"
#include "../view/nav_tree_view.hpp"
#include "../view/record_view.hpp"
#include "active_plugin_controller.hpp"
#include "copy_refusal.hpp"
#include "editor_settings.hpp"
#include "exclusion_rule_writer.hpp"
#include "menu_eligibility.hpp"
#include "merge_controller.hpp"
#include <scanner/merge_exclusions.hpp>
#include <scanner/record_conflict.hpp>
#include <utility/app_logger.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <settings_store.hpp>
#include <string>
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QMenu>
#include <QMessageBox>

static void grey_out_copy(QAction * action, const QString & tooltip)
{
	if (tooltip.isEmpty())
		return;

	action->setEnabled(false);
	action->setToolTip(tooltip);
}

view_context_menu_t::row_kind_caps_t view_context_menu_t::caps_for(row_kind_t kind)
{
	switch (kind)
	{
	case row_kind_t::sub_record:
	case row_kind_t::schema_record:
		return { .can_copy = true, .can_remove = true, .can_lock = true };

	case row_kind_t::group:
	case row_kind_t::field_of_group:
		return { .can_copy = true, .can_remove = true, .can_lock = true };

	case row_kind_t::field_of_schema:
		return { .can_copy = true, .can_remove = true, .can_lock = true };

	case row_kind_t::other:
		return {};
	}

	return {};
}

view_context_menu_t::view_context_menu_t(
    plugin_session_t & session,
    record_view_t & record_view,
    nav_tree_view_t & nav_view,
    merge_controller_t & merge_controller,
    active_plugin_controller_t & active_plugin_controller,
    settings_store_t & settings,
    const editor_settings_t & editor_values,
    settings_changed_fn on_settings_changed)
    : m_session(session)
    , m_record_view(record_view)
    , m_nav_view(nav_view)
    , m_merge(merge_controller)
    , m_active_plugin(active_plugin_controller)
    , m_settings(settings)
    , m_editor_settings(editor_values)
    , m_on_settings_changed(std::move(on_settings_changed))
{}

void view_context_menu_t::show_nav_menu(const QPoint & global_pos, const nav_tree_model_t::node_info_t & info)
{
	if (info.plugin_idx < 0)
		return;

	const bool is_active = m_session.scan().is_active_plugin(info.plugin_idx);
	QMenu menu;

	if (!info.record_id.empty() && is_active)
	{
		add_nav_lock_action(menu, info);

		add_exclude_record_action(menu, info);

		menu.addSeparator();

		menu.addAction(QCoreApplication::translate("yEditor", "Remove Record from Active Plugin"), [this, info]() {
			m_merge.remove_record_from_active(info.rec_type, info.record_id);
		});
	}
	else if (!info.record_id.empty() && !is_active)
	{
		const bool record_in_active = m_session.scan().find_active_content(info.rec_type, info.record_id) != nullptr;
		auto * copy_action =
		    menu.addAction(QCoreApplication::translate("yEditor", "Copy Record to Active Plugin"), [this, info]() {
			m_merge.copy_whole_record(info.plugin_idx, info.rec_type, info.record_id);
		});
		const auto reason = menu_eligibility::copy_disabled_reason(
		    menu_eligibility::whole_record_copy_inputs(
		        { .has_active_plugin = m_session.scan().has_active(),
		          .record_in_active_plugin = record_in_active,
		          .record_type_allows = record_allows_copy(info.rec_type) }));
		grey_out_copy(
		    copy_action,
		    menu_eligibility::copy_block_tooltip(reason, m_merge.copy_refusal(info.rec_type, info.record_id)));

		menu.addSeparator();

		add_exclude_record_action(menu, info);
	}
	else if (!info.rec_type.empty() && info.record_id.empty())
	{
		add_exclude_type_action(menu, info);
	}
	else if (info.rec_type.empty() && info.record_id.empty())
	{
		build_source_file_menu(menu, info);
	}

	if (menu.actions().isEmpty())
		return;

	menu.setToolTipsVisible(true);
	menu.exec(global_pos);
}

void view_context_menu_t::add_nav_lock_action(QMenu & menu, const nav_tree_model_t::node_info_t & info)
{
	merge_lock_t lock;
	lock.rec_type = info.rec_type;
	lock.record_id = info.record_id;
	lock.scope = lock_scope_t::whole_record;
	const auto reason = menu_eligibility::lock_disabled_reason(
	    { .on_merged_patch = m_session.scan().plugin_filename(info.plugin_idx) == merged_patch::filename,
	      .merged_patch_is_active = m_session.scan().is_active_plugin(info.plugin_idx),
	      .record_type_allows = record_allows_lock(info.rec_type),
	      .row_shape_allows = true });
	const bool can_lock = reason == menu_eligibility::disabled_reason_t::none;
	const bool locked = can_lock && m_merge.is_active_locked(lock);
	const auto label = locked ? QCoreApplication::translate("yEditor", "Unlock in Merged Patch")
	                          : QCoreApplication::translate("yEditor", "Lock in Merged Patch");
	auto * action = menu.addAction(label, [this, lock]() { m_merge.toggle_active_lock(lock); });
	action->setEnabled(can_lock);
	action->setToolTip(menu_eligibility::tooltip_for(reason));
}

void view_context_menu_t::build_source_file_menu(QMenu & menu, const nav_tree_model_t::node_info_t & info)
{
	const auto & filename = m_session.scan().plugin_filename(info.plugin_idx);
	const bool is_patch = m_session.patch_plugins().count(filename) > 0;
	const bool is_active = m_session.scan().is_active_plugin(info.plugin_idx);

	auto rules = merge_exclusions_t::parse(m_editor_settings.merge_excludes);
	const exclude_rule_t file_rule { exclude_kind_t::file, filename };
	const bool excluded = std::any_of(
	    rules.begin(), rules.end(), [&file_rule](const exclude_rule_t & rule) { return rule == file_rule; });

	auto * set_active_action =
	    menu.addAction(QCoreApplication::translate("yEditor", "Set as Active Plugin"), [this, info]() {
		m_active_plugin.set_active_plugin(info.plugin_idx);
	});
	set_active_action->setToolTip(
	    QCoreApplication::translate("yEditor", "Make this the plugin that receives copied records"));
	set_active_action->setEnabled(!is_active);

	menu.addSeparator();

	menu.addAction(
	    excluded ? QCoreApplication::translate("yEditor", "Include in Merged Patch")
	             : QCoreApplication::translate("yEditor", "Exclude from Merged Patch"),
	    [this, file_rule, excluded]() { apply_record_exclusion(file_rule, !excluded); });

	if (!plugin_session_t::guard_patch_enabled)
		return;

	menu.addAction(
	    is_patch ? QCoreApplication::translate("yEditor", "Unmark as Guard Patch")
	             : QCoreApplication::translate("yEditor", "Mark as Guard Patch"),
	    [this, info, filename, is_patch]()
	{
		auto patch_copy = m_session.patch_plugins();
		if (is_patch)
			patch_copy.erase(filename);
		else
			patch_copy.insert(filename);

		m_session.set_patch_plugins(patch_copy);
		m_session.save_session_state(m_settings.file_path());
		m_nav_view.notify_plugin_changed(info.plugin_idx);
	});
}

void view_context_menu_t::add_exclude_record_action(QMenu & menu, const nav_tree_model_t::node_info_t & info)
{
	const auto token = merge_exclusions::anchored_id_token(info.record_id);
	auto rules = merge_exclusions_t::parse(m_editor_settings.merge_excludes);

	const bool excluded = std::any_of(rules.begin(), rules.end(), [&token](const exclude_rule_t & rule) {
		return rule.kind == exclude_kind_t::record_id && rule.target == token;
	});

	const auto label = excluded ? QCoreApplication::translate("yEditor", "Include Record in Merged Patch")
	                            : QCoreApplication::translate("yEditor", "Exclude Record from Merged Patch");

	app_logger_t::add_log(
	    "[debug] exclude menu: " + info.rec_type + " \"" + info.record_id + "\" rule " +
	        (excluded ? "present" : "absent") + ", " + std::to_string(rules.size()) + " rules loaded\n",
	    true);

	menu.addAction(
	    label, [this, token, excluded]() { apply_record_exclusion({ exclude_kind_t::record_id, token }, !excluded); });
}

void view_context_menu_t::add_exclude_type_action(QMenu & menu, const nav_tree_model_t::node_info_t & info)
{
	auto rules = merge_exclusions_t::parse(m_editor_settings.merge_excludes);
	const exclude_rule_t type_rule { exclude_kind_t::record_type, info.rec_type };

	const bool excluded = std::any_of(
	    rules.begin(), rules.end(), [&type_rule](const exclude_rule_t & rule) { return rule == type_rule; });

	const auto label = excluded ? QCoreApplication::translate("yEditor", "Include Type in Merged Patch")
	                            : QCoreApplication::translate("yEditor", "Exclude Type from Merged Patch");

	menu.addAction(label, [this, type_rule, excluded]() { apply_record_exclusion(type_rule, !excluded); });
}

void view_context_menu_t::apply_record_exclusion(const exclude_rule_t & rule, bool add_rule)
{
	const auto rule_count = exclusion_rule_writer::apply_change(m_settings, { rule, add_rule });
	app_logger_t::add_log(
	    "[debug] exclusion rule " + std::string(add_rule ? "added" : "removed") + ": " +
	        merge_exclusions_t::kind_token(rule.kind) + ":" + rule.target + ", " + std::to_string(rule_count) +
	        " rules saved\n",
	    true);

	if (m_on_settings_changed)
		m_on_settings_changed();
}

void view_context_menu_t::show_view_menu(const QPoint & global_pos, const QModelIndex & index)
{
	if (!index.isValid())
		return;

	const auto * node = m_record_view.model()->node_from_index(index);
	if (!node)
		return;

	const auto & row = *node;
	const auto & rec_type = m_record_view.model()->record_type();
	const auto & record_id = m_record_view.model()->record_id();
	const bool is_field_row = index.parent().isValid();
	const int parent_row_idx = is_field_row ? index.parent().row() : index.row();

	const auto & visible = m_record_view.model()->rows();
	if (!is_field_row && (parent_row_idx < 0 || parent_row_idx >= static_cast<int>(visible.size())))
		return;

	const int col = index.column() - 1;
	const bool has_valid_column =
	    col >= 0 && col < static_cast<int>(m_record_view.model()->column_plugin_indices().size());

	const int plugin_idx = has_valid_column ? m_record_view.model()->column_plugin_indices()[col] : -1;

	const int bin_idx =
	    (has_valid_column && col < static_cast<int>(row.binary_ranges.size())) ? row.binary_ranges[col].start : -1;

	const auto kind = [&]() -> row_kind_t
	{
		if (is_field_row && row.type.empty())
			return row_kind_t::field_of_schema;

		if (row.type.empty())
			return row_kind_t::other;

		if (is_field_row && !row.children.empty() && row.size == 0)
			return row_kind_t::field_of_group;

		if (is_field_row)
			return row_kind_t::field_of_schema;

		if (!row.children.empty() && row.size == 0)
			return row_kind_t::group;

		if (!row.children.empty() && row.size > 0 && bin_idx >= 0)
			return row_kind_t::schema_record;

		if (row.children.empty() && bin_idx >= 0)
			return row_kind_t::sub_record;

		return row_kind_t::other;
	}();

	view_menu_context_t context { index,          row,  rec_type, record_id, plugin_idx, col, bin_idx,
		                          parent_row_idx, kind, false,    false };
	QMenu menu;

	if (has_valid_column)
	{
		const bool is_on_active = m_session.scan().is_active_plugin(plugin_idx);
		const bool is_on_merged_patch = m_session.scan().plugin_filename(plugin_idx) == merged_patch::filename;
		const bool record_in_active = m_session.scan().find_active_content(rec_type, record_id) != nullptr;
		context.on_merged_patch = is_on_merged_patch;
		context.on_active_plugin = is_on_active;
		const auto plan = menu_eligibility::plan_view_menu(
		    { .clicked_plugin_is_active = is_on_active,
		      .clicked_plugin_is_merged_patch = is_on_merged_patch,
		      .record_in_active_plugin = record_in_active,
		      .row_has_copy_target = caps_for(kind).can_copy });
		if (plan.lock_menu)
			build_lock_menu(menu, context);
		if (plan.copy_menu == menu_eligibility::view_copy_menu_t::whole_record)
			build_copy_to_merge_menu(menu, context);
		if (plan.copy_menu == menu_eligibility::view_copy_menu_t::row_level)
			build_source_copy_menu(menu, context);
	}

	if (kind == row_kind_t::sub_record || kind == row_kind_t::schema_record)
		build_sub_record_ignore_menu(menu, context);

	if (has_valid_column && m_session.scan().has_active() && m_session.scan().is_active_plugin(plugin_idx))
		build_merge_remove_menu(menu, context);

	if (menu.actions().isEmpty())
		return;

	menu.setToolTipsVisible(true);
	menu.exec(global_pos);
}

void view_context_menu_t::build_sub_record_ignore_menu(QMenu & menu, const view_menu_context_t & context)
{
	const auto target = context.rec_type + ":" + context.row.type;
	auto rules = merge_exclusions_t::parse(m_editor_settings.merge_excludes);

	const bool excluded_by_sub = std::any_of(rules.begin(), rules.end(), [&target](const exclude_rule_t & rule) {
		return rule.kind == exclude_kind_t::sub_record && rule.target == target;
	});

	if (!menu.actions().isEmpty())
		menu.addSeparator();

	const auto label = excluded_by_sub ? QCoreApplication::translate("yEditor", "Include Sub-Record \"%1\"")
	                                   : QCoreApplication::translate("yEditor", "Exclude Sub-Record \"%1\"");

	menu.addAction(label.arg(QString::fromStdString(target)), [this, target, excluded_by_sub]() {
		toggle_ignore_rule(target, excluded_by_sub);
	});
}

void view_context_menu_t::toggle_ignore_rule(const std::string & rule, bool remove_rule)
{
	exclusion_rule_writer::apply_change(m_settings, { { exclude_kind_t::sub_record, rule }, !remove_rule });
	if (m_on_settings_changed)
		m_on_settings_changed();
}

void view_context_menu_t::build_copy_to_merge_menu(QMenu & menu, const view_menu_context_t & context)
{
	const auto * behavior = find_record_behavior(context.rec_type);

	if (behavior->copy_strategy == copy_strategy_t::header_and_selected_group)
	{
		auto * action =
		    menu.addAction(QCoreApplication::translate("yEditor", "Copy Record to Active Plugin"), [this, &context]() {
			m_merge.copy_cell_record(
			    context.plugin_idx, context.rec_type, context.record_id, context.index, context.col);
		});
		grey_out_whole_record_copy(action, context);
	}
	else
	{
		auto * action =
		    menu.addAction(QCoreApplication::translate("yEditor", "Copy Record to Active Plugin"), [this, &context]() {
			m_merge.copy_whole_record(context.plugin_idx, context.rec_type, context.record_id);
		});
		grey_out_whole_record_copy(action, context);
	}
}

field_binary_resolver::resolved_field_t view_context_menu_t::resolve_schema_field(
    const view_menu_context_t & context) const
{
	std::vector<const view_tree_model_t::view_node_t *> ancestors;
	QModelIndex ancestor_index = context.index.parent();

	while (ancestor_index.isValid())
	{
		ancestors.push_back(m_record_view.model()->node_from_index(ancestor_index));
		ancestor_index = ancestor_index.parent();
	}

	return field_binary_resolver::resolve(ancestors, context.col, context.row.schema_field_index);
}

field_binary_resolver::resolved_bit_t view_context_menu_t::resolve_schema_bit(const view_menu_context_t & context) const
{
	std::vector<const view_tree_model_t::view_node_t *> ancestors;
	QModelIndex ancestor_index = context.index.parent();

	while (ancestor_index.isValid())
	{
		ancestors.push_back(m_record_view.model()->node_from_index(ancestor_index));
		ancestor_index = ancestor_index.parent();
	}

	return field_binary_resolver::resolve_bit(
	    ancestors, context.col, context.row.schema_field_index, context.row.bit_index);
}

void view_context_menu_t::add_copy_bit_action(QMenu & menu, const view_menu_context_t & context)
{
	const auto resolved = resolve_schema_bit(context);
	if (!resolved.found)
	{
		auto * unresolved = menu.addAction(QCoreApplication::translate("yEditor", "Copy Bit to Active Plugin"));
		grey_out_copy(
		    unresolved, menu_eligibility::tooltip_for(menu_eligibility::disabled_reason_t::row_shape_forbids));
		return;
	}
	merge_controller_t::copy_bit_params_t params;
	params.plugin_idx = context.plugin_idx;
	params.rec_type = context.rec_type;
	params.record_id = context.record_id;
	params.bit.record_type = context.rec_type;
	params.bit.sub_type = resolved.sub_type;
	params.bit.sub_size = resolved.sub_size;
	params.bit.binary_idx = resolved.binary_index;
	params.bit.field_idx = resolved.field_index;
	params.bit.bit_index = resolved.bit_index;

	auto * action =
	    menu.addAction(QCoreApplication::translate("yEditor", "Copy Bit to Active Plugin"), [this, params]() {
		m_merge.copy_bit(params);
	});
	grey_out_ineligible_copy(action, context);
}

void view_context_menu_t::add_copy_group_action(QMenu & menu, const view_menu_context_t & context)
{
	auto * action =
	    menu.addAction(QCoreApplication::translate("yEditor", "Copy Group to Active Plugin"), [this, &context]() {
		m_merge.copy_group(context.plugin_idx, context.rec_type, context.record_id, context.parent_row_idx);
	});
	grey_out_ineligible_copy(action, context);
}

void view_context_menu_t::grey_out_ineligible_copy(QAction * action, const view_menu_context_t & context)
{
	const auto reason = menu_eligibility::copy_disabled_reason(
	    { .has_active_plugin = m_session.scan().has_active(),
	      .record_in_active_plugin = false,
	      .record_type_allows = record_allows_copy(context.rec_type),
	      .row_shape_allows = caps_for(context.kind).can_copy });
	grey_out_copy(
	    action,
	    menu_eligibility::copy_block_tooltip(reason, m_merge.copy_refusal(context.rec_type, context.record_id)));
}

void view_context_menu_t::grey_out_whole_record_copy(QAction * action, const view_menu_context_t & context)
{
	const auto reason = menu_eligibility::copy_disabled_reason(
	    menu_eligibility::whole_record_copy_inputs(
	        { .has_active_plugin = m_session.scan().has_active(),
	          .record_in_active_plugin = context.on_active_plugin,
	          .record_type_allows = record_allows_copy(context.rec_type) }));
	grey_out_copy(
	    action,
	    menu_eligibility::copy_block_tooltip(reason, m_merge.copy_refusal(context.rec_type, context.record_id)));
}

void view_context_menu_t::build_source_copy_menu(QMenu & menu, const view_menu_context_t & context)
{
	switch (context.kind)
	{
	case row_kind_t::sub_record:
	case row_kind_t::schema_record:
	{
		const auto sub_type = context.row.type;
		const auto bin_idx = context.bin_idx;
		auto * action = menu.addAction(
		    QCoreApplication::translate("yEditor", "Copy Sub-Record to Active Plugin"),
		    [this, &context, sub_type, bin_idx]()
		{ m_merge.copy_sub_record(context.plugin_idx, context.rec_type, context.record_id, sub_type, bin_idx); });
		grey_out_ineligible_copy(action, context);
		break;
	}

	case row_kind_t::group:
	{
		add_copy_group_action(menu, context);
		break;
	}

	case row_kind_t::field_of_schema:
	{
		if (context.row.bit_index >= 0)
		{
			add_copy_bit_action(menu, context);
			break;
		}

		const auto resolved = resolve_schema_field(context);
		if (!resolved.found)
		{
			auto * unresolved = menu.addAction(QCoreApplication::translate("yEditor", "Copy Field to Active Plugin"));
			grey_out_copy(
			    unresolved, menu_eligibility::tooltip_for(menu_eligibility::disabled_reason_t::row_shape_forbids));
			break;
		}
		const auto sub_type = resolved.sub_type;
		const auto sub_size = resolved.sub_size;
		const int field_bin = resolved.binary_index;
		const int child_field_idx = context.row.schema_field_index;

		auto * action = menu.addAction(
		    QCoreApplication::translate("yEditor", "Copy Field to Active Plugin"),
		    [this, &context, sub_type, sub_size, field_bin, child_field_idx]()
		{
			m_merge.copy_field(
			    context.plugin_idx,
			    context.rec_type,
			    context.record_id,
			    sub_type,
			    sub_size,
			    field_bin,
			    child_field_idx);
		});
		grey_out_ineligible_copy(action, context);
		break;
	}

	case row_kind_t::field_of_group:
	{
		add_copy_group_action(menu, context);
		break;
	}

	case row_kind_t::other:
		break;
	}
}

void view_context_menu_t::build_merge_remove_menu(QMenu & menu, const view_menu_context_t & context)
{
	if (!caps_for(context.kind).can_remove)
		return;

	const auto & visible = m_record_view.model()->rows();

	switch (context.kind)
	{
	case row_kind_t::sub_record:
	case row_kind_t::schema_record:
	{
		if (context.bin_idx >= 0)
		{
			const auto removed_type = context.row.type;
			const auto bin_idx = context.bin_idx;

			if (!menu.actions().isEmpty())
				menu.addSeparator();

			menu.addAction(
			    QCoreApplication::translate("yEditor", "Remove Sub-Record from Active Plugin"),
			    [this, &context, bin_idx, removed_type]()
			{ m_merge.remove_sub_record(context.rec_type, context.record_id, bin_idx, removed_type); });
		}

		break;
	}

	case row_kind_t::group:
	case row_kind_t::field_of_group:
	{
		if (context.kind == row_kind_t::field_of_group &&
		    (context.parent_row_idx < 0 || context.parent_row_idx >= static_cast<int>(visible.size())))
			break;

		const auto & target_row =
		    (context.kind == row_kind_t::field_of_group) ? visible[context.parent_row_idx] : context.row;

		if (context.col < 0 || context.col >= static_cast<int>(target_row.binary_ranges.size()))
			break;

		auto merge_range = target_row.binary_ranges[context.col];

		if (merge_range.start >= 0)
		{
			if (!menu.actions().isEmpty())
				menu.addSeparator();

			menu.addAction(
			    QCoreApplication::translate("yEditor", "Remove Group from Active Plugin"),
			    [this, &context, merge_range]()
			{ m_merge.remove_group(context.rec_type, context.record_id, merge_range); });
		}

		break;
	}

	case row_kind_t::field_of_schema:
	{
		const auto resolved = resolve_schema_field(context);
		if (!resolved.found)
			break;

		const int merge_bin = resolved.binary_index;
		const auto removed_type = resolved.sub_type;

		if (!menu.actions().isEmpty())
			menu.addSeparator();

		menu.addAction(
		    QCoreApplication::translate("yEditor", "Remove Sub-Record from Active Plugin"),
		    [this, &context, merge_bin, removed_type]()
		{ m_merge.remove_sub_record(context.rec_type, context.record_id, merge_bin, removed_type); });

		break;
	}

	case row_kind_t::other:
		break;
	}
}

merge_lock_t view_context_menu_t::build_lock_for(const view_menu_context_t & context) const
{
	merge_lock_t lock;
	lock.rec_type = context.rec_type;
	lock.record_id = context.record_id;

	switch (context.kind)
	{
	case row_kind_t::sub_record:
	case row_kind_t::schema_record:
		lock.scope = lock_scope_t::sub_record;
		lock.sub_type = context.row.type;
		lock.occurrence = context.row.occurrence;
		lock.sub_size = context.row.size;
		break;

	case row_kind_t::field_of_schema:
	{
		if (context.row.bit_index >= 0)
		{
			const auto resolved = resolve_schema_bit(context);
			lock.scope = lock_scope_t::bit;
			lock.sub_type = resolved.sub_type;
			lock.sub_size = resolved.sub_size;
			lock.field_index = resolved.field_index;
			lock.bit_index = resolved.bit_index;
			lock.occurrence = resolved.occurrence;
			break;
		}

		const auto resolved = resolve_schema_field(context);
		lock.scope = lock_scope_t::field;
		lock.sub_type = resolved.sub_type;
		lock.sub_size = resolved.sub_size;
		lock.field_index = context.row.schema_field_index;
		lock.occurrence = resolved.occurrence;
		break;
	}

	case row_kind_t::group:
	case row_kind_t::field_of_group:
	{
		lock.scope = lock_scope_t::group;

		const auto & visible = m_record_view.model()->rows();
		if (context.parent_row_idx < 0 || context.parent_row_idx >= static_cast<int>(visible.size()))
			break;

		const auto & group_row = visible[context.parent_row_idx];
		if (context.col < 0 || context.col >= static_cast<int>(group_row.binary_ranges.size()))
			break;

		const auto & range = group_row.binary_ranges[context.col];
		if (range.start < 0)
			break;

		lock.group_start = range.start;
		lock.group_end = range.end_pos;
		break;
	}

	case row_kind_t::other:
		lock.scope = lock_scope_t::whole_record;
		break;
	}

	return lock;
}

void view_context_menu_t::build_lock_menu(QMenu & menu, const view_menu_context_t & context)
{
	const auto lock = build_lock_for(context);
	const bool needs_sub_type =
	    lock.scope == lock_scope_t::sub_record || lock.scope == lock_scope_t::field || lock.scope == lock_scope_t::bit;
	const bool invalid_sub_type = needs_sub_type && lock.sub_type.empty();
	const bool invalid_group = lock.scope == lock_scope_t::group && lock.group_start < 0;
	const auto reason = menu_eligibility::lock_disabled_reason(
	    { .on_merged_patch = context.on_merged_patch,
	      .merged_patch_is_active = context.on_active_plugin,
	      .record_type_allows = record_allows_lock(context.rec_type),
	      .row_shape_allows = caps_for(context.kind).can_lock && !invalid_sub_type && !invalid_group });
	const bool can_lock = reason == menu_eligibility::disabled_reason_t::none;
	const bool locked = can_lock && m_merge.is_active_locked(lock);

	if (!menu.actions().isEmpty())
		menu.addSeparator();

	const auto label = locked ? QCoreApplication::translate("yEditor", "Unlock in Merged Patch")
	                          : QCoreApplication::translate("yEditor", "Lock in Merged Patch");

	auto * action =
	    can_lock ? menu.addAction(label, [this, lock]() { m_merge.toggle_active_lock(lock); }) : menu.addAction(label);
	action->setEnabled(can_lock);
	action->setToolTip(menu_eligibility::tooltip_for(reason));
}
