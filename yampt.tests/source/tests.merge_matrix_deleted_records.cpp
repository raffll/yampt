#include "merge_matrix/merge_matrix_catch_report.hpp"
#include "merge_matrix/merge_matrix_deleted_cases.hpp"
#include "merge_matrix/merge_matrix_phase3_runner.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <iostream>
#include <utility/record_behavior.hpp>
namespace {
const std::vector<std::string> extra_record_types = { "ARMO", "DIAL", "FACT", "INFO", "LEVC", "LEVI", "REGN" };
std::vector<std::string> deleted_record_types()
{
	auto record_types = merge_matrix_phase3_runner::generic_path_record_types();
	record_types.insert(record_types.end(), extra_record_types.begin(), extra_record_types.end());
	return record_types;
}
bool composition_has_record_id(const std::string & record_type)
{
	const std::string id_sub_type = record_id_sub_type_for(record_type);
	for (const auto & sub_record : record_composition(record_type))
	{
		if (id_sub_type == sub_record.sub_type)
			return true;
	}
	return false;
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, truth table matrix, deleted records are one presence unit", "[u][matrix][matrix_deleted]")
{
	for (const auto & record_type : deleted_record_types())
	{
		INFO(record_type);
		if (!composition_has_record_id(record_type))
		{
			std::cout << "[matrix] " << record_type << " skipped, its id sub-record is not in the record composition\n";
			continue;
		}

		merge_matrix_runner::matrix_outcome_t outcome;
		for (const auto & value_case : merge_matrix_deleted_cases::deleted_record_cases(record_type))
		{
			outcome.level = value_case.level;
			merge_matrix_value_case::run_value_case(value_case, outcome);
		}
		merge_matrix_catch_report::report_outcome(outcome, record_type);
		std::cout << "[matrix] " << record_type << " level=" << outcome.level << " cases=" << outcome.total_cases << '\n';
		REQUIRE(outcome.total_cases > 0);
	}
}
