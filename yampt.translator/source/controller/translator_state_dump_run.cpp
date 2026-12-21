#include "../main_window.hpp"
#include "translator_state_dump.hpp"
#include "translator_state_dump_snapshot.hpp"
#include "translator_state_dump_steps.hpp"
#include "window_panels.hpp"
#include <utility/app_logger.hpp>
#include <settings_store.hpp>
#include <filesystem>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>

namespace translator_state_dump {

namespace {

constexpr const char * working_copy_name = "yTranslator.ini";

void log_error(const std::string & message)
{
	app_logger_t::add_log("[error] dump-state: " + message + "\r\n");
}

bool write_json(const std::string & path, const QJsonObject & root)
{
	QFile file(QString::fromStdString(path));
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		return false;

	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	return true;
}

QString source_settings_path(const options_t & options)
{
	if (options.settings_path.empty())
		return QDir(settings_store_t::settings_dir()).filePath(QString::fromLatin1(working_copy_name));

	return QFileInfo(QString::fromStdString(options.settings_path)).absoluteFilePath();
}

steps_result_t read_steps(const options_t & options)
{
	QFile file(QString::fromStdString(options.steps_path));
	if (!file.open(QIODevice::ReadOnly))
	{
		steps_result_t result;
		result.error = "cannot read " + options.steps_path;
		return result;
	}

	return parse_steps(file.readAll().toStdString());
}

bool make_working_copy(const QString & source_path, const QString & copy_path)
{
	if (!QFile::exists(source_path))
		return true;

	return QFile::copy(source_path, copy_path);
}

QJsonObject context_to_json(const options_t & options, main_window_t & window)
{
	const auto settings_path = source_settings_path(options);
	QJsonObject settings_json;
	settings_json["file"] = settings_path;
	settings_json["file_exists"] = QFile::exists(settings_path);

	QJsonObject window_json;
	window_json["visible"] = window.isVisible();

	QJsonObject context;
	context["settings"] = settings_json;
	context["steps_file"] = QString::fromStdString(options.steps_path);
	context["window"] = window_json;
	context["replaced_steps"] = QJsonArray {
		"settings: a working copy in a temporary folder is used, the given file is never written",
		"workspace scan and file watcher: skipped, the sidebar lists the opened files only",
		"window geometry and first-run dialog: skipped",
		"dictionaries are never saved; Auto Translate sends no request",
	};
	return context;
}

QJsonObject run_one_step(const step_t & current_step, window_panels_t & panels)
{
	const auto outcome = run_step(current_step, panels);
	QCoreApplication::processEvents();

	QJsonObject result;
	result["step"] = QString::fromUtf8(step_name(current_step.step_kind).data());
	result["ok"] = outcome.ok;
	if (!outcome.ok)
		result["error"] = QString::fromStdString(outcome.error);

	if (outcome.ok && current_step.step_kind == step_kind_t::dump)
	{
		result["name"] = QString::fromStdString(current_step.dump_name);
		result["snapshot"] = snapshot_window(panels);
	}

	return result;
}

struct steps_run_t
{
	QJsonArray results;
	bool all_ok = true;
};

steps_run_t run_all_steps(const std::vector<step_t> & steps, window_panels_t & panels)
{
	steps_run_t run_result;
	for (size_t index = 0; index < steps.size() && run_result.all_ok; ++index)
	{
		auto result = run_one_step(steps[index], panels);
		result["index"] = static_cast<int>(index);
		run_result.all_ok = result["ok"].toBool();
		run_result.results.append(result);
	}

	return run_result;
}

} // namespace

int run(const options_t & options)
{
	const auto source_path = source_settings_path(options);
	if (!options.settings_path.empty() && !std::filesystem::exists(options.settings_path))
	{
		log_error("settings file not found: " + options.settings_path);
		return exit_failed;
	}

	const auto parsed = read_steps(options);
	if (!parsed.error.empty())
	{
		log_error(parsed.error);
		return exit_bad_options;
	}

	QTemporaryDir working_folder;
	const auto copy_path = working_folder.filePath(QString::fromLatin1(working_copy_name));
	if (!working_folder.isValid() || !make_working_copy(source_path, copy_path))
	{
		log_error("cannot create the working copy of the settings");
		return exit_failed;
	}

	main_window_t window(window_launch_t { copy_path, true });
	auto panels = window.panels();

	const auto run_result = run_all_steps(parsed.steps, panels);

	QJsonObject root;
	root["context"] = context_to_json(options, window);
	root["steps"] = run_result.results;
	if (!write_json(options.output_path, root))
	{
		log_error("cannot write " + options.output_path);
		return exit_failed;
	}

	return run_result.all_ok ? exit_ok : exit_failed;
}

} // namespace translator_state_dump
