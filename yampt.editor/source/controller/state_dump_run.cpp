#include "../view/plugin_workspace_view.hpp"
#include "state_dump.hpp"
#include <utility/app_logger.hpp>
#include <filesystem>
#include <settings_store.hpp>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>

namespace state_dump {

namespace {

bool load_plugins(const options_t & options, plugin_workspace_view_t & workspace)
{
	if (!options.session)
		return options.folder.empty() ? workspace.automation_load_plugins(options.plugins)
		                              : workspace.automation_load_folder(options.folder);

	workspace.restore_session_state();
	if (workspace.automation_session().scan().plugin_count() == 0)
		return false;

	workspace.save_session_state();
	return true;
}

const char * load_mode_name(const options_t & options)
{
	if (options.session)
		return "session";

	return options.folder.empty() ? "plugins" : "folder";
}

QJsonObject context_to_json(
    const options_t & options,
    settings_store_t & settings,
    const plugin_workspace_view_t & workspace,
    bool loaded,
    bool merged)
{
	const auto & session = workspace.automation_session();
	const auto & scan = session.scan();

	QJsonObject settings_json;
	settings_json["file"] = settings.file_path();
	settings_json["file_exists"] = QFile::exists(settings.file_path());

	QJsonObject load;
	load["mode"] = load_mode_name(options);
	load["folder"] = QString::fromStdString(options.folder);
	load["loaded"] = loaded;
	QJsonArray plugins;
	for (int index = 0; index < static_cast<int>(scan.plugin_count()); ++index)
		plugins.append(QString::fromStdString(scan.plugin_path(index)));
	load["plugins"] = plugins;
	load["active_plugin"] =
	    scan.has_active() ? QString::fromStdString(scan.plugin_filename(scan.active_plugin_index())) : QString();

	QJsonObject merge;
	merge["requested"] = options.merge;
	merge["created"] = merged;
	const auto & editor_values = workspace.automation_editor_settings();
	merge["exclusion_rules"] = QString::fromStdString(editor_values.merge_excludes);
	merge["fog_fix"] = editor_values.merge_fog_fix_enabled;
	merge["summon_fix"] = editor_values.merge_summon_fix_enabled;
	merge["cell_name_fix"] = editor_values.merge_cell_name_fix_enabled;

	QJsonObject locks;
	const auto locks_path = workspace.automation_active_plugin_controller().merged_patch_locks_path();
	locks["file"] = QString::fromStdString(locks_path);
	locks["file_exists"] = !locks_path.empty() && QFile::exists(QString::fromStdString(locks_path));
	locks["count"] = static_cast<int>(session.locks().all().size());

	QJsonObject view;
	view["codepage"] = editor_values.display_codepage;
	view["hide_duplicates"] = workspace.is_hide_duplicates();
	view["show_deleted_strikeout"] = workspace.is_show_deleted_strikeout();
	view["show_optional_placeholders"] = workspace.is_show_optional_placeholders();
	QJsonArray ignored;
	for (const auto & [rec_type, sub_type] : workspace.automation_conflict_scope().ignored)
		ignored.append(QString::fromStdString(rec_type + ":" + sub_type));
	view["conflict_ignored"] = ignored;

	QJsonObject context;
	context["settings"] = settings_json;
	context["load"] = load;
	context["merge"] = merge;
	context["locks"] = locks;
	context["view"] = view;
	context["replaced_steps"] = QJsonArray {
		"folder picker: the folder is given",
		"plugin selection dialog: every plugin, as the dialog preselects them",
		"regenerate merged patch question: answered Yes",
		"progress dialogs and the Lua scan: skipped",
		"saving the merged patch, the locks, the session and the last directory: skipped",
	};
	return context;
}

bool write_json(const std::string & path, const QJsonObject & root)
{
	QFile file(QString::fromStdString(path));
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		return false;
	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	return true;
}

void log_error(const std::string & message)
{
	app_logger_t::add_log("[error] dump-state: " + message + "\r\n");
}

} // namespace

int run(const options_t & options)
{
	if (!options.settings_path.empty() && !std::filesystem::exists(options.settings_path))
	{
		log_error("settings file not found: " + options.settings_path);
		return 1;
	}

	// settings_store_t resolves a relative name against the config folder, so a given file is made absolute first and
	// the file that is checked is the file that is read.
	const auto settings_file = options.settings_path.empty()
	                               ? settings_store_t::editor_filename()
	                               : QFileInfo(QString::fromStdString(options.settings_path)).absoluteFilePath();
	settings_store_t settings(settings_file);
	plugin_workspace_view_t workspace(settings);
	workspace.set_automation_mode(true);
	workspace.apply_saved_view_settings();

	const bool loaded = load_plugins(options, workspace);
	const bool merged = loaded && options.merge && workspace.automation_create_merged_patch();

	QJsonObject root;
	root["context"] = context_to_json(options, settings, workspace, loaded, merged);

	int exit_code = 0;
	if (!loaded)
	{
		log_error("plugins could not be loaded");
		exit_code = 1;
	}
	if (options.merge && !merged)
	{
		log_error("the merged patch was not created");
		exit_code = 1;
	}

	QJsonArray records;
	for (const auto & [rec_type, record_id] : options.records)
	{
		QJsonObject record;
		const auto * model = loaded ? workspace.automation_show_record(rec_type, record_id) : nullptr;
		if (model != nullptr)
			record = record_view_to_json(*model);
		record["type"] = QString::fromStdString(rec_type);
		record["id"] = QString::fromStdString(record_id);
		record["found"] = model != nullptr;
		if (model == nullptr)
		{
			log_error("record not found " + rec_type + ":" + record_id);
			exit_code = 1;
		}
		records.append(record);
	}
	root["records"] = records;

	if (!write_json(options.output_path, root))
	{
		log_error("cannot write " + options.output_path);
		return 1;
	}

	return exit_code;
}

} // namespace state_dump
