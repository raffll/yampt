#include "merge_matrix/merge_matrix_guard_oracle.hpp"
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <algorithm>
namespace merge_matrix_guard_oracle {
using merge_matrix_patterns::pattern_t;
namespace {
struct guard_symbols_t
{
	int master_symbol;
	int behind_symbol;
	int guard_symbol;
};
size_t last_index_differing_from_master(const pattern_t & pattern, size_t end_index)
{
	for (size_t version = end_index; version > 0; --version)
	{
		if (pattern[version] != pattern.front())
			return version;
	}
	return 0;
}
guard_symbols_t symbols_of(const pattern_t & pattern, const guard_layout_t & layout)
{
	const auto behind_index = last_index_differing_from_master(pattern, layout.guard_index - 1);
	return { pattern.front(), pattern[behind_index], pattern[layout.guard_index] };
}
size_t later_change_index(const pattern_t & pattern, const guard_layout_t & layout)
{
	const auto last_index = last_index_differing_from_master(pattern, pattern.size() - 1);
	return last_index > layout.guard_index ? last_index : 0;
}
pattern_t without_guard(const pattern_t & pattern, size_t guard_index)
{
	auto remaining = pattern;
	remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(guard_index));
	return remaining;
}
size_t index_without_guard(const pattern_t & pattern, size_t guard_index)
{
	const auto remaining_index = merge_matrix_value_case::expected_version_index(without_guard(pattern, guard_index));
	return remaining_index < guard_index ? remaining_index : remaining_index + 1;
}
bool has_later_versions(const pattern_t & pattern, const guard_layout_t & layout)
{
	return layout.guard_index + 1 < pattern.size();
}
} // namespace
size_t expected_version_index(const pattern_t & pattern, const guard_layout_t & layout)
{
	if (!layout.guard_defines_record)
		return index_without_guard(pattern, layout.guard_index);
	const auto later_index = later_change_index(pattern, layout);
	if (later_index != 0)
		return later_index;
	const auto symbols = symbols_of(pattern, layout);
	if (symbols.guard_symbol != symbols.behind_symbol)
		return layout.guard_index;
	return last_index_differing_from_master(pattern, layout.guard_index - 1);
}
std::string rule_label(const pattern_t & pattern, const guard_layout_t & layout)
{
	if (!layout.guard_defines_record)
		return "rule4_record_not_in_guard";
	if (later_change_index(pattern, layout) != 0)
		return "rule3_later_change_wins";
	const auto symbols = symbols_of(pattern, layout);
	const bool guard_settles = symbols.guard_symbol != symbols.behind_symbol;
	if (guard_settles && has_later_versions(pattern, layout))
		return "rule3_later_equal_to_master_keeps_guard";
	if (!guard_settles)
		return "rule2_guard_agrees";
	return symbols.guard_symbol == symbols.master_symbol ? "rule1_guard_restores_master" : "rule1_guard_differs";
}
} // namespace merge_matrix_guard_oracle
