#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_deleted_known_failures.hpp"
namespace merge_matrix_known_failures {
namespace {
constexpr std::string_view leveled_removal_reference = "leveled list removal by a lower version beats a later change";
constexpr std::string_view appended_sub_record_reference = "a sub-record an intermediate adds that the winner lacks is appended at the end of the record";
} // namespace
const std::vector<known_failure_t> & known_failures()
{
	static const auto entries = []
	{
	std::vector<known_failure_t> list = {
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
		{ "INFO", "NAME", 0, "P3.2", "-,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::sub_record, "" },
		{ "INFO", "NAME", 0, "extra", "-,v,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::sub_record, "" },
		{ "INFO", "NAME", 0, "P4.5", "-,v,w,-", "I11", appended_sub_record_reference, merge_matrix_levels::sub_record, "" },
		{ "INFO", "NAME", 0, "P4.2", "-,v,-,-", "I11", appended_sub_record_reference, merge_matrix_levels::sub_record, "" },
		{ "INFO", "NAME", 0, "P4.3", "-,-,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::sub_record, "" },
		{ "INFO", "PNAM", 0, "P3.7", "B,B,-", "I11", appended_sub_record_reference, merge_matrix_levels::independent_sub_record, "sub_record=PNAM rotation=2" },
		{ "INFO", "PNAM", 0, "extra", "B,-,B,-", "I11", appended_sub_record_reference, merge_matrix_levels::independent_sub_record, "sub_record=PNAM rotation=29" },
		{ "INFO", "PNAM", 0, "extra", "B,-,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::independent_sub_record, "sub_record=PNAM rotation=33" },
		{ "INFO", "PNAM", 0, "P4.7", "B,-,-,-", "I11", appended_sub_record_reference, merge_matrix_levels::independent_sub_record, "sub_record=PNAM rotation=36" },
		{ "INFO", "PNAM", 0, "extra", "-,v,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::independent_sub_record, "sub_record=PNAM rotation=39" },
		{ "INFO", "NAME", 0, "extra", "-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,v,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,e,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,e,-,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,e,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_value, "sub_record=NAME" },
		{ "INFO", "NAME", 0, "extra", "-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
		{ "INFO", "NAME", 0, "extra", "-,v,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,v,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
		{ "INFO", "NAME", 0, "extra", "-,-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,-,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
		{ "INFO", "NAME", 0, "extra", "-,e,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,e,v,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
		{ "INFO", "NAME", 0, "extra", "-,e,-,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,e,-,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
		{ "INFO", "NAME", 0, "extra", "-,e,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_only" },
		{ "INFO", "NAME", 0, "extra", "-,e,e,-", "I11", appended_sub_record_reference, merge_matrix_levels::empty_sub_record, "layout=size_0_and_null_byte" },
	};
	merge_matrix_deleted_known_failures::append_all(list);
	return list;
	}();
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
