#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_report.hpp"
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
