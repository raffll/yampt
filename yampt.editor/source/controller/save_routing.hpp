#pragma once

#include <scanner/merge_exclusions.hpp>
#include <set>
#include <string>
#include <vector>

namespace save_routing {

enum class save_path_t
{
	created_plugin,
	loaded_plugin
};

struct master_selection_input_t
{
	const std::vector<std::string> & plugin_filenames;
	const std::set<std::string> & copy_source_filenames;
	int active_index = -1;
};

struct merge_master_input_t
{
	const std::vector<std::vector<int>> & entry_plugin_indices;
	const std::vector<std::string> & plugin_filenames;
	const merge_exclusions_t & exclusions;
	int active_index = -1;
	std::vector<int> ref_owner_indices = {};
};

save_path_t decide_save_path(const std::string & filename, const std::set<std::string> & created_plugins);

std::vector<int> select_copy_source_indices(const master_selection_input_t & input);
std::vector<int> select_merge_master_indices(const merge_master_input_t & input);

} // namespace save_routing
