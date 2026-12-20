#pragma once
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <string>
namespace merge_matrix_record_builder {
std::string unit_payload(const merge_matrix_unit_list::merge_unit_t & unit, int symbol);
std::string build_version(const merge_matrix_unit_list::merge_unit_t & unit, int symbol);
} // namespace merge_matrix_record_builder
