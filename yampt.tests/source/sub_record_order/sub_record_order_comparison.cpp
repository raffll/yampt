#include "sub_record_order/sub_record_order_comparison.hpp"
#include "sub_record_order/sub_record_order_checker.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <algorithm>
namespace sub_record_order {
namespace {
constexpr std::string_view delete_sub_type = "DELE";
constexpr int not_found = -1;

struct composed_rank_t
{
	std::string sub_type;
	int row_position;
};

using disagreement_list_t = std::vector<disagreement_t>;

disagreement_t make_disagreement(const record_order_t & order, disagreement_kind_t kind, std::string_view sub_type)
{
	const mismatch_key_t key { order.record_type, kind, sub_type };
	return { std::string(order.record_type), kind, std::string(sub_type), classify_mismatch(key) };
}

int find_composition_position(const std::vector<record_sub_record_t> & composition, std::string_view sub_type)
{
	for (size_t position = 0; position < composition.size(); ++position)
	{
		if (composition[position].sub_type == sub_type)
			return static_cast<int>(position);
	}
	return not_found;
}

void add_absent_in_composition(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	for (const auto & row : request.order.rows)
	{
		for (const auto & sub_type : row.sub_types)
		{
			if (sub_type == delete_sub_type)
				continue;

			if (find_composition_position(request.composition, sub_type) == not_found)
				disagreements.push_back(make_disagreement(request.order, disagreement_kind_t::absent_in_composition, sub_type));
		}
	}
}

void add_absent_in_table(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	for (const auto & composed : request.composition)
	{
		if (find_row_position(request.order, composed.sub_type) == not_found)
			disagreements.push_back(make_disagreement(request.order, disagreement_kind_t::absent_in_table, composed.sub_type));
	}
}

std::vector<size_t> find_displaced_positions(const std::vector<int> & row_positions)
{
	const auto count = row_positions.size();
	std::vector<size_t> lengths(count, 1);
	std::vector<int> predecessors(count, not_found);
	for (size_t current = 0; current < count; ++current)
	{
		for (size_t earlier = 0; earlier < current; ++earlier)
		{
			if (row_positions[earlier] > row_positions[current] || lengths[earlier] + 1 <= lengths[current])
				continue;

			lengths[current] = lengths[earlier] + 1;
			predecessors[current] = static_cast<int>(earlier);
		}
	}
	std::vector<bool> kept(count, false);
	const auto it_best = std::max_element(lengths.begin(), lengths.end());
	auto cursor = it_best == lengths.end() ? not_found : static_cast<int>(it_best - lengths.begin());
	for (; cursor != not_found; cursor = predecessors[static_cast<size_t>(cursor)])
		kept[static_cast<size_t>(cursor)] = true;

	std::vector<size_t> displaced;
	for (size_t position = 0; position < count; ++position)
	{
		if (!kept[position])
			displaced.push_back(position);
	}
	return displaced;
}

std::vector<composed_rank_t> collect_composed_ranks(const comparison_request_t & request)
{
	std::vector<composed_rank_t> ranks;
	for (const auto & composed : request.composition)
	{
		const auto row_position = find_row_position(request.order, composed.sub_type);
		if (row_position != not_found)
			ranks.push_back({ composed.sub_type, row_position });
	}
	return ranks;
}

void add_relative_order(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	const auto ranks = collect_composed_ranks(request);
	std::vector<int> row_positions;
	for (const auto & rank : ranks)
		row_positions.push_back(rank.row_position);

	for (const auto position : find_displaced_positions(row_positions))
		disagreements.push_back(make_disagreement(request.order, disagreement_kind_t::relative_order, ranks[position].sub_type));
}

void add_repeat_kind(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	for (const auto & composed : request.composition)
	{
		const auto row_position = find_row_position(request.order, composed.sub_type);
		if (row_position == not_found)
			continue;

		const auto table_repeats = is_unit_repeating(request.order, static_cast<size_t>(row_position));
		const auto composition_repeats = composed.kind == sub_record_kind_t::repeatable;
		if (table_repeats != composition_repeats)
			disagreements.push_back(make_disagreement(request.order, disagreement_kind_t::repeat_kind, composed.sub_type));
	}
}

void add_shared_slot_split(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	for (const auto & row : request.order.rows)
	{
		const auto present = std::count_if(row.sub_types.begin(), row.sub_types.end(), [&](std::string_view sub_type) {
			return find_composition_position(request.composition, sub_type) != not_found;
		});
		if (present > 1)
			disagreements.push_back(
			    make_disagreement(request.order, disagreement_kind_t::shared_slot_split, row.sub_types.front()));
	}
}

void add_bound_groups(const comparison_request_t & request, disagreement_list_t & disagreements)
{
	std::vector<bound_group_t> reported_groups;
	for (const auto & row : request.order.rows)
	{
		if (row.group == bound_group_t::none || row.one_of)
			continue;

		if (std::find(reported_groups.begin(), reported_groups.end(), row.group) != reported_groups.end())
			continue;

		reported_groups.push_back(row.group);
		const auto members = std::count_if(request.order.rows.begin(), request.order.rows.end(), [&](const order_row_t & other_row) {
			return other_row.group == row.group;
		});
		if (members > 1)
			disagreements.push_back(
			    make_disagreement(request.order, disagreement_kind_t::bound_group_unexpressed, row.sub_types.front()));
	}
}
} // namespace

std::vector<disagreement_t> compare_record(const comparison_request_t & request)
{
	disagreement_list_t disagreements;
	if (request.composition.empty())
	{
		disagreements.push_back(make_disagreement(request.order, disagreement_kind_t::composition_missing, ""));
		return disagreements;
	}

	add_absent_in_composition(request, disagreements);
	add_absent_in_table(request, disagreements);
	add_relative_order(request, disagreements);
	add_repeat_kind(request, disagreements);
	add_shared_slot_split(request, disagreements);
	add_bound_groups(request, disagreements);
	return disagreements;
}

std::vector<disagreement_t> compare_all_records()
{
	disagreement_list_t disagreements;
	for (const auto & order : all_record_orders())
	{
		const auto & composition = record_composition(std::string(order.record_type));
		const auto found = compare_record({ order, composition });
		disagreements.insert(disagreements.end(), found.begin(), found.end());
	}
	return disagreements;
}

std::string describe_disagreement(const disagreement_t & disagreement)
{
	const auto label = disagreement.mismatch ? mismatch_label(*disagreement.mismatch) : std::string("unclassified");
	return label + " " + disagreement.record_type + " " + std::string(disagreement_label(disagreement.kind)) + " " + disagreement.sub_type;
}

} // namespace sub_record_order
