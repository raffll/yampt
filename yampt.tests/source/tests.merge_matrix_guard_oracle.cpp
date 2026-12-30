#include "merge_matrix/merge_matrix_guard_oracle.hpp"
#include <catch2/catch_all.hpp>
#include <string>
#include <vector>
namespace {
using merge_matrix_guard_oracle::guard_layout_t;
using merge_matrix_patterns::pattern_t;
constexpr int absent = merge_matrix_patterns::absent_symbol;
struct hand_worked_t
{
pattern_t pattern;
guard_layout_t layout;
size_t expected_index;
std::string expected_label;
};
void check_all(const std::vector<hand_worked_t> & cases)
{
for (const auto & hand_worked : cases)
{
INFO(merge_matrix_patterns::describe_pattern(hand_worked.pattern) << " guard=" << hand_worked.layout.guard_index);
CHECK(merge_matrix_guard_oracle::expected_version_index(hand_worked.pattern, hand_worked.layout) == hand_worked.expected_index);
CHECK(merge_matrix_guard_oracle::rule_label(hand_worked.pattern, hand_worked.layout) == hand_worked.expected_label);
}
}
} // namespace
TEST_CASE("auto_merge_t::execute, guard oracle, rule 1 guard disagrees with what is behind it", "[u][matrix][guard_oracle]")
{
check_all({
{ { 0, 1, 0 }, { 2, true }, 2, "rule1_guard_restores_master" },
{ { 0, 1, 2 }, { 2, true }, 2, "rule1_guard_differs" },
{ { 0, 1, 2, 1 }, { 3, true }, 3, "rule1_guard_differs" },
{ { 0, 1, 2, 0 }, { 3, true }, 3, "rule1_guard_restores_master" },
{ { 0, 0, 1 }, { 2, true }, 2, "rule1_guard_differs" },
{ { 0, 1 }, { 1, true }, 1, "rule1_guard_differs" },
		{ { 0, 1, 0, 0 }, { 3, true }, 3, "rule1_guard_restores_master" },
});
}
TEST_CASE("auto_merge_t::execute, guard oracle, rule 2 guard agrees with what is behind it", "[u][matrix][guard_oracle]")
{
check_all({
{ { 0, 1, 1 }, { 2, true }, 1, "rule2_guard_agrees" },
{ { 0, 1, 2, 2 }, { 3, true }, 2, "rule2_guard_agrees" },
{ { 0, 0, 0 }, { 1, true }, 0, "rule2_guard_agrees" },
{ { 0, 0, 0 }, { 2, true }, 0, "rule2_guard_agrees" },
{ { 0, 1, 0, 1 }, { 3, true }, 1, "rule2_guard_agrees" },
{ { 0, 1, 2, 1, 1 }, { 4, true }, 3, "rule2_guard_agrees" },
});
}
TEST_CASE("auto_merge_t::execute, guard oracle, rule 3 later plugins", "[u][matrix][guard_oracle]")
{
check_all({
{ { 0, 1, 2, 3 }, { 2, true }, 3, "rule3_later_change_wins" },
{ { 0, 1, 0, 2 }, { 2, true }, 3, "rule3_later_change_wins" },
{ { 0, 1, 2, 3, 0 }, { 2, true }, 3, "rule3_later_change_wins" },
{ { 0, 1, 1, 2, 3 }, { 2, true }, 4, "rule3_later_change_wins" },
{ { 0, 1, 2, 0 }, { 2, true }, 2, "rule3_later_equal_to_master_keeps_guard" },
{ { 0, 1, 0, 0 }, { 2, true }, 2, "rule3_later_equal_to_master_keeps_guard" },
{ { 0, 1, 2, 0, 0 }, { 2, true }, 2, "rule3_later_equal_to_master_keeps_guard" },
{ { 0, 1, 2, 0 }, { 1, true }, 2, "rule3_later_change_wins" },
{ { 0, 1, 1, 0 }, { 2, true }, 1, "rule2_guard_agrees" },
});
}
TEST_CASE("auto_merge_t::execute, guard oracle, rule 4 record not in the guard", "[u][matrix][guard_oracle]")
{
check_all({
{ { 0, 1, 2 }, { 1, false }, 2, "rule4_record_not_in_guard" },
{ { 0, 1, 2 }, { 2, false }, 1, "rule4_record_not_in_guard" },
{ { 0, 1, 0 }, { 1, false }, 0, "rule4_record_not_in_guard" },
{ { 0, 1, 2, 0 }, { 2, false }, 1, "rule4_record_not_in_guard" },
{ { 0, 1, 2, 3 }, { 1, false }, 3, "rule4_record_not_in_guard" },
{ { 0, 1, 2, 3 }, { 3, false }, 2, "rule4_record_not_in_guard" },
});
}
TEST_CASE("auto_merge_t::execute, guard oracle, rule 5 presence of a list entry or a whole record", "[u][matrix][guard_oracle]")
{
check_all({
{ { absent, 1, absent }, { 2, true }, 2, "rule1_guard_restores_master" },
{ { 0, absent, 0 }, { 2, true }, 2, "rule1_guard_restores_master" },
{ { absent, 1, 1 }, { 2, true }, 1, "rule2_guard_agrees" },
{ { absent, absent, absent, 1 }, { 2, true }, 3, "rule3_later_change_wins" },
{ { 0, absent, absent, 0 }, { 2, true }, 1, "rule2_guard_agrees" },
{ { absent, 1, 2 }, { 1, false }, 2, "rule4_record_not_in_guard" },
});
}
TEST_CASE("auto_merge_t::execute, guard oracle, rule 5 units of one record are decided independently", "[u][matrix][guard_oracle]")
{
const guard_layout_t layout { 2, true };
check_all({
{ { 0, 1, 0 }, layout, 2, "rule1_guard_restores_master" },
{ { 0, 1, 1 }, layout, 1, "rule2_guard_agrees" },
{ { 0, 0, 1 }, layout, 2, "rule1_guard_differs" },
{ { 0, 0, 0 }, layout, 0, "rule2_guard_agrees" },
});
}