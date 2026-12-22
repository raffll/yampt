#include "sub_record_order/sub_record_order_checker.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <algorithm>
#include <array>
#include <map>
namespace sub_record_order {
namespace {
constexpr std::string_view delete_sub_type = "DELE";
constexpr int first_two_digit_number = 10;

struct sequence_view_t
{
	const record_order_t & order;
	const std::vector<std::string> & sequence;
	std::vector<int> row_positions;
};

struct row_pair_t
{
	size_t previous;
	size_t current;
};

struct classification_rule_t
{
	std::string_view record_type;
	disagreement_kind_t kind;
	std::string_view sub_type;
	mismatch_id_t mismatch;
};

constexpr std::string_view any_sub_type = "";

constexpr std::array classification_rules = {
	classification_rule_t { "APPA", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_01 },
	classification_rule_t { "ARMO", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_02 },
	classification_rule_t { "BOOK", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_03 },
	classification_rule_t { "CLOT", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_04 },
	classification_rule_t { "DOOR", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_05 },
	classification_rule_t { "RACE", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_06 },
	classification_rule_t { "SSCR", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_07 },
	classification_rule_t { "PGRD", disagreement_kind_t::relative_order, any_sub_type, mismatch_id_t::mismatch_08 },
	classification_rule_t { "CREA", disagreement_kind_t::absent_in_composition, "CNDT", mismatch_id_t::mismatch_09 },
	classification_rule_t { "NPC_", disagreement_kind_t::absent_in_composition, "CNDT", mismatch_id_t::mismatch_09 },
	classification_rule_t { "CREA", disagreement_kind_t::shared_slot_split, any_sub_type, mismatch_id_t::mismatch_09 },
	classification_rule_t { "NPC_", disagreement_kind_t::shared_slot_split, any_sub_type, mismatch_id_t::mismatch_09 },
	classification_rule_t { "CREA", disagreement_kind_t::repeat_kind, "DNAM", mismatch_id_t::mismatch_09 },
	classification_rule_t { "NPC_", disagreement_kind_t::repeat_kind, "DNAM", mismatch_id_t::mismatch_09 },
	classification_rule_t { "INFO", disagreement_kind_t::repeat_kind, "INTV", mismatch_id_t::mismatch_10 },
	classification_rule_t { "INFO", disagreement_kind_t::repeat_kind, "FLTV", mismatch_id_t::mismatch_10 },
	classification_rule_t { "CELL@ref", disagreement_kind_t::relative_order, "MVRF", mismatch_id_t::mismatch_11 },
	classification_rule_t { "CELL@ref", disagreement_kind_t::relative_order, "CNDT", mismatch_id_t::mismatch_11 },
	classification_rule_t { "CELL@ref", disagreement_kind_t::relative_order, "XSOL", mismatch_id_t::mismatch_12 },
	classification_rule_t { "CELL@ref", disagreement_kind_t::absent_in_composition, "NAM0", mismatch_id_t::mismatch_13 },
	classification_rule_t { "TES3", disagreement_kind_t::composition_missing, any_sub_type, mismatch_id_t::mismatch_14 },
};

std::vector<int> build_row_positions(const record_order_t & order, const std::vector<std::string> & sequence)
{
	std::vector<int> row_positions;
	for (const auto & sub_type : sequence)
	{
		if (sub_type == delete_sub_type)
		{
			row_positions.push_back(-1);
			continue;
		}

		row_positions.push_back(find_row_position(order, sub_type));
	}
	return row_positions;
}

bool is_restart_allowed(const sequence_view_t & view, const row_pair_t & pair)
{
	const auto & previous_row = view.order.rows[pair.previous];
	const auto & current_row = view.order.rows[pair.current];
	if (current_row.group == bound_group_t::none || current_row.group != previous_row.group)
		return false;

	if (!is_unit_repeating(view.order, pair.current))
		return false;

	return pair.current == 0 || view.order.rows[pair.current - 1].group != current_row.group;
}

void check_rank_order(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	int previous_row = -1;
	for (size_t position = 0; position < view.sequence.size(); ++position)
	{
		const auto current_row = view.row_positions[position];
		if (current_row < 0)
			continue;

		const auto is_backward = previous_row >= 0 && current_row < previous_row;
		const row_pair_t pair { static_cast<size_t>(std::max(previous_row, 0)), static_cast<size_t>(current_row) };
		if (is_backward && !is_restart_allowed(view, pair))
			violations.push_back({ violation_kind_t::out_of_order, position, view.sequence[position] });

		previous_row = current_row;
	}
}

void check_duplicates(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	std::vector<int> counts(view.order.rows.size(), 0);
	for (size_t position = 0; position < view.sequence.size(); ++position)
	{
		const auto current_row = view.row_positions[position];
		if (current_row < 0)
			continue;

		const auto row_position = static_cast<size_t>(current_row);
		++counts[row_position];
		if (counts[row_position] > 1 && !is_unit_repeating(view.order, row_position))
			violations.push_back({ violation_kind_t::duplicate_sub_record, position, view.sequence[position] });
	}
}

void check_one_of(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	std::map<bound_group_t, int> seen_rows;
	for (size_t position = 0; position < view.sequence.size(); ++position)
	{
		const auto current_row = view.row_positions[position];
		if (current_row < 0)
			continue;

		const auto & row = view.order.rows[static_cast<size_t>(current_row)];
		if (!row.one_of)
			continue;

		const auto [it_seen, inserted] = seen_rows.try_emplace(row.group, current_row);
		if (!inserted && it_seen->second != current_row)
			violations.push_back({ violation_kind_t::one_of_conflict, position, view.sequence[position] });
	}
}

bound_group_t group_at(const sequence_view_t & view, size_t position)
{
	const auto row_position = view.row_positions[position];
	if (row_position < 0)
		return bound_group_t::none;

	return view.order.rows[static_cast<size_t>(row_position)].group;
}

void check_group_contiguous(const sequence_view_t & view, bound_group_t group, std::vector<violation_t> & violations)
{
	std::vector<size_t> members;
	for (size_t position = 0; position < view.sequence.size(); ++position)
	{
		if (group_at(view, position) == group)
			members.push_back(position);
	}
	if (members.size() < 2)
		return;

	for (size_t position = members.front(); position < members.back(); ++position)
	{
		if (group_at(view, position) == group)
			continue;

		violations.push_back({ violation_kind_t::split_bound_group, position, view.sequence[position] });
		return;
	}
}

void check_bound_groups(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	std::vector<bound_group_t> checked_groups;
	for (const auto & row : view.order.rows)
	{
		if (row.group == bound_group_t::none)
			continue;

		if (std::find(checked_groups.begin(), checked_groups.end(), row.group) != checked_groups.end())
			continue;

		checked_groups.push_back(row.group);
		check_group_contiguous(view, row.group, violations);
	}
}

int find_condition_lead_row(const record_order_t & order)
{
	for (size_t position = 0; position < order.rows.size(); ++position)
	{
		if (order.rows[position].group == bound_group_t::condition)
			return static_cast<int>(position);
	}
	return -1;
}

bool is_condition_value(const sequence_view_t & view, size_t position)
{
	return group_at(view, position) == bound_group_t::condition && view.row_positions[position] != find_condition_lead_row(view.order);
}

void check_conditions(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	const auto lead_row = find_condition_lead_row(view.order);
	if (lead_row < 0)
		return;

	for (size_t position = 0; position < view.sequence.size(); ++position)
	{
		const auto has_next = position + 1 < view.sequence.size();
		if (view.row_positions[position] == lead_row && !(has_next && is_condition_value(view, position + 1)))
			violations.push_back({ violation_kind_t::condition_without_value, position, view.sequence[position] });

		const auto follows_lead = position > 0 && view.row_positions[position - 1] == lead_row;
		if (is_condition_value(view, position) && !follows_lead)
			violations.push_back({ violation_kind_t::condition_without_value, position, view.sequence[position] });
	}
}

void check_delete_last(const sequence_view_t & view, std::vector<violation_t> & violations)
{
	for (size_t position = 0; position + 1 < view.sequence.size(); ++position)
	{
		if (view.sequence[position] == delete_sub_type)
			violations.push_back({ violation_kind_t::delete_not_last, position, view.sequence[position] });
	}
}

const classification_rule_t * find_classification_rule(const mismatch_key_t & key)
{
	for (const auto & rule : classification_rules)
	{
		if (rule.record_type != key.record_type || rule.kind != key.kind)
			continue;

		if (rule.sub_type == any_sub_type || rule.sub_type == key.sub_type)
			return &rule;
	}
	return nullptr;
}
} // namespace

std::vector<violation_t> check_order(const order_request_t & request)
{
	const auto * ptr_order = find_record_order(request.record_type);
	if (!ptr_order)
		return { { violation_kind_t::unknown_record_type, 0, std::string(request.record_type) } };

	const sequence_view_t view { *ptr_order, request.sequence, build_row_positions(*ptr_order, request.sequence) };
	std::vector<violation_t> violations;
	check_rank_order(view, violations);
	check_duplicates(view, violations);
	check_one_of(view, violations);
	check_bound_groups(view, violations);
	check_conditions(view, violations);
	check_delete_last(view, violations);
	return violations;
}

std::string_view violation_label(violation_kind_t kind)
{
	switch (kind)
	{
	case violation_kind_t::unknown_record_type: return "unknown_record_type";
	case violation_kind_t::out_of_order: return "out_of_order";
	case violation_kind_t::duplicate_sub_record: return "duplicate_sub_record";
	case violation_kind_t::split_bound_group: return "split_bound_group";
	case violation_kind_t::one_of_conflict: return "one_of_conflict";
	case violation_kind_t::condition_without_value: return "condition_without_value";
	case violation_kind_t::delete_not_last: return "delete_not_last";
	}
	return "unknown_record_type";
}

std::string_view disagreement_label(disagreement_kind_t kind)
{
	switch (kind)
	{
	case disagreement_kind_t::composition_missing: return "composition_missing";
	case disagreement_kind_t::absent_in_composition: return "absent_in_composition";
	case disagreement_kind_t::absent_in_table: return "absent_in_table";
	case disagreement_kind_t::relative_order: return "relative_order";
	case disagreement_kind_t::repeat_kind: return "repeat_kind";
	case disagreement_kind_t::shared_slot_split: return "shared_slot_split";
	case disagreement_kind_t::bound_group_unexpressed: return "bound_group_unexpressed";
	}
	return "composition_missing";
}

std::optional<mismatch_id_t> classify_mismatch(const mismatch_key_t & key)
{
	if (key.kind == disagreement_kind_t::bound_group_unexpressed)
		return mismatch_id_t::mismatch_15;

	const auto * ptr_rule = find_classification_rule(key);
	if (!ptr_rule)
		return std::nullopt;

	return ptr_rule->mismatch;
}

std::string mismatch_label(mismatch_id_t mismatch)
{
	const auto number = static_cast<int>(mismatch) + 1;
	return std::string("M") + (number < first_two_digit_number ? "0" : "") + std::to_string(number);
}

} // namespace sub_record_order
