#include "sub_record_order/sub_record_order_cases.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <algorithm>
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_schema.hpp>
#include <iostream>
#include <optional>
#include <scanner/merge_patch_ops.hpp>
#include <scanner/plugin_scan.hpp>
namespace {
using namespace sub_record_order_cases;
constexpr const char * group_sub_record = "copy sub-record";
constexpr const char * group_bound_group = "copy group";
constexpr const char * group_field = "copy field";
constexpr const char * ordinary_active_file = "yampt_order_copy_active.esp";
constexpr const char * merged_patch_file = "Merged Patch.esp";
constexpr size_t first_member = 0;
constexpr int first_field = 0;
std::vector<std::string> patch_failures(const copy_case_t & copy_case, const patch_result_t & result)
{
	if (!result.success)
		return { "patch_failed " + copy_case.label };
	auto failures = order_failures(copy_case.record_type, result.content);
	const auto sequence = sub_type_sequence(result.content);
	for (const auto & member : copy_case.members)
	{
		if (std::find(sequence.begin(), sequence.end(), member.sub_type) == sequence.end())
			failures.push_back("copied_sub_record_missing " + member.sub_type);
	}
	return failures;
}
patch_result_t run_sub_record_copy(const copy_case_t & copy_case)
{
	const auto & member = copy_case.members[first_member];
	return merge_patch_ops_t::patch_sub_record(
	    copy_case.target_content, copy_case.source_content, member.sub_type, member.binary_idx);
}
patch_result_t run_group_copy(const copy_case_t & copy_case)
{
	std::vector<std::pair<std::string, int>> indices;
	for (const auto & member : copy_case.members)
		indices.emplace_back(member.sub_type, member.binary_idx);
	return merge_patch_ops_t::patch_group(copy_case.target_content, copy_case.source_content, indices);
}
std::optional<patch_result_t> run_field_copy(const copy_case_t & copy_case)
{
	const auto & member = copy_case.members[first_member];
	const auto source_subs = sub_record_merge_t::parse_sub_records(copy_case.source_content);
	const auto sub_size = source_subs[member.binary_idx].data.size();
	const auto * schema = find_schema(copy_case.record_type, member.sub_type, sub_size);
	if (!schema || schema->field_count == 0)
		return std::nullopt;
	return merge_patch_ops_t::patch_field(
	    copy_case.target_content, copy_case.source_content, copy_case.record_type, member.sub_type, sub_size,
	    member.binary_idx, first_field);
}
struct failure_sink_t
{
	failure_groups_t & groups;
	const char * group;
};
struct case_outcome_t
{
	const copy_case_t & copy_case;
	const patch_result_t & result;
};
void collect_failures(const failure_sink_t & sink, const case_outcome_t & outcome)
{
	for (const auto & failure : patch_failures(outcome.copy_case, outcome.result))
		sink.groups[sink.group].insert(describe_failure(outcome.copy_case, failure));
}
void sweep_single_cases(const sub_record_order::record_order_t & order, failure_groups_t & groups)
{
	for (const auto & copy_case : build_single_cases(order))
	{
		collect_failures({ groups, group_sub_record }, { copy_case, run_sub_record_copy(copy_case) });
		if (const auto field_result = run_field_copy(copy_case))
			collect_failures({ groups, group_field }, { copy_case, *field_result });
	}
}
void sweep_group_cases(const sub_record_order::record_order_t & order, failure_groups_t & groups)
{
	for (const auto & copy_case : build_group_cases(order))
		collect_failures({ groups, group_bound_group }, { copy_case, run_group_copy(copy_case) });
}
std::vector<std::string> whole_record_failures(const sub_record_order::record_order_t & order, const char * active_file)
{
	const std::string record_type(order.record_type);
	const auto content = build_full_record(order);
	plugin_scan_t scan;
	scan.set_active_plugin(active_file);
	scan.copy_record_to_active_raw(record_type, "yampt_order_record", content);
	const auto * copied = scan.find_active_content(record_type, "yampt_order_record");
	if (!copied)
		return { "not_copied" };
	return order_failures(record_type, *copied);
}
const sub_record_order::record_order_t & order_of(const char * record_type)
{
	const auto * order = sub_record_order::find_record_order(record_type);
	REQUIRE(order != nullptr);
	return *order;
}
const copy_case_t & case_for(const std::vector<copy_case_t> & cases, const std::string & sub_type)
{
	const auto found = std::find_if(cases.begin(), cases.end(), [&](const copy_case_t & copy_case) {
		return copy_case.label == sub_type;
	});
	REQUIRE(found != cases.end());
	return *found;
}
} // namespace
TEST_CASE("merge_patch_ops_t::patch_sub_record, copying the last table row keeps table order", "[u]")
{
	const auto cases = build_single_cases(order_of("ACTI"));
	const auto & copy_case = case_for(cases, "SCRI");
	CHECK(patch_failures(copy_case, run_sub_record_copy(copy_case)).empty());
}
TEST_CASE("merge_patch_ops_t::patch_field, copying the last table row keeps table order", "[u]")
{
	const auto cases = build_single_cases(order_of("ACTI"));
	const auto & copy_case = case_for(cases, "SCRI");
	const auto result = run_field_copy(copy_case);
	if (result)
		CHECK(patch_failures(copy_case, *result).empty());
}
TEST_CASE("merge_patch_ops_t::patch_group, copying a trailing bound group keeps table order", "[u]")
{
	const auto cases = build_group_cases(order_of("ALCH"));
	REQUIRE(cases.size() == 1);
	CHECK(patch_failures(cases[0], run_group_copy(cases[0])).empty());
}
TEST_CASE("merge_patch_ops_t::patch_sub_record, an omitted sub-record is absent from the target", "[u]")
{
	for (const auto * order : sweep_orders())
	{
		for (const auto & copy_case : build_single_cases(*order))
		{
			const auto target = sub_type_sequence(copy_case.target_content);
			const auto source = sub_type_sequence(copy_case.source_content);
			INFO(copy_case.record_type << " " << copy_case.label);
			CHECK(target.size() + copy_case.members.size() == source.size());
			CHECK(order_failures(copy_case.record_type, copy_case.source_content).empty());
		}
	}
}
TEST_CASE("plugin_scan_t::copy_record_to_active_raw, whole record keeps table order in an ordinary active plugin", "[u]")
{
	for (const auto * order : sweep_orders())
	{
		INFO(order->record_type);
		CHECK(whole_record_failures(*order, ordinary_active_file).empty());
	}
}
TEST_CASE("plugin_scan_t::copy_record_to_active_raw, whole record keeps table order in the merged patch", "[u]")
{
	for (const auto * order : sweep_orders())
	{
		INFO(order->record_type);
		CHECK(whole_record_failures(*order, merged_patch_file).empty());
	}
}
TEST_CASE("merge_patch_ops_t::patch_sub_record, order coverage copy failures grouped by path", "[u][.order_coverage]")
{
	failure_groups_t groups;
	size_t total_cases = 0;
	for (const auto * order : sweep_orders())
	{
		total_cases += build_single_cases(*order).size() + build_group_cases(*order).size();
		sweep_single_cases(*order, groups);
		sweep_group_cases(*order, groups);
	}
	print_failure_groups(groups);
	std::cout << "copy: cases=" << total_cases << ", groups=" << groups.size() << '\n';
}
