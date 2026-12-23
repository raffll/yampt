#pragma once
#include "merge_matrix/merge_matrix_invariants.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include <string>
#include <vector>
namespace merge_matrix_runner {
struct matrix_failure_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string row_id;
	std::string pattern_text;
	merge_matrix_invariants::invariant_failure_t failure;
	std::string level = std::string(merge_matrix_levels::sub_record);
	std::string detail;
};
struct matrix_outcome_t
{
	std::string level = std::string(merge_matrix_levels::sub_record);
	size_t total_cases = 0;
	std::vector<matrix_failure_t> failures;
};
struct run_options_t
{
	bool table_order = false;
};
matrix_outcome_t run_record_type(const std::string & record_type);
matrix_outcome_t run_record_type(const std::string & record_type, const run_options_t & options);
} // namespace merge_matrix_runner
