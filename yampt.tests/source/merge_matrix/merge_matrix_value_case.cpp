#include "merge_matrix/merge_matrix_value_case.hpp"
#include "merge_matrix/merge_matrix_truth_rows.hpp"
#include <scanner/leveled_list_merge.hpp>
#include <algorithm>
namespace merge_matrix_value_case {
using merge_matrix_invariants::invariant_failure_t;
namespace {
const char * const record_identifier = "matrix_record";
const char * const trailing_null_invariant = "I5";
constexpr size_t minimum_versions_for_sub_record_merge = 3;
constexpr size_t minimum_versions_for_leveled_merge = 2;
constexpr size_t letter_stride = 2;
struct compared_values_t
{
	const std::optional<std::string> & left;
	const std::optional<std::string> & right;
};
struct case_outcome_t
{
	const value_case_t & value_case;
	const merge_result_t & result;
};
const std::string & content_after_merge(const case_outcome_t & outcome)
{
	const auto & contents = outcome.value_case.contents;
	return outcome.result.changed ? outcome.result.content : contents.back();
}
merge_input_t make_input(const value_case_t & value_case)
{
	merge_input_t input;
	input.rec_type = value_case.record_type;
	input.record_id = record_identifier;
	input.version_contents = value_case.contents;
	return input;
}

size_t minimum_versions_for_merge(merge_seam_t seam)
{
	return seam == merge_seam_t::leveled_list_merge ? minimum_versions_for_leveled_merge
	                                                : minimum_versions_for_sub_record_merge;
}

merge_result_t merge_through_seam(const value_case_t & value_case, const merge_input_t & input)
{
	if (value_case.seam == merge_seam_t::leveled_list_merge)
		return leveled_list_merge_t::merge(input);

	return sub_record_merge_t::merge(input);
}

std::string trim_trailing_nulls(const std::string & text)
{
	const auto last_text_char = text.find_last_not_of('\0');
	return last_text_char == std::string::npos ? std::string() : text.substr(0, last_text_char + 1);
}
bool values_equal(const value_check_t & check, const compared_values_t & values)
{
	if (values.left.has_value() != values.right.has_value())
		return false;

	if (!values.left)
		return true;

	if (check.mode == compare_mode_t::exact)
		return *values.left == *values.right;

	return trim_trailing_nulls(*values.left) == trim_trailing_nulls(*values.right);
}
std::string describe_value(const value_check_t & check, const case_outcome_t & outcome, const std::optional<std::string> & value)
{
	if (!value)
		return "-";

	const auto text = merge_matrix_patterns::describe_pattern(check.pattern);
	const auto & contents = outcome.value_case.contents;
	for (size_t position = 0; position < contents.size(); ++position)
	{
		const auto version_value = check.extract(contents[position]);
		if (values_equal(check, { version_value, value }))
			return std::string(1, text[position * letter_stride]);
	}
	return "other";
}
std::string derived_invariant(const value_check_t & check)
{
	if (!check.invariant_label.empty())
		return check.invariant_label;

	const auto & pattern = check.pattern;
	if (check.winner_only || pattern.back() != pattern.front())
		return merge_matrix_invariants::winner_changed;

	const bool any_differs = std::any_of(
	    pattern.begin(), pattern.end(), [&pattern](int symbol) { return symbol != pattern.front(); });
	return any_differs ? merge_matrix_invariants::intermediate_changed : merge_matrix_invariants::nobody_changed;
}
size_t check_expected_index(const value_check_t & check)
{
	return check.winner_only ? check.pattern.size() - 1 : expected_version_index(check.pattern);
}
std::string expected_content(const value_check_t & check, const case_outcome_t & outcome)
{
	if (check.solo_contents.empty())
		return outcome.value_case.contents[check_expected_index(check)];

	auto input = make_input(outcome.value_case);
	input.version_contents = check.solo_contents;
	const auto solo = merge_through_seam(outcome.value_case, input);
	return solo.changed ? solo.content : check.solo_contents.back();
}

std::vector<invariant_failure_t> check_value(const value_check_t & check, const case_outcome_t & outcome)
{
	const auto expected = check.extract(expected_content(check, outcome));
	const auto actual = check.extract(content_after_merge(outcome));
	if (values_equal(check, { expected, actual }))
		return {};

	return { { derived_invariant(check), describe_value(check, outcome, expected), describe_value(check, outcome, actual) } };
}
std::vector<invariant_failure_t> check_logical_change(const value_check_t & check, const case_outcome_t & outcome)
{
	if (check.mode != compare_mode_t::trailing_nulls_ignored)
		return {};

	const auto & contents = outcome.value_case.contents;
	const auto expected = check.extract(contents[check_expected_index(check)]);
	const auto winner = check.extract(contents.back());
	const bool should_change = !values_equal(check, { expected, winner });
	if (outcome.result.changed == should_change)
		return {};

	const auto describe_flag = [](bool flag) { return flag ? "changed" : "unchanged"; };
	return { { trailing_null_invariant, describe_flag(should_change), describe_flag(outcome.result.changed) } };
}
std::vector<invariant_failure_t> check_changed_flag(const case_outcome_t & outcome)
{
	const bool content_differs = outcome.result.content != outcome.value_case.contents.back();
	if (outcome.result.changed == content_differs)
		return {};

	const auto describe_flag = [](bool flag) { return flag ? "changed" : "unchanged"; };
	return { { merge_matrix_invariants::changed_flag, describe_flag(content_differs), describe_flag(outcome.result.changed) } };
}
std::vector<invariant_failure_t> check_two_versions(const case_outcome_t & outcome)
{
	if (!outcome.result.changed && outcome.result.content == outcome.value_case.contents.back())
		return {};

	return { { merge_matrix_invariants::two_versions,
	           "unchanged winner",
	           outcome.result.changed ? "changed" : "content differs" } };
}
std::vector<invariant_failure_t> check_leveled_stability(const case_outcome_t & outcome)
{
	auto input = make_input(outcome.value_case);
	input.version_contents.back() = outcome.result.content;
	const auto again = merge_through_seam(outcome.value_case, input);
	const auto & again_content = again.changed ? again.content : input.version_contents.back();
	if (again_content == outcome.result.content)
		return {};

	return { { stability, "same content", "content differs" } };
}

std::vector<invariant_failure_t> check_stability(const case_outcome_t & outcome)
{
	if (!outcome.result.changed)
		return {};

	if (outcome.value_case.seam == merge_seam_t::leveled_list_merge)
		return check_leveled_stability(outcome);

	auto input = make_input(outcome.value_case);
	input.version_contents.back() = outcome.result.content;
	const auto again = sub_record_merge_t::merge(input);
	if (!again.changed && again.content == outcome.result.content)
		return {};

	return { { stability, "unchanged", again.changed ? "changed" : "content differs" } };
}
struct failure_sink_t
{
	const case_outcome_t & outcome;
	const value_check_t & check;
	merge_matrix_runner::matrix_outcome_t & matrix_outcome;
};
void record_failures(const failure_sink_t & sink, const std::vector<invariant_failure_t> & failures)
{
	const auto & check = sink.check;
	for (const auto & failure : failures)
	{
		sink.matrix_outcome.failures.push_back({ check.unit,
		                                         merge_matrix_truth_rows::row_id_for_pattern(check.pattern),
		                                         merge_matrix_patterns::describe_pattern(check.pattern),
		                                         failure,
		                                         sink.outcome.value_case.level,
		                                         check.detail });
	}
}
std::vector<invariant_failure_t> case_level_failures(const case_outcome_t & outcome)
{
	const auto & value_case = outcome.value_case;
	if (value_case.contents.size() < minimum_versions_for_merge(value_case.seam))
		return check_two_versions(outcome);

	std::vector<invariant_failure_t> failures;
	if (value_case.seam == merge_seam_t::sub_record_merge)
		failures = check_changed_flag(outcome);

	const auto unstable = check_stability(outcome);
	failures.insert(failures.end(), unstable.begin(), unstable.end());
	return failures;
}
} // namespace
std::optional<std::string> sub_record_value(const std::string & content, const std::string & sub_type)
{
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == sub_type)
			return sub_record.data;
	}
	return std::nullopt;
}
size_t expected_version_index(const merge_matrix_patterns::pattern_t & pattern)
{
	for (size_t version = pattern.size() - 1; version > 0; --version)
	{
		if (pattern[version] != pattern.front())
			return version;
	}
	return 0;
}
void run_value_case(const value_case_t & value_case, merge_matrix_runner::matrix_outcome_t & outcome)
{
	const auto result = merge_through_seam(value_case, make_input(value_case));
	const case_outcome_t case_outcome { value_case, result };
	++outcome.total_cases;
	const failure_sink_t case_sink { case_outcome, value_case.checks.front(), outcome };
	record_failures(case_sink, case_level_failures(case_outcome));
	record_failures(case_sink,
	                merge_matrix_invariants::check_condition_block(value_case.record_type, content_after_merge(case_outcome)));
	if (value_case.contents.size() < minimum_versions_for_merge(value_case.seam))
		return;

	for (const auto & check : value_case.checks)
	{
		const failure_sink_t sink { case_outcome, check, outcome };
		record_failures(sink, check_value(check, case_outcome));
		record_failures(sink, check_logical_change(check, case_outcome));
	}
}
} // namespace merge_matrix_value_case
