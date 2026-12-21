#include "merge_matrix/merge_matrix_required_sub_records.hpp"
#include <algorithm>
#include <iterator>
namespace merge_matrix_required_sub_records {
const std::vector<required_entry_t> & required_entries()
{
	static const std::vector<required_entry_t> entries = {
		{ "ACTI", "NAME", "loadacti.cpp", 43 },
		{ "ALCH", "NAME", "loadalch.cpp", 64 },
		{ "ALCH", "ALDT", "loadalch.cpp", 66 },
		{ "APPA", "NAME", "loadappa.cpp", 59 },
		{ "APPA", "AADT", "loadappa.cpp", 61 },
		{ "ARMO", "NAME", "loadarmo.cpp", 95 },
		{ "ARMO", "AODT", "loadarmo.cpp", 97 },
		{ "BODY", "NAME", "loadbody.cpp", 53 },
		{ "BODY", "BYDT", "loadbody.cpp", 55 },
		{ "BOOK", "NAME", "loadbook.cpp", 111 },
		{ "BOOK", "BKDT", "loadbook.cpp", 113 },
		{ "BSGN", "NAME", "loadbsgn.cpp", 48 },
		{ "CELL", "DATA", "loadcell.cpp", 124 },
		{ "CLAS", "NAME", "loadclas.cpp", 140 },
		{ "CLAS", "CLDT", "loadclas.cpp", 142 },
		{ "CLOT", "NAME", "loadclot.cpp", 67 },
		{ "CLOT", "CTDT", "loadclot.cpp", 69 },
		{ "CONT", "NAME", "loadcont.cpp", 85 },
		{ "CONT", "CNDT", "loadcont.cpp", 87 },
		{ "CONT", "FLAG", "loadcont.cpp", 89 },
		{ "CREA", "NAME", "loadcrea.cpp", 195 },
		{ "CREA", "FLAG", "loadcrea.cpp", 199 },
		{ "CREA", "NPDT", "loadcrea.cpp", 197 },
		{ "DOOR", "NAME", "loaddoor.cpp", 49 },
		{ "ENCH", "NAME", "loadench.cpp", 51 },
		{ "ENCH", "ENDT", "loadench.cpp", 53 },
		{ "FACT", "NAME", "loadfact.cpp", 158 },
		{ "FACT", "FADT", "loadfact.cpp", 160 },
		{ "INGR", "NAME", "loadingr.cpp", 129 },
		{ "INGR", "IRDT", "loadingr.cpp", 131 },
		{ "LAND", "INTV", "loadland.cpp", 89 },
		{ "LEVC", "NAME", "loadlevlist.cpp", 75 },
		{ "LEVI", "NAME", "loadlevlist.cpp", 75 },
		{ "LIGH", "NAME", "loadligh.cpp", 62 },
		{ "LIGH", "LHDT", "loadligh.cpp", 64 },
		{ "LOCK", "NAME", "loadlock.cpp", 59 },
		{ "LOCK", "LKDT", "loadlock.cpp", 61 },
		{ "LTEX", "NAME", "loadltex.cpp", 43 },
		{ "LTEX", "INTV", "loadltex.cpp", 45 },
		{ "MISC", "NAME", "loadmisc.cpp", 59 },
		{ "MISC", "MCDT", "loadmisc.cpp", 61 },
		{ "NPC_", "NAME", "loadnpc.cpp", 233 },
		{ "NPC_", "FLAG", "loadnpc.cpp", 237 },
		{ "NPC_", "NPDT", "loadnpc.cpp", 235 },
		{ "PGRD", "DATA", "loadpgrd.cpp", 141 },
		{ "PROB", "NAME", "loadprob.cpp", 59 },
		{ "PROB", "PBDT", "loadprob.cpp", 61 },
		{ "RACE", "NAME", "loadrace.cpp", 174 },
		{ "RACE", "RADT", "loadrace.cpp", 176 },
		{ "REGN", "NAME", "loadregn.cpp", 124 },
		{ "REPA", "NAME", "loadrepa.cpp", 59 },
		{ "REPA", "RIDT", "loadrepa.cpp", 61 },
		{ "SCPT", "SCHD", "loadscpt.cpp", 159 },
		{ "SKIL", "INDX", "loadskil.cpp", 107 },
		{ "SKIL", "SKDT", "loadskil.cpp", 111 },
		{ "SNDG", "NAME", "loadsndg.cpp", 46 },
		{ "SNDG", "DATA", "loadsndg.cpp", 48 },
		{ "SOUN", "NAME", "loadsoun.cpp", 50 },
		{ "SOUN", "DATA", "loadsoun.cpp", 52 },
		{ "SPEL", "NAME", "loadspel.cpp", 55 },
		{ "SPEL", "SPDT", "loadspel.cpp", 57 },
		{ "SSCR", "NAME", "loadsscr.cpp", 39 },
		{ "SSCR", "DATA", "loadsscr.cpp", 41 },
		{ "STAT", "NAME", "loadstat.cpp", 39 },
		{ "WEAP", "NAME", "loadweap.cpp", 180 },
		{ "WEAP", "WPDT", "loadweap.cpp", 182 },
	};
	return entries;
}
bool is_required(const merge_matrix_unit_list::merge_unit_t & unit)
{
	const auto & entries = required_entries();
	return std::any_of(
		entries.begin(),
		entries.end(),
		[&unit](const required_entry_t & entry) { return entry.record_type == unit.record_type && entry.sub_type == unit.sub_type; });
}
bool pattern_allowed(const merge_matrix_unit_list::merge_unit_t & unit, const merge_matrix_patterns::pattern_t & pattern)
{
	if (!is_required(unit))
		return true;


	return std::find(pattern.begin(), pattern.end(), merge_matrix_patterns::absent_symbol) == pattern.end();
}
std::vector<merge_matrix_patterns::pattern_t> allowed_patterns(
	const merge_matrix_unit_list::merge_unit_t & unit,
	const std::vector<merge_matrix_patterns::pattern_t> & patterns)
{
	std::vector<merge_matrix_patterns::pattern_t> result;
	std::copy_if(
		patterns.begin(),
		patterns.end(),
		std::back_inserter(result),
		[&unit](const merge_matrix_patterns::pattern_t & pattern) { return pattern_allowed(unit, pattern); });
	return result;
}
} // namespace merge_matrix_required_sub_records