#pragma once
#include "merge_matrix/merge_matrix_list_support.hpp"
namespace merge_matrix_keyed_cases {
merge_matrix_list_support::case_list_t key_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t independent_key_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t duplicate_key_cases(const std::string & record_type);
} // namespace merge_matrix_keyed_cases
