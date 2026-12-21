#pragma once
#include <string>
#include <vector>
namespace merge_matrix_patterns {
constexpr int absent_symbol = -1;
constexpr int empty_symbol = -2;
using pattern_t = std::vector<int>;
std::vector<pattern_t> enumerate_patterns(size_t version_count, bool include_absent);
std::vector<pattern_t> enumerate_empty_patterns(size_t version_count);
std::vector<pattern_t> enumerate_two_value_patterns(size_t version_count);
std::string describe_pattern(const pattern_t & pattern);
} // namespace merge_matrix_patterns
