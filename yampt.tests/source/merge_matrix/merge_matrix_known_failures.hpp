#pragma once
#include "merge_matrix/merge_matrix_runner.hpp"
#include <string_view>
#include <vector>
namespace merge_matrix_known_failures {
constexpr std::string_view leveled_removal_reference = "leveled list removal by a lower version beats a later change";
struct known_failure_t
{
	std::string_view record_type;
	std::string_view sub_type;
	size_t payload_size;
	std::string_view row_id;
	std::string_view pattern_text;
	std::string_view invariant;
	std::string_view todo_reference;
	std::string_view level = merge_matrix_levels::sub_record;
	std::string_view detail;
};
const std::vector<known_failure_t> & known_failures();
bool matches_failure(const known_failure_t & known, const merge_matrix_runner::matrix_failure_t & failure);
bool is_well_formed(const known_failure_t & known);
} // namespace merge_matrix_known_failures
