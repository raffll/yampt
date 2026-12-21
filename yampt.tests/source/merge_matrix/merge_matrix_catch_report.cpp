#include "merge_matrix/merge_matrix_catch_report.hpp"
#include "merge_matrix/merge_matrix_phase3_runner.hpp"
#include "merge_matrix/merge_matrix_report.hpp"
#include <catch2/catch_all.hpp>
#include <iostream>
namespace merge_matrix_catch_report {
const std::vector<std::string_view> & all_generic_levels()
{
	static const std::vector<std::string_view> levels = {
		merge_matrix_levels::field,
		merge_matrix_levels::byte_splice,
		merge_matrix_levels::bit,
		merge_matrix_levels::header_bit,
		merge_matrix_levels::independent_sub_record,
		merge_matrix_levels::independent_field,
		merge_matrix_levels::independent_bit,
		merge_matrix_levels::independent_header_bit,
		merge_matrix_levels::trailing_null,
		merge_matrix_levels::empty_value,
		merge_matrix_levels::empty_sub_record,
	};
	return levels;
}
void report_outcome(const merge_matrix_runner::matrix_outcome_t & outcome, const std::string & record_type)
{
	const auto report = merge_matrix_report::build_report(outcome, record_type);
	for (const auto & line : report.lines)
		std::cout << line << '\n';

	std::cout << record_type << " level=" << outcome.level << " " << merge_matrix_report::format_summary(report) << '\n';
	INFO(record_type + " " + outcome.level);
	CHECK(report.unexpected == 0);
	CHECK(report.stale == 0);
}
void run_generic_levels(const std::string & record_type, const generic_levels_t & request)
{
	size_t record_total = 0;
	if (request.include_sub_record_level)
	{
		const auto sub_record_outcome = merge_matrix_runner::run_record_type(record_type);
		report_outcome(sub_record_outcome, record_type);
		record_total += sub_record_outcome.total_cases;
	}
	for (const auto level : request.levels)
	{
		const auto outcome = merge_matrix_phase3_runner::run_level(record_type, level);
		report_outcome(outcome, record_type);
		record_total += outcome.total_cases;
	}
	std::cout << "[matrix] " << record_type << " unit levels cases=" << record_total << '\n';
	REQUIRE(record_total > 0);
}
} // namespace merge_matrix_catch_report
