#include "workspace_search_view.hpp"
#include "match_highlight_delegate.hpp"
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {
constexpr int hit_index_role = Qt::UserRole + 1;
constexpr int dictionary_column = 0;
constexpr int key_column = 1;
constexpr int original_column = 2;
constexpr int translation_column = 3;
constexpr int dictionary_column_width = 180;
constexpr int key_column_width = 160;
constexpr int text_column_width = 280;
} // namespace

workspace_search_view_t::workspace_search_view_t(QWidget * parent)
    : QWidget(parent)
{
	auto * layout = new QVBoxLayout(this);
	layout->setContentsMargins(2, 2, 2, 2);
	layout->setSpacing(2);
	auto * input_layout = new QHBoxLayout();
	m_phrase_field = new QLineEdit(this);
	m_phrase_field->setPlaceholderText(tr("Search all dictionaries"));
	m_phrase_field->setClearButtonEnabled(true);
	m_phrase_field->setObjectName("workspace_search_phrase");
	m_search_button = new QPushButton(tr("Search"), this);
	m_search_button->setToolTip(tr("Search the phrase in every open dictionary"));
	input_layout->addWidget(m_phrase_field, 1);
	input_layout->addWidget(m_search_button);
	layout->addLayout(input_layout);
	m_summary_label = new QLabel(this);
	layout->addWidget(m_summary_label);
	m_results_tree = new QTreeWidget(this);
	m_results_tree->setObjectName("workspace_search_results");
	m_results_tree->setRootIsDecorated(false);
	m_results_tree->setUniformRowHeights(true);
	m_results_tree->setColumnCount(4);
	m_results_tree->setHeaderLabels({ tr("Dictionary"), tr("Key"), tr("Original"), tr("Translation") });
	m_results_tree->setColumnWidth(dictionary_column, dictionary_column_width);
	m_results_tree->setColumnWidth(key_column, key_column_width);
	m_results_tree->setColumnWidth(original_column, text_column_width);
	m_results_tree->setColumnWidth(translation_column, text_column_width);
	m_highlight_delegate = new match_highlight_delegate_t(m_results_tree);
	m_results_tree->setItemDelegate(m_highlight_delegate);
	layout->addWidget(m_results_tree, 1);
	connect(m_phrase_field, &QLineEdit::returnPressed, this, &workspace_search_view_t::on_search_triggered);
	connect(m_search_button, &QPushButton::clicked, this, &workspace_search_view_t::on_search_triggered);
	connect(m_results_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem * result_row) {
		on_result_clicked(result_row);
	});
	connect(m_results_tree, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem * result_row) {
		on_result_clicked(result_row);
	});
}

void workspace_search_view_t::on_search_triggered()
{
	emit search_requested(m_phrase_field->text());
}

void workspace_search_view_t::show_results(const workspace_search::search_result_t & result)
{
	m_results_tree->clear();
	m_hits = result.hits;
	m_highlight_delegate->set_phrase(m_phrase_field->text().toStdString());
	for (size_t hit_index = 0; hit_index < m_hits.size(); ++hit_index)
	{
		const auto & hit = m_hits[hit_index];
		auto * result_row = new QTreeWidgetItem(m_results_tree);
		result_row->setText(dictionary_column, QFileInfo(QString::fromStdString(hit.document_path)).fileName());
		result_row->setText(key_column, QString::fromStdString(hit.row.key_text));
		result_row->setText(original_column, QString::fromStdString(hit.row.old_text));
		result_row->setText(translation_column, QString::fromStdString(hit.row.new_text));
		result_row->setData(dictionary_column, hit_index_role, static_cast<qulonglong>(hit_index));
	}
	const auto count = static_cast<int>(m_hits.size());
	if (m_hits.empty())
		m_summary_label->setText(tr("No results"));
	else if (result.truncated)
		m_summary_label->setText(tr("First %n result(s) shown", nullptr, count));
	else
		m_summary_label->setText(tr("%n result(s)", nullptr, count));
}

void workspace_search_view_t::on_result_clicked(QTreeWidgetItem * result_row)
{
	if (!result_row)
		return;
	const auto hit_index = static_cast<size_t>(result_row->data(dictionary_column, hit_index_role).toULongLong());
	if (hit_index >= m_hits.size())
		return;
	emit result_activated(m_hits[hit_index]);
}