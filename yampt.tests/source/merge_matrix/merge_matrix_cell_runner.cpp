#include "merge_matrix/merge_matrix_cell_runner.hpp"
#include "merge_matrix/merge_matrix_truth_rows.hpp"
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <scanner/sub_record_merge.hpp>
#include <algorithm>
#include <cstring>
#include <map>
#include <optional>
namespace merge_matrix_cell_runner {
using merge_matrix_cell_effective::environment_t;
using merge_matrix_invariants::invariant_failure_t;
using merge_matrix_patterns::pattern_t;
using optional_text_t = std::optional<std::string>;
namespace {
const char * const matrix_record_id = "matrix_record";
const char * const trailing_null_invariant = "I5";
const char * const case_level_sub_type = "(record)";
constexpr size_t minimum_versions_for_merge = 3;
constexpr size_t letter_stride = 2;
constexpr size_t reference_payload_size = 4;
struct run_context_t
{
	const cell_case_t & cell_case;
	std::vector<environment_t> chain;
	merge_result_t result;
	environment_t patched;
};
struct check_context_t
{
	const run_context_t & run;
	const cell_check_t & check;
	std::vector<optional_text_t> values;
	pattern_t pattern;
};
struct failure_sink_t
{
	const check_context_t & context;
	merge_matrix_runner::matrix_outcome_t & outcome;
	bool is_case_level = false;
};
std::string trim_trailing_nulls(const std::string & text)
{
	const auto last_text_char = text.find_last_not_of('\0');
	return last_text_char == std::string::npos ? std::string() : text.substr(0, last_text_char + 1);
}
bool values_equal(const cell_check_t & check, const optional_text_t & left, const optional_text_t & right)
{
	if (left.has_value() != right.has_value())
		return false;

	if (!left)
		return true;

	if (check.mode == compare_mode_t::exact)
		return *left == *right;

	return trim_trailing_nulls(*left) == trim_trailing_nulls(*right);
}
std::map<uint32_t, uint64_t> winner_identity_map(const cell_case_t & cell_case)
{
	std::map<uint32_t, uint64_t> by_reference;
	size_t group_index = 0;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(cell_case.contents.back()))
	{
		if (entry.type != "FRMR")
			continue;

		uint32_t raw_reference = 0;
		std::memcpy(&raw_reference, entry.data.data(), reference_payload_size);
		by_reference[raw_reference] = cell_case.identities.back().at(group_index++);
	}
	return by_reference;
}
std::vector<uint64_t> identities_of_winner_groups(const cell_case_t & cell_case, const std::string & content)
{
	const auto by_reference = winner_identity_map(cell_case);
	std::vector<uint64_t> identities;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
	{
		if (entry.type != "FRMR")
			continue;

		uint32_t raw_reference = 0;
		std::memcpy(&raw_reference, entry.data.data(), reference_payload_size);
		identities.push_back(by_reference.at(raw_reference));
	}
	return identities;
}
merge_input_t make_input(const cell_case_t & cell_case)
{
	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = matrix_record_id;
	input.version_contents = cell_case.contents;
	input.ref_identities = cell_case.identities;
	return input;
}
run_context_t make_run(const cell_case_t & cell_case)
{
	run_context_t run { cell_case, merge_matrix_cell_effective::build_chain(cell_case.contents, cell_case.identities), {}, {} };
	run.result = sub_record_merge_t::merge(make_input(cell_case));
	run.patched = run.chain.back();
	if (run.result.changed)
	{
		const environment_t patch { run.result.content, identities_of_winner_groups(cell_case, run.result.content) };
		run.patched = merge_matrix_cell_effective::apply_over(run.chain.back(), patch);
	}
	return run;
}
pattern_t derive_pattern(const cell_check_t & check, const std::vector<optional_text_t> & values)
{
	pattern_t pattern;
	std::vector<optional_text_t> distinct;
	for (const auto & value : values)
	{
		if (!value)
		{
			pattern.push_back(merge_matrix_patterns::absent_symbol);

			continue;
		}

		const auto found = std::find_if(distinct.begin(), distinct.end(), [&check, &value](const optional_text_t & known)
		                                 { return values_equal(check, known, value); });
		pattern.push_back(static_cast<int>(found - distinct.begin()));
		if (found == distinct.end())
			distinct.push_back(value);
	}
	return pattern;
}
std::string derived_invariant(const check_context_t & context)
{
	const auto & check = context.check;
	const auto & pattern = context.pattern;
	if (!check.invariant_label.empty())
		return check.invariant_label;

	if (check.expectation == expectation_t::winner_value || pattern.back() != pattern.front())
		return merge_matrix_invariants::winner_changed;

	const bool any_differs = std::any_of(pattern.begin(), pattern.end(), [&pattern](int symbol) { return symbol != pattern.front(); });
	return any_differs ? merge_matrix_invariants::intermediate_changed : merge_matrix_invariants::nobody_changed;
}
std::string describe_value(const check_context_t & context, const optional_text_t & value)
{
	if (!value)
		return "-";

	const auto text = merge_matrix_patterns::describe_pattern(context.pattern);
	for (size_t position = 0; position < context.values.size(); ++position)
	{
		if (values_equal(context.check, context.values[position], value))
			return std::string(1, text[position * letter_stride]);
	}
	return "other";
}
bool winner_has_water_member(const run_context_t & run)
{
	for (const auto & entry : sub_record_merge_t::partition_cell(run.cell_case.contents.back()).header)
	{
		if (entry.type == "INTV" || entry.type == "WHGT")
			return true;
	}
	return false;
}
bool adds_water_kind(const optional_text_t & candidate, const optional_text_t & winner)
{
	const auto kinds = [](const optional_text_t & value)
	{
		const auto text = value.value_or(std::string());
		return std::make_pair(text.find("INTV:") != std::string::npos, text.find("WHGT:") != std::string::npos);
	};
	const auto candidate_kinds = kinds(candidate);
	const auto winner_kinds = kinds(winner);
	return (candidate_kinds.first && !winner_kinds.first) || (candidate_kinds.second && !winner_kinds.second);
}
optional_text_t expected_value(const check_context_t & context)
{
	if (context.check.expectation == expectation_t::winner_value)
		return context.values.back();

	const auto & candidate = context.values[merge_matrix_value_case::expected_version_index(context.pattern)];
	const bool other_kind_blocked = context.check.expectation == expectation_t::water_group &&
									winner_has_water_member(context.run) && adds_water_kind(candidate, context.values.back());
	return other_kind_blocked ? context.values.back() : candidate;
}
void record_failure(const failure_sink_t & sink, const invariant_failure_t & failure)
{
	const auto & context = sink.context;
	const auto unit = sink.is_case_level
						  ? merge_matrix_unit_list::merge_unit_t { "CELL", case_level_sub_type, merge_matrix_unit_list::payload_kind_t::bytes, 0 }
						  : context.check.unit;
	const auto detail = sink.is_case_level ? "case first check " + context.check.detail : context.check.detail;
	sink.outcome.failures.push_back({ unit,
	                                  merge_matrix_truth_rows::row_id_for_pattern(context.pattern),
	                                  merge_matrix_patterns::describe_pattern(context.pattern),
	                                  failure,
	                                  context.run.cell_case.level,
	                                  detail });
}
const char * describe_flag(bool flag)
{
	return flag ? "changed" : "unchanged";
}
void check_value(const failure_sink_t & sink)
{
	const auto & context = sink.context;
	const auto expected = expected_value(context);
	const auto actual = context.check.extract(context.run.patched);
	if (values_equal(context.check, expected, actual))
		return;

	record_failure(sink, { derived_invariant(context), describe_value(context, expected), describe_value(context, actual) });
}
void check_logical_change(const failure_sink_t & sink)
{
	const auto & context = sink.context;
	if (context.check.mode != compare_mode_t::trailing_nulls_ignored)
		return;

	const bool should_change = !values_equal(context.check, expected_value(context), context.values.back());
	if (sink.context.run.result.changed == should_change)
		return;

	record_failure(sink, { trailing_null_invariant, describe_flag(should_change), describe_flag(context.run.result.changed) });
}
check_context_t make_check_context(const run_context_t & run, const cell_check_t & check)
{
	check_context_t context { run, check, {}, {} };
	for (const auto & environment : run.chain)
		context.values.push_back(check.extract(environment));

	context.pattern = derive_pattern(check, context.values);
	return context;
}
void check_two_versions(const failure_sink_t & sink)
{
	const auto & run = sink.context.run;
	if (!run.result.changed && run.result.content == run.cell_case.contents.back())
		return;

	record_failure(sink, { merge_matrix_invariants::two_versions, "unchanged winner", run.result.changed ? "changed" : "content differs" });
}
void check_changed_flag(const failure_sink_t & sink)
{
	const auto & run = sink.context.run;
	const bool content_differs = run.result.content != run.cell_case.contents.back();
	if (run.result.changed == content_differs)
		return;

	record_failure(sink, { merge_matrix_invariants::changed_flag, describe_flag(content_differs), describe_flag(run.result.changed) });
}
void check_stability(const failure_sink_t & sink)
{
	const auto & run = sink.context.run;
	if (!run.result.changed)
		return;

	auto input = make_input(run.cell_case);
	input.version_contents.back() = run.result.content;
	input.ref_identities.back() = identities_of_winner_groups(run.cell_case, run.result.content);
	const auto again = sub_record_merge_t::merge(input);
	if (!again.changed && again.content == run.result.content)
		return;

	record_failure(sink, { merge_matrix_value_case::stability, "unchanged", again.changed ? "changed" : "content differs" });
}
void run_case_level_checks(const failure_sink_t & sink)
{
	if (sink.context.run.cell_case.contents.size() < minimum_versions_for_merge)
	{
		check_two_versions(sink);

		return;
	}
	check_changed_flag(sink);
	check_stability(sink);
}
} // namespace
void run_cell_case(const cell_case_t & cell_case, merge_matrix_runner::matrix_outcome_t & outcome)
{
	const auto run = make_run(cell_case);
	++outcome.total_cases;
	bool case_level_done = false;
	for (const auto & check : cell_case.checks)
	{
		const auto context = make_check_context(run, check);
		const failure_sink_t sink { context, outcome, false };
		if (!case_level_done)
			run_case_level_checks({ context, outcome, true });

		case_level_done = true;
		if (cell_case.contents.size() < minimum_versions_for_merge)
			continue;

		check_value(sink);
		check_logical_change(sink);
	}
}
} // namespace merge_matrix_cell_runner
