#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <model/nav_tree_model.hpp>
#include <scanner/merge_lock_set.hpp>
#include <scanner/plugin_scan.hpp>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include <QPersistentModelIndex>
#include <QSignalSpy>
namespace {
std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result = type;
	const auto size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	return result + data;
}
std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header = rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + subs;
}
std::string make_ltex_plugin(uint32_t index)
{
	std::string intv(4, '\0');
	std::memcpy(intv.data(), &index, 4);
	return make_record("TES3", make_sub("HEDR", std::string(300, '\0'))) +
	       make_record(
	           "LTEX",
	           make_sub("NAME", std::string("nav_reset_ltex") + '\0') + make_sub("INTV", intv) +
	               make_sub("DATA", std::string("tex.dds") + '\0'));
}
struct nav_fixture_t
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	std::vector<std::filesystem::path> files;
	nav_fixture_t()
	{
		add_plugin("yampt_nav_reset_a.esm", make_ltex_plugin(1));
		add_plugin("yampt_nav_reset_b.esp", make_ltex_plugin(2));
		scan.rebuild_conflicts();
	}
	void add_plugin(const std::string & filename, const std::string & content)
	{
		const auto path = test_temp::dir() / filename;
		std::ofstream file(path, std::ios::binary);
		file.write(content.data(), static_cast<std::streamsize>(content.size()));
		file.close();
		REQUIRE(scan.load_plugin(path.string()));
		files.push_back(path);
	}
	~nav_fixture_t()
	{
		for (const auto & path : files)
			std::filesystem::remove(path);
	}
};
using filter_state_t = nav_tree_model_t::filter_state_t;
std::vector<std::pair<std::string, filter_state_t>> advanced_filters_changes()
{
	std::vector<std::pair<std::string, filter_state_t>> changes;
	filter_state_t state;
	state.filter_conflict_all = true;
	state.conflict_all_set = { conflict_all_t::conflict };
	changes.emplace_back("conflict all", state);
	state = {};
	state.filter_conflict_this = true;
	state.conflict_this_set = { conflict_this_t::conflict_wins };
	changes.emplace_back("conflict this", state);
	state = {};
	state.filter_by_type = true;
	state.type_set = { "LTEX" };
	changes.emplace_back("record type", state);
	state = {};
	state.filter_deleted = true;
	changes.emplace_back("deleted only", state);
	state = {};
	state.filter_locked_only = true;
	changes.emplace_back("locked only", state);
	state = {};
	state.filter_excluded_only = true;
	changes.emplace_back("excluded only", state);
	state = {};
	state.filter_lua_severity = true;
	state.lua_severity_set = { conflict_severity_t::blocking };
	changes.emplace_back("lua severity", state);
	state = {};
	state.filter_lua_interface = true;
	state.lua_interface_set = { "I.AI" };
	changes.emplace_back("lua interface", state);
	state = {};
	state.show_cell_nam0_conflicts = true;
	changes.emplace_back("show CELL NAM0 conflicts", state);
	state = {};
	state.show_ltex_intv_conflicts = true;
	changes.emplace_back("show LTEX INTV conflicts", state);
	return changes;
}
} // namespace
TEST_CASE("nav_tree_model_t::set_filter, every Advanced Filters change resets the model once", "[i][qt]")
{
	for (const auto & [kind, state] : advanced_filters_changes())
	{
		INFO(kind);
		nav_fixture_t fixture;
		nav_tree_model_t model(fixture.scan, fixture.locks);
		model.rebuild();
		REQUIRE(model.rowCount({}) > 0);
		const QPersistentModelIndex file_row(model.index(0, 0, {}));
		REQUIRE(file_row.isValid());
		QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
		QSignalSpy layouts(&model, &QAbstractItemModel::layoutChanged);
		model.set_filter(state);
		CHECK(resets.count() == 1);
		CHECK(layouts.count() == 0);
		CHECK_FALSE(file_row.isValid());
	}
}
TEST_CASE("nav_tree_model_t::clear_filter, resets the model once", "[i][qt]")
{
	nav_fixture_t fixture;
	nav_tree_model_t model(fixture.scan, fixture.locks);
	filter_state_t state;
	state.filter_by_type = true;
	state.type_set = { "LTEX" };
	model.set_filter(state);
	REQUIRE(model.rowCount({}) > 0);
	const QPersistentModelIndex file_row(model.index(0, 0, {}));
	REQUIRE(file_row.isValid());
	QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
	QSignalSpy layouts(&model, &QAbstractItemModel::layoutChanged);
	model.clear_filter();
	CHECK(resets.count() == 1);
	CHECK(layouts.count() == 0);
	CHECK_FALSE(file_row.isValid());
}
