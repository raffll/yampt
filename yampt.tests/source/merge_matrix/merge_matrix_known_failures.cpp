#include "merge_matrix/merge_matrix_known_failures.hpp"
namespace merge_matrix_known_failures {
namespace {
constexpr std::string_view paired_fields_reference = "paired min/max fields overwritten by a lower intermediate";
constexpr std::string_view enam_removal_reference = "ENAM slot removal by an intermediate is ignored";
constexpr std::string_view npdt_removal_reference = "NPDT removal by an intermediate is ignored";
constexpr std::string_view npdt_addition_reference = "NPDT addition by an intermediate is dropped when the winner lacks it";
constexpr std::string_view npdt_changed_reference = "NPDT changed is reported when the result equals the winner";
} // namespace
const std::vector<known_failure_t> & known_failures()
{
	static const std::vector<known_failure_t> entries = {
		{ "WEAP", "WPDT", 32, "4.6", "B,v,w,B", "I3", paired_fields_reference },
		{ "ALCH", "ENAM", 24, "P3.6", "B,-,B", "I3", enam_removal_reference },
		{ "ALCH", "ENAM", 24, "P4.9", "B,B,-,B", "I3", enam_removal_reference },
		{ "ALCH", "ENAM", 24, "extra", "B,v,-,B", "I3", enam_removal_reference },
		{ "ALCH", "ENAM", 24, "P4.8", "B,-,B,B", "I3", enam_removal_reference },
		{ "ALCH", "ENAM", 24, "extra", "B,-,-,B", "I3", enam_removal_reference },
		{ "NPC_", "NPDT", 12, "P3.6", "B,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 12, "P4.9", "B,B,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 12, "extra", "B,v,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 12, "P4.8", "B,-,B,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 12, "extra", "B,-,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 52, "P3.6", "B,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 52, "P4.9", "B,B,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 52, "extra", "B,v,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 52, "P4.8", "B,-,B,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 52, "extra", "B,-,-,B", "I3", npdt_removal_reference },
		{ "NPC_", "NPDT", 12, "P3.2", "-,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 12, "P4.2", "-,v,-,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 12, "P4.3", "-,-,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 12, "P4.5", "-,v,w,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 52, "P3.2", "-,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 52, "P4.2", "-,v,-,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 52, "P4.3", "-,-,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 52, "P4.5", "-,v,w,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,v,-", "I3", npdt_addition_reference },
		{ "NPC_", "NPDT", 12, "P3.3", "-,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "P3.4", "-,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "P3.5", "-,v,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "P4.4", "-,-,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "P4.6", "-,v,-,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,v,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,w,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,w,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,w,y", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,v,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,-,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 12, "extra", "-,-,v,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "P3.3", "-,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "P3.4", "-,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "P3.5", "-,v,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "P4.4", "-,-,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "P4.6", "-,v,-,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,v,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,w,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,w,w", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,w,y", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,v,-,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,-,v,v", "I4", npdt_changed_reference },
		{ "NPC_", "NPDT", 52, "extra", "-,-,v,w", "I4", npdt_changed_reference },
		{ "CREA", "NPDT", 96, "4.6", "B,v,w,B", "I3", paired_fields_reference },
		{ "ENCH", "ENAM", 24, "P3.6", "B,-,B", "I3", enam_removal_reference },
		{ "ENCH", "ENAM", 24, "P4.9", "B,B,-,B", "I3", enam_removal_reference },
		{ "ENCH", "ENAM", 24, "extra", "B,v,-,B", "I3", enam_removal_reference },
		{ "ENCH", "ENAM", 24, "P4.8", "B,-,B,B", "I3", enam_removal_reference },
		{ "ENCH", "ENAM", 24, "extra", "B,-,-,B", "I3", enam_removal_reference },
		{ "SPEL", "ENAM", 24, "P3.6", "B,-,B", "I3", enam_removal_reference },
		{ "SPEL", "ENAM", 24, "P4.9", "B,B,-,B", "I3", enam_removal_reference },
		{ "SPEL", "ENAM", 24, "extra", "B,v,-,B", "I3", enam_removal_reference },
		{ "SPEL", "ENAM", 24, "P4.8", "B,-,B,B", "I3", enam_removal_reference },
		{ "SPEL", "ENAM", 24, "extra", "B,-,-,B", "I3", enam_removal_reference },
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
return known.row_id == failure.row_id && known.pattern_text == failure.pattern_text;
}
bool is_well_formed(const known_failure_t & known)
{
const bool has_reference = !known.todo_reference.empty();
const bool names_unit = !known.record_type.empty() && !known.sub_type.empty();
const bool names_case = !known.row_id.empty() && !known.pattern_text.empty();
return has_reference && names_unit && names_case && !known.invariant.empty();
}
} // namespace merge_matrix_known_failures
