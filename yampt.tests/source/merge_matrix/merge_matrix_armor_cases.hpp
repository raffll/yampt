#pragma once
#include "merge_matrix/merge_matrix_list_support.hpp"
namespace merge_matrix_armor_cases {
merge_matrix_list_support::case_list_t part_group_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t male_name_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t female_name_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t independent_part_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t independent_name_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t header_value_cases(const std::string & record_type);
merge_matrix_list_support::case_list_t header_flag_cases(const std::string & record_type);
} // namespace merge_matrix_armor_cases
