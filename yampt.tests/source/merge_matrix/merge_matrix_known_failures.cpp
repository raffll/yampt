#include "merge_matrix/merge_matrix_known_failures.hpp"
namespace merge_matrix_known_failures {
namespace {
constexpr std::string_view npdt_changed_reference = "NPDT changed is reported when the result equals the winner";
constexpr std::string_view npco_duplicate_reference = "NPCO entries with the same item id are collapsed to the first count";
constexpr std::string_view cell_water_reference = "CELL water group (INTV/WHGT) not merged as a unit";
} // namespace
const std::vector<known_failure_t> & known_failures()
{
	static const std::vector<known_failure_t> entries = {
		{ "NPC_", "NPDT", 52, "3.2", "B,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12" },
		{ "NPC_", "NPDT", 52, "3.2", "B,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12" },
		{ "NPC_", "NPDT", 52, "3.2", "B,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52" },
		{ "NPC_", "NPDT", 52, "3.2", "B,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52" },
		{ "NPC_", "NPDT", 52, "3.3", "B,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52" },
		{ "NPC_", "NPDT", 52, "3.3", "B,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12" },
		{ "NPC_", "NPDT", 52, "3.4", "B,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12" },
		{ "NPC_", "NPDT", 52, "3.4", "B,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12" },
		{ "NPC_", "NPDT", 52, "3.4", "B,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52" },
		{ "NPC_", "NPDT", 52, "3.4", "B,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52" },
		{ "NPC_", "NPDT", 52, "3.5", "B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52" },
		{ "NPC_", "NPDT", 52, "4.2", "B,B,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.2", "B,B,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.2", "B,B,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.2", "B,B,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.3", "B,B,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.3", "B,B,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.13", "B,B,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.13", "B,B,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.13", "B,B,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.13", "B,B,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.7", "B,B,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.4", "B,v,B,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.4", "B,v,B,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.14", "B,v,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.14", "B,v,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.14", "B,v,B,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.14", "B,v,B,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.8", "B,v,B,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.5", "B,v,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.5", "B,v,v,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.10", "B,v,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.10", "B,v,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.10", "B,v,v,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.10", "B,v,v,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.12", "B,v,v,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.6", "B,v,w,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.6", "B,v,w,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.6", "B,v,w,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.6", "B,v,w,B", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.15", "B,v,w,v", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.11", "B,v,w,w", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,12,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,12,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,12,52,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=52,52,52,12" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,12,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,12,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,12,52,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I4", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "NPC_", "NPDT", 52, "4.9", "B,v,w,y", "I7", npdt_changed_reference, merge_matrix_levels::size_change, "sizes=12,52,52,52" },
		{ "CONT", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "CONT", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
		{ "CONT", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "CONT", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
		{ "CREA", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "CREA", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
		{ "CREA", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "CREA", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
		{ "NPC_", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "NPC_", "NPCO", 36, "3.1", "B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
		{ "NPC_", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key absent" },
		{ "NPC_", "NPCO", 36, "4.1", "B,B,B,B", "I1", npco_duplicate_reference, merge_matrix_levels::keyed_duplicate, "key=key_duplicate twice tested key present" },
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
