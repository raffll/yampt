#pragma once
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
namespace merge_matrix_list_support {
using case_list_t = std::vector<merge_matrix_value_case::value_case_t>;
using version_builder_t = std::function<std::string(size_t version)>;
using pattern_list_t = std::vector<merge_matrix_patterns::pattern_t>;
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
constexpr const char * independence_label = "I6";
enum class pattern_set_t
{
	with_absence,
	value_only,
	presence_only
};
struct pattern_pair_t
{
	merge_matrix_patterns::pattern_t left_pattern;
	merge_matrix_patterns::pattern_t right_pattern;
};
struct case_request_t
{
	std::string record_type;
	std::string_view level;
	size_t version_count;
	version_builder_t build_version;
	std::vector<merge_matrix_value_case::value_check_t> checks;
	merge_matrix_value_case::merge_seam_t seam = merge_matrix_value_case::merge_seam_t::sub_record_merge;
};
struct check_request_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string detail;
	merge_matrix_patterns::pattern_t pattern;
	merge_matrix_value_case::value_extractor_t extract;
	std::string invariant_label;
};
struct pair_symbols_t
{
	int left_symbol;
	int right_symbol;
};
using pair_builder_t = std::function<std::string(const pair_symbols_t & symbols)>;
struct independent_request_t
{
	std::string record_type;
	std::string_view level;
	pattern_pair_t pair;
	pair_builder_t build_version;
	check_request_t left_check;
	check_request_t right_check;
	int left_solo_symbol = merge_matrix_patterns::absent_symbol;
	int right_solo_symbol = merge_matrix_patterns::absent_symbol;
	merge_matrix_value_case::merge_seam_t seam = merge_matrix_value_case::merge_seam_t::sub_record_merge;
};
pattern_list_t patterns_for(size_t version_count, pattern_set_t set);
merge_matrix_value_case::value_case_t make_independent_case(const independent_request_t & request);
std::vector<pattern_pair_t> pattern_pairs(size_t version_count, pattern_set_t set);
merge_matrix_unit_list::merge_unit_t list_unit(
    const std::string & record_type,
    const std::string & sub_type,
    size_t payload_size);
merge_matrix_value_case::value_check_t make_check(const check_request_t & request);
merge_matrix_value_case::value_case_t make_case(const case_request_t & request);
std::string make_sub(const std::string & type, const std::string & data);
std::string append_sub_records(const std::string & content, const sub_record_sequence_t & entries);
std::string make_record(const std::string & record_type, const std::string & body, uint32_t record_flags = 0);
std::string make_text(const std::string & text);
std::string fixed_text(const std::string & text, size_t length);
std::string little_endian(uint32_t value, size_t byte_count);
std::string trim_at_null(const std::string & text);
std::string value_name(const std::string & prefix, int symbol);
bool is_present(int symbol);
} // namespace merge_matrix_list_support
