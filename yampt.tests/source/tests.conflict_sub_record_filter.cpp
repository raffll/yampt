#include "../../yampt.editor/source/model/conflict_sub_record_filter.hpp"
#include "../../yampt.editor/source/model/view_tree_model.hpp"
#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/plugin_scan.hpp>
#include <scanner/record_conflict.hpp>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	const auto size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header;
	header += rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + subs;
}

std::string make_string_field(const std::string & text)
{
	return text + std::string(1, '\0');
}

std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

std::string make_plugin_body(const std::string & record)
{
	return make_record("TES3", make_sub("HEDR", std::string(300, '\0'))) + record;
}

std::string make_ltex(uint32_t index, const std::string & texture)
{
	return make_plugin_body(make_record(
	    "LTEX",
	    make_sub("NAME", make_string_field("filter_test_ltex")) + make_sub("INTV", make_uint32(index)) +
	        make_sub("DATA", make_string_field(texture))));
}

std::string make_cell(uint32_t object_count, uint32_t grid_x)
{
	std::string data = make_uint32(1) + make_uint32(grid_x) + make_uint32(0);
	return make_plugin_body(make_record(
	    "CELL",
	    make_sub("NAME", make_string_field("Filter Test Cell")) + make_sub("DATA", data) +
	        make_sub("NAM0", make_uint32(object_count))));
}

struct scan_fixture_t
{
	plugin_scan_t scan;
	std::vector<std::string> temp_files;

	void add_plugin(const std::string & filename, const std::string & content)
	{
		const auto path = (test_temp::dir() / filename).string();
		std::ofstream file(path, std::ios::binary);
		file.write(content.data(), static_cast<std::streamsize>(content.size()));
		file.close();
		REQUIRE(scan.load_plugin(path));
		temp_files.push_back(path);
	}

	const conflict_entry_t * find_first(const std::string & rec_type) const
	{
		for (const auto & entry : scan.entries())
		{
			if (entry.rec_type == rec_type)
				return &entry;
		}

		return nullptr;
	}

	~scan_fixture_t()
	{
		for (const auto & path : temp_files)
			std::filesystem::remove(path);
	}
};

const sub_record_key_set_t ltex_intv_ignored = { { "LTEX", "INTV" } };
const sub_record_key_set_t cell_nam0_ignored = { { "CELL", "NAM0" } };

const view_tree_model_t::view_node_t * find_row_by_type(const view_tree_model_t & model, const std::string & type)
{
	for (const auto & row : model.rows())
	{
		if (row.type == type)
			return &row;
	}

	return nullptr;
}

} // namespace

TEST_CASE("record_conflict::find_conflict_policy, CELL NAM0 has no special policy beyond the cell wildcard", "[u]")
{
	const auto policy = record_conflict::find_conflict_policy("CELL", "NAM0");
	REQUIRE(policy.skip_non_existent == true);
}

TEST_CASE("record_conflict::find_conflict_policy, LTEX INTV has the default policy", "[u]")
{
	const auto policy = record_conflict::find_conflict_policy("LTEX", "INTV");
	REQUIRE(policy.skip_non_existent == false);
}

TEST_CASE("record_conflict::find_conflict_policy, CELL NAM0 and DATA share one policy", "[u]")
{
	const auto nam0_policy = record_conflict::find_conflict_policy("CELL", "NAM0");
	const auto data_policy = record_conflict::find_conflict_policy("CELL", "DATA");
	REQUIRE(nam0_policy.skip_non_existent == data_policy.skip_non_existent);
}

TEST_CASE("record_conflict::changed_record_types, collects record types of differing keys", "[u]")
{
	const sub_record_key_set_t before = { { "CELL", "NAM0" }, { "LTEX", "INTV" } };
	const sub_record_key_set_t after = { { "LTEX", "INTV" } };

	const auto changed = record_conflict::changed_record_types(before, after);

	REQUIRE(changed == std::set<std::string> { "CELL" });
}

TEST_CASE("record_conflict::changed_record_types, equal sets change nothing", "[u]")
{
	REQUIRE(record_conflict::changed_record_types(ltex_intv_ignored, ltex_intv_ignored).empty());
}

TEST_CASE("conflict_sub_record_filter::scope_for, both checkboxes off ignores both sub-records", "[u]")
{
	const auto scope = conflict_sub_record_filter::scope_for({});

	REQUIRE(scope.ignored == sub_record_key_set_t { { "CELL", "NAM0" }, { "LTEX", "INTV" } });
}

TEST_CASE("conflict_sub_record_filter::scope_for, CELL:NAM0 checkbox alone shows only CELL NAM0", "[u]")
{
	nav_tree_filter_t::filter_state_t state;
	state.show_cell_nam0_conflicts = true;

	const auto scope = conflict_sub_record_filter::scope_for(state);

	REQUIRE(scope.ignored == ltex_intv_ignored);
}

TEST_CASE("conflict_sub_record_filter::scope_for, LTEX:INTV checkbox alone shows only LTEX INTV", "[u]")
{
	nav_tree_filter_t::filter_state_t state;
	state.show_ltex_intv_conflicts = true;

	const auto scope = conflict_sub_record_filter::scope_for(state);

	REQUIRE(scope.ignored == cell_nam0_ignored);
}

TEST_CASE("conflict_sub_record_filter::scope_for, both checkboxes on ignores nothing", "[u]")
{
	nav_tree_filter_t::filter_state_t state;
	state.show_cell_nam0_conflicts = true;
	state.show_ltex_intv_conflicts = true;

	const auto scope = conflict_sub_record_filter::scope_for(state);

	REQUIRE(scope.ignored.empty());
	REQUIRE(scope.omitted_rows.empty());
}

TEST_CASE("conflict_sub_record_filter::scope_for, only the CELL NAM0 row is omitted while hidden", "[u]")
{
	const auto scope = conflict_sub_record_filter::scope_for({});

	REQUIRE(scope.omitted_rows == cell_nam0_ignored);
}

TEST_CASE("conflict_sub_record_filter::scope_for, unrelated filter fields do not change the scope", "[u]")
{
	nav_tree_filter_t::filter_state_t state;
	state.filter_deleted = true;
	state.filter_conflict_all = true;

	REQUIRE(conflict_sub_record_filter::scope_for(state) == conflict_sub_record_filter::scope_for({}));
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, LTEX INTV difference is a conflict when nothing is ignored", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_ltex_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_ltex_b.esp", make_ltex(2, "tex.dds"));

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all > conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status > conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, CELL NAM0 difference is a conflict when nothing is ignored", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_cell_a.esm", make_cell(3, 0));
	fixture.add_plugin("yampt_filter_cell_b.esp", make_cell(9, 0));

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("CELL");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all > conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status > conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, ignored LTEX INTV leaves an INTV-only difference as no conflict", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_ltex_ign_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_ltex_ign_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.set_ignored_conflict_sub_records(ltex_intv_ignored);

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all <= conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status == conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, ignored CELL NAM0 leaves a NAM0-only difference as no conflict", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_cell_ign_a.esm", make_cell(3, 0));
	fixture.add_plugin("yampt_filter_cell_ign_b.esp", make_cell(9, 0));
	fixture.scan.set_ignored_conflict_sub_records(cell_nam0_ignored);

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("CELL");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all <= conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status == conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, ignoring one sub-record does not hide the other", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_split_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_split_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.set_ignored_conflict_sub_records(cell_nam0_ignored);

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all > conflict_all_t::no_conflict);
}

TEST_CASE("plugin_scan_t::rebuild_conflicts, other sub-records keep their own status next to an ignored one", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_mixed_a.esm", make_ltex(1, "first.dds"));
	fixture.add_plugin("yampt_filter_mixed_b.esp", make_ltex(2, "second.dds"));
	fixture.scan.set_ignored_conflict_sub_records(ltex_intv_ignored);

	fixture.scan.rebuild_conflicts();

	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	CHECK(entry->conflict_all > conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status > conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::set_ignored_conflict_sub_records, toggling recomputes loaded entries", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_toggle_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_toggle_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.set_ignored_conflict_sub_records(ltex_intv_ignored);
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	REQUIRE(entry->conflict_all <= conflict_all_t::no_conflict);

	fixture.scan.set_ignored_conflict_sub_records({});
	CHECK(entry->conflict_all > conflict_all_t::no_conflict);

	fixture.scan.set_ignored_conflict_sub_records(ltex_intv_ignored);
	CHECK(entry->conflict_all <= conflict_all_t::no_conflict);
	CHECK(entry->versions[1].status == conflict_this_t::identical_to_master);
}

TEST_CASE("plugin_scan_t::set_ignored_conflict_sub_records, other record types are not touched", "[i]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_scope_a.esm", make_cell(3, 0));
	fixture.add_plugin("yampt_filter_scope_b.esp", make_cell(9, 0));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("CELL");
	REQUIRE(entry != nullptr);
	REQUIRE(entry->conflict_all > conflict_all_t::no_conflict);

	fixture.scan.set_ignored_conflict_sub_records(ltex_intv_ignored);

	CHECK(entry->conflict_all > conflict_all_t::no_conflict);
}

TEST_CASE("view_tree_model_t::set_record, hidden LTEX INTV row shows no conflict color", "[u]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_view_ltex_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_view_ltex_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	view_tree_model_t model;

	model.set_record(fixture.scan, *entry);

	const auto * row = find_row_by_type(model, "INTV");
	REQUIRE(row != nullptr);
	CHECK(row->row_conflict_all < conflict_all_t::no_conflict);
}

TEST_CASE("view_tree_model_t::set_conflict_display_scope, shown LTEX INTV row gets a conflict color", "[u]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_view_shown_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_view_shown_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	view_tree_model_t model;
	model.set_record(fixture.scan, *entry);

	nav_tree_filter_t::filter_state_t state;
	state.show_ltex_intv_conflicts = true;
	model.set_conflict_display_scope(conflict_sub_record_filter::scope_for(state));

	const auto * row = find_row_by_type(model, "INTV");
	REQUIRE(row != nullptr);
	CHECK(row->row_conflict_all > conflict_all_t::no_conflict);
}

TEST_CASE("view_tree_model_t::set_conflict_display_scope, CELL NAM0 checkbox does not color LTEX INTV", "[u]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_view_split_a.esm", make_ltex(1, "tex.dds"));
	fixture.add_plugin("yampt_filter_view_split_b.esp", make_ltex(2, "tex.dds"));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("LTEX");
	REQUIRE(entry != nullptr);
	view_tree_model_t model;

	nav_tree_filter_t::filter_state_t state;
	state.show_cell_nam0_conflicts = true;
	model.set_conflict_display_scope(conflict_sub_record_filter::scope_for(state));
	model.set_record(fixture.scan, *entry);

	const auto * row = find_row_by_type(model, "INTV");
	REQUIRE(row != nullptr);
	CHECK(row->row_conflict_all < conflict_all_t::no_conflict);
}

TEST_CASE("view_tree_model_t::set_record, CELL NAM0 row is omitted while hidden", "[u]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_view_cell_a.esm", make_cell(3, 0));
	fixture.add_plugin("yampt_filter_view_cell_b.esp", make_cell(9, 0));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("CELL");
	REQUIRE(entry != nullptr);
	view_tree_model_t model;

	model.set_record(fixture.scan, *entry);

	CHECK(find_row_by_type(model, "NAM0") == nullptr);
}

TEST_CASE("view_tree_model_t::set_conflict_display_scope, shown CELL NAM0 row gets a conflict color", "[u]")
{
	scan_fixture_t fixture;
	fixture.add_plugin("yampt_filter_view_cellshown_a.esm", make_cell(3, 0));
	fixture.add_plugin("yampt_filter_view_cellshown_b.esp", make_cell(9, 0));
	fixture.scan.rebuild_conflicts();
	const auto * entry = fixture.find_first("CELL");
	REQUIRE(entry != nullptr);
	view_tree_model_t model;
	model.set_record(fixture.scan, *entry);

	nav_tree_filter_t::filter_state_t state;
	state.show_cell_nam0_conflicts = true;
	model.set_conflict_display_scope(conflict_sub_record_filter::scope_for(state));

	const auto * row = find_row_by_type(model, "NAM0");
	REQUIRE(row != nullptr);
	CHECK(row->row_conflict_all > conflict_all_t::no_conflict);
}
