#include "merge_matrix/merge_matrix_field_units.hpp"
#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "merge_matrix/merge_matrix_phase3_runner.hpp"
#include "merge_matrix/merge_matrix_report.hpp"
#include <catch2/catch_all.hpp>
#include <iostream>
namespace {
void run_level_for_all_types(std::string_view level)
{
	size_t level_total = 0;
	for (const auto & record_type : merge_matrix_phase3_runner::generic_path_record_types())
	{
		const auto outcome = merge_matrix_phase3_runner::run_level(record_type, level);
		const auto report = merge_matrix_report::build_report(outcome, record_type);
		for (const auto & line : report.lines)
			std::cout << line << '\n';

		std::cout << record_type << " level=" << level << " " << merge_matrix_report::format_summary(report) << '\n';
		level_total += outcome.total_cases;
		INFO(record_type);
		CHECK(report.unexpected == 0);
		CHECK(report.stale == 0);
	}
	std::cout << "[matrix] level=" << level << " cases=" << level_total << '\n';
	REQUIRE(level_total > 0);
}
bool has_field_unit(const std::string & record_type, const std::string & sub_type, const std::string & name)
{
	for (const auto & field_unit : merge_matrix_field_units::list_field_units(record_type))
	{
		if (field_unit.unit.sub_type == sub_type && field_unit.name == name)
			return true;
	}
	return false;
}
bool has_bit_unit(const std::string & record_type, const std::string & name)
{
	for (const auto & bit_unit : merge_matrix_field_units::list_bit_units(record_type))
	{
		if (bit_unit.name == name)
			return true;
	}
	return false;
}
bool has_independence_unit(const std::string & record_type, const std::string & sub_type)
{
	for (const auto & unit : merge_matrix_field_units::list_independence_units(record_type))
	{
		if (unit.sub_type == sub_type)
			return true;
	}
	return false;
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, empty and two value pattern counts", "[u][matrix]")
{
	CHECK(merge_matrix_patterns::enumerate_empty_patterns(2).size() == 5);
	CHECK(merge_matrix_patterns::enumerate_empty_patterns(3).size() == 22);
	CHECK(merge_matrix_patterns::enumerate_empty_patterns(4).size() == 99);
	CHECK(merge_matrix_patterns::enumerate_two_value_patterns(2).size() == 2);
	CHECK(merge_matrix_patterns::enumerate_two_value_patterns(3).size() == 4);
	CHECK(merge_matrix_patterns::enumerate_two_value_patterns(4).size() == 8);
	CHECK(merge_matrix_patterns::describe_pattern({ 0, merge_matrix_patterns::empty_symbol, 1 }) == "B,e,v");
	CHECK(merge_matrix_patterns::describe_pattern({ merge_matrix_patterns::empty_symbol, 0, 0 }) == "e,v,v");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, field and bit units come from the schemas", "[u][matrix]")
{
	CHECK(has_field_unit("WEAP", "WPDT", "Speed"));
	CHECK(has_field_unit("NPC_", "NPDT", "Strength"));
	CHECK(has_field_unit("NPC_", "NPDT", "Health"));
	CHECK(has_field_unit("WEAP", "WPDT", "Chop Min+Chop Max"));
	CHECK_FALSE(has_field_unit("WEAP", "WPDT", "Chop Min"));
	CHECK(has_bit_unit("WEAP", "Flags[1]"));
	CHECK_FALSE(has_bit_unit("WEAP", "Flags[2]"));
	CHECK_FALSE(has_field_unit("WEAP", "WPDT", "Flags"));
	CHECK(has_independence_unit("WEAP", "WPDT"));
	CHECK_FALSE(has_independence_unit("NPC_", "NPDT"));
	CHECK_FALSE(has_independence_unit("ALCH", "ENAM"));
	CHECK_FALSE(has_independence_unit("NPC_", "FLAG"));
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, known failure list levels are well formed", "[u][matrix]")
{
	for (const auto & known : merge_matrix_known_failures::known_failures())
	{
		INFO(std::string(known.record_type) + " " + std::string(known.sub_type) + " " + std::string(known.level));
		CHECK_FALSE(known.level.empty());
	}
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, field values", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::field);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, byte splice inside multi byte fields", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::byte_splice);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, flag bits", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::bit);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, header flag bits", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::header_bit);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, independent sub-records", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::independent_sub_record);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, independent fields", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::independent_field);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, independent flag bits", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::independent_bit);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, independent header flag bits", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::independent_header_bit);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, trailing nulls are not a change", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::trailing_null);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, empty value is not absent", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::empty_value);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, empty sub-record with size 0 is not absent", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::empty_sub_record);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, size changes between versions", "[u][matrix]")
{
	run_level_for_all_types(merge_matrix_levels::size_change);
}
