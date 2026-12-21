#pragma once
#include "merge_matrix/merge_matrix_list_support.hpp"
namespace merge_matrix_enam_cases {
merge_matrix_list_support::case_list_t first_slot_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t last_slot_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t independent_slot_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t slot_field_cases(const std::string & record_type);
} // namespace merge_matrix_enam_cases
