#pragma once
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <string>
#include <vector>
namespace merge_matrix_field_units {
struct field_unit_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string name;
	size_t offset;
	size_t length;
};
struct bit_unit_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string name;
	size_t offset;
	unsigned bit_index;
};
std::vector<field_unit_t> list_field_units(const std::string & record_type);
std::vector<bit_unit_t> list_bit_units(const std::string & record_type);
std::vector<merge_matrix_unit_list::merge_unit_t> list_independence_units(const std::string & record_type);
std::vector<merge_matrix_unit_list::merge_unit_t> list_variable_size_units(const std::string & record_type);
bool is_winner_only_unit(const merge_matrix_unit_list::merge_unit_t & unit);
bool is_variable_size_unit(const merge_matrix_unit_list::merge_unit_t & unit);
bool supports_empty_value(const merge_matrix_unit_list::merge_unit_t & unit);
} // namespace merge_matrix_field_units
