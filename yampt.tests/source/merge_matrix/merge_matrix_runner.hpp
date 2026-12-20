#pragma once
#include "merge_matrix/merge_matrix_invariants.hpp"
#include <string>
#include <vector>
namespace merge_matrix_runner {
struct matrix_failure_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string row_id;
	std::string pattern_text;
	merge_matrix_invariants::invariant_failure_t failure;
};
struct matrix_outcome_t
{
	size_t total_cases = 0;
	std::vector<matrix_failure_t> failures;
};
matrix_outcome_t run_record_type(const std::string & record_type);
} // namespace merge_matrix_runner
