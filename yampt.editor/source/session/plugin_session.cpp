#include "plugin_session.hpp"
#include "../patcher/patch_builder.hpp"
#include "merged_patch_name.hpp"
#include <io/folder_plugin_order.hpp>
#include <io/profile_reader.hpp>
#include <utility/string_utils.hpp>
#include <algorithm>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTextStream>

plugin_session_t::plugin_session_t(QObject * parent)
    : QObject(parent)
    , m_patch_builder(std::make_unique<patch_builder_t>())
{}

plugin_session_t::~plugin_session_t() = default;

void plugin_session_t::unload_if_loaded()
{
	if (m_load_source == load_source_t::none)
		return;

	unload_all();
}

void plugin_session_t::load_from_folder(const std::vector<std::string> & paths, const std::string & base_path)
{
	unload_if_loaded();
	m_load_base_path = base_path;
	m_load_source = load_source_t::folder;
	m_lua_data_paths = { base_path };
	m_lua_mod_names = {};
	load_plugins_internal(paths);
}

void plugin_session_t::load_from_mo2_profile(const QString & profile_dir)
{
	auto paths = parse_mo2_profile(profile_dir);
	if (paths.empty())
		return;

	unload_if_loaded();
	m_load_base_path = profile_dir.toStdString();
	m_load_source = load_source_t::mo2_profile;
	build_lua_paths_for_mo2(profile_dir);
	load_plugins_internal(paths);
}

void plugin_session_t::load_from_openmw_cfg(const QString & cfg_path)
{
	auto paths = parse_openmw_cfg(cfg_path);
	if (paths.empty())
		return;

	unload_if_loaded();
	const auto cfg_dir = QFileInfo(cfg_path).absolutePath();
	m_load_base_path = cfg_dir.toStdString();
	m_load_source = load_source_t::openmw_cfg;
	build_lua_paths_for_openmw(cfg_path);
	load_plugins_internal(paths);
}

void plugin_session_t::unload_all()
{
	reset_scan();
	m_patch_builder->clear();
	m_load_source = load_source_t::none;
	m_load_base_path.clear();
	m_lua_load_order.clear();
	m_lua_data_paths.clear();
	m_lua_mod_names.clear();
	emit plugins_unloaded();
}

void plugin_session_t::reset_scan()
{
	m_scan = plugin_scan_t();
	m_locks.replace_all({});
	report_conflict_computation([this] { m_scan.set_ignored_conflict_sub_records(m_ignored_conflict_sub_records); });
}

void plugin_session_t::set_ignored_conflict_sub_records(const sub_record_key_set_t & ignored)
{
	m_ignored_conflict_sub_records = ignored;
	report_conflict_computation([this, &ignored] { m_scan.set_ignored_conflict_sub_records(ignored); });
}

void plugin_session_t::rebuild_conflicts(const plugin_scan_t::conflict_progress_fn_t & progress_fn)
{
	report_conflict_computation([this, &progress_fn] { m_scan.rebuild_conflicts(progress_fn); });
}

void plugin_session_t::report_conflict_computation(const std::function<void()> & computation)
{
	const auto error_line = plugin_scan_t::capture_computation_failure(computation);
	if (!error_line.empty())
		emit log_message(error_line);
}

plugin_scan_t & plugin_session_t::scan()
{
	return m_scan;
}

const plugin_scan_t & plugin_session_t::scan() const
{
	return m_scan;
}

merge_lock_set_t & plugin_session_t::locks()
{
	return m_locks;
}

const merge_lock_set_t & plugin_session_t::locks() const
{
	return m_locks;
}

bool plugin_session_t::resync_locks_to_active(const std::string & rec_type, const std::string & record_id)
{
	const auto * active_content = m_scan.find_active_content(rec_type, record_id);
	if (active_content == nullptr)
		return false;

	return m_locks.resync_to_content(rec_type, record_id, *active_content);
}

patch_builder_t & plugin_session_t::patch_builder()
{
	return *m_patch_builder;
}

void plugin_session_t::register_created_plugin(const std::string & filename)
{
	m_created_plugins.insert(filename);
}

const std::set<std::string> & plugin_session_t::created_plugins() const
{
	return m_created_plugins;
}

const std::set<std::string> & plugin_session_t::patch_plugins() const
{
	static const std::set<std::string> none;
	return guard_patch_enabled ? m_patch_plugins : none;
}

const std::set<std::string> & plugin_session_t::stored_patch_plugins() const
{
	return m_patch_plugins;
}

void plugin_session_t::set_patch_plugins(const std::set<std::string> & patch)
{
	m_patch_plugins = patch;
}

plugin_session_t::load_source_t plugin_session_t::load_source() const
{
	return m_load_source;
}

const std::string & plugin_session_t::load_base_path() const
{
	return m_load_base_path;
}

const std::vector<std::string> & plugin_session_t::lua_data_paths() const
{
	return m_lua_data_paths;
}

const std::vector<std::string> & plugin_session_t::lua_load_order() const
{
	return m_lua_load_order;
}

const std::vector<std::string> & plugin_session_t::lua_mod_names() const
{
	return m_lua_mod_names;
}

void plugin_session_t::save_session_state(const QString & ini_path)
{
	QSettings settings(ini_path, QSettings::IniFormat);

	settings.setValue("session/load_source", static_cast<int>(m_load_source));
	settings.setValue("session/load_base_path", QString::fromStdString(m_load_base_path));

	const int active_idx = m_scan.active_plugin_index();
	if (active_idx >= 0)
		settings.setValue("session/active_plugin_path", QString::fromStdString(m_scan.plugin_path(active_idx)));
	else
		settings.remove("session/active_plugin_path");

	QStringList patch_list;
	for (const auto & name : m_patch_plugins)
		patch_list.append(QString::fromStdString(name));

	settings.setValue("merge/patch_plugins", patch_list);

	QStringList created_list;
	for (const auto & name : m_created_plugins)
		created_list.append(QString::fromStdString(name));

	settings.setValue("session/created_plugins", created_list);
}

void plugin_session_t::restore_session_state(const QString & ini_path)
{
	QSettings settings(ini_path, QSettings::IniFormat);

	m_load_source = static_cast<load_source_t>(settings.value("session/load_source", 0).toInt());
	m_load_base_path = settings.value("session/load_base_path").toString().toStdString();

	const auto patch_list = settings.value("merge/patch_plugins").toStringList();
	m_patch_plugins.clear();
	for (const auto & name : patch_list)
		m_patch_plugins.insert(name.toStdString());

	const auto created_list = settings.value("session/created_plugins").toStringList();
	m_created_plugins.clear();
	for (const auto & name : created_list)
		m_created_plugins.insert(name.toStdString());

	if (m_load_base_path.empty())
		return;

	switch (m_load_source)
	{
	case load_source_t::folder:
		restore_folder_session();
		break;

	case load_source_t::mo2_profile:
	{
		auto paths = parse_mo2_profile(QString::fromStdString(m_load_base_path));
		if (!paths.empty())
		{
			build_lua_paths_for_mo2(QString::fromStdString(m_load_base_path));
			load_plugins_internal(paths);
		}

		break;
	}
	case load_source_t::openmw_cfg:
	{
		const auto cfg_path = QString::fromStdString(m_load_base_path) + "/openmw.cfg";
		auto paths = parse_openmw_cfg(cfg_path);
		if (!paths.empty())
		{
			build_lua_paths_for_openmw(cfg_path);
			load_plugins_internal(paths);
		}

		break;
	}
	case load_source_t::none:
		break;
	}

	const auto active_path = settings.value("session/active_plugin_path").toString().toStdString();
	if (!active_path.empty())
		restore_active_plugin(active_path);
}

void plugin_session_t::restore_active_plugin(const std::string & active_path)
{
	auto separator_pos = active_path.find_last_of("/\\");
	const auto filename = (separator_pos != std::string::npos) ? active_path.substr(separator_pos + 1) : active_path;

	for (int i = 0; i < static_cast<int>(m_scan.plugin_count()); ++i)
	{
		if (m_scan.plugin_filename(i) != filename)
			continue;

		if (m_scan.active_plugin_index() == i)
			return;

		m_scan.set_active_from_loaded(i);
		rebuild_conflicts();
		return;
	}

	if (!QFile::exists(QString::fromStdString(active_path)))
		return;

	try
	{
		if (!m_scan.load_plugin(active_path))
		{
			emit log_message("[warning] skipping invalid active plugin (not a TES3 file): " + filename);
			return;
		}

		const int loaded_idx = static_cast<int>(m_scan.plugin_count()) - 1;
		m_scan.set_active_from_loaded(loaded_idx);
		m_scan.rebuild_conflicts();
		emit log_message("[info] restored active plugin: " + filename);
	}
	catch (const std::exception & exception)
	{
		emit log_message("[error] restoring active plugin " + filename + ": " + exception.what());
	}
}

std::vector<std::string> plugin_session_t::list_folder_plugins(const std::string & folder_path)
{
	const QDir data_dir(QString::fromStdString(folder_path));
	const auto file_list = data_dir.entryInfoList({ "*.esm", "*.esp" }, QDir::Files, QDir::Time | QDir::Reversed);

	std::vector<std::string> plugin_paths;
	for (const auto & file_info : file_list)
		plugin_paths.push_back(file_info.absoluteFilePath().toStdString());

	const auto file_exists = [](const std::string & path) { return QFile::exists(QString::fromStdString(path)); };
	return folder_plugin_order::order_folder_plugins({ plugin_paths, file_exists });
}

void plugin_session_t::restore_folder_session()
{
	const auto paths = list_folder_plugins(m_load_base_path);

	if (paths.empty())
		return;

	m_lua_data_paths = { m_load_base_path };
	m_lua_mod_names = {};
	load_plugins_internal(paths);
}

void plugin_session_t::build_lua_paths_for_mo2(const QString & profile_dir)
{
	m_lua_data_paths.clear();
	m_lua_mod_names.clear();

	QDir profile(profile_dir);
	QDir mo2_root = profile;
	mo2_root.cdUp();
	mo2_root.cdUp();

	const auto mods_path = mo2_root.absolutePath() + "/mods";

	QString modlist_path = profile_dir + "/modlist.txt";
	QFile modlist_file(modlist_path);
	if (!modlist_file.open(QIODevice::ReadOnly | QIODevice::Text))
		return;

	std::vector<std::string> enabled_mods;
	QTextStream stream(&modlist_file);
	while (!stream.atEnd())
	{
		auto line = stream.readLine().trimmed();
		if (line.startsWith('+'))
			enabled_mods.push_back(line.mid(1).toStdString());
	}
	modlist_file.close();
	std::reverse(enabled_mods.begin(), enabled_mods.end());

	for (const auto & mod_name : enabled_mods)
	{
		const auto mod_dir = mods_path + "/" + QString::fromStdString(mod_name);
		if (QDir(mod_dir).exists())
		{
			m_lua_data_paths.push_back(mod_dir.toStdString());
			m_lua_mod_names.push_back(mod_name);
		}
	}

	const auto overwrite_path = mo2_root.absolutePath() + "/overwrite";
	if (QDir(overwrite_path).exists())
	{
		m_lua_data_paths.push_back(overwrite_path.toStdString());
		m_lua_mod_names.push_back("Overwrite");
	}
}

void plugin_session_t::build_lua_paths_for_openmw(const QString & cfg_path)
{
	m_lua_data_paths.clear();
	m_lua_mod_names.clear();

	QFile cfg_file(cfg_path);
	if (!cfg_file.open(QIODevice::ReadOnly | QIODevice::Text))
		return;

	QTextStream stream(&cfg_file);
	while (!stream.atEnd())
	{
		auto line = stream.readLine().trimmed();
		if (!line.startsWith("data=") && !line.startsWith("data ="))
			continue;

		auto value = line.mid(line.indexOf('=') + 1).trimmed();
		if (value.startsWith('"') && value.endsWith('"'))
			value = value.mid(1, value.size() - 2);

		if (!QDir(value).exists())
			continue;

		m_lua_data_paths.push_back(value.toStdString());

		const auto dir_name = QDir(value).dirName().toStdString();
		m_lua_mod_names.push_back(dir_name);
	}
	cfg_file.close();
}

void plugin_session_t::load_plugins_internal(const std::vector<std::string> & paths)
{
	reset_scan();
	m_patch_builder->clear();

	m_lua_load_order.clear();
	for (const auto & path : paths)
		m_lua_load_order.emplace_back(string_utils::extract_filename(path));
	const int total_steps = static_cast<int>(paths.size());
	int completed_steps = 0;
	emit load_progress(completed_steps, total_steps);

	for (const auto & path : paths)
	{
		emit load_progress(completed_steps, total_steps);
		++completed_steps;

		auto filename = path;
		auto pos = filename.find_last_of("/\\");
		if (pos != std::string::npos)
			filename = filename.substr(pos + 1);

		emit load_phase(
		    QCoreApplication::translate("yEditor", "Loading %1").arg(QString::fromStdString(filename)).toStdString());

		if (!QFile::exists(QString::fromStdString(path)))
		{
			emit log_message("[warning] skipping missing plugin: " + path);
			continue;
		}

		try
		{
			if (!m_scan.load_plugin(path))
			{
				emit log_message("[warning] skipping invalid plugin (not a TES3 file): " + filename);
				continue;
			}

			const int loaded_idx = static_cast<int>(m_scan.plugin_count()) - 1;

			if (filename == merged_patch::filename)
			{
				m_scan.set_active_from_loaded(loaded_idx);
				emit log_message("[info] loaded merge plugin: " + filename);
			}
			else
			{
				const auto & idx = m_scan.index(loaded_idx);
				emit log_message(
				    "[info] loaded " + m_scan.plugin_filename(loaded_idx) + " (" +
				    std::to_string(idx.entries().size()) + " records indexed)");
			}
		}
		catch (const std::exception & exception)
		{
			emit log_message("[error] loading " + filename + ": " + exception.what());
		}
	}

	if (m_scan.plugin_count() == 0)
		return;

	warn_missing_masters();
	warn_frmr_master_problems();

	emit load_phase(QCoreApplication::translate("yEditor", "Computing conflicts...").toStdString());
	emit load_progress(0, 1);
	rebuild_conflicts([this](size_t done, size_t total)
	{ emit load_progress(static_cast<int>(done), static_cast<int>(total)); });
	emit plugins_loaded();
}

void plugin_session_t::warn_frmr_master_problems()
{
	const auto problems = m_scan.count_frmr_master_problems();
	for (int plugin_idx = 0; plugin_idx < static_cast<int>(problems.size()); ++plugin_idx)
	{
		const auto & counts = problems[static_cast<size_t>(plugin_idx)];
		const auto filename = m_scan.plugin_filename(plugin_idx);
		if (counts.master_not_loaded_before == 0 && counts.invalid_master == 0)
			continue;
		std::string problem_text;
		if (counts.master_not_loaded_before > 0)
			problem_text = std::to_string(counts.master_not_loaded_before) +
			               " placed references name a master that is not loaded before it";
		if (counts.invalid_master > 0)
		{
			if (!problem_text.empty())
				problem_text += ", ";
			problem_text += std::to_string(counts.invalid_master) + " placed references have an invalid master number";
		}
		emit log_message(
		    "[warning] " + filename + ": " + problem_text + "; OpenMW treats them as new objects of this plugin");
	}
}

void plugin_session_t::warn_missing_masters()
{
	const int plugin_count = static_cast<int>(m_scan.plugin_count());

	std::vector<std::string> loaded_filenames;
	loaded_filenames.reserve(static_cast<size_t>(plugin_count));
	for (int i = 0; i < plugin_count; ++i)
		loaded_filenames.push_back(m_scan.plugin_filename(i));

	for (int i = 0; i < plugin_count; ++i)
	{
		const auto missing = plugin_scan_t::missing_masters(m_scan.master_list(i), loaded_filenames);
		for (const auto & master : missing)
			emit log_message(
			    "[warning] " + m_scan.plugin_filename(i) + " declares master \"" + master +
			    "\" which is not loaded (it may be in a different folder)");
	}
}

std::vector<std::string> plugin_session_t::parse_mo2_profile(const QString & profile_dir)
{
	auto plugin_names = read_load_order(profile_dir);
	if (plugin_names.empty())
		return {};

	QDir profile(profile_dir);
	QDir mo2_root = profile;
	mo2_root.cdUp();
	mo2_root.cdUp();

	const auto mods_path = mo2_root.absolutePath() + "/mods";
	const auto game_data_path = resolve_game_data_path(mo2_root.absolutePath());

	mo2_resolve_context_t context;

	QString modlist_path = profile_dir + "/modlist.txt";
	QFile modlist_file(modlist_path);
	if (modlist_file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		QTextStream modlist_stream(&modlist_file);
		while (!modlist_stream.atEnd())
		{
			auto mod_line = modlist_stream.readLine().trimmed();
			if (mod_line.startsWith('+'))
				context.enabled_mods.push_back(mod_line.mid(1).toStdString());
		}
		modlist_file.close();
		std::reverse(context.enabled_mods.begin(), context.enabled_mods.end());
	}

	context.mods_path = mods_path;
	context.game_data_path = game_data_path;
	context.overwrite_path = mo2_root.absolutePath() + "/overwrite";

	auto paths = resolve_mo2_plugins(plugin_names, context);

	static const std::vector<std::string> master_files = { "Morrowind.esm", "Tribunal.esm", "Bloodmoon.esm" };

	for (const auto & master : master_files)
	{
		bool found = false;
		for (const auto & resolved : paths)
		{
			auto separator_pos = resolved.find_last_of("/\\");
			auto filename = (separator_pos != std::string::npos) ? resolved.substr(separator_pos + 1) : resolved;
			if (QString::fromStdString(filename).compare(QString::fromStdString(master), Qt::CaseInsensitive) == 0)
			{
				found = true;
				break;
			}
		}

		if (!found)
			emit log_message(
			    "[warning] master file not found in load order: " + master + " (searched in " +
			    context.game_data_path.toStdString() + ")");
	}

	append_output_plugins(paths, context.overwrite_path);
	return paths;
}

std::vector<std::string> plugin_session_t::read_load_order(const QString & profile_dir)
{
	QString loadorder_path = profile_dir + "/loadorder.txt";
	QFile loadorder_file(loadorder_path);
	if (!loadorder_file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		emit log_message("[error] cannot open loadorder.txt in " + profile_dir.toStdString());
		return {};
	}

	std::vector<std::string> plugin_names;
	QTextStream stream(&loadorder_file);
	while (!stream.atEnd())
	{
		auto line = stream.readLine().trimmed();
		if (line.isEmpty() || line.startsWith('#'))
			continue;

		if (line.startsWith('*'))
			line = line.mid(1);

		plugin_names.push_back(line.toStdString());
	}
	loadorder_file.close();
	return plugin_names;
}

QString plugin_session_t::resolve_game_data_path(const QString & mo2_root_path)
{
	QSettings mo2_ini(mo2_root_path + "/ModOrganizer.ini", QSettings::IniFormat);
	auto result = mo2_ini.value("General/gamePath").toString();
	if (result.isEmpty())
		result = mo2_ini.value("Settings/game_path").toString();

	if (result.isEmpty())
	{
		QFile ini_file(mo2_root_path + "/ModOrganizer.ini");
		if (ini_file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			QTextStream ini_stream(&ini_file);
			while (!ini_stream.atEnd())
			{
				auto ini_line = ini_stream.readLine().trimmed();
				if (!ini_line.startsWith("gamePath=") && !ini_line.startsWith("gamePath ="))
					continue;

				result = ini_line.mid(ini_line.indexOf('=') + 1).trimmed();
				if (result.startsWith("@ByteArray(") && result.endsWith(")"))
					result = result.mid(11, result.size() - 12);

				break;
			}
			ini_file.close();
		}
	}

	if (result.isEmpty())
		return {};

	result.replace('\\', '/');
	if (!result.endsWith("/Data Files"))
		result += "/Data Files";

	return result;
}

void plugin_session_t::append_output_plugins(std::vector<std::string> & paths, const QString & output_dir)
{
	std::set<std::string> output_names = m_created_plugins;
	output_names.insert(std::string(merged_patch::filename));

	const auto matches_output = [&output_names](const std::string & path)
	{
		auto separator_pos = path.find_last_of("/\\");
		auto filename = (separator_pos != std::string::npos) ? path.substr(separator_pos + 1) : path;
		for (const auto & name : output_names)
		{
			if (QString::fromStdString(filename).compare(QString::fromStdString(name), Qt::CaseInsensitive) == 0)
				return true;
		}

		return false;
	};

	std::erase_if(paths, matches_output);

	for (const auto & name : output_names)
	{
		const auto full_path = output_dir + "/" + QString::fromStdString(name);
		if (QFile::exists(full_path))
			paths.push_back(full_path.toStdString());
	}
}

std::vector<std::string> plugin_session_t::resolve_mo2_plugins(
    const std::vector<std::string> & plugin_names,
    const mo2_resolve_context_t & context)
{
	const auto file_exists = [](const std::string & path) { return QFile::exists(QString::fromStdString(path)); };

	std::vector<std::string> paths;
	for (const auto & name : plugin_names)
	{
		const auto resolved = profile_reader_t::resolve_mo2_plugin_with_stub(
		    name,
		    context.overwrite_path.toStdString(),
		    context.enabled_mods,
		    context.mods_path.toStdString(),
		    context.game_data_path.toStdString(),
		    file_exists);
		if (resolved.empty())
		{
			emit log_message("[warning] cannot find: " + name);
			continue;
		}

		if (profile_reader_t::is_openmw_stub_name(name) && resolved.size() == 1)
			emit log_message("[warning] openmw stub " + name + ": real file not found, loading stub only");

		paths.insert(paths.end(), resolved.begin(), resolved.end());
	}

	if (paths.empty())
		emit log_message("[warning] no plugins resolved from MO2 profile");

	return paths;
}

std::vector<std::string> plugin_session_t::parse_openmw_cfg(const QString & cfg_path)
{
	QFile cfg_file(cfg_path);
	if (!cfg_file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		emit log_message("[error] cannot open " + cfg_path.toStdString());
		return {};
	}

	std::vector<std::string> data_dirs;
	std::vector<std::string> content_names;

	QTextStream stream(&cfg_file);
	while (!stream.atEnd())
	{
		auto line = stream.readLine().trimmed();

		if (line.startsWith("data=") || line.startsWith("data ="))
		{
			auto value = line.mid(line.indexOf('=') + 1).trimmed();
			if (value.startsWith('"') && value.endsWith('"'))
				value = value.mid(1, value.size() - 2);

			data_dirs.push_back(value.toStdString());
		}
		else if (line.startsWith("content=") || line.startsWith("content ="))
		{
			auto value = line.mid(line.indexOf('=') + 1).trimmed();
			content_names.push_back(value.toStdString());
		}
	}
	cfg_file.close();

	auto paths = resolve_openmw_content(content_names, data_dirs);
	append_output_plugins_from_data_dirs(paths, data_dirs);
	return paths;
}

void plugin_session_t::append_output_plugins_from_data_dirs(
    std::vector<std::string> & paths,
    const std::vector<std::string> & data_dirs)
{
	std::set<std::string> output_names = m_created_plugins;
	output_names.insert(std::string(merged_patch::filename));

	for (auto it_dir = data_dirs.rbegin(); it_dir != data_dirs.rend(); ++it_dir)
	{
		for (const auto & name : output_names)
		{
			const auto candidate = QString::fromStdString(*it_dir) + "/" + QString::fromStdString(name);
			if (!QFile::exists(candidate))
				continue;

			append_output_plugins(paths, QString::fromStdString(*it_dir));
			return;
		}
	}

	append_output_plugins(paths, {});
}

std::vector<std::string> plugin_session_t::resolve_openmw_content(
    const std::vector<std::string> & content_names,
    const std::vector<std::string> & data_dirs)
{
	std::vector<std::string> paths;
	for (const auto & name : content_names)
	{
		const auto & resolved = resolve_single_content(name, data_dirs);
		if (!resolved.empty())
			paths.push_back(resolved);
		else
			emit log_message("[warning] cannot find: " + name);
	}

	if (paths.empty())
		emit log_message("[warning] no plugins resolved from openmw.cfg");

	return paths;
}

std::string plugin_session_t::resolve_single_content(
    const std::string & content_name,
    const std::vector<std::string> & data_dirs)
{
	for (auto it_dir = data_dirs.rbegin(); it_dir != data_dirs.rend(); ++it_dir)
	{
		const auto candidate = QString::fromStdString(*it_dir) + "/" + QString::fromStdString(content_name);
		if (QFile::exists(candidate))
			return candidate.toStdString();
	}

	return {};
}
