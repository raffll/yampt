#pragma once
#include "merge_matrix/merge_matrix_case_support.hpp"
#include <string>
namespace merge_matrix_record_cases {
using merge_matrix_case_support::case_list_t;
case_list_t header_bit_cases(const std::string & record_type);
case_list_t independent_header_bit_cases(const std::string & record_type);
case_list_t independent_sub_record_cases(const std::string & record_type);
case_list_t empty_value_cases(const std::string & record_type);
case_list_t empty_sub_record_cases(const std::string & record_type);
case_list_t trailing_null_cases(const std::string & record_type);
case_list_t size_change_cases(const std::string & record_type);
} // namespace merge_matrix_record_cases
