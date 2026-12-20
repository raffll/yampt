#pragma once
#include "../editor/workspace_search.hpp"
#include <QWidget>
class match_highlight_delegate_t;
class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

class workspace_search_view_t : public QWidget
{
	Q_OBJECT

public:
	explicit workspace_search_view_t(QWidget * parent = nullptr);
	void show_results(const workspace_search::search_result_t & result);
signals:
	void search_requested(const QString & phrase);
	void result_activated(const workspace_search::search_hit_t & hit);
private slots:
	void on_search_triggered();
	void on_result_clicked(QTreeWidgetItem * result_row);

private:
	QLineEdit * m_phrase_field = nullptr;
	QPushButton * m_search_button = nullptr;
	QLabel * m_summary_label = nullptr;
	QTreeWidget * m_results_tree = nullptr;
	match_highlight_delegate_t * m_highlight_delegate = nullptr;
	std::vector<workspace_search::search_hit_t> m_hits;
};