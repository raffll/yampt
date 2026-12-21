#pragma once
#include "merge_matrix/merge_matrix_cell_runner.hpp"
#include <vector>
namespace merge_matrix_cell_group_cases {
using case_list_t = std::vector<merge_matrix_cell_runner::cell_case_t>;
case_list_t owner_cases();
case_list_t added_cases();
case_list_t deleted_cases();
case_list_t marker_cases();
case_list_t independent_reference_cases();
case_list_t group_and_header_cases();
} // namespace merge_matrix_cell_group_cases
