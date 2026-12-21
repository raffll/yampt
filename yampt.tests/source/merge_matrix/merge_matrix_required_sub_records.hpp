#pragma once
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_unit_list.hpp"
#include <string_view>
#include <vector>
namespace merge_matrix_required_sub_records {
struct required_entry_t
{
	std::string_view record_type;
	std::string_view sub_type;
	std::string_view openmw_file;
	unsigned openmw_line;
};
const std::vector<required_entry_t> & required_entries();
bool is_required(const merge_matrix_unit_list::merge_unit_t & unit);
bool pattern_allowed(const merge_matrix_unit_list::merge_unit_t & unit, const merge_matrix_patterns::pattern_t & pattern);
std::vector<merge_matrix_patterns::pattern_t> allowed_patterns(
	const merge_matrix_unit_list::merge_unit_t & unit,
	const std::vector<merge_matrix_patterns::pattern_t> & patterns);
} // namespace merge_matrix_required_sub_records