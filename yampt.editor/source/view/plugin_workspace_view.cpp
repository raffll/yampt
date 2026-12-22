#include "plugin_workspace_view.hpp"
#include "../dialog/filter_dialog.hpp"
#include "../dialog/plugin_select_dialog.hpp"
#include "../model/conflict_sub_record_filter.hpp"
#include "../model/filter_composer.hpp"
#include "../session/lua_scan_worker.hpp"
#include "../session/plugin_session.hpp"
#include "count_label_format.hpp"
#include "editor_delegates.hpp"
#include <scanner/batch_cleaner.hpp>
#include <scanner/merge_exclusions.hpp>
#include <scanner/record_conflict.hpp>
#include <utility/app_logger.hpp>
#include <utility/string_utils.hpp>
#include <log_mirror.hpp>
#include <set>
#include <settings_store.hpp>
#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QProgressDialog>
#include <QScreen>
#include <QSettings>
#include <QShortcut>
#include <QTreeView>
#include <QVBoxLayout>

plugin_workspace_view_t::plugin_workspace_view_t(settings_store_t & settings, QWidget * parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_editor_settings(editor_settings::read(settings))
{
	auto * main_layout = new QVBoxLayout(this);
	main_layout->setContentsMargins(4, 4, 4, 4);
	main_layout->setSpacing(4);

	m_lbl_count = new QLabel(this);

	m_session = new plugin_session_t(this);

	setup_views();

	m_edit_controller = new field_edit_controller_t(*m_session, this);
	m_preview->set_edit_controller(m_edit_controller);
	m_preview->set_editable_columns(&m_editable_columns);

	main_layout->addWidget(m_main_splitter, 1);

	m_status_label = new QLabel(this);

	m_nav_tabs = new QTabWidget(this);
	m_nav_tabs->setTabPosition(QTabWidget::North);

	m_nav_view = new nav_tree_view_t(m_session->scan(), m_session->locks(), m_nav_tabs);
	m_nav_view->set_patch_plugins(&m_session->patch_plugins());
	m_nav_view->set_editable_columns(&m_editable_columns);

	m_lua_view = new lua_tree_view_t(m_nav_tabs);

	m_nav_tabs->addTab(m_nav_view, tr("Plugins"));
	m_nav_tabs->addTab(m_lua_view, tr("Lua"));

	m_content_splitter->insertWidget(0, m_nav_tabs);

	m_record_view = new record_view_t(this);
	m_record_view->model()->set_patch_plugins(&m_session->patch_plugins());
	m_record_view->model()->set_merge_locks(&m_session->locks());
	m_record_view->model()->set_editable_columns(&m_editable_columns);
	m_record_view->model()->set_display_codepage(static_cast<codepage_t>(m_editor_settings.display_codepage));
	m_nav_view->set_display_codepage(static_cast<codepage_t>(m_editor_settings.display_codepage));
	apply_conflict_display_scope();
	m_content_splitter->insertWidget(1, m_record_view);
	m_content_splitter->setSizes({ 300, 600 });

	m_plugin_saver = std::make_unique<plugin_saver_t>(
	    *m_session, m_editor_settings, [this](const std::string & msg) { log_message(msg); });
	m_plugin_saver->set_navigation_rebuild_callback([this]() { m_nav_view->rebuild_preserving_state(); });

	m_active_plugin_controller = std::make_unique<active_plugin_controller_t>(
	    *m_session, *m_plugin_saver, [this](const std::string & msg) { log_message(msg); });
	m_active_plugin_controller->set_refresh_callback([this]() { refresh_all_views(); });
	m_active_plugin_controller->set_navigation_rebuild_callback([this]() { m_nav_view->rebuild_preserving_state(); });

	m_merge_controller = new merge_controller_t(
	    { *m_session, *m_record_view, *m_nav_view, m_editor_settings, *m_plugin_saver, *m_active_plugin_controller },
	    [this](const std::string & msg) { log_message(msg); });

	m_merge_controller->set_refresh_callback([this]() { refresh_all_views(); });

	m_merge_controller->set_lock_changed_callback([this](const std::string & rec_type, const std::string & record_id)
	{ on_merge_lock_changed(rec_type, record_id); });

	m_merge_controller->set_progress_callback([this](int done, int total) { update_progress(done, total); });

	m_merge_controller->set_phase_callback([this](const std::string & label)
	{ set_progress_phase(QString::fromStdString(label)); });

	m_context_menu = new view_context_menu_t(
	    *m_session,
	    *m_record_view,
	    *m_nav_view,
	    *m_merge_controller,
	    *m_active_plugin_controller,
	    m_settings,
	    m_editor_settings,
	    [this]() { on_settings_changed(); });

	setup_connections();
}

void plugin_workspace_view_t::setup_views()
{
	m_main_splitter = new QSplitter(Qt::Vertical, this);
	m_content_splitter = new QSplitter(Qt::Horizontal);

	m_lua_scan_worker = new lua_scan_worker_t(this);

	m_bottom_tabs = new QTabWidget(m_main_splitter);
	m_messages = new messages_view_t(m_bottom_tabs);
	m_preview = new preview_view_t(m_bottom_tabs);
	m_history_view = new history_view_t(m_bottom_tabs);
	m_bottom_tabs->addTab(m_preview, tr("Edit"));
	m_bottom_tabs->addTab(m_history_view, tr("History"));
	m_bottom_tabs->addTab(m_messages, tr("Log"));

	m_main_splitter->addWidget(m_content_splitter);
	m_main_splitter->addWidget(m_bottom_tabs);
	m_main_splitter->setSizes({ 600, 150 });
	m_main_splitter->setChildrenCollapsible(true);
}

void plugin_workspace_view_t::setup_connections()
{
	connect(m_nav_view, &nav_tree_view_t::selection_changed, this, &plugin_workspace_view_t::on_nav_selection_changed);
	connect(m_nav_view, &nav_tree_view_t::context_menu_requested, this, &plugin_workspace_view_t::on_nav_context_menu);

	connect(m_lua_view, &lua_tree_view_t::selection_changed, this, &plugin_workspace_view_t::on_lua_selection_changed);

	connect(
	    m_record_view, &record_view_t::context_menu_requested, this, &plugin_workspace_view_t::on_view_context_menu);
	connect(
	    m_record_view, &record_view_t::selection_changed, this, &plugin_workspace_view_t::on_view_selection_changed);

	connect(m_session, &plugin_session_t::plugins_loaded, this, &plugin_workspace_view_t::rebuild_after_load);
	connect(
	    m_session,
	    &plugin_session_t::plugins_unloaded,
	    this,
	    [this]()
	{
		if (m_lua_scan_worker->isRunning())
			m_lua_scan_worker->cancel_scan();

		m_plugin_saver->clear_copy_sources();
		m_lua_view->clear();
		m_record_view->clear();
		m_nav_view->rebuild();
		m_edit_history.clear();
		m_history_view->clear();
		update_status();
		emit active_plugin_changed(active_plugin_filename());
	});
	connect(m_session, &plugin_session_t::log_message, this, &plugin_workspace_view_t::log_message);
	connect(m_session, &plugin_session_t::load_progress, this, [this](int done, int total) {
		update_progress(done, total);
	});
	connect(m_session, &plugin_session_t::load_phase, this, [this](const std::string & label) {
		set_progress_phase(QString::fromStdString(label));
	});

	connect(m_lua_scan_worker, &lua_scan_worker_t::scan_complete, this, &plugin_workspace_view_t::on_lua_scan_complete);

	auto * copy_shortcut = new QShortcut(QKeySequence::Copy, m_record_view->tree());
	connect(copy_shortcut, &QShortcut::activated, this, &plugin_workspace_view_t::on_view_copy);

	connect(
	    m_edit_controller,
	    &field_edit_controller_t::record_modified,
	    this,
	    [this]()
	{
		refresh_all_views();
		m_plugin_saver->save_active_plugin();
	});

	connect(m_edit_controller, &field_edit_controller_t::locks_resynced, this, [this]() {
		m_active_plugin_controller->persist_active_locks();
	});

	connect(m_preview, &preview_view_t::edit_committed, this, [this]() { refresh_all_views(); });
}

void plugin_workspace_view_t::load_plugins_from_paths(
    const std::vector<std::string> & paths,
    const std::string & base_path)
{
	plugin_select_dialog_t dlg(paths, this);
	if (dlg.exec() != QDialog::Accepted)
		return;

	const auto selected = dlg.selected_paths();
	if (selected.empty())
		return;

	load_selected_plugins(selected, base_path);
}

void plugin_workspace_view_t::load_selected_plugins(
    const std::vector<std::string> & paths,
    const std::string & base_path)
{
	show_progress(tr("Loading plugins..."));
	m_session->load_from_folder(paths, base_path);
	m_active_plugin_controller->sync_active_locks();
	hide_progress();
}

void plugin_workspace_view_t::on_load_data_files()
{
	const auto initial_dir = QString::fromStdString(m_settings.last_directory());
	QString dir = QFileDialog::getExistingDirectory(this, tr("Select Data Files Folder"), initial_dir);

	if (dir.isEmpty())
		return;

	const auto paths = plugin_session_t::list_folder_plugins(dir.toStdString());

	if (paths.empty())
	{
		log_message("[warning] no ESM/ESP files found in " + dir.toStdString());
		return;
	}

	load_plugins_from_paths(paths, dir.toStdString());
	m_settings.set_last_directory(dir.toStdString());
	m_active_plugin_controller->load_existing_merged_patch();
}

void plugin_workspace_view_t::on_load_mo2_profile()
{
	const auto initial_dir = QString::fromStdString(m_settings.last_directory());
	QString profile_dir = QFileDialog::getExistingDirectory(this, tr("Select MO2 Profile Folder"), initial_dir);

	if (profile_dir.isEmpty())
		return;

	show_progress(tr("Loading plugins..."));
	m_session->load_from_mo2_profile(profile_dir);
	m_active_plugin_controller->sync_active_locks();
	hide_progress();
	m_settings.set_last_directory(profile_dir.toStdString());
}

void plugin_workspace_view_t::on_load_openmw_cfg()
{
	const auto initial_dir = QString::fromStdString(m_settings.last_directory());

	QString cfg_path =
	    QFileDialog::getOpenFileName(this, tr("Select openmw.cfg"), initial_dir, "OpenMW config (openmw.cfg)");

	if (cfg_path.isEmpty())
		return;

	show_progress(tr("Loading plugins..."));
	m_session->load_from_openmw_cfg(cfg_path);
	m_active_plugin_controller->sync_active_locks();
	hide_progress();
	const auto cfg_dir = QFileInfo(cfg_path).absolutePath();
	m_settings.set_last_directory(cfg_dir.toStdString());
}

void plugin_workspace_view_t::on_unload_all()
{
	m_session->unload_all();
}

void plugin_workspace_view_t::on_create_merged_patch()
{
	create_merged_patch_and_refresh();
}

bool plugin_workspace_view_t::create_merged_patch_and_refresh()
{
	m_progress_label = tr("Creating merged patch...");
	const bool created = m_merge_controller->create_merged_patch();
	hide_progress();
	m_progress_label.clear();

	if (!created)
		return false;

	refresh_all_views();
	update_status();
	return true;
}

void plugin_workspace_view_t::on_create_new_plugin()
{
	if (m_session->scan().plugin_count() < 1)
	{
		log_message("[error] no plugins loaded");
		return;
	}

	bool accepted = false;
	const auto entered = QInputDialog::getText(
	    this, tr("New Plugin"), tr("Plugin file name:"), QLineEdit::Normal, tr("New Plugin.esp"), &accepted);

	if (!accepted)
		return;

	auto filename = entered.trimmed();
	if (filename.isEmpty())
		return;

	if (!filename.endsWith(".esp", Qt::CaseInsensitive) && !filename.endsWith(".esm", Qt::CaseInsensitive))
		filename += ".esp";

	m_active_plugin_controller->create_new_plugin(filename.toStdString());
	refresh_all_views();
	update_status();
}

void plugin_workspace_view_t::on_clean_all()
{
	if (m_session->scan().plugin_count() < 1)
	{
		log_message("[error] no plugins loaded to clean");
		return;
	}

	const auto output_path = m_plugin_saver->resolve_output_directory();
	if (output_path.empty())
	{
		log_message("[error] cannot determine output directory");
		return;
	}

	log_message("[info] clean: output=" + output_path);

	batch_cleaner_t cleaner(m_session->scan(), [this](const std::string & message) { log_message(message); });

	clean_options_t options;
	options.evil_gmst = m_editor_settings.clean_evil_gmst_enabled;
	options.junk_cell = m_editor_settings.clean_junk_cell_enabled;
	options.update_master_sizes = m_editor_settings.clean_update_master_sizes;
	options.update_version = m_editor_settings.clean_update_version;
	cleaner.set_options(options);

	const auto results = cleaner.clean_all(output_path);
	if (results.empty())
		log_message("[info] no records to clean");
}

void plugin_workspace_view_t::rebuild_after_load()
{
	rebuild_nav_preserving_state();
	on_filter_changed();
	update_status();
	start_lua_scan();
	emit active_plugin_changed(active_plugin_filename());
}

void plugin_workspace_view_t::apply_merge_excludes()
{
	m_nav_view->set_merge_excludes(m_editor_settings.merge_excludes);
	m_record_view->model()->set_merge_excludes(m_editor_settings.merge_excludes);
}

void plugin_workspace_view_t::on_settings_changed()
{
	m_editor_settings = editor_settings::read(m_settings);
	const auto codepage = static_cast<codepage_t>(m_editor_settings.display_codepage);
	m_record_view->model()->set_display_codepage(codepage);
	m_nav_view->set_display_codepage(codepage);
	apply_merge_excludes();

	if (m_session->scan().plugin_count() > 0)
		refresh_all_views();

	const auto current = m_record_view->tree()->currentIndex();
	if (current.isValid())
		on_view_selection_changed(current);
}

QString plugin_workspace_view_t::active_plugin_filename() const
{
	const int active_idx = m_session->scan().active_plugin_index();
	if (active_idx < 0)
		return {};

	return QString::fromStdString(m_session->scan().plugin_filename(active_idx));
}

void plugin_workspace_view_t::refresh_all_views()
{
	emit active_plugin_changed(active_plugin_filename());

	const auto displayed_rec_type = m_record_view->model()->record_type();
	const auto displayed_record_id = m_record_view->model()->record_id();

	const auto current_cell = m_record_view->tree()->currentIndex();
	const int cell_column = current_cell.column();

	std::vector<int> ancestor_rows;
	for (auto walk = current_cell; walk.isValid(); walk = walk.parent())
		ancestor_rows.push_back(walk.row());

	rebuild_nav_preserving_state();

	if (displayed_rec_type.empty())
		return;

	const auto * entry = m_session->scan().find(displayed_rec_type, displayed_record_id);
	if (entry == nullptr)
		return;

	m_nav_view->select_record(displayed_rec_type, displayed_record_id);
	display_record_in_view(*entry);

	const auto * model = m_record_view->model();
	QModelIndex restored_cell;
	for (size_t depth = 0; depth < ancestor_rows.size(); ++depth)
	{
		const int ancestor_row = ancestor_rows[ancestor_rows.size() - 1 - depth];
		const bool is_leaf = depth + 1 == ancestor_rows.size();
		const int column = is_leaf ? cell_column : 0;
		restored_cell = model->index(ancestor_row, column, restored_cell);

		if (!restored_cell.isValid())
			return;
	}

	if (!restored_cell.isValid())
		return;

	m_record_view->tree()->setCurrentIndex(restored_cell);
	on_view_selection_changed(restored_cell);
}

void plugin_workspace_view_t::rebuild_nav_preserving_state()
{
	m_nav_view->rebuild_preserving_state();
}

void plugin_workspace_view_t::on_merge_lock_changed(const std::string & rec_type, const std::string & record_id)
{
	m_nav_view->notify_record_changed(rec_type, record_id);

	const auto displayed_rec_type = m_record_view->model()->record_type();
	const auto displayed_record_id = m_record_view->model()->record_id();
	if (displayed_rec_type != rec_type || displayed_record_id != record_id)
		return;

	const auto current_cell = m_record_view->tree()->currentIndex();
	const int cell_column = current_cell.column();

	std::vector<int> ancestor_rows;
	for (auto walk = current_cell; walk.isValid(); walk = walk.parent())
		ancestor_rows.push_back(walk.row());

	const auto * entry = m_session->scan().find(rec_type, record_id);
	if (entry == nullptr)
		return;

	display_record_in_view(*entry);

	const auto * model = m_record_view->model();
	QModelIndex restored_cell;
	for (size_t depth = 0; depth < ancestor_rows.size(); ++depth)
	{
		const int ancestor_row = ancestor_rows[ancestor_rows.size() - 1 - depth];
		const bool is_leaf = depth + 1 == ancestor_rows.size();
		const int column = is_leaf ? cell_column : 0;
		restored_cell = model->index(ancestor_row, column, restored_cell);

		if (!restored_cell.isValid())
			return;
	}

	if (!restored_cell.isValid())
		return;

	m_record_view->tree()->setCurrentIndex(restored_cell);
	on_view_selection_changed(restored_cell);
}

void plugin_workspace_view_t::on_nav_selection_changed(const nav_tree_model_t::node_info_t & info)
{
	if (m_preview)
		m_preview->clear();

	if (info.rec_type.empty())
	{
		m_record_view->clear();
		update_status();
		return;
	}

	const auto * entry = m_session->scan().find(info.rec_type, info.record_id);
	if (!entry)
	{
		m_record_view->clear();
		update_status();
		return;
	}

	display_record_in_view(*entry);
	update_status();
}

void plugin_workspace_view_t::on_lua_selection_changed(const lua_tree_model_t::node_info_t & info)
{
	if (info.registration_idx < 0)
	{
		m_record_view->clear();
		return;
	}

	const auto idx = static_cast<size_t>(info.registration_idx);
	if (idx >= m_lua_scan_result.registrations.size())
	{
		m_record_view->clear();
		return;
	}

	const auto & registration = m_lua_scan_result.registrations[idx];

	for (const auto & conflict : m_lua_scan_result.conflicts)
	{
		for (const auto & reg : conflict.registrations)
		{
			if (reg.script_path == registration.script_path && reg.line_number == registration.line_number)
			{
				m_record_view->model()->set_lua_conflict(conflict);
				m_record_view->resize_columns();
				return;
			}
		}
	}

	m_record_view->model()->set_lua_registration(registration);
	m_record_view->resize_columns();
}

void plugin_workspace_view_t::set_conflicts_only(bool value)
{
	m_conflicts_only = value;
	on_filter_changed();
}

void plugin_workspace_view_t::set_show_deleted_strikeout(bool value)
{
	m_record_view->model()->set_show_deleted_strikeout(value);
	m_nav_view->set_show_deleted_strikeout(value);
}

bool plugin_workspace_view_t::is_show_deleted_strikeout() const
{
	return m_record_view->model()->show_deleted_strikeout();
}

void plugin_workspace_view_t::set_show_optional_placeholders(bool value)
{
	m_record_view->model()->set_show_optional_placeholders(value);
	m_record_view->refresh_expansion();
}

bool plugin_workspace_view_t::is_show_optional_placeholders() const
{
	return m_record_view->model()->show_optional_placeholders();
}

void plugin_workspace_view_t::on_filter_changed()
{
	apply_effective_filter();
}

void plugin_workspace_view_t::set_hide_duplicates(bool hide)
{
	m_hide_duplicates = hide;
	m_nav_view->set_hide_duplicates(hide);

	const auto info = m_nav_view->current_selection();
	if (info.record_id.empty())
		return;

	const auto * entry = m_session->scan().find(info.rec_type, info.record_id);
	if (!entry)
		return;

	display_record_in_view(*entry);

	if (m_preview)
		m_preview->clear();
}

void plugin_workspace_view_t::set_show_openmw_stubs(bool show)
{
	m_show_openmw_stubs = show;
	m_nav_view->set_hide_openmw_stubs(!show);
}

void plugin_workspace_view_t::set_preview_scroll_sync(bool enabled)
{
	if (m_preview)
		m_preview->set_scroll_sync(enabled);
}

void plugin_workspace_view_t::on_advanced_filter()
{
	auto types = m_session->scan().all_types();
	filter_dialog_t dlg(types, this);

	filter_dialog_t::filter_state_t dlg_state;
	dlg_state.filter_conflict_all = m_advanced_filter.filter_conflict_all;
	dlg_state.conflict_all_set = m_advanced_filter.conflict_all_set;
	dlg_state.filter_conflict_this = m_advanced_filter.filter_conflict_this;
	dlg_state.conflict_this_set = m_advanced_filter.conflict_this_set;
	dlg_state.filter_by_type = m_advanced_filter.filter_by_type;
	dlg_state.type_set = m_advanced_filter.type_set;
	dlg_state.filter_deleted = m_advanced_filter.filter_deleted;
	dlg_state.filter_locked_only = m_advanced_filter.filter_locked_only;
	dlg_state.filter_excluded_only = m_advanced_filter.filter_excluded_only;
	dlg_state.filter_lua_severity = m_advanced_filter.filter_lua_severity;
	dlg_state.lua_severity_set = m_advanced_filter.lua_severity_set;
	dlg_state.filter_lua_interface = m_advanced_filter.filter_lua_interface;
	dlg_state.lua_interface_set = m_advanced_filter.lua_interface_set;
	dlg_state.show_cell_nam0_conflicts = m_advanced_filter.show_cell_nam0_conflicts;
	dlg_state.show_ltex_intv_conflicts = m_advanced_filter.show_ltex_intv_conflicts;
	dlg.set_state(dlg_state);

	if (dlg.exec() != QDialog::Accepted)
		return;

	const auto result = dlg.state();

	m_advanced_filter.filter_conflict_all = result.filter_conflict_all;
	m_advanced_filter.conflict_all_set = result.conflict_all_set;
	m_advanced_filter.filter_conflict_this = result.filter_conflict_this;
	m_advanced_filter.conflict_this_set = result.conflict_this_set;
	m_advanced_filter.filter_by_type = result.filter_by_type;
	m_advanced_filter.type_set = result.type_set;
	m_advanced_filter.filter_deleted = result.filter_deleted;
	m_advanced_filter.filter_locked_only = result.filter_locked_only;
	m_advanced_filter.filter_excluded_only = result.filter_excluded_only;
	m_advanced_filter.filter_lua_severity = result.filter_lua_severity;
	m_advanced_filter.lua_severity_set = result.lua_severity_set;
	m_advanced_filter.filter_lua_interface = result.filter_lua_interface;
	m_advanced_filter.lua_interface_set = result.lua_interface_set;
	m_advanced_filter.show_cell_nam0_conflicts = result.show_cell_nam0_conflicts;
	m_advanced_filter.show_ltex_intv_conflicts = result.show_ltex_intv_conflicts;

	apply_effective_filter();
}

void plugin_workspace_view_t::reset_all_filters()
{
	m_conflicts_only = false;
	m_advanced_filter = {};
	m_search_filter = {};
	apply_effective_filter();
}

void plugin_workspace_view_t::apply_search(
    const std::string & query,
    bool search_in_id,
    bool search_in_name,
    bool case_sensitive,
    bool regex_mode)
{
	m_search_filter.filter_by_id = search_in_id && !query.empty();
	m_search_filter.id_text = search_in_id ? query : std::string {};
	m_search_filter.filter_by_name = search_in_name && !query.empty();
	m_search_filter.name_text = search_in_name ? query : std::string {};
	m_search_filter.search_case_sensitive = case_sensitive;
	m_search_filter.search_regex = regex_mode;

	apply_effective_filter();
}

void plugin_workspace_view_t::on_nav_context_menu(const QPoint & global_pos, const nav_tree_model_t::node_info_t & info)
{
	m_context_menu->show_nav_menu(global_pos, info);
}

void plugin_workspace_view_t::on_view_context_menu(const QPoint & global_pos, const QModelIndex & index)
{
	m_context_menu->show_view_menu(global_pos, index);
}

void plugin_workspace_view_t::on_view_copy()
{
	auto indexes = m_record_view->tree()->selectionModel()->selectedIndexes();
	if (indexes.isEmpty())
		return;

	QStringList texts;
	for (const auto & idx : indexes)
	{
		auto text = idx.data(Qt::DisplayRole).toString();
		if (!text.isEmpty())
			texts.append(text);
	}

	if (!texts.isEmpty())
		QApplication::clipboard()->setText(texts.join("\t"));
}

void plugin_workspace_view_t::on_view_selection_changed(const QModelIndex & current)
{
	if (!current.isValid() || !m_preview)
	{
		m_preview->clear();
		return;
	}

	const auto * model = m_record_view->model();
	const int clicked_col = current.column();
	if (clicked_col < 1)
	{
		m_preview->clear();
		return;
	}

	const auto * node = model->node_from_index(current);
	if (node != nullptr && node->is_info_chain && !node->children.empty())
	{
		m_preview->clear();
		return;
	}

	m_preview->set_editing_enabled(false);

	const auto right_text = model->full_value_at(current);
	const auto left_text = first_existing_previous_value(current);

	if (right_text == non_existent_value && (left_text.empty() || left_text == non_existent_value))
	{
		m_preview->clear();
		return;
	}

	m_preview->update_selection(current, model, right_text);
	m_preview->show_comparison(left_text, right_text);
}

std::string plugin_workspace_view_t::first_existing_previous_value(const QModelIndex & current) const
{
	const auto * model = m_record_view->model();
	if (!model)
		return {};

	for (int col = current.column() - 1; col >= 1; --col)
	{
		const auto index = model->index(current.row(), col, current.parent());
		if (!index.isValid())
			continue;

		const auto value = model->full_value_at(index);
		if (value.empty() || value == non_existent_value)
			continue;

		return value;
	}

	return {};
}

void plugin_workspace_view_t::display_record_in_view(const conflict_entry_t & entry)
{
	if (m_hide_duplicates && entry.versions.size() > 1)
	{
		conflict_entry_t filtered;
		filtered.rec_type = entry.rec_type;
		filtered.record_id = entry.record_id;
		filtered.display_name = entry.display_name;
		filtered.dial_name = entry.dial_name;
		filtered.conflict_all = entry.conflict_all;

		std::set<int> seen_plugins;
		for (auto it = entry.versions.rbegin(); it != entry.versions.rend(); ++it)
		{
			if (seen_plugins.count(it->plugin_idx))
				continue;

			seen_plugins.insert(it->plugin_idx);
			filtered.versions.insert(filtered.versions.begin(), *it);
		}

		m_record_view->display_record(m_session->scan(), filtered);
	}
	else
	{
		m_record_view->display_record(m_session->scan(), entry);
	}

	m_editable_columns.set_merge_column(m_record_view->model()->active_column());
}

void plugin_workspace_view_t::update_status()
{
	size_t plugin_count = m_session->scan().plugin_count();
	size_t record_count = m_session->scan().entries().size();
	size_t conflict_count = 0;

	for (const auto & entry : m_session->scan().entries())
	{
		if (entry.conflict_all == conflict_all_t::conflict)
			++conflict_count;
	}

	const auto lua_conflict_count = m_lua_scan_result.conflicts.size();
	m_lbl_count->setText(count_label_format::format(plugin_count, record_count, conflict_count, lua_conflict_count));

	const auto info = m_nav_view->current_selection();

	auto mode_prefix = build_mode_prefix();

	if (info.plugin_idx >= 0)
	{
		m_status_label->setText(
		    mode_prefix + QString::fromStdString(m_session->scan().plugin_filename(info.plugin_idx)));
	}
	else
	{
		auto without_selection = mode_prefix.trimmed();
		if (without_selection.endsWith("|"))
			without_selection.chop(1);

		m_status_label->setText(without_selection.trimmed());
	}
}

QString plugin_workspace_view_t::build_mode_prefix() const
{
	if (!m_session || m_session->load_base_path().empty())
		return {};

	QString mode_tag;
	switch (m_session->load_source())
	{
	case plugin_session_t::load_source_t::folder:
		mode_tag = "Folder";
		break;
	case plugin_session_t::load_source_t::mo2_profile:
		mode_tag = "MO2";
		break;
	case plugin_session_t::load_source_t::openmw_cfg:
		mode_tag = "OpenMW";
		break;
	default:
		return {};
	}

	const auto canonical_base = string_utils::canonicalize_path(m_session->load_base_path());

	return mode_tag + " | " + QString::fromStdString(canonical_base) + " | ";
}

void plugin_workspace_view_t::log_message(const std::string & msg)
{
	m_messages->log(msg);
	log_mirror_t::instance().write(msg);
}

void plugin_workspace_view_t::save_session_state()
{
	const auto ini_path = m_settings.file_path();

	m_session->save_session_state(ini_path);

	QSettings settings(ini_path, QSettings::IniFormat);

	settings.setValue("session/main_splitter", m_main_splitter->saveState());
	settings.setValue("session/content_splitter", m_content_splitter->saveState());
	settings.setValue("view/hide_duplicates", m_hide_duplicates);
	settings.setValue("view/show_openmw_stubs", m_show_openmw_stubs);
	settings.setValue("view/show_deleted_strikeout", m_record_view->model()->show_deleted_strikeout());
	settings.setValue("view/show_optional_placeholders", m_record_view->model()->show_optional_placeholders());
	settings.setValue("view/nav_header", m_nav_view->tree_widget()->header()->saveState());

	const auto info = m_nav_view->current_selection();
	if (info.plugin_idx >= 0 && !info.record_id.empty())
	{
		settings.setValue("session/nav_rec_type", QString::fromStdString(info.rec_type));
		settings.setValue("session/nav_record_id", QString::fromStdString(info.record_id));
	}
	else
	{
		settings.remove("session/nav_rec_type");
		settings.remove("session/nav_record_id");
	}
}

void plugin_workspace_view_t::apply_saved_view_settings(QSettings & settings)
{
	m_conflicts_only = false;
	m_hide_duplicates = settings.value("view/hide_duplicates", false).toBool();
	m_show_openmw_stubs = settings.value("view/show_openmw_stubs", false).toBool();

	m_record_view->model()->set_show_deleted_strikeout(settings.value("view/show_deleted_strikeout", false).toBool());
	m_nav_view->set_show_deleted_strikeout(m_record_view->model()->show_deleted_strikeout());
	m_record_view->model()->set_show_optional_placeholders(
	    settings.value("view/show_optional_placeholders", false).toBool());
	m_nav_view->set_hide_duplicates(m_hide_duplicates);
	m_nav_view->set_hide_openmw_stubs(!m_show_openmw_stubs);
}

void plugin_workspace_view_t::apply_saved_view_settings()
{
	QSettings settings(m_settings.file_path(), QSettings::IniFormat);
	apply_saved_view_settings(settings);
}

void plugin_workspace_view_t::set_automation_mode(bool enabled)
{
	m_automation_mode = enabled;
	m_merge_controller->set_automation_mode(enabled);
	m_plugin_saver->set_automation_mode(enabled);
}

// Open Folder without the folder picker and with the plugin selection the dialog preselects (every plugin). The
// last directory is not stored.
bool plugin_workspace_view_t::automation_load_folder(const std::string & folder)
{
	const auto paths = plugin_session_t::list_folder_plugins(folder);
	if (paths.empty())
	{
		log_message("[warning] no ESM/ESP files found in " + folder);
		return false;
	}

	load_selected_plugins(paths, folder);
	m_active_plugin_controller->load_existing_merged_patch();
	return m_session->scan().plugin_count() > 0;
}

// The given plugins in the given order, loaded as Open Folder loads its selection, with no folder: there is no output
// folder, so no merged patch is taken from it and no locks file is read.
bool plugin_workspace_view_t::automation_load_plugins(const std::vector<std::string> & paths)
{
	load_selected_plugins(paths, {});
	return m_session->scan().plugin_count() == paths.size();
}

bool plugin_workspace_view_t::automation_create_merged_patch()
{
	return create_merged_patch_and_refresh();
}

const view_tree_model_t * plugin_workspace_view_t::automation_show_record(
    const std::string & rec_type,
    const std::string & record_id)
{
	const auto * entry = m_session->scan().find(rec_type, record_id);
	if (entry == nullptr)
	{
		for (const auto & candidate : m_session->scan().entries())
		{
			if (candidate.rec_type == rec_type && string_utils::case_insensitive_equal(candidate.record_id, record_id))
			{
				entry = &candidate;
				break;
			}
		}
	}

	if (entry == nullptr)
		return nullptr;

	display_record_in_view(*entry);
	return m_record_view->model();
}

conflict_sub_record_filter::display_scope_t plugin_workspace_view_t::automation_conflict_scope() const
{
	return conflict_sub_record_filter::scope_for(m_advanced_filter);
}

void plugin_workspace_view_t::restore_session_state()
{
	QSettings settings(m_settings.file_path(), QSettings::IniFormat);

	apply_saved_view_settings(settings);

	auto nav_header_state = settings.value("view/nav_header").toByteArray();
	if (!nav_header_state.isEmpty())
		m_nav_view->tree_widget()->header()->restoreState(nav_header_state);

	auto main_state = settings.value("session/main_splitter").toByteArray();
	if (!main_state.isEmpty())
		m_main_splitter->restoreState(main_state);

	auto content_state = settings.value("session/content_splitter").toByteArray();
	if (!content_state.isEmpty())
		m_content_splitter->restoreState(content_state);

	show_progress(tr("Loading plugins..."));
	m_session->restore_session_state(m_settings.file_path());
	m_active_plugin_controller->sync_active_locks();
	hide_progress();

	emit active_plugin_changed(active_plugin_filename());

	auto rec_type = settings.value("session/nav_rec_type").toString().toStdString();
	auto record_id = settings.value("session/nav_record_id").toString().toStdString();

	if (rec_type.empty() && record_id.empty())
		return;

	auto target_index = m_nav_view->find_index(rec_type, record_id);
	if (!target_index.isValid())
		return;

	auto parent = m_nav_view->parent_index(target_index);
	if (parent.isValid())
	{
		auto grandparent = m_nav_view->parent_index(parent);
		if (grandparent.isValid())
			m_nav_view->tree_widget()->expand(grandparent);

		m_nav_view->tree_widget()->expand(parent);
	}

	m_nav_view->tree_widget()->setCurrentIndex(target_index);
	m_nav_view->tree_widget()->scrollTo(target_index);
}

void plugin_workspace_view_t::show_progress(const QString & label)
{
	if (m_automation_mode)
		return;

	if (!m_progress_dialog)
	{
		m_progress_dialog = new QProgressDialog(this);
		m_progress_dialog->setWindowModality(Qt::WindowModal);
		m_progress_dialog->setCancelButton(nullptr);
		m_progress_dialog->setMinimumDuration(0);
		m_progress_dialog->setAutoClose(false);
		m_progress_dialog->setAutoReset(false);

		const auto * target_screen = screen();
		if (target_screen)
		{
			const int quarter_width = target_screen->availableGeometry().width() / 4;
			m_progress_dialog->setFixedWidth(quarter_width);
		}
	}

	m_progress_label = label;
	m_progress_dialog->setWindowTitle(label);
	m_progress_dialog->setLabelText(label);
	m_progress_dialog->setRange(0, 0);
	m_progress_dialog->setValue(0);
	m_progress_dialog->show();
	QApplication::processEvents();
}

void plugin_workspace_view_t::update_progress(int done, int total)
{
	if (m_automation_mode)
		return;

	if (!m_progress_dialog || !m_progress_dialog->isVisible())
		show_progress(m_progress_label.isEmpty() ? tr("Working...") : m_progress_label);

	if (total > 0 && done < total)
	{
		m_progress_dialog->setRange(0, total);
		m_progress_dialog->setValue(done);
	}
	else
	{
		m_progress_dialog->setRange(0, 0);
	}

	QApplication::processEvents();
}

void plugin_workspace_view_t::set_progress_phase(const QString & label)
{
	if (m_automation_mode)
		return;

	m_progress_label = label;

	if (!m_progress_dialog || !m_progress_dialog->isVisible())
	{
		show_progress(label);

		return;
	}

	m_progress_dialog->setLabelText(label);
	QApplication::processEvents();
}

void plugin_workspace_view_t::hide_progress()
{
	if (!m_progress_dialog)
		return;

	m_progress_dialog->hide();
	QApplication::processEvents();
}

void plugin_workspace_view_t::refresh_views()
{
	m_nav_view->tree_widget()->viewport()->update();
	m_record_view->tree()->viewport()->update();
}

void plugin_workspace_view_t::start_lua_scan()
{
	if (m_automation_mode)
		return;

	if (m_lua_scan_worker->isRunning())
	{
		m_lua_scan_worker->cancel_scan();
		m_lua_scan_worker->wait();
	}

	const auto & data_paths = m_session->lua_data_paths();
	const auto & mod_names = m_session->lua_mod_names();

	if (data_paths.empty())
		return;

	log_message("[info] starting lua handler scan...");
	m_status_label->setText(tr("Scanning Lua handlers..."));
	m_lua_scan_worker->start_scan({ data_paths, mod_names, m_session->lua_load_order() });
}

void plugin_workspace_view_t::on_lua_scan_complete(const lua_scan_result_t & result)
{
	m_lua_scan_result = result;

	const auto conflict_count = result.conflicts.size();
	const auto reg_count = result.registrations.size();

	log_message(
	    "[info] lua scan complete: " + std::to_string(reg_count) + " registrations, " + std::to_string(conflict_count) +
	    " conflicts");

	for (const auto & warning : result.warnings)
		log_message(warning);

	m_lua_view->set_scan_result(result);
	update_status();
}

nav_tree_model_t::filter_state_t plugin_workspace_view_t::build_effective_filter() const
{
	return filter_composer::compose_filter(m_conflicts_only, m_advanced_filter, m_search_filter);
}

void plugin_workspace_view_t::apply_conflict_display_scope()
{
	const auto scope = conflict_sub_record_filter::scope_for(m_advanced_filter);
	m_session->set_ignored_conflict_sub_records(scope.ignored);
	m_record_view->model()->set_conflict_display_scope(scope);
}

void plugin_workspace_view_t::apply_effective_filter()
{
	apply_conflict_display_scope();
	const auto state = build_effective_filter();

	apply_merge_excludes();
	app_logger_t::add_log(
	    "[debug] filter applied: locked only " + std::to_string(state.filter_locked_only) + ", excluded only " +
	        std::to_string(state.filter_excluded_only) + ", exclusion rules " +
	        std::to_string(merge_exclusions_t::parse(m_editor_settings.merge_excludes).size()) + "\n",
	    true);

	if (state == nav_tree_model_t::filter_state_t {})
		m_nav_view->clear_filter();
	else
		m_nav_view->set_filter(state);

	clear_views_if_record_filtered_out();

	update_status();
	emit filters_active_changed(state != nav_tree_model_t::filter_state_t {});
}

void plugin_workspace_view_t::clear_views_if_record_filtered_out()
{
	const auto displayed_rec_type = m_record_view->model()->record_type();
	const auto displayed_record_id = m_record_view->model()->record_id();
	if (displayed_rec_type.empty())
		return;

	const auto index = m_nav_view->find_index(displayed_rec_type, displayed_record_id);
	if (index.isValid())
		return;

	m_record_view->clear();
	if (m_preview)
		m_preview->clear();
}
