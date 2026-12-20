#pragma once
#include <string>
#include <vector>

struct merge_reason_input_t
{
	std::vector<std::string> version_contents;
	std::vector<std::string> plugin_names;
	std::string merged_content;
};

namespace merge_reason
{
// Versions are in load order, the last one is the winner. Returns the sub-records of the merged record that come from
// another plugin than the winner, grouped by plugin, or "same as winner".
std::string describe(const merge_reason_input_t & input);
} // namespace merge_reason
