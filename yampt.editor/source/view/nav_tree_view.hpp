#pragma once

#include "../model/nav_tree_model.hpp"
#include <set>
#include <string>
#include <QWidget>

class QTreeView;
class QKeyEvent;
class plugin_scan_t;
class editable_column_set_t;

class nav_tree_view_t : public QWidget
{
	Q_OBJECT

public:
	nav_tree_view_t(plugin_scan_t & scan, const merge_lock_set_t & locks, QWidget * parent = nullptr);

	void rebuild();
	void rebuild_preserving_state();
	void refresh_colors();
	void notify_record_changed(const std::string & rec_type, const std::string & record_id);
	void notify_plugin_changed(int plugin_idx);
	void set_filter(const nav_tree_model_t::filter_state_t & state);
	void clear_filter();
	void set_merge_excludes(const std::string & serialized);
	void set_hide_duplicates(bool hide);
	void set_hide_openmw_stubs(bool hide);
	void set_show_deleted_strikeout(bool value);
	void set_patch_plugins(const std::set<std::string> * patch);
	void set_editable_columns(const editable_column_set_t * editable);
	void set_display_codepage(codepage_t codepage);

	nav_tree_model_t::node_info_t current_selection() const;
	nav_tree_model_t::node_info_t node_at(const QModelIndex & index) const;
	void select_record(const std::string & rec_type, const std::string & record_id);
	QModelIndex find_index(const std::string & rec_type, const std::string & record_id) const;
	QModelIndex parent_index(const QModelIndex & index) const;

	QTreeView * tree_widget() const;

signals:
	void selection_changed(const nav_tree_model_t::node_info_t & info);
	void context_menu_requested(const QPoint & global_pos, const nav_tree_model_t::node_info_t & info);

private:
	bool eventFilter(QObject * obj, QEvent * event) override;
	bool handle_type_ahead(QKeyEvent * key_event);
	int next_matching_plugin_row(const std::string & lowered_prefix, int start_row) const;
	bool handle_viewport_drag(QEvent * event);
	void connect_debug_signals();
	void save_expansion_state();
	void restore_expansion_state();
	void restore_selection(const nav_tree_model_t::node_info_t & info);
	std::string node_path_key(const QModelIndex & index) const;

	QTreeView * m_tree = nullptr;
	nav_tree_model_t * m_model = nullptr;
	std::set<std::string> m_expanded_items;
};
