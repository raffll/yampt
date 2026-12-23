#include "sub_record_order/sub_record_order_cases.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "sub_record_order/sub_record_order_checker.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <scanner/sub_record_merge.hpp>
#include <iostream>
#include <optional>
namespace sub_record_order_cases {
namespace {
using namespace sub_record_order;
constexpr int payload_symbol = 1;
constexpr size_t size_field_bytes = 4;
constexpr size_t header_padding_bytes = 8;
constexpr std::string_view alternative_value_sub_type = "FLTV";
constexpr std::string_view excluded_header_type = "TES3";
constexpr std::string_view excluded_reference_type = "CELL@ref";
struct built_record_t
{
	const record_order_t & order;
	sub_record_sequence_t subs;
	std::vector<size_t> row_of_sub;
};
struct omission_request_t
{
	const built_record_t & built;
	std::set<size_t> omitted;
};
std::string make_header(std::string_view record_type)
{
	std::string header(record_type);
	header.append(size_field_bytes, '\0');
	header.append(header_padding_bytes, '\0');
	return header;
}
std::string sub_payload(const std::string & record_type, const std::string & sub_type)
{
	const auto unit = merge_matrix_unit_list::bystander_unit(record_type, sub_type);
	return merge_matrix_record_builder::unit_payload(unit, payload_symbol);
}
std::vector<std::string_view> row_sub_types(const order_row_t & row)
{
	if (row.one_of)
		return { row.sub_types.front() };
	return row.sub_types;
}
bool is_omittable(const order_row_t & row)
{
	return row.occurrence == occurrence_t::optional || row.occurrence == occurrence_t::optional_repeats;
}
bool is_alternative_value(const order_row_t & row)
{
	return row.group == bound_group_t::condition && row.sub_types.front() == alternative_value_sub_type;
}
bool is_included_row(const order_row_t & row, std::set<bound_group_t> & taken_one_of_groups)
{
	if (row.group == bound_group_t::deletion || is_alternative_value(row))
		return false;
	if (!row.one_of || row.group == bound_group_t::none)
		return true;
	return taken_one_of_groups.insert(row.group).second;
}
built_record_t build_subs(const record_order_t & order)
{
	built_record_t built { order, {}, {} };
	const std::string record_type(order.record_type);
	std::set<bound_group_t> taken_one_of_groups;
	for (size_t row_index = 0; row_index < order.rows.size(); ++row_index)
	{
		if (!is_included_row(order.rows[row_index], taken_one_of_groups))
			continue;
		for (const auto sub_type : row_sub_types(order.rows[row_index]))
		{
			built.subs.push_back({ std::string(sub_type), sub_payload(record_type, std::string(sub_type)) });
			built.row_of_sub.push_back(row_index);
		}
	}
	return built;
}
std::string content_without(const omission_request_t & request)
{
	sub_record_sequence_t kept;
	for (size_t position = 0; position < request.built.subs.size(); ++position)
	{
		if (!request.omitted.contains(position))
			kept.push_back(request.built.subs[position]);
	}
	return sub_record_merge_t::reconstruct_record(make_header(request.built.order.record_type), kept);
}
std::optional<copy_case_t> make_case(const omission_request_t & request)
{
	copy_case_t copy_case;
	copy_case.record_type = std::string(request.built.order.record_type);
	copy_case.source_content = content_without({ request.built, {} });
	copy_case.target_content = content_without(request);
	if (!order_failures(copy_case.record_type, copy_case.target_content).empty())
		return std::nullopt;
	for (const auto position : request.omitted)
		copy_case.members.push_back({ request.built.subs[position].type, static_cast<int>(position) });
	copy_case.label = copy_case.members.front().sub_type;
	return copy_case;
}
bool row_is_omittable_at(const built_record_t & built, size_t position)
{
	return is_omittable(built.order.rows[built.row_of_sub[position]]);
}
bound_group_t group_at(const built_record_t & built, size_t position)
{
	return built.order.rows[built.row_of_sub[position]].group;
}
std::map<bound_group_t, std::set<size_t>> group_positions(const built_record_t & built)
{
	std::map<bound_group_t, std::set<size_t>> positions;
	for (size_t position = 0; position < built.subs.size(); ++position)
	{
		if (group_at(built, position) != bound_group_t::none)
			positions[group_at(built, position)].insert(position);
	}
	return positions;
}
bool all_omittable(const built_record_t & built, const std::set<size_t> & positions)
{
	for (const auto position : positions)
	{
		if (!row_is_omittable_at(built, position))
			return false;
	}
	return true;
}
} // namespace
std::vector<const record_order_t *> sweep_orders()
{
	std::vector<const record_order_t *> orders;
	for (const auto & order : all_record_orders())
	{
		if (order.record_type == excluded_header_type || order.record_type == excluded_reference_type)
			continue;
		orders.push_back(&order);
	}
	return orders;
}
std::string build_full_record(const record_order_t & order)
{
	return content_without({ build_subs(order), {} });
}
std::vector<std::string> sub_type_sequence(const std::string & content)
{
	std::vector<std::string> sequence;
	for (const auto & sub : sub_record_merge_t::parse_sub_records(content))
		sequence.push_back(sub.type);
	return sequence;
}
std::vector<copy_case_t> build_single_cases(const record_order_t & order)
{
	const auto built = build_subs(order);
	std::vector<copy_case_t> cases;
	for (size_t position = 0; position < built.subs.size(); ++position)
	{
		if (!row_is_omittable_at(built, position))
			continue;
		if (const auto copy_case = make_case({ built, { position } }))
			cases.push_back(*copy_case);
	}
	return cases;
}
std::vector<copy_case_t> build_group_cases(const record_order_t & order)
{
	const auto built = build_subs(order);
	std::vector<copy_case_t> cases;
	for (const auto & [group, positions] : group_positions(built))
	{
		if (group == bound_group_t::deletion || !all_omittable(built, positions))
			continue;
		if (const auto copy_case = make_case({ built, positions }))
			cases.push_back(*copy_case);
	}
	return cases;
}
std::vector<std::string> order_failures(const std::string & record_type, const std::string & content)
{
	const auto sequence = sub_type_sequence(content);
	std::vector<std::string> failures;
	for (const auto & violation : check_order({ record_type, sequence }))
		failures.push_back(std::string(violation_label(violation.kind)) + " " + violation.sub_type);
	return failures;
}
std::string describe_failure(const copy_case_t & copy_case, const std::string & failure)
{
	return copy_case.record_type + " " + copy_case.label + " " + failure;
}
void print_failure_groups(const failure_groups_t & groups)
{
	for (const auto & [group, lines] : groups)
	{
		std::map<std::string, size_t> counts;
		for (const auto & line : lines)
			++counts[line.substr(0, line.find(' '))];
		std::cout << "group " << group << ": distinct=" << lines.size() << '\n';
		for (const auto & [record_type, count] : counts)
			std::cout << "  " << record_type << "=" << count;
		std::cout << '\n';
		for (const auto & line : lines)
			std::cout << "  " << line << '\n';
	}
}
} // namespace sub_record_order_cases
