#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include <functional>
#include <optional>
#include <string>
#include <vector>
namespace merge_matrix_value_case {
using value_extractor_t = std::function<std::optional<std::string>(const std::string &)>;
enum class compare_mode_t
{
	exact,
	trailing_nulls_ignored
};
struct value_check_t
{
	merge_matrix_unit_list::merge_unit_t unit;
	std::string detail;
	merge_matrix_patterns::pattern_t pattern;
	value_extractor_t extract;
	std::string invariant_label;
	bool winner_only = false;
	compare_mode_t mode = compare_mode_t::exact;
	std::vector<std::string> solo_contents;
};
enum class merge_seam_t
{
	sub_record_merge,
	leveled_list_merge
};

struct value_case_t
{
	std::string record_type;
	std::string level;
	std::vector<std::string> contents;
	std::vector<value_check_t> checks;
	merge_seam_t seam = merge_seam_t::sub_record_merge;
};
constexpr const char * stability = "I7";
std::optional<std::string> sub_record_value(const std::string & content, const std::string & sub_type);
size_t expected_version_index(const merge_matrix_patterns::pattern_t & pattern);
void run_value_case(const value_case_t & value_case, merge_matrix_runner::matrix_outcome_t & outcome);
} // namespace merge_matrix_value_case
