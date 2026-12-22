#pragma once
#include "merge_matrix/merge_matrix_patterns.hpp"
#include <string>
namespace merge_matrix_guard_oracle {
struct guard_layout_t
{
	size_t guard_index;
	bool guard_defines_record;
};
size_t expected_version_index(const merge_matrix_patterns::pattern_t & pattern, const guard_layout_t & layout);
std::string rule_label(const merge_matrix_patterns::pattern_t & pattern, const guard_layout_t & layout);
} // namespace merge_matrix_guard_oracle
