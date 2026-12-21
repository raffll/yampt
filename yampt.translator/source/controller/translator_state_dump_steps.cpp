#include "translator_state_dump_steps.hpp"
#include "../controller/editor_controller.hpp"
#include "../model/record_table_model.hpp"
#include "../session/sidebar_controller.hpp"
#include "../view/editor_view.hpp"
#include "../view/filter_tree_view.hpp"
#include "../view/record_table_view.hpp"
#include "../view/status_filter_view.hpp"
#include <QAction>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QListWidget>
#include <QToolButton>

namespace translator_state_dump {

namespace {

struct filter_target_t
{
	std::vector<filter_row_snapshot_t> snapshots;
	QListWidget * list_widget;
};

step_outcome_t failure(const std::string & message)
{
	return { false, message };
}

step_outcome_t require_current_row(const window_panels_t & panels)
{
	if (panels.active_document == nullptr)
		return failure("no document is open");

	if (panels.editor_controller.current_row() < 0)
		return failure("no row is selected");

	return {};
}

step_outcome_t run_open(const step_t & current_step, const window_panels_t & panels)
{
	if (!panels.sidebar_controller.open_file(current_step.file_path) || panels.active_document == nullptr)
		return failure("file not opened " + current_step.file_path);

	return {};
}

step_outcome_t run_select(const step_t & current_step, const window_panels_t & panels)
{
	if (panels.active_document == nullptr)
		return failure("no document is open");

	const auto & model = panels.table_model;
	for (int row_index = 0; row_index < model.rowCount(); ++row_index)
	{
		const auto * row_data = model.row_at(row_index);
		if (row_data->type != current_step.row_type || row_data->key_text != current_step.row_key)
			continue;

		panels.table_view.selectionModel()->setCurrentIndex(
		    model.index(row_index, 0), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
		if (panels.editor_controller.current_row() != row_index)
			return failure("row not loaded " + current_step.row_key);

		return {};
	}

	return failure("row not found " + domain_types::type_to_str(current_step.row_type) + ":" + current_step.row_key);
}

step_outcome_t run_type(const step_t & current_step, const window_panels_t & panels)
{
	if (const auto outcome = require_current_row(panels); !outcome.ok)
		return outcome;

	const auto typed_text = QString::fromStdString(current_step.text_value.value_or(std::string {}));
	panels.editor_view.translation_editor()->setPlainText(typed_text);
	return {};
}

step_outcome_t run_commit(const window_panels_t & panels)
{
	if (const auto outcome = require_current_row(panels); !outcome.ok)
		return outcome;

	emit panels.editor_view.apply_clicked();
	return {};
}

step_outcome_t run_row_action(QAction & action, const window_panels_t & panels)
{
	if (const auto outcome = require_current_row(panels); !outcome.ok)
		return outcome;

	action.trigger();
	return {};
}

step_outcome_t run_set_untranslated(const window_panels_t & panels)
{
	if (panels.active_document == nullptr)
		return failure("no document is open");

	if (panels.table_view.selected_rows().isEmpty())
		return failure("no row is selected");

	panels.status_actions.set_untranslated.trigger();
	return {};
}

step_outcome_t click_filter_row(const filter_target_t & target, const std::string & label)
{
	for (size_t index = 0; target.list_widget != nullptr && index < target.snapshots.size(); ++index)
	{
		if (target.snapshots[index].label != label)
			continue;

		emit target.list_widget->itemClicked(target.list_widget->item(static_cast<int>(index)));
		return {};
	}

	return failure("no filter row " + label);
}

step_outcome_t run_search(const step_t & current_step, const window_panels_t & panels)
{
	const auto & toggles = panels.search_toggles;
	if (current_step.case_sensitive)
		toggles.case_sensitive.setChecked(*current_step.case_sensitive);

	if (current_step.regex)
		toggles.regex.setChecked(*current_step.regex);

	if (current_step.all_dicts)
		toggles.all_dicts.setChecked(*current_step.all_dicts);

	if (current_step.columns)
	{
		toggles.column_key.setChecked(current_step.columns->count(search_column_t::key) > 0);
		toggles.column_original.setChecked(current_step.columns->count(search_column_t::original) > 0);
		toggles.column_translation.setChecked(current_step.columns->count(search_column_t::translation) > 0);
	}

	if (current_step.text_value)
		panels.search_field.setText(QString::fromStdString(*current_step.text_value));

	return {};
}

} // namespace

step_outcome_t run_step(const step_t & current_step, window_panels_t & panels)
{
	const auto & actions = panels.status_actions;
	switch (current_step.step_kind)
	{
	case step_kind_t::open:
		return run_open(current_step, panels);
	case step_kind_t::select:
		return run_select(current_step, panels);
	case step_kind_t::type:
		return run_type(current_step, panels);
	case step_kind_t::commit:
		return run_commit(panels);
	case step_kind_t::copy_original:
		return run_row_action(actions.copy_original, panels);
	case step_kind_t::set_status:
		return run_row_action(
		    current_step.status == status_t::translated ? actions.set_translated : actions.set_in_progress, panels);
	case step_kind_t::set_untranslated:
		return run_set_untranslated(panels);
	case step_kind_t::type_filter:
		return click_filter_row(
		    { panels.filter_tree.row_snapshots(), panels.filter_tree.findChild<QListWidget *>() }, current_step.label);
	case step_kind_t::status_filter:
		return click_filter_row(
		    { panels.status_filter.row_snapshots(), panels.status_filter.findChild<QListWidget *>() },
		    current_step.label);
	case step_kind_t::search:
		return run_search(current_step, panels);
	case step_kind_t::dump:
		return {};
	}

	return failure("unknown step");
}

} // namespace translator_state_dump
