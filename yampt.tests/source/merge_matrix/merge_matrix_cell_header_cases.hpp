#pragma once
#include "merge_matrix/merge_matrix_cell_runner.hpp"
#include <vector>
namespace merge_matrix_cell_header_cases {
using case_list_t = std::vector<merge_matrix_cell_runner::cell_case_t>;
case_list_t sub_record_cases();
case_list_t water_cases();
case_list_t independent_cases();
case_list_t empty_cases();
} // namespace merge_matrix_cell_header_cases
