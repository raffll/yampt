#include "merge_matrix/merge_matrix_invariants.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "sub_record_order/sub_record_order_checker.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <optional>
namespace merge_matrix_invariants {
using merge_matrix_patterns::absent_symbol;
namespace {
constexpr size_t minimum_versions_for_merge = 3;
constexpr size_t letter_stride = 2;
const std::string enam_sub_type = "ENAM";
const std::string armor_part_index_sub_type = "INDX";
const std::string response_sub_type = "NAME";
const std::string result_script_sub_type = "BNAM";
const std::string & content_after_merge(const case_run_t & run)
{
	return run.result.changed ? run.result.content : run.winner_content;
}
std::optional<std::string> unit_value_in(const std::string & content, const std::string & sub_type)
{
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (sub_record.type == sub_type)
			return sub_record.data;
	}
	return std::nullopt;
}
std::optional<std::string> payload_of_symbol(const case_run_t & run, int symbol)
{
	if (symbol == absent_symbol)
		return std::nullopt;
	return merge_matrix_record_builder::unit_payload(run.unit, symbol);
}
std::string describe_value(const case_run_t & run, const std::optional<std::string> & value)
{
	if (!value)
		return "-";
	const auto text = merge_matrix_patterns::describe_pattern(run.pattern);
	for (size_t position = 0; position < run.pattern.size(); ++position)
	{
		if (payload_of_symbol(run, run.pattern[position]) == value)
			return std::string(1, text[position * letter_stride]);
	}
	return "other";
}
const char * value_invariant_id(const merge_matrix_patterns::pattern_t & pattern)
{
	const bool winner_differs = pattern.back() != pattern.front();
	if (winner_differs)
		return winner_changed;
	const bool any_differs = std::any_of(
	    pattern.begin(), pattern.end(), [&pattern](int symbol) { return symbol != pattern.front(); });
	return any_differs ? intermediate_changed : nobody_changed;
}
std::vector<invariant_failure_t> check_two_versions(const case_run_t & run)
{
	if (!run.result.changed && run.result.content == run.winner_content)
		return {};
	return { { two_versions, "unchanged winner", run.result.changed ? "changed" : "content differs" } };
}
bool is_winner_only_unit(const merge_matrix_unit_list::merge_unit_t & unit)
{
	const auto * rule = find_sub_record_rule(find_record_behavior(unit.record_type), unit.sub_type, unit.payload_size);
	if (is_condition_list_sub_type(unit.record_type, unit.sub_type) || is_single_choice_sub_type(unit.record_type, unit.sub_type))
		return false;
	return rule && has_flag(rule->flags, sub_rule_flag_t::skip_merge);
}

std::vector<invariant_failure_t> check_winner_only_value(const case_run_t & run)
{
	const auto expected = payload_of_symbol(run, run.pattern.back());
	const auto actual = unit_value_in(content_after_merge(run), run.unit.sub_type);
	if (expected == actual)
		return {};
	return { { winner_changed, describe_value(run, expected), describe_value(run, actual) } };
}

std::vector<invariant_failure_t> check_unit_value(const case_run_t & run)
{
	if (is_winner_only_unit(run.unit))
		return check_winner_only_value(run);
	const auto expected = payload_of_symbol(run, expected_symbol(run.pattern));
	const auto actual = unit_value_in(content_after_merge(run), run.unit.sub_type);
	if (expected == actual)
		return {};
	return { { value_invariant_id(run.pattern), describe_value(run, expected), describe_value(run, actual) } };
}
std::vector<invariant_failure_t> check_changed_flag(const case_run_t & run)
{
	const bool content_differs = run.result.content != run.winner_content;
	if (run.result.changed == content_differs)
		return {};
	const auto describe_flag = [](bool flag) { return flag ? "changed" : "unchanged"; };
	return { { changed_flag, describe_flag(content_differs), describe_flag(run.result.changed) } };
}
std::vector<std::string> ordered_sub_record_types(const std::string & content, const std::string & record_type)
{
	const bool effects_rewritten_as_group = sub_record_merge_t::is_enam_record_type(record_type);
	const auto * reaction_pair = reaction_pair_for(record_type);
	std::vector<std::string> types;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
	{
		if (effects_rewritten_as_group && sub_record.type == enam_sub_type)
			continue;

		if (is_condition_list_sub_type(record_type, sub_record.type))
			continue;

		const bool is_reaction = reaction_pair && (sub_record.type == reaction_pair->key_sub_type ||
		                                           sub_record.type == reaction_pair->value_sub_type);
		if (is_reaction)
			continue;

		const bool is_armor_part = merge_strategy_for(record_type) == merge_strategy_t::armor_parts &&
		                           (sub_record.type == armor_part_index_sub_type ||
		                            is_armor_part_sub_type(record_type, sub_record.type));
		if (is_armor_part)
			continue;

		types.push_back(sub_record.type);
	}
	return types;
}
std::optional<size_t> composition_slot(const std::string & record_type, const std::string & sub_type)
{
	const auto & composition = record_composition(record_type);
	for (size_t slot = 0; slot < composition.size(); ++slot)
	{
		if (sub_type != composition[slot].sub_type)
			continue;
		if (composition[slot].slot_with != nullptr)
			return composition_slot(record_type, composition[slot].slot_with);
		return slot;
	}
	return std::nullopt;
}
bool sits_at_composition_slot(const std::string & record_type, const std::vector<std::string> & merged_types, size_t index)
{
	const auto slot = composition_slot(record_type, merged_types[index]).value_or(0);
	for (size_t earlier = 0; earlier < index; ++earlier)
	{
		const auto earlier_slot = composition_slot(record_type, merged_types[earlier]);
		if (earlier_slot && *earlier_slot > slot)
			return false;
	}
	return true;
}
struct order_input_t
{
	const std::string & record_type;
	const std::vector<std::string> & winner_types;
	const std::vector<std::string> & merged_types;
};
bool follows_winner_order(const order_input_t & input)
{
	const auto & winner_types = input.winner_types;
	size_t cursor = 0;
	bool appended_started = false;
	for (size_t index = 0; index < input.merged_types.size(); ++index)
	{
		const auto & type = input.merged_types[index];
		const auto found = std::find(winner_types.begin() + static_cast<std::ptrdiff_t>(cursor), winner_types.end(), type);
		if (found == winner_types.end())
		{
			if (!composition_slot(input.record_type, type))
				appended_started = true;
			else if (!sits_at_composition_slot(input.record_type, input.merged_types, index))
				return false;
			continue;
		}
		if (appended_started)
			return false;
		cursor = static_cast<size_t>(found - winner_types.begin()) + 1;
	}
	return true;
}
std::vector<invariant_failure_t> check_output_order(const case_run_t & run)
{
	const auto winner_types = ordered_sub_record_types(run.winner_content, run.unit.record_type);
	const auto merged_types = ordered_sub_record_types(content_after_merge(run), run.unit.record_type);
	if (follows_winner_order({ run.unit.record_type, winner_types, merged_types }))
		return {};
	return { { output_order, "winner order", "reordered" } };
}
void append_failures(std::vector<invariant_failure_t> & target, const std::vector<invariant_failure_t> & source)
{
	target.insert(target.end(), source.begin(), source.end());
}
struct position_span_t
{
	size_t first_position;
	size_t last_position;
};
bool placed_between_anchors(const sub_record_sequence_t & sub_records, const position_span_t & block)
{
	for (size_t position = 0; position < sub_records.size(); ++position)
	{
		const auto & sub_type = sub_records[position].type;
		if (sub_type == response_sub_type && position > block.first_position)
			return false;

		if (sub_type == result_script_sub_type && position < block.last_position)
			return false;
	}
	return true;
}
bool values_follow_conditions(const std::string & record_type, const sub_record_sequence_t & sub_records)
{
	for (size_t position = 0; position < sub_records.size(); ++position)
	{
		if (!is_condition_list_text_sub_type(record_type, sub_records[position].type))
			continue;

		const size_t next_position = position + 1;
		if (next_position == sub_records.size())
			return false;

		const auto & next_type = sub_records[next_position].type;
		if (!is_condition_list_sub_type(record_type, next_type) || is_condition_list_text_sub_type(record_type, next_type))
			return false;
	}
	return true;
}
std::vector<std::string> all_sub_types(const std::string & content)
{
	std::vector<std::string> types;
	for (const auto & sub_record : sub_record_merge_t::parse_sub_records(content))
		types.push_back(sub_record.type);
	return types;
}
bool has_violation(const std::vector<sub_record_order::violation_t> & violations, const sub_record_order::violation_t & wanted)
{
	return std::any_of(violations.begin(),
	                   violations.end(),
	                   [&wanted](const sub_record_order::violation_t & violation)
	                   { return violation.kind == wanted.kind && violation.sub_type == wanted.sub_type; });
}
std::string winner_violation_group(const std::string & record_type, const std::string & sub_type)
{
	using sub_record_order::disagreement_kind_t;
	for (const auto kind : { disagreement_kind_t::relative_order,
	                         disagreement_kind_t::absent_in_composition,
	                         disagreement_kind_t::shared_slot_split,
	                         disagreement_kind_t::repeat_kind,
	                         disagreement_kind_t::composition_missing })
	{
		const auto mismatch = sub_record_order::classify_mismatch({ record_type, kind, sub_type });
		if (mismatch)
			return sub_record_order::mismatch_label(*mismatch);
	}
	return "winner order, no M id";
}
} // namespace
std::vector<invariant_failure_t> check_table_order(const case_run_t & run)
{
	const auto & record_type = run.unit.record_type;
	const auto merged_types = all_sub_types(content_after_merge(run));
	const auto merged_violations = sub_record_order::check_order({ record_type, merged_types });
	if (merged_violations.empty())
		return {};
	const auto winner_types = all_sub_types(run.winner_content);
	const auto winner_violations = sub_record_order::check_order({ record_type, winner_types });
	std::vector<invariant_failure_t> failures;
	for (const auto & violation : merged_violations)
	{
		const auto group = has_violation(winner_violations, violation)
		                       ? winner_violation_group(record_type, violation.sub_type)
		                       : std::string(append_order_group);
		const auto label = std::string(sub_record_order::violation_label(violation.kind)) + " " + violation.sub_type;
		failures.push_back({ table_order, group, label });
	}
	return failures;
}
std::vector<invariant_failure_t> check_condition_block(const std::string & record_type, const std::string & content)
{
	if (!has_condition_list(record_type))
		return {};

	const auto sub_records = sub_record_merge_t::parse_sub_records(content);
	std::vector<size_t> positions;
	for (size_t position = 0; position < sub_records.size(); ++position)
	{
		if (is_condition_list_sub_type(record_type, sub_records[position].type))
			positions.push_back(position);
	}
	if (positions.empty())
		return {};

	if (positions.back() - positions.front() + 1 != positions.size())
		return { { condition_block, "one contiguous block", "split" } };

	if (!placed_between_anchors(sub_records, { positions.front(), positions.back() }))
		return { { condition_block, "after NAME and before BNAM", "misplaced" } };

	if (!values_follow_conditions(record_type, sub_records))
		return { { condition_block, "value after each SCVR", "missing value" } };

	return {};
}
int expected_symbol(const merge_matrix_patterns::pattern_t & pattern)
{
	for (size_t version = pattern.size() - 1; version > 0; --version)
	{
		if (pattern[version] != pattern.front())
			return pattern[version];
	}
	return pattern.front();
}
std::vector<invariant_failure_t> check_invariants(const case_run_t & run)
{
	auto failures = check_condition_block(run.unit.record_type, content_after_merge(run));
	if (run.pattern.size() < minimum_versions_for_merge)
	{
		append_failures(failures, check_two_versions(run));
		return failures;
	}
	append_failures(failures, check_unit_value(run));
	append_failures(failures, check_changed_flag(run));
	append_failures(failures, check_output_order(run));
	return failures;
}
} // namespace merge_matrix_invariants
