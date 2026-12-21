#pragma once
#include "merge_matrix/merge_matrix_case_support.hpp"
#include <string>
namespace merge_matrix_field_cases {
using merge_matrix_case_support::case_list_t;
case_list_t field_cases(const std::string & record_type);
case_list_t byte_splice_cases(const std::string & record_type);
case_list_t bit_cases(const std::string & record_type);
case_list_t independent_field_cases(const std::string & record_type);
case_list_t independent_bit_cases(const std::string & record_type);
} // namespace merge_matrix_field_cases
