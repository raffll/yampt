#pragma once

#include "../controller/active_plugin_controller.hpp"
#include "../controller/editor_settings.hpp"
#include "../controller/merge_controller.hpp"
#include "../controller/plugin_saver.hpp"
#include "../controller/view_context_menu.hpp"
#include "../model/conflict_sub_record_filter.hpp"
#include "../model/edit_log.hpp"
#include "../model/editable_column_set.hpp"
#include "../model/lua_tree_model.hpp"
#include "../model/nav_tree_model.hpp"
#include "../session/plugin_session.hpp"
#include "history_view.hpp"
#include "lua_tree_view.hpp"
#include "messages_view.hpp"
#include "nav_tree_view.hpp"
#include "preview_view.hpp"
#include "record_view.hpp"
#include <scanner/lua_scanner.hpp>
#include <scanner/plugin_scan.hpp>
#include <memory>
#include <QLabel>
#include <QProgressDialog>
#include <QSettings>
#include <QSplitter>
#include <QTabWidget>
#include <QWidget>

class lua_scan_worker_t;
class settings_store_t;

class plugin_workspace_view_t : public QWidget
{
	Q_OBJECT

public:
	explicit plugin_workspace_view_t(settings_store_t & settings, QWidget * parent = nullptr);

	void save_session_state();
	void restore_session_state();

	// Automation (yEditor --dump-state). Each call runs the same code as the matching action in the window; only the
	// steps that need a person are replaced: the folder picker (the folder is given), the plugin selection dialog (every
	// plugin, as the dialog preselects them), and the regenerate question (Yes). Progress dialogs and the Lua scan are
	// skipped, and nothing is written to disk or to yEditor.ini.
	void set_automation_mode(bool enabled);
	void apply_saved_view_settings();
	bool automation_load_folder(const std::string & folder);
	bool automation_load_plugins(const std::vector<std::string> & paths);
	bool automation_create_merged_patch();
	const view_tree_model_t * automation_show_record(const std::string & rec_type, const std::string & record_id);

	const plugin_session_t & automation_session() const
	{
		return *m_session;
	}

	const active_plugin_controller_t & automation_active_plugin_controller() const
	{
		return *m_active_plugin_controller;
	}

	conflict_sub_record_filter::display_scope_t automation_conflict_scope() const;
	const editor_settings_t & automation_editor_settings() const
	{
		return m_editor_settings;
	}

	void set_conflicts_only(bool value);
	void set_show_deleted_strikeout(bool value);
	void set_show_optional_placeholders(bool value);

	bool is_conflicts_only() const
	{
		return m_conflicts_only;
	}

	bool is_hide_duplicates() const
	{
		return m_hide_duplicates;
	}

	bool is_show_openmw_stubs() const
	{
		return m_show_openmw_stubs;
	}

	bool is_show_deleted_strikeout() const;
	bool is_show_optional_placeholders() const;

	QLabel * count_label() const
	{
		return m_lbl_count;
	}

	QLabel * status_label() const
	{
		return m_status_label;
	}

	void refresh_views();
	void reset_all_filters();

	QWidget * sidebar_widget() const
	{
		return m_nav_tabs;
	}

	QWidget * bottom_panel_widget() const
	{
		return m_bottom_tabs;
	}

	void set_preview_scroll_sync(bool enabled);

	QString active_plugin_filename() const;

public slots:
	void on_load_data_files();
	void on_load_mo2_profile();
	void on_load_openmw_cfg();
	void on_unload_all();
	void on_create_merged_patch();
	void on_create_new_plugin();
	void on_clean_all();
	void on_advanced_filter();
	void on_settings_changed();
	void set_hide_duplicates(bool hide);
	void set_show_openmw_stubs(bool show);
	void apply_search(
	    const std::string & query,
	    bool search_in_id,
	    bool search_in_name,
	    bool case_sensitive,
	    bool regex_mode);

private slots:
	void on_nav_selection_changed(const nav_tree_model_t::node_info_t & info);
	void on_lua_selection_changed(const lua_tree_model_t::node_info_t & info);
	void on_nav_context_menu(const QPoint & global_pos, const nav_tree_model_t::node_info_t & info);
	void on_filter_changed();
	void on_view_context_menu(const QPoint & global_pos, const QModelIndex & index);
	void on_view_copy();
	void on_view_selection_changed(const QModelIndex & current);

signals:
	void filters_active_changed(bool active);
	void active_plugin_changed(const QString & filename);

private:
	void setup_views();
	void setup_connections();
	void rebuild_after_load();
	void update_status();
	void log_message(const std::string & msg);
	void rebuild_nav_preserving_state();
	void refresh_all_views();
	void apply_merge_excludes();
	void on_merge_lock_changed(const std::string & rec_type, const std::string & record_id);
	void clear_views_if_record_filtered_out();
	void load_plugins_from_paths(const std::vector<std::string> & paths, const std::string & base_path);
	void display_record_in_view(const conflict_entry_t & entry);
	std::string first_existing_previous_value(const QModelIndex & current) const;
	QString build_mode_prefix() const;
	void start_lua_scan();
	void on_lua_scan_complete(const lua_scan_result_t & result);
	nav_tree_model_t::filter_state_t build_effective_filter() const;
	void apply_conflict_display_scope();
	void apply_effective_filter();
	void show_progress(const QString & label);
	void update_progress(int done, int total);
	void set_progress_phase(const QString & label);
	void hide_progress();

	settings_store_t & m_settings;
	editor_settings_t m_editor_settings;
	plugin_session_t * m_session = nullptr;
	std::unique_ptr<plugin_saver_t> m_plugin_saver;
	std::unique_ptr<active_plugin_controller_t> m_active_plugin_controller;
	merge_controller_t * m_merge_controller = nullptr;
	view_context_menu_t * m_context_menu = nullptr;
	field_edit_controller_t * m_edit_controller = nullptr;
	editable_column_set_t m_editable_columns;

	bool m_conflicts_only = false;
	QLabel * m_lbl_count = nullptr;

	QSplitter * m_main_splitter = nullptr;
	QSplitter * m_content_splitter = nullptr;
	QTabWidget * m_nav_tabs = nullptr;
	nav_tree_view_t * m_nav_view = nullptr;
	lua_tree_view_t * m_lua_view = nullptr;
	record_view_t * m_record_view = nullptr;
	messages_view_t * m_messages = nullptr;
	preview_view_t * m_preview = nullptr;
	history_view_t * m_history_view = nullptr;
	QTabWidget * m_bottom_tabs = nullptr;

	edit_log_t m_edit_history;

	lua_scan_worker_t * m_lua_scan_worker = nullptr;
	lua_scan_result_t m_lua_scan_result;

	QLabel * m_status_label = nullptr;
	QProgressDialog * m_progress_dialog = nullptr;
	QString m_progress_label;

	nav_tree_model_t::filter_state_t m_advanced_filter;
	nav_tree_model_t::filter_state_t m_search_filter;
	bool m_hide_duplicates = false;
	bool m_automation_mode = false;
	void apply_saved_view_settings(QSettings & settings);
	void load_selected_plugins(const std::vector<std::string> & paths, const std::string & base_path);
	bool create_merged_patch_and_refresh();
	bool m_show_openmw_stubs = false;
};
