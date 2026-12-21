#include "merge_matrix/merge_matrix_catch_report.hpp"
#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include "merge_matrix/merge_matrix_cell_effective.hpp"
#include "merge_matrix/merge_matrix_cell_group_cases.hpp"
#include "merge_matrix/merge_matrix_cell_header_cases.hpp"
#include "merge_matrix/merge_matrix_dialogue_cases.hpp"
#include "merge_matrix/merge_matrix_known_failures.hpp"
#include "merge_matrix/merge_matrix_levels.hpp"
#include "merge_matrix/merge_matrix_region_cases.hpp"
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <iostream>
namespace {
using cell_case_list_t = std::vector<merge_matrix_cell_runner::cell_case_t>;
const std::vector<std::string_view> cell_unit_levels = {
	merge_matrix_levels::field,
	merge_matrix_levels::byte_splice,
	merge_matrix_levels::bit,
	merge_matrix_levels::header_bit,
	merge_matrix_levels::independent_field,
	merge_matrix_levels::independent_bit,
	merge_matrix_levels::independent_header_bit,
	merge_matrix_levels::trailing_null,
};
void run_cell_level(const cell_case_list_t & cases, std::string_view level)
{
	merge_matrix_runner::matrix_outcome_t outcome;
	outcome.level = std::string(level);
	for (const auto & cell_case : cases)
		merge_matrix_cell_runner::run_cell_case(cell_case, outcome);

	merge_matrix_catch_report::report_outcome(outcome, "CELL");
	std::cout << "[matrix] CELL level=" << level << " cases=" << outcome.total_cases << '\n';
	REQUIRE(outcome.total_cases > 0);
}
void run_value_level(const merge_matrix_list_support::case_list_t & cases, const std::string & record_type)
{
	merge_matrix_runner::matrix_outcome_t outcome;
	for (const auto & value_case : cases)
	{
		outcome.level = value_case.level;
		merge_matrix_value_case::run_value_case(value_case, outcome);
	}
	merge_matrix_catch_report::report_outcome(outcome, record_type);
	std::cout << "[matrix] " << record_type << " level=" << outcome.level << " cases=" << outcome.total_cases << '\n';
	REQUIRE(outcome.total_cases > 0);
}
bool composition_has(const std::string & record_type, const std::string & sub_type)
{
	for (const auto & sub_record : record_composition(record_type))
	{
		if (sub_type == sub_record.sub_type)
			return true;
	}
	return false;
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL carry groups and header units come from the tables", "[u][matrix][matrix_cells]")
{
	const auto groups = merge_matrix_cell_effective::carry_groups();
	REQUIRE(groups.size() == 4);
	CHECK(groups.at("water") == std::vector<std::string> { "INTV", "WHGT" });
	CHECK(groups.at("AMBI") == std::vector<std::string> { "AMBI" });
	CHECK(groups.at("RGNN") == std::vector<std::string> { "RGNN" });
	CHECK(groups.at("NAM5") == std::vector<std::string> { "NAM5" });
	for (const auto & unit : merge_matrix_cell_builder::header_units())
		CHECK(composition_has("CELL", unit.sub_type));
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL effective chain carries header groups and references", "[u][matrix][matrix_cells]")
{
	using merge_matrix_cell_builder::cell_version_t;
	using merge_matrix_cell_builder::group_spec_t;
	const auto first = merge_matrix_cell_builder::build_version({ { { "AMBI", std::string(16, 'a') } }, { group_spec_t { 7, 7, 1, 0, false, std::nullopt } } });
	const auto second = merge_matrix_cell_builder::build_version({ { { "AMBI", std::nullopt }, { "RGNN", std::nullopt } }, {} });
	const auto chain = merge_matrix_cell_effective::build_chain({ first.content, second.content }, { first.identities, second.identities });
	REQUIRE(chain.size() == 2);
	CHECK(merge_matrix_cell_effective::header_extractor("AMBI")(chain.back()) == std::string(16, 'a'));
	CHECK(merge_matrix_cell_effective::header_extractor("RGNN")(chain.back()).has_value());
	CHECK(merge_matrix_cell_effective::owner_extractor(7)(chain.back()).has_value());
	REQUIRE(chain.back().identities.size() == 1);
	CHECK(chain.back().identities.front() == 7);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL header sub-records", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_header_cases::sub_record_cases(), merge_matrix_levels::cell_header_sub_record);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL water height group", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_header_cases::water_cases(), merge_matrix_levels::cell_header_water);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL independent header sub-records", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_header_cases::independent_cases(), merge_matrix_levels::cell_header_independent);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL empty region is not absent", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_header_cases::empty_cases(), merge_matrix_levels::cell_header_empty);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL unit levels", "[u][matrix][matrix_cells]")
{
	merge_matrix_catch_report::run_generic_levels("CELL", { false, cell_unit_levels });
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL reference owner", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::owner_cases(), merge_matrix_levels::cell_group_owner);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL reference added after the master", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::added_cases(), merge_matrix_levels::cell_group_added);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL reference deletion", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::deleted_cases(), merge_matrix_levels::cell_group_deleted);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL moved reference markers", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::marker_cases(), merge_matrix_levels::cell_group_marker);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL independent references", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::independent_reference_cases(), merge_matrix_levels::cell_group_independent_refs);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, CELL reference group and header together", "[u][matrix][matrix_cells]")
{
	run_cell_level(merge_matrix_cell_group_cases::group_and_header_cases(), merge_matrix_levels::cell_group_and_header);
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, REGN unit levels", "[u][matrix][matrix_cells]")
{
	merge_matrix_catch_report::run_generic_levels("REGN", { true, merge_matrix_catch_report::all_generic_levels() });
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, REGN weather size changes", "[u][matrix][matrix_cells]")
{
	run_value_level(merge_matrix_region_cases::weather_size_cases("REGN"), "REGN");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, REGN sound occurrences", "[u][matrix][matrix_cells]")
{
	run_value_level(merge_matrix_region_cases::sound_occurrence_cases("REGN"), "REGN");
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, DIAL unit levels", "[u][matrix][matrix_cells]")
{
	merge_matrix_catch_report::run_generic_levels("DIAL", { true, merge_matrix_catch_report::all_generic_levels() });
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, INFO unit levels", "[u][matrix][matrix_cells]")
{
	merge_matrix_catch_report::run_generic_levels("INFO", { true, merge_matrix_catch_report::all_generic_levels() });
}
TEST_CASE("sub_record_merge_t::merge, truth table matrix, INFO conditions come from the winner", "[u][matrix][matrix_cells]")
{
	run_value_level(merge_matrix_dialogue_cases::condition_cases("INFO"), "INFO");
}
