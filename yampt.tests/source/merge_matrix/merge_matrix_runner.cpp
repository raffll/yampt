#include "merge_matrix/merge_matrix_runner.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_required_sub_records.hpp"
#include "merge_matrix/merge_matrix_truth_rows.hpp"
#include <scanner/sub_record_merge.hpp>
namespace merge_matrix_runner {
using merge_matrix_patterns::pattern_t;
using merge_matrix_unit_list::merge_unit_t;
namespace {
constexpr size_t smallest_version_count = 2;
constexpr size_t largest_version_count = 4;
const char * const matrix_record_id = "matrix_record";
std::vector<pattern_t> all_patterns()
{
	std::vector<pattern_t> patterns;
	for (size_t version_count = smallest_version_count; version_count <= largest_version_count; ++version_count)
	{
		const auto group = merge_matrix_patterns::enumerate_patterns(version_count, true);
		patterns.insert(patterns.end(), group.begin(), group.end());
	}
	return patterns;
}
merge_input_t build_input(const merge_unit_t & unit, const pattern_t & pattern)
{
	merge_input_t input;
	input.rec_type = unit.record_type;
	input.record_id = matrix_record_id;
	for (const auto symbol : pattern)
		input.version_contents.push_back(merge_matrix_record_builder::build_version(unit, symbol));
	return input;
}
struct pattern_request_t
{
	const merge_unit_t & unit;
	const pattern_t & pattern;
	const run_options_t & options;
};
void record_failures(
    const pattern_request_t & request,
    const std::vector<merge_matrix_invariants::invariant_failure_t> & failures,
    matrix_outcome_t & outcome)
{
	for (const auto & failure : failures)
	{
		outcome.failures.push_back({ request.unit,
		                             merge_matrix_truth_rows::row_id_for_pattern(request.pattern),
		                             merge_matrix_patterns::describe_pattern(request.pattern),
		                             failure });
	}
}
void run_pattern(const pattern_request_t & request, matrix_outcome_t & outcome)
{
	const auto & unit = request.unit;
	const auto & pattern = request.pattern;
	const auto input = build_input(unit, pattern);
	const merge_matrix_invariants::case_run_t run { unit,
		                                            pattern,
		                                            input.version_contents.back(),
		                                            sub_record_merge_t::merge(input) };
	++outcome.total_cases;
	record_failures(request, merge_matrix_invariants::check_invariants(run), outcome);
	if (request.options.table_order)
		record_failures(request, merge_matrix_invariants::check_table_order(run), outcome);
}
} // namespace
matrix_outcome_t run_record_type(const std::string & record_type)
{
	return run_record_type(record_type, run_options_t {});
}
matrix_outcome_t run_record_type(const std::string & record_type, const run_options_t & options)
{
	matrix_outcome_t outcome;
	const auto patterns = all_patterns();
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		for (const auto & pattern : patterns)
		{
			if (!merge_matrix_required_sub_records::pattern_allowed(unit, pattern))
				continue;

			run_pattern({ unit, pattern, options }, outcome);
		}
	}
	return outcome;
}
} // namespace merge_matrix_runner
