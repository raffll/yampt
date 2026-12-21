#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace merge_matrix_catch_report {
struct generic_levels_t
{
	bool include_sub_record_level;
	std::vector<std::string_view> levels;
};
const std::vector<std::string_view> & all_generic_levels();
void report_outcome(const merge_matrix_runner::matrix_outcome_t & outcome, const std::string & record_type);
void run_generic_levels(const std::string & record_type, const generic_levels_t & request);
} // namespace merge_matrix_catch_report
