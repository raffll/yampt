#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_report.hpp"
#include "merge_matrix/merge_matrix_required_sub_records.hpp"
#include "merge_matrix/merge_matrix_runner.hpp"
#include "merge_matrix/merge_matrix_truth_rows.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <iostream>
#include <set>
namespace {
using merge_matrix_patterns::enumerate_patterns;
using merge_matrix_unit_list::list_units;
void run_matrix_for_record_type(const std::string & record_type)
{
	const auto outcome = merge_matrix_runner::run_record_type(record_type);
	const auto report = merge_matrix_report::build_report(outcome, record_type);
	for (const auto & line : report.lines)
		std::cout << line << '\n';
	std::cout << record_type << " " << merge_matrix_report::format_summary(report) << '\n';
	REQUIRE(outcome.total_cases > 0);
	CHECK(report.unexpected == 0);
	CHECK(report.stale == 0);
}
bool has_unit(const std::string & record_type, const std::string & sub_type, size_t payload_size)
{
	for (const auto & unit : list_units(record_type))
	{
		if (unit.sub_type == sub_type && unit.payload_size == payload_size)
			return true;
	}
	return false;
}
bool has_sub_type(const std::string & record_type, const std::string & sub_type)
{
	for (const auto & unit : list_units(record_type))
	{
		if (unit.sub_type == sub_type)
			return true;
	}
	return false;
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, pattern counts", "[u][matrix]")
{
	CHECK(enumerate_patterns(2, false).size() == 2);
	CHECK(enumerate_patterns(3, false).size() == 5);
	CHECK(enumerate_patterns(4, false).size() == 15);
	CHECK(enumerate_patterns(2, true).size() == 5);
	CHECK(enumerate_patterns(3, true).size() == 15);
	CHECK(enumerate_patterns(4, true).size() == 52);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, every value pattern has a truth table row", "[u][matrix]")
{
	std::set<std::string> row_ids;
	for (size_t version_count = 2; version_count <= 4; ++version_count)
	{
		for (const auto & pattern : enumerate_patterns(version_count, false))
		{
			const auto row_id = merge_matrix_truth_rows::row_id_for_pattern(pattern);
			INFO(merge_matrix_patterns::describe_pattern(pattern));
			CHECK(row_id != merge_matrix_truth_rows::extra_row_id);
			row_ids.insert(row_id);
		}
	}
	CHECK(row_ids.size() == 22);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, absence patterns map to the P rows", "[u][matrix]")
{
	CHECK(merge_matrix_truth_rows::row_id_for_pattern({ 0, -1, 0 }) == "P3.6");
	CHECK(merge_matrix_truth_rows::row_id_for_pattern({ 0, 1, -1, -1 }) == "P4.11");
	CHECK(merge_matrix_truth_rows::row_id_for_pattern({ -1, 0, 1, 0 }) == merge_matrix_truth_rows::extra_row_id);
	CHECK(merge_matrix_patterns::describe_pattern({ -1, 0, 1, -1 }) == "-,v,w,-");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, unit lists come from the tables", "[u][matrix]")
{
	CHECK(has_unit("WEAP", "WPDT", 32));
	CHECK(has_unit("WEAP", "ENAM", 0));
	CHECK(has_unit("ALCH", "ENAM", 24));
	CHECK(has_unit("MISC", "MCDT", 12));
	CHECK(has_unit("NPC_", "NPDT", 12));
	CHECK(has_unit("NPC_", "NPDT", 52));
	CHECK(has_unit("DOOR", "SNAM", 0));
	CHECK_FALSE(has_sub_type("NPC_", "NPCO"));
	CHECK_FALSE(has_sub_type("NPC_", "NPCS"));
	CHECK_FALSE(has_sub_type("DOOR", "NAME"));
}
namespace {
merge_matrix_unit_list::merge_unit_t unit_of(const std::string & record_type, const std::string & sub_type)
{
	return { record_type, sub_type, merge_matrix_unit_list::payload_kind_t::bytes, 0 };
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, required table names the OpenMW loader lines", "[u][matrix]")
{
	std::set<std::string> keys;
	for (const auto & entry : merge_matrix_required_sub_records::required_entries())
	{
		INFO(std::string(entry.record_type) + " " + std::string(entry.sub_type));
		CHECK(entry.openmw_file.starts_with("load"));
		CHECK(entry.openmw_line > 0);
		CHECK(keys.insert(std::string(entry.record_type) + "/" + std::string(entry.sub_type)).second);
	}
	CHECK(keys.contains("NPC_/NPDT"));
	CHECK(keys.contains("CREA/NPDT"));
	CHECK(keys.contains("NPC_/NAME"));
	CHECK(keys.contains("CELL/DATA"));
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, required sub-record is never absent in a pattern", "[u][matrix]")
{
	const auto npdt = unit_of("NPC_", "NPDT");
	const auto optional_unit = unit_of("DOOR", "SNAM");
	CHECK(merge_matrix_required_sub_records::is_required(npdt));
	CHECK_FALSE(merge_matrix_required_sub_records::is_required(optional_unit));
	CHECK_FALSE(merge_matrix_required_sub_records::pattern_allowed(npdt, { 0, -1, 0 }));
	CHECK(merge_matrix_required_sub_records::pattern_allowed(npdt, { 0, 1, 0 }));
	CHECK(merge_matrix_required_sub_records::pattern_allowed(optional_unit, { 0, -1, 0 }));
	CHECK(merge_matrix_required_sub_records::allowed_patterns(npdt, enumerate_patterns(3, true)).size() == 5);
	CHECK(merge_matrix_required_sub_records::allowed_patterns(optional_unit, enumerate_patterns(3, true)).size() == 15);
	CHECK(merge_matrix_required_sub_records::allowed_patterns(npdt, enumerate_patterns(4, true)).size() == 15);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, known failure list is well formed", "[u][matrix]")
{
	for (const auto & known : merge_matrix_known_failures::known_failures())
	{
		INFO(std::string(known.record_type) + " " + std::string(known.sub_type));
		CHECK(merge_matrix_known_failures::is_well_formed(known));
	}
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ENAM is the last sub-record of effect list types", "[u][matrix]")
{
for (const std::string record_type : { "ALCH", "ENCH", "SPEL" })
{
INFO(record_type);
CHECK(is_enam_effect_list(record_type));
const auto & composition = record_composition(record_type);
REQUIRE_FALSE(composition.empty());
CHECK(std::string(composition.back().sub_type) == "ENAM");
}
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, DOOR", "[u][matrix]")
{
	run_matrix_for_record_type("DOOR");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, MISC", "[u][matrix]")
{
	run_matrix_for_record_type("MISC");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, WEAP", "[u][matrix]")
{
	run_matrix_for_record_type("WEAP");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, ALCH", "[u][matrix]")
{
	run_matrix_for_record_type("ALCH");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, NPC_", "[u][matrix]")
{
	run_matrix_for_record_type("NPC_");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, ACTI", "[u][matrix]")
{
	run_matrix_for_record_type("ACTI");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, APPA", "[u][matrix]")
{
	run_matrix_for_record_type("APPA");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, BODY", "[u][matrix]")
{
	run_matrix_for_record_type("BODY");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, BOOK", "[u][matrix]")
{
	run_matrix_for_record_type("BOOK");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, BSGN", "[u][matrix]")
{
	run_matrix_for_record_type("BSGN");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, CLAS", "[u][matrix]")
{
	run_matrix_for_record_type("CLAS");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, CONT", "[u][matrix]")
{
	run_matrix_for_record_type("CONT");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, CREA", "[u][matrix]")
{
	run_matrix_for_record_type("CREA");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, ENCH", "[u][matrix]")
{
	run_matrix_for_record_type("ENCH");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, GLOB", "[u][matrix]")
{
	run_matrix_for_record_type("GLOB");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, GMST", "[u][matrix]")
{
	run_matrix_for_record_type("GMST");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, INGR", "[u][matrix]")
{
	run_matrix_for_record_type("INGR");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, LIGH", "[u][matrix]")
{
	run_matrix_for_record_type("LIGH");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, LOCK", "[u][matrix]")
{
	run_matrix_for_record_type("LOCK");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, LTEX", "[u][matrix]")
{
	run_matrix_for_record_type("LTEX");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, MGEF", "[u][matrix]")
{
	run_matrix_for_record_type("MGEF");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, PROB", "[u][matrix]")
{
	run_matrix_for_record_type("PROB");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, RACE", "[u][matrix]")
{
	run_matrix_for_record_type("RACE");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, REPA", "[u][matrix]")
{
	run_matrix_for_record_type("REPA");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, SKIL", "[u][matrix]")
{
	run_matrix_for_record_type("SKIL");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, SNDG", "[u][matrix]")
{
	run_matrix_for_record_type("SNDG");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, SOUN", "[u][matrix]")
{
	run_matrix_for_record_type("SOUN");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, SPEL", "[u][matrix]")
{
	run_matrix_for_record_type("SPEL");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, SSCR", "[u][matrix]")
{
	run_matrix_for_record_type("SSCR");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, STAT", "[u][matrix]")
{
	run_matrix_for_record_type("STAT");
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, merge excluded record types", "[u][matrix]")
{
	for (const std::string record_type : { "LAND", "PGRD", "SCPT" })
	{
		INFO(record_type);
		CHECK(is_merge_excluded(record_type));
		CHECK_FALSE(record_composition(record_type).empty());
	}
}

TEST_CASE("sub_record_merge_t::merge, truth table matrix, GMST LTEX and GLOB units come from the tables", "[u][matrix]")
{
	CHECK(has_unit("LTEX", "INTV", 4));
	CHECK(has_unit("GLOB", "FNAM", 1));
	CHECK(has_unit("GLOB", "FLTV", 4));
	CHECK(has_unit("GMST", "STRV", 0));
	CHECK(has_unit("GMST", "INTV", 4));
	CHECK(has_unit("GMST", "FLTV", 4));
}