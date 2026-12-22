#include "merge_matrix/merge_matrix_known_failures.hpp"
namespace merge_matrix_known_failures {
namespace {
constexpr std::string_view leveled_removal_reference = "leveled list removal by a lower version beats a later change";
} // namespace
const std::vector<known_failure_t> & known_failures()
{
	static const std::vector<known_failure_t> entries = {
		{ "LEVC", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,v,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,v,-,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,-,B,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,B", "I3", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "P4.10", "B,-,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVC", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,v,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,v,-,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,-,B,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,B", "I3", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "extra", "B,-,v,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "P4.10", "B,-,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,v,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,v,-,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,-,B,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,B", "I3", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "P4.10", "B,-,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_item, "item=item_under_test" },
		{ "LEVI", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,v,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,v,-,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,-,B,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,B", "I3", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "extra", "B,-,v,w", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVI", "INTV", 2, "P4.10", "B,-,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_occurrence, "item=item_under_test occurrence=1" },
		{ "LEVC", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_fixture_remove_wins, "fixture sc_remove_wins contested entries" },
		{ "LEVI", "INTV", 2, "P3.9", "B,-,v", "I2", leveled_removal_reference, merge_matrix_levels::leveled_fixture_remove_wins, "fixture sc_remove_wins contested entries" },
	};
	return entries;
}
bool matches_failure(const known_failure_t & known, const merge_matrix_runner::matrix_failure_t & failure)
{
const auto & unit = failure.unit;
if (known.record_type != unit.record_type || known.sub_type != unit.sub_type)
return false;
if (known.payload_size != unit.payload_size || known.invariant != failure.failure.invariant)
return false;
if (known.level != failure.level || known.detail != failure.detail)
return false;
return known.row_id == failure.row_id && known.pattern_text == failure.pattern_text;
}
bool is_well_formed(const known_failure_t & known)
{
const bool has_reference = !known.todo_reference.empty();
const bool names_unit = !known.record_type.empty() && !known.sub_type.empty();
const bool names_case = !known.row_id.empty() && !known.pattern_text.empty();
const bool names_level =
    !known.level.empty() && (known.level == merge_matrix_levels::sub_record || !known.detail.empty());
return has_reference && names_unit && names_case && names_level && !known.invariant.empty();
}
} // namespace merge_matrix_known_failures
