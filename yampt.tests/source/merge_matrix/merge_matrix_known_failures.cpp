#include "merge_matrix/merge_matrix_known_failures.hpp"
namespace merge_matrix_known_failures {
namespace {
constexpr std::string_view leveled_removal_reference = "leveled list removal by a lower version beats a later change";
constexpr std::string_view cell_water_reference = "CELL water group (INTV/WHGT) not merged as a unit";
constexpr std::string_view appended_sub_record_reference = "a sub-record an intermediate adds that the winner lacks is appended at the end of the record";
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
		{ "CELL", "INTV+WHGT", 4, "3.5", "B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=1" },
		{ "CELL", "INTV+WHGT", 4, "3.5", "B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=2" },
		{ "CELL", "INTV+WHGT", 4, "4.7", "B,B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=1" },
		{ "CELL", "INTV+WHGT", 4, "4.7", "B,B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=2" },
		{ "CELL", "INTV+WHGT", 4, "4.11", "B,v,w,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=8" },
		{ "CELL", "INTV+WHGT", 4, "4.8", "B,v,B,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=9" },
		{ "CELL", "INTV+WHGT", 4, "4.9", "B,v,w,y", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=12" },
		{ "CELL", "INTV+WHGT", 4, "4.12", "B,v,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=13" },
		{ "CELL", "INTV+WHGT", 4, "4.9", "B,v,w,y", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=16" },
		{ "CELL", "INTV+WHGT", 4, "4.9", "B,v,w,y", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=17" },
		{ "CELL", "INTV+WHGT", 4, "4.12", "B,v,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=22" },
		{ "CELL", "(record)", 0, "4.12", "B,v,v,w", "I7", cell_water_reference, merge_matrix_levels::cell_header_independent, "case first check sub_record=DATA rotation=25" },
		{ "CELL", "INTV+WHGT", 4, "4.7", "B,B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=28" },
		{ "CELL", "INTV+WHGT", 4, "4.7", "B,B,v,w", "I6", cell_water_reference, merge_matrix_levels::cell_header_independent, "water group rotation=29" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=intv,whgt,intv,none" },
		{ "CELL", "INTV+WHGT", 4, "4.4", "B,v,B,B", "I3", cell_water_reference, merge_matrix_levels::cell_header_water, "water group states=intv,whgt,intv,none" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=intv,whgt2,intv,none" },
		{ "CELL", "INTV+WHGT", 4, "4.4", "B,v,B,B", "I3", cell_water_reference, merge_matrix_levels::cell_header_water, "water group states=intv,whgt2,intv,none" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=whgt,intv,whgt,none" },
		{ "CELL", "INTV+WHGT", 4, "4.4", "B,v,B,B", "I3", cell_water_reference, merge_matrix_levels::cell_header_water, "water group states=whgt,intv,whgt,none" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=whgt2,intv,whgt2,none" },
		{ "CELL", "INTV+WHGT", 4, "4.4", "B,v,B,B", "I3", cell_water_reference, merge_matrix_levels::cell_header_water, "water group states=whgt2,intv,whgt2,none" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=intv,whgt,intv,intv" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=intv,whgt2,intv,intv" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=whgt,intv,whgt,whgt" },
		{ "CELL", "(record)", 0, "4.4", "B,v,B,B", "I7", cell_water_reference, merge_matrix_levels::cell_header_water, "case first check water group states=whgt2,intv,whgt2,whgt2" },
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
