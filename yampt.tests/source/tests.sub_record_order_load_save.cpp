#include "sub_record_order/sub_record_order_cases.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <filesystem>
#include <iostream>
#include <optional>
#include <patcher/patch_builder.hpp>
#include <scanner/plugin_scan.hpp>
namespace {
using namespace sub_record_order_cases;
constexpr const char * group_load = "load";
constexpr const char * group_save = "load-save";
constexpr const char * record_identifier = "yampt_order_record";
constexpr const char * header_record_type = "TES3";
struct stage_request_t
{
	std::string record_type;
	std::string path;
};
std::string plugin_file(const std::string & record_type, const char * role)
{
	return "yampt_order_" + record_type + "_" + role + ".esp";
}
std::string plugin_path(const std::string & filename)
{
	return (test_temp::dir() / filename).string();
}
bool write_source_plugin(const stage_request_t & request, const std::string & content)
{
	patch_builder_t builder;
	builder.add_record_raw(request.record_type, record_identifier, content);
	return builder.save(request.path, "yEditor", "order coverage", {});
}
std::optional<size_t> find_record_index(const plugin_scan_t & scan, const std::string & record_type)
{
	for (const auto & indexed : scan.index(0).entries())
	{
		if (indexed.rec_type == record_type)
			return indexed.record_index;
	}
	return std::nullopt;
}
std::vector<std::string> loaded_failures(const stage_request_t & request, const std::string & expected_content)
{
	plugin_scan_t scan;
	if (!scan.load_plugin(request.path))
		return { "plugin_not_loaded" };
	const auto record_index = find_record_index(scan, request.record_type);
	if (!record_index)
		return { "record_missing" };
	const auto content = scan.read_record_content(0, *record_index);
	auto failures = order_failures(request.record_type, content);
	if (sub_type_sequence(content) != sub_type_sequence(expected_content))
		failures.push_back("sequence_changed");
	return failures;
}
bool save_copied_patch(const stage_request_t & source, const std::string & patch_path)
{
	plugin_scan_t scan;
	if (!scan.load_plugin(source.path))
		return false;
	const auto record_index = find_record_index(scan, source.record_type);
	if (!record_index)
		return false;
	scan.set_active_plugin(plugin_file(source.record_type, "patch"));
	scan.rebuild_conflicts();
	scan.copy_record_to_active(0, *record_index);
	patch_builder_t builder;
	for (size_t index = 0; index < scan.active_record_count(); ++index)
	{
		if (scan.active_record_type(index) == header_record_type)
			continue;
		builder.add_record_raw(
		    scan.active_record_type(index), scan.active_record_id(index), scan.active_record_content(index));
	}
	return builder.save(patch_path, "yEditor", "order coverage", {});
}
std::vector<std::string> save_failures(const stage_request_t & source, const std::string & expected_content)
{
	const stage_request_t patch { source.record_type, plugin_path(plugin_file(source.record_type, "patch")) };
	if (!save_copied_patch(source, patch.path))
		return { "patch_not_saved" };
	return loaded_failures(patch, expected_content);
}
void sweep_record_type(const sub_record_order::record_order_t & order, failure_groups_t & groups)
{
	const std::string record_type(order.record_type);
	const auto content = build_full_record(order);
	const stage_request_t source { record_type, plugin_path(plugin_file(record_type, "source")) };
	const copy_case_t label_case { record_type, "record", content, content, {} };
	if (!write_source_plugin(source, content))
	{
		groups[group_load].insert(describe_failure(label_case, "plugin_not_written"));
		return;
	}
	for (const auto & failure : loaded_failures(source, content))
		groups[group_load].insert(describe_failure(label_case, failure));
	for (const auto & failure : save_failures(source, content))
		groups[group_save].insert(describe_failure(label_case, failure));
	std::filesystem::remove(source.path);
	std::filesystem::remove(plugin_path(plugin_file(record_type, "patch")));
}
failure_groups_t sweep_types(const std::vector<std::string> & record_types)
{
	failure_groups_t groups;
	for (const auto & record_type : record_types)
	{
		const auto * order = sub_record_order::find_record_order(record_type);
		REQUIRE(order != nullptr);
		sweep_record_type(*order, groups);
	}
	return groups;
}
} // namespace
TEST_CASE("plugin_scan_t::load_plugin, a saved plugin keeps the sub-record order of a simple record", "[i]")
{
	const auto groups = sweep_types({ "ACTI", "ALCH" });
	for (const auto & [group, lines] : groups)
	{
		INFO(group);
		CHECK(lines.empty());
	}
}
TEST_CASE("plugin_scan_t::copy_record_to_active, a copied record saved and reloaded keeps the order", "[i]")
{
	const auto groups = sweep_types({ "DOOR", "NPC_" });
	for (const auto & [group, lines] : groups)
	{
		INFO(group);
		CHECK(lines.empty());
	}
}
TEST_CASE("plugin_scan_t::load_plugin, order coverage load-save failures grouped by stage", "[i][.order_coverage]")
{
	std::vector<std::string> record_types;
	for (const auto * order : sweep_orders())
		record_types.emplace_back(order->record_type);
	const auto groups = sweep_types(record_types);
	print_failure_groups(groups);
	std::cout << "load-save: types=" << record_types.size() << ", groups=" << groups.size() << '\n';
}
