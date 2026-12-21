#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace merge_matrix_phase3_runner {
const std::vector<std::string> & generic_path_record_types();
merge_matrix_runner::matrix_outcome_t run_level(const std::string & record_type, std::string_view level);
} // namespace merge_matrix_phase3_runner
