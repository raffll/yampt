#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <string>
#include <vector>
namespace merge_matrix_guard_cases {
using case_list_t = std::vector<merge_matrix_value_case::value_case_t>;
struct guard_sweep_t
{
case_list_t source_cases;
std::string level;
};
void run_guard_sweep(const guard_sweep_t & sweep, merge_matrix_runner::matrix_outcome_t & outcome);
} // namespace merge_matrix_guard_cases
