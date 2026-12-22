#pragma once
#include "merge_matrix/merge_matrix_known_failures.hpp"
#include <string_view>
#include <vector>
namespace merge_matrix_guard_known_failures {
constexpr std::string_view guard_patch_reference = "the guard patch drops the versions before the guard and compares whole records";
void append_part_1(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_2(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_3(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_4(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_5(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
} // namespace merge_matrix_guard_known_failures
