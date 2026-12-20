#include "merge_matrix/merge_matrix_patterns.hpp"
#include <algorithm>
#include <string_view>
namespace merge_matrix_patterns {
namespace {
constexpr std::string_view changed_letters = "vwyz";
constexpr char base_letter = 'B';
constexpr char absent_letter = '-';
struct enumeration_t
{
	size_t version_count;
	bool include_absent;
	std::vector<pattern_t> patterns;
};
void extend_pattern(enumeration_t & enumeration, pattern_t & current)
{
	if (current.size() == enumeration.version_count)
	{
		enumeration.patterns.push_back(current);
		return;
	}
	const int distinct_count = current.empty() ? 0 : std::max(*std::max_element(current.begin(), current.end()) + 1, 0);
	for (int symbol = 0; symbol <= distinct_count; ++symbol)
	{
		current.push_back(symbol);
		extend_pattern(enumeration, current);
		current.pop_back();
	}
	if (!enumeration.include_absent)
		return;
	current.push_back(absent_symbol);
	extend_pattern(enumeration, current);
	current.pop_back();
}
char letter_for_symbol(const pattern_t & pattern, int symbol)
{
	if (symbol == absent_symbol)
		return absent_letter;
	const bool base_present = pattern.front() != absent_symbol;
	if (base_present && symbol == 0)
		return base_letter;
	const auto letter_index = static_cast<size_t>(base_present ? symbol - 1 : symbol);
	return changed_letters[letter_index];
}
} // namespace
std::vector<pattern_t> enumerate_patterns(size_t version_count, bool include_absent)
{
	enumeration_t enumeration { version_count, include_absent, {} };
	pattern_t current;
	extend_pattern(enumeration, current);
	return enumeration.patterns;
}
std::string describe_pattern(const pattern_t & pattern)
{
	std::string text;
	for (const auto symbol : pattern)
	{
		if (!text.empty())
			text += ',';
		text += letter_for_symbol(pattern, symbol);
	}
	return text;
}
} // namespace merge_matrix_patterns
