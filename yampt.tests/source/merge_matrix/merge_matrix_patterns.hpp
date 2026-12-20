#pragma once
#include <string>
#include <vector>
namespace merge_matrix_patterns {
constexpr int absent_symbol = -1;
using pattern_t = std::vector<int>;
std::vector<pattern_t> enumerate_patterns(size_t version_count, bool include_absent);
std::string describe_pattern(const pattern_t & pattern);
} // namespace merge_matrix_patterns
