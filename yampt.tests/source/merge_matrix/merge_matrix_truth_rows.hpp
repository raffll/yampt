#pragma once
#include "merge_matrix/merge_matrix_patterns.hpp"
#include <string>
namespace merge_matrix_truth_rows {
constexpr const char * extra_row_id = "extra";
std::string row_id_for_pattern(const merge_matrix_patterns::pattern_t & pattern);
} // namespace merge_matrix_truth_rows
