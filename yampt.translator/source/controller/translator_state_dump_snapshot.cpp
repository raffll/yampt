#include "translator_state_dump_snapshot.hpp"
#include "../controller/editor_controller.hpp"
#include "../editor/row_filter.hpp"
#include "../highlighter/highlight_applier.hpp"
#include "../model/dict_document.hpp"
#include "../model/record_table_model.hpp"
#include "../model/sidebar_model.hpp"
#include "../session/session.hpp"
#include "../view/annotations_view.hpp"
#include "../view/book_preview_view.hpp"
#include "../view/editor_view.hpp"
#include "../view/filter_tree_view.hpp"
#include "../view/history_view.hpp"
#include "../view/log_view.hpp"
#include "../view/record_table_view.hpp"
#include "../view/status_filter_view.hpp"
#include "../view/translation_suggestion_view.hpp"
#include "../view/validation_view.hpp"
#include "translator_state_dump.hpp"
#include <algorithm>
#include <array>
#include <QComboBox>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTextBrowser>
#include <QToolButton>
#include <QTreeWidget>

namespace translator_state_dump {

namespace {

constexpr int log_tail_line_count = 10;

constexpr std::array<std::pair<file_type_t, const char *>, 6> file_type_names { {
	{ file_type_t::plugin, "plugin" },
	{ file_type_t::base_dict, "base_dict" },
	{ file_type_t::user_dict, "user_dict" },
	{ file_type_t::yaml_l10n, "yaml_l10n" },
	{ file_type_t::loc_file, "loc_file" },
	{ file_type_t::eet_file, "eet_file" },
} };

QString qstring_of(const std::string & text_content)
{
	return QString::fromStdString(text_content);
}

const char * file_type_name(file_type_t type)
{
	for (const auto & [candidate, name] : file_type_names)
	{
		if (candidate == type)
			return name;
	}

	return "";
}

QJsonObject node_to_json(const sidebar_render_node_t & node)
{
	QJsonObject object;
	object["label"] = qstring_of(node.label);
	object["root_path"] = qstring_of(node.root_path);

	QJsonArray items;
	for (const auto & item_node : node.items)
	{
		QJsonObject entry_object;
		entry_object["path"] = qstring_of(item_node.path);
		entry_object["display_text"] = qstring_of(item_node.display_text);
		entry_object["type"] = file_type_name(item_node.type);
		entry_object["is_native_yaml"] = item_node.is_native_yaml;
		items.append(entry_object);
	}
	object["items"] = items;

	QJsonArray children;
	for (const auto & child : node.children)
		children.append(node_to_json(child));
	object["children"] = children;
	return object;
}

QJsonObject snapshot_sidebar(const window_panels_t & panels)
{
	const auto active_path = panels.active_document ? panels.active_document->path() : std::string {};
	const auto model = build_render_model(panels.file_list, panels.session, active_path);

	QJsonArray roots;
	for (const auto & root_object : model.roots)
		roots.append(node_to_json(root_object));

	QJsonArray unsaved;
	for (const auto * document : panels.session.all_dirty())
		unsaved.append(qstring_of(document->path()));

	QJsonObject sidebar;
	sidebar["roots"] = roots;
	sidebar["active_path"] = qstring_of(active_path);
	sidebar["unsaved_paths"] = unsaved;
	sidebar["has_unsaved"] = panels.session.has_any_unsaved();
	sidebar["window_title"] = panels.window.windowTitle();
	return sidebar;
}

QJsonObject row_to_json(const record_table_model_t & model, int row_value)
{
	const auto * row_data = model.row_at(row_value);
	QJsonObject object;
	object["type"] = qstring_of(domain_types::type_to_str(row_data->type));
	object["key"] = qstring_of(row_data->key_text);
	object["is_child"] = row_data->is_child;
	object["old"] = qstring_of(row_data->old_text);
	object["new"] = qstring_of(row_data->new_text);
	object["status"] = QString::fromUtf8(status_to_string(row_data->status).data());
	object["record_index"] = static_cast<int>(row_data->record_index);
	object["source_path"] = qstring_of(row_data->source_path);

	QJsonArray cells;
	for (int column = 0; column < model.columnCount(); ++column)
		cells.append(model.data(model.index(row_value, column), Qt::DisplayRole).toString());
	object["cells"] = cells;
	return object;
}

QJsonObject snapshot_search(const window_panels_t & panels)
{
	const auto & toggles = panels.search_toggles;
	const auto * dict_document = dynamic_cast<const dict_document_t *>(panels.active_document);

	QJsonArray columns;
	if (toggles.column_key.isChecked())
		columns.append("key");
	if (toggles.column_original.isChecked())
		columns.append("original");
	if (toggles.column_translation.isChecked())
		columns.append("translation");

	QJsonObject search;
	search["query"] = panels.search_field.text();
	search["case_sensitive"] = toggles.case_sensitive.isChecked();
	search["regex"] = toggles.regex.isChecked();
	search["all_dicts"] = toggles.all_dicts.isChecked();
	search["all_dicts_active"] = toggles.all_dicts.isChecked() && panels.row_filter.has_query() && dict_document;
	search["columns"] = columns;
	return search;
}

QJsonObject snapshot_table(const window_panels_t & panels)
{
	const auto & model = panels.table_model;

	QJsonArray columns;
	for (int section = 0; section < model.columnCount(); ++section)
		columns.append(model.headerData(section, Qt::Horizontal, Qt::DisplayRole).toString());

	QJsonArray row_array;
	for (int row_value = 0; row_value < model.rowCount(); ++row_value)
		row_array.append(row_to_json(model, row_value));

	QJsonArray selected;
	for (const int row_value : panels.table_view.selected_rows())
		selected.append(row_value);

	QJsonArray type_filter;
	for (const auto type : panels.filter_tree.get_active_types())
		type_filter.append(qstring_of(domain_types::type_to_str(type)));

	QJsonArray status_filter;
	for (const auto status : panels.status_filter.get_active_statuses())
		status_filter.append(QString::fromUtf8(status_to_string(status).data()));

	QJsonObject filters;
	filters["types"] = type_filter;
	filters["statuses"] = status_filter;

	QJsonObject table;
	table["document"] = qstring_of(panels.active_document ? panels.active_document->path() : std::string {});
	table["columns"] = columns;
	table["row_count"] = model.rowCount();
	table["rows"] = row_array;
	table["current_row"] = panels.editor_controller.current_row();
	table["selected_rows"] = selected;
	table["search"] = snapshot_search(panels);
	table["filters"] = filters;
	return table;
}

QJsonObject filter_rows_to_json(const std::vector<filter_row_snapshot_t> & snapshots)
{
	QJsonArray row_array;
	for (const auto & snapshot : snapshots)
	{
		QJsonObject row_value;
		row_value["label"] = qstring_of(snapshot.label);
		row_value["counter"] = qstring_of(snapshot.counter);
		row_value["selected"] = snapshot.selected;
		row_value["hidden"] = snapshot.hidden;
		row_array.append(row_value);
	}

	QJsonObject object;
	object["rows"] = row_array;
	return object;
}

QJsonObject selection_to_json(const QTextEdit::ExtraSelection & selection)
{
	QJsonObject object;
	object["start"] = selection.cursor.selectionStart();
	object["end"] = selection.cursor.selectionEnd();
	object["text"] = selection.cursor.selectedText();
	return object;
}

QJsonArray selections_to_json(const QList<QTextEdit::ExtraSelection> & selections)
{
	QJsonArray array;
	for (const auto & selection : selections)
		array.append(selection_to_json(selection));

	return array;
}

QJsonArray annotation_selections_to_json(const QList<QTextEdit::ExtraSelection> & selections)
{
	QJsonArray array;
	for (const auto & selection : selections)
	{
		auto object = selection_to_json(selection);
		const auto kind_value = static_cast<highlight_kind_t>(selection.format.property(highlight_kind_property).toInt());
		object["kind"] = QString::fromUtf8(highlight_kind_name(kind_value).data());
		array.append(object);
	}

	return array;
}

QJsonObject highlights_to_json(const extra_selections_state_t & selections)
{
	QJsonObject object;
	object["annotations"] = annotation_selections_to_json(selections.annotations);
	object["grammar"] = selections_to_json(selections.grammar);
	object["adapted_diff"] = selections_to_json(selections.adapted_diff);
	object["overflow"] = selections_to_json(selections.overflow);
	return object;
}

QJsonObject snapshot_editor(const window_panels_t & panels)
{
	const auto & editor = panels.editor_view;

	QJsonObject highlights;
	highlights["original"] = highlights_to_json(panels.selections.original);
	highlights["adapted"] = highlights_to_json(panels.selections.adapted);
	highlights["translation"] = highlights_to_json(panels.selections.translation);

	QJsonObject object;
	object["original"] = editor.original_view()->toPlainText();
	object["adapted"] = editor.details_view()->toPlainText();
	object["translation"] = editor.translation_editor()->toPlainText();
	object["read_only"] = editor.translation_editor()->isReadOnly();
	object["loaded_text"] = panels.editor_controller.loaded_text();
	object["highlights"] = highlights;
	return object;
}

QJsonObject tree_item_to_json(const QTreeWidgetItem & item_node)
{
	QJsonArray columns;
	for (int column = 0; column < item_node.columnCount(); ++column)
		columns.append(item_node.text(column));

	QJsonArray children;
	for (int index = 0; index < item_node.childCount(); ++index)
		children.append(tree_item_to_json(*item_node.child(index)));

	QJsonObject object;
	object["columns"] = columns;
	object["children"] = children;
	return object;
}

QJsonObject snapshot_annotations(const window_panels_t & panels)
{
	QJsonArray row_array;
	const auto * tree_widget = panels.side_views.annotations.findChild<QTreeWidget *>();
	for (int index = 0; tree_widget != nullptr && index < tree_widget->topLevelItemCount(); ++index)
		row_array.append(tree_item_to_json(*tree_widget->topLevelItem(index)));

	QJsonObject object;
	object["rows"] = row_array;
	return object;
}

QJsonObject snapshot_history(const window_panels_t & panels)
{
	QJsonArray row_array;
	const auto * list_widget = panels.side_views.history.findChild<QListWidget *>();
	for (int index = 0; list_widget != nullptr && index < list_widget->count(); ++index)
		row_array.append(list_widget->item(index)->text());

	QJsonObject object;
	object["rows"] = row_array;
	return object;
}

QJsonObject snapshot_auto_translate(const window_panels_t & panels)
{
	const auto & suggestion_view = panels.side_views.auto_translate;
	const auto * combo = suggestion_view.findChild<QComboBox *>();

	QJsonArray providers;
	for (int index = 0; combo != nullptr && index < combo->count(); ++index)
		providers.append(combo->itemText(index));

	const auto * active = suggestion_view.active_provider();
	QJsonObject object;
	object["providers"] = providers;
	object["active"] = active ? qstring_of(active->name()) : QString();
	object["active_available"] = active != nullptr && active->is_available();
	const auto * message_box = suggestion_view.findChild<QPlainTextEdit *>();
	object["message_box"] = message_box != nullptr ? message_box->toPlainText() : QString();
	QJsonArray text_outside_box;
	for (const auto * label : suggestion_view.findChildren<QLabel *>())
	{
		if (label->isVisibleTo(&suggestion_view) && !label->text().isEmpty())
			text_outside_box.append(label->text());
	}
	object["text_outside_box"] = text_outside_box;
	return object;
}

QJsonObject snapshot_book_preview(const window_panels_t & panels)
{
	const auto browsers = panels.side_views.book_preview.findChildren<QTextBrowser *>();

	QJsonObject object;
	object["original"] = browsers.size() > 0 ? browsers[0]->toPlainText() : QString();
	object["translation"] = browsers.size() > 1 ? browsers[1]->toPlainText() : QString();
	return object;
}

QJsonObject snapshot_status_bar(const window_panels_t & panels)
{
	const auto * label_widget = panels.side_views.validation.findChild<QLabel *>();

	QJsonObject object;
	object["active_file"] = panels.active_file_label.text();
	object["progress"] = panels.progress_label.text();
	object["message"] = panels.window.statusBar()->currentMessage();
	object["validation"] = label_widget != nullptr ? label_widget->text() : QString();
	return object;
}

QJsonObject snapshot_log(const window_panels_t & panels)
{
	const auto * text_edit = panels.side_views.log.findChild<QPlainTextEdit *>();
	const auto lines = text_edit != nullptr ? text_edit->toPlainText().split('\n') : QStringList {};

	QJsonArray last_lines;
	for (qsizetype index = std::max<qsizetype>(0, lines.size() - log_tail_line_count); index < lines.size(); ++index)
		last_lines.append(lines[index]);

	QJsonObject object;
	object["last_lines"] = last_lines;
	return object;
}

QJsonObject snapshot_validation(const window_panels_t & panels)
{
	const auto * label_widget = panels.side_views.validation.findChild<QLabel *>();

	QJsonObject object;
	object["text"] = label_widget != nullptr ? label_widget->text() : QString();
	return object;
}

} // namespace

QJsonObject snapshot_window(const window_panels_t & panels)
{
	QJsonObject root_object;
	root_object["sidebar"] = snapshot_sidebar(panels);
	root_object["table"] = snapshot_table(panels);
	root_object["filter_tree"] = filter_rows_to_json(panels.filter_tree.row_snapshots());
	root_object["status_filter"] = filter_rows_to_json(panels.status_filter.row_snapshots());
	root_object["editor"] = snapshot_editor(panels);
	root_object["annotations"] = snapshot_annotations(panels);
	root_object["validation"] = snapshot_validation(panels);
	root_object["history"] = snapshot_history(panels);
	root_object["auto_translate"] = snapshot_auto_translate(panels);
	root_object["book_preview"] = snapshot_book_preview(panels);
	root_object["status_bar"] = snapshot_status_bar(panels);
	root_object["log"] = snapshot_log(panels);
	return root_object;
}

} // namespace translator_state_dump
