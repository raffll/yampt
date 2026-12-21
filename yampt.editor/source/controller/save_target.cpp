#include "save_target.hpp"
#include "../session/merged_patch_name.hpp"
#include "editor_settings.hpp"
#include "save_routing.hpp"
#include <utility/string_utils.hpp>
#include <filesystem>
#include <QDir>

namespace save_target {

std::string relative_output_directory(plugin_session_t::load_source_t load_source, const editor_settings_t & settings)
{
	if (load_source == plugin_session_t::load_source_t::mo2_profile)
		return settings.output_dir_mo2;

	if (load_source == plugin_session_t::load_source_t::openmw_cfg)
		return settings.output_dir_openmw;

	return settings.output_dir_folder;
}

std::string output_directory(const std::string & load_base_path, const std::string & relative_directory)
{
	if (load_base_path.empty())
		return {};

	const auto base = QString::fromStdString(load_base_path);
	const auto relative = QString::fromStdString(relative_directory);

	if (relative.isEmpty())
		return QDir::cleanPath(base).toStdString();

	return QDir::cleanPath(QDir(base).filePath(relative)).toStdString();
}

std::string output_path(const plugin_scan_t & scan, const std::string & output_directory_path)
{
	const int active_idx = scan.active_plugin_index();

	if (active_idx >= 0)
	{
		const auto & original_path = scan.plugin_path(active_idx);
		const bool is_loaded_plugin = original_path.find_first_of("/\\") != std::string::npos;

		if (is_loaded_plugin)
			return original_path;
	}

	if (output_directory_path.empty())
		return {};

	const std::string filename =
	    active_idx >= 0 ? scan.plugin_filename(active_idx) : std::string(merged_patch::filename);

	return QDir(QString::fromStdString(output_directory_path)).filePath(QString::fromStdString(filename)).toStdString();
}

patch_builder_t::master_entry_t master_entry_for_plugin(const plugin_scan_t & scan, int plugin_idx)
{
	patch_builder_t::master_entry_t master;
	master.filename = scan.plugin_filename(plugin_idx);

	try
	{
		master.file_size = std::filesystem::file_size(scan.plugin_path(plugin_idx));
	}
	catch (...)
	{
		master.file_size = 0;
	}

	return master;
}

std::vector<patch_builder_t::master_entry_t> master_list(
    const plugin_scan_t & scan,
    const merge_exclusions_t & exclusions)
{
	std::vector<std::vector<int>> entry_plugin_indices;
	for (const auto & entry : scan.entries())
	{
		auto & plugin_indices = entry_plugin_indices.emplace_back();
		for (const auto & version : entry.versions)
			plugin_indices.push_back(version.plugin_idx);
	}

	std::vector<std::string> plugin_filenames;
	int active_index = -1;
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
	{
		plugin_filenames.push_back(scan.plugin_filename(i));
		if (scan.is_active_plugin(i))
			active_index = i;
	}

	std::vector<int> ref_owner_indices;
	for (const auto & owner : scan.active_ref_owner_files())
	{
		for (int i = 0; i < static_cast<int>(plugin_filenames.size()); ++i)
		{
			if (string_utils::case_insensitive_equal(plugin_filenames[i], owner))
				ref_owner_indices.push_back(i);
		}
	}

	std::vector<patch_builder_t::master_entry_t> masters;
	for (const int plugin_index : save_routing::select_merge_master_indices(
	         { entry_plugin_indices, plugin_filenames, exclusions, active_index, ref_owner_indices }))
		masters.push_back(master_entry_for_plugin(scan, plugin_index));

	return masters;
}

} // namespace save_target
