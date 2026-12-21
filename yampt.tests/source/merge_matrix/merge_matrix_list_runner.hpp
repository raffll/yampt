#pragma once
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "merge_matrix/merge_matrix_runner.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace merge_matrix_list_runner {
using case_factory_t = merge_matrix_list_support::case_list_t (*)(const std::string & record_type);
struct level_factory_t
{
	std::string_view level;
	case_factory_t factory;
};
struct mechanism_t
{
	std::vector<std::string> record_types;
	std::vector<level_factory_t> levels;
};
const mechanism_t & leveled_lists();
const mechanism_t & keyed_lists();
const mechanism_t & faction_reactions();
const mechanism_t & enam_slots();
const mechanism_t & armor_parts();
merge_matrix_runner::matrix_outcome_t run_level(const std::string & record_type, const level_factory_t & level_factory);
} // namespace merge_matrix_list_runner
