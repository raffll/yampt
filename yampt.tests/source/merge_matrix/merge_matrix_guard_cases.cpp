#include "merge_matrix/merge_matrix_guard_cases.hpp"
#include "merge_matrix/merge_matrix_guard_oracle.hpp"
#include "merge_matrix/merge_matrix_guard_scenario.hpp"
#include "merge_matrix/merge_matrix_truth_rows.hpp"
namespace merge_matrix_guard_cases {
using merge_matrix_guard_oracle::guard_layout_t;
using merge_matrix_value_case::value_case_t;
using merge_matrix_value_case::value_check_t;
namespace {
constexpr size_t letter_stride = 2;
constexpr size_t first_guard_index = 1;
const char * const record_name_sub_type = "NAME";
struct guard_run_t
{
	const value_case_t & source;
	guard_layout_t layout;
};
struct guard_failure_input_t
{
	const guard_run_t & run;
	const std::optional<std::string> & expected;
	const std::optional<std::string> & actual;
};
std::string record_id_of(const value_case_t & source)
{
	for (const auto & content : source.contents)
	{
		const auto name = merge_matrix_value_case::sub_record_value(content, record_name_sub_type);
		if (!name)
			continue;

		return name->substr(0, name->find('\0'));
	}
	return {};
}
bool is_single_value_case(const value_case_t & source)
{
	if (source.checks.size() != 1 || source.contents.size() < 2)
		return false;
	const auto & check = source.checks.front();
	return check.solo_contents.empty() && !check.winner_only;
}
std::string describe_value(const guard_run_t & run, const std::optional<std::string> & value)
{
	if (!value)
		return "-";
	const auto & check = run.source.checks.front();
	const auto letters = merge_matrix_patterns::describe_pattern(check.pattern);
	for (size_t version = 0; version < run.source.contents.size(); ++version)
	{
		if (check.extract(run.source.contents[version]) == value)
			return std::string(1, letters[version * letter_stride]);
	}
	return "other";
}
std::string describe_detail(const guard_run_t & run)
{
	const auto & check = run.source.checks.front();
	const auto guard_text = " guard=" + std::to_string(run.layout.guard_index);
	return check.detail + guard_text + (run.layout.guard_defines_record ? "" : " guard_without_record");
}
merge_matrix_runner::matrix_failure_t make_failure(const guard_failure_input_t & input)
{
	const auto & run = input.run;
	const auto & check = run.source.checks.front();
	return { check.unit,
		     merge_matrix_truth_rows::row_id_for_pattern(check.pattern),
		     merge_matrix_patterns::describe_pattern(check.pattern),
		     { merge_matrix_guard_oracle::rule_label(check.pattern, run.layout),
		       describe_value(run, input.expected),
		       describe_value(run, input.actual) },
		     run.source.level,
		     describe_detail(run) };
}
void run_guard_run(const guard_run_t & run, const std::string & level, merge_matrix_runner::matrix_outcome_t & outcome)
{
	const auto & check = run.source.checks.front();
	const merge_matrix_guard_scenario::scenario_t scenario { run.source.record_type,
		                                                     record_id_of(run.source),
		                                                     run.source.contents,
		                                                     run.layout.guard_index,
		                                                     run.layout.guard_defines_record };
	const auto result = merge_matrix_guard_scenario::run_scenario(scenario);
	const auto expected_index = merge_matrix_guard_oracle::expected_version_index(check.pattern, run.layout);
	const auto expected = check.extract(run.source.contents[expected_index]);
	const auto actual = check.extract(result.effective_content);
	++outcome.total_cases;
	if (expected == actual)
		return;
	auto failure = make_failure({ run, expected, actual });
	failure.level = level;
	outcome.failures.push_back(failure);
}
} // namespace
void run_guard_sweep(const guard_sweep_t & sweep, merge_matrix_runner::matrix_outcome_t & outcome)
{
	outcome.level = sweep.level;
	for (const auto & source : sweep.source_cases)
	{
		if (!is_single_value_case(source))
			continue;
		for (size_t guard_index = first_guard_index; guard_index < source.contents.size(); ++guard_index)
		{
			run_guard_run({ source, { guard_index, true } }, sweep.level, outcome);
			run_guard_run({ source, { guard_index, false } }, sweep.level, outcome);
		}
	}
}
} // namespace merge_matrix_guard_cases
