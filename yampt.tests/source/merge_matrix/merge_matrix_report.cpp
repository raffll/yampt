#include "merge_matrix/merge_matrix_report.hpp"
#include "merge_matrix/merge_matrix_known_failures.hpp"
#include <QtGlobal>
namespace merge_matrix_report {
using merge_matrix_known_failures::known_failure_t;
using merge_matrix_runner::matrix_failure_t;
namespace {
const char * const print_all_variable = "YAMPT_MATRIX_ALL";
struct scope_t
{
	const std::string & record_type;
	const std::string & level;
};
std::string format_stale_line(const known_failure_t & known)
{
	return "[matrix] stale known failure, remove this entry: " + std::string(known.record_type) + " " +
	       std::string(known.sub_type) + " size=" + std::to_string(known.payload_size) +
	       " level=" + std::string(known.level) + " detail=" + std::string(known.detail) +
	       " row=" + std::string(known.row_id) + " pattern=" + std::string(known.pattern_text) +
	       " invariant=" + std::string(known.invariant);
}
bool is_known(const matrix_failure_t & failure, std::vector<size_t> & match_counts)
{
	const auto & known_list = merge_matrix_known_failures::known_failures();
	bool found = false;
	for (size_t known_index = 0; known_index < known_list.size(); ++known_index)
	{
		if (!merge_matrix_known_failures::matches_failure(known_list[known_index], failure))
			continue;
		++match_counts[known_index];
		found = true;
	}
	return found;
}
void add_stale_lines(matrix_report_t & report, const std::vector<size_t> & match_counts, const scope_t & scope)
{
	const auto & known_list = merge_matrix_known_failures::known_failures();
	for (size_t known_index = 0; known_index < known_list.size(); ++known_index)
	{
		const auto & known = known_list[known_index];
		if (known.record_type != scope.record_type || known.level != scope.level || match_counts[known_index] != 0)
			continue;
		++report.stale;
		report.lines.push_back(format_stale_line(known_list[known_index]));
	}
}
void trim_to_cap(matrix_report_t & report)
{
	if (qEnvironmentVariableIntValue(print_all_variable) != 0 || report.lines.size() <= line_cap)
		return;
	report.lines.resize(line_cap);
}
} // namespace
std::string format_failure_line(const matrix_failure_t & failure)
{
	const bool is_sub_record_level = failure.level == merge_matrix_levels::sub_record;
	const auto level_text = is_sub_record_level ? std::string() : " level=" + failure.level + " detail=" + failure.detail;
	return "[matrix] " + merge_matrix_unit_list::describe_unit(failure.unit) + level_text + " row=" + failure.row_id +
	       " pattern=" + failure.pattern_text + " invariant=" + failure.failure.invariant +
	       " expected=" + failure.failure.expected + " got=" + failure.failure.actual;
}
std::string format_summary(const matrix_report_t & report)
{
	return "[matrix] total=" + std::to_string(report.total) + " failed=" + std::to_string(report.failed) +
	       " known=" + std::to_string(report.known) + " stale=" + std::to_string(report.stale) +
	       " unexpected=" + std::to_string(report.unexpected);
}
matrix_report_t build_report(const merge_matrix_runner::matrix_outcome_t & outcome, const std::string & record_type)
{
	matrix_report_t report;
	report.total = outcome.total_cases;
	report.failed = outcome.failures.size();
	std::vector<size_t> match_counts(merge_matrix_known_failures::known_failures().size(), 0);
	for (const auto & failure : outcome.failures)
	{
		if (is_known(failure, match_counts))
		{
			++report.known;
			continue;
		}
		++report.unexpected;
		report.lines.push_back(format_failure_line(failure));
	}
	add_stale_lines(report, match_counts, { record_type, outcome.level });
	trim_to_cap(report);
	return report;
}
} // namespace merge_matrix_report
