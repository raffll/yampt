#pragma once
#include "merge_matrix/merge_matrix_known_failures.hpp"
#include <string_view>
#include <vector>
namespace merge_matrix_deleted_known_failures {
constexpr std::string_view general_deletion_reference = "whole-record deletion is not one presence unit in the general merge";
constexpr std::string_view leveled_deletion_reference = "the leveled-list merge ignores whole-record deletion";
void append_part_1(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_2(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_3(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_part_4(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries);
} // namespace merge_matrix_deleted_known_failures
