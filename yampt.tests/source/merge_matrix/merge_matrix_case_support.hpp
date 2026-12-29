#pragma once
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <string>
#include <vector>
namespace merge_matrix_case_support {
using case_list_t = std::vector<merge_matrix_value_case::value_case_t>;
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr unsigned header_flag_bit_count = 32;
struct bit_combo_t
{
	merge_matrix_patterns::pattern_t pattern;
	bool base_bit;
};
std::vector<bit_combo_t> bit_combos(size_t version_count);
bool bit_in_version(const bit_combo_t & combo, size_t version);
std::string describe_base_bit(const bit_combo_t & combo);
merge_matrix_value_case::value_extractor_t field_extractor(const std::string & sub_type, size_t offset, size_t length);
merge_matrix_value_case::value_extractor_t bit_extractor(const std::string & sub_type, size_t offset, unsigned bit_index);
merge_matrix_value_case::value_extractor_t header_bit_extractor(unsigned bit_index);
bool is_winner_only_header_bit(unsigned bit_index);
bool is_presence_header_bit(unsigned bit_index);
} // namespace merge_matrix_case_support
