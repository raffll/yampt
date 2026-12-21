#pragma once
#include "merge_matrix/merge_matrix_list_support.hpp"
namespace merge_matrix_leveled_cases {
merge_matrix_list_support::case_list_t item_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t occurrence_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t independent_item_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t header_value_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t header_bit_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t header_flag_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t fixture_remove_wins_cases(const std::string & record_type);
} // namespace merge_matrix_leveled_cases
