#include "merge_matrix/merge_matrix_truth_rows.hpp"
#include <algorithm>
#include <array>
#include <string_view>
namespace merge_matrix_truth_rows {
namespace {
struct truth_row_t
{
	std::string_view pattern_text;
	std::string_view row_id;
};
constexpr auto truth_rows = std::to_array<truth_row_t>({
    { "B,B", "2.1" },
    { "B,v", "2.2" },
    { "B,B,B", "3.1" },
    { "B,B,v", "3.2" },
    { "B,v,B", "3.3" },
    { "B,v,v", "3.4" },
    { "B,v,w", "3.5" },
    { "B,B,B,B", "4.1" },
    { "B,B,B,v", "4.2" },
    { "B,B,v,B", "4.3" },
    { "B,v,B,B", "4.4" },
    { "B,v,v,B", "4.5" },
    { "B,v,w,B", "4.6" },
    { "B,B,v,w", "4.7" },
    { "B,v,B,w", "4.8" },
    { "B,v,w,y", "4.9" },
    { "B,v,v,v", "4.10" },
    { "B,v,w,w", "4.11" },
    { "B,v,v,w", "4.12" },
    { "B,B,v,v", "4.13" },
    { "B,v,B,v", "4.14" },
    { "B,v,w,v", "4.15" },
});
constexpr auto absence_rows = std::to_array<truth_row_t>({
    { "-,-", "P2.1" },
    { "-,v", "P2.2" },
    { "B,-", "P2.3" },
    { "-,-,-", "P3.1" },
    { "-,v,-", "P3.2" },
    { "-,-,v", "P3.3" },
    { "-,v,v", "P3.4" },
    { "-,v,w", "P3.5" },
    { "B,-,B", "P3.6" },
    { "B,B,-", "P3.7" },
    { "B,-,-", "P3.8" },
    { "B,-,v", "P3.9" },
    { "B,v,-", "P3.10" },
    { "-,-,-,-", "P4.1" },
    { "-,v,-,-", "P4.2" },
    { "-,-,v,-", "P4.3" },
    { "-,-,-,v", "P4.4" },
    { "-,v,w,-", "P4.5" },
    { "-,v,-,w", "P4.6" },
    { "B,-,-,-", "P4.7" },
    { "B,-,B,B", "P4.8" },
    { "B,B,-,B", "P4.9" },
    { "B,-,-,v", "P4.10" },
    { "B,v,-,-", "P4.11" },
});
template <typename table_t>
std::string find_row(const table_t & table, const std::string & pattern_text)
{
	const auto found = std::find_if(
	    table.begin(), table.end(), [&pattern_text](const truth_row_t & row) { return row.pattern_text == pattern_text; });
	if (found == table.end())
		return extra_row_id;
	return std::string(found->row_id);
}
} // namespace
std::string row_id_for_pattern(const merge_matrix_patterns::pattern_t & pattern)
{
	const auto pattern_text = merge_matrix_patterns::describe_pattern(pattern);
	const bool has_absence = std::find(pattern.begin(), pattern.end(), merge_matrix_patterns::absent_symbol) != pattern.end();
	return has_absence ? find_row(absence_rows, pattern_text) : find_row(truth_rows, pattern_text);
}
} // namespace merge_matrix_truth_rows
