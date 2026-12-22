#pragma once
#include <optional>
#include <string>
#include <vector>
namespace merge_matrix_guard_scenario {
struct scenario_t
{
	std::string record_type;
	std::string record_id;
	std::vector<std::string> contents;
	size_t guard_index;
	bool guard_defines_record;
};
struct scenario_result_t
{
	std::optional<std::string> written_content;
	std::string effective_content;
};
scenario_result_t run_scenario(const scenario_t & scenario);
std::string make_plugin_bytes(const std::vector<std::string> & masters, const std::string & record_bytes);
} // namespace merge_matrix_guard_scenario
