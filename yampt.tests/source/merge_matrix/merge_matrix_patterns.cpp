#include "merge_matrix/merge_matrix_patterns.hpp"
#include <algorithm>
#include <string_view>
namespace merge_matrix_patterns {
namespace {
constexpr std::string_view changed_letters = "vwyz";
constexpr char base_letter = 'B';
constexpr char absent_letter = '-';
constexpr char empty_letter = 'e';
constexpr int two_value_symbol_count = 2;
struct enumeration_t
{
	size_t version_count;
	bool include_absent;
	bool include_empty;
	std::vector<pattern_t> patterns;
};
void extend_with_special(enumeration_t & enumeration, pattern_t & current, int symbol);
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
	if (enumeration.include_absent)
		extend_with_special(enumeration, current, absent_symbol);
	if (enumeration.include_empty)
		extend_with_special(enumeration, current, empty_symbol);
}
void extend_with_special(enumeration_t & enumeration, pattern_t & current, int symbol)
{
	current.push_back(symbol);
	extend_pattern(enumeration, current);
	current.pop_back();
}
char letter_for_symbol(const pattern_t & pattern, int symbol)
{
	if (symbol == absent_symbol)
		return absent_letter;

	if (symbol == empty_symbol)
		return empty_letter;

	const bool base_present = pattern.front() >= 0;
	if (base_present && symbol == 0)
		return base_letter;

	const auto letter_index = static_cast<size_t>(base_present ? symbol - 1 : symbol);
	return changed_letters[letter_index];
}
} // namespace
std::vector<pattern_t> enumerate_patterns(size_t version_count, bool include_absent)
{
	enumeration_t enumeration { version_count, include_absent, false, {} };
	pattern_t current;
	extend_pattern(enumeration, current);
	return enumeration.patterns;
}
std::vector<pattern_t> enumerate_empty_patterns(size_t version_count)
{
	enumeration_t enumeration { version_count, true, true, {} };
	pattern_t current;
	extend_pattern(enumeration, current);
	std::vector<pattern_t> result;
	for (const auto & pattern : enumeration.patterns)
	{
		if (std::find(pattern.begin(), pattern.end(), empty_symbol) != pattern.end())
			result.push_back(pattern);
	}
	return result;
}
std::vector<pattern_t> enumerate_two_value_patterns(size_t version_count)
{
	std::vector<pattern_t> result;
	for (const auto & pattern : enumerate_patterns(version_count, false))
	{
		if (*std::max_element(pattern.begin(), pattern.end()) < two_value_symbol_count)
			result.push_back(pattern);
	}
	return result;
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
