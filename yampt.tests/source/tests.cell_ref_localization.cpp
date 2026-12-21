#include <catch2/catch_all.hpp>
#include <scanner/cell_ref_localization.hpp>
#include <scanner/frmr_resolution.hpp>
#include <scanner/merge_patch_store.hpp>
#include <cstring>
#include <string>
#include <vector>

namespace {

using frmr_resolution::loaded_master_list_t;

constexpr uint32_t master_byte_shift = 24;
constexpr size_t record_header_size = 16;

uint32_t raw_reference(uint32_t master_byte, uint32_t reference_number)
{
	return (master_byte << master_byte_shift) | reference_number;
}

std::string make_sub_record(const std::string & sub_type, const std::string & payload)
{
	std::string sub_record = sub_type;
	const uint32_t payload_size = static_cast<uint32_t>(payload.size());
	sub_record.append(reinterpret_cast<const char *>(&payload_size), sizeof(payload_size));
	return sub_record + payload;
}

std::string make_frmr(uint32_t raw_frmr)
{
	return make_sub_record("FRMR", std::string(reinterpret_cast<const char *>(&raw_frmr), sizeof(raw_frmr)));
}

std::string make_cell(const std::string & sub_records)
{
	std::string content = "CELL";
	const uint32_t body_size = static_cast<uint32_t>(sub_records.size());
	content.append(reinterpret_cast<const char *>(&body_size), sizeof(body_size));
	content.append(8, '\0');
	return content + sub_records;
}

uint32_t read_uint32(const std::string & content, size_t offset)
{
	uint32_t value = 0;
	std::memcpy(&value, content.data() + offset, sizeof(value));
	return value;
}

std::vector<loaded_master_list_t> make_load_order()
{
	return {
		{ "Morrowind.esm", {} },
		{ "Tribunal.esm", { "Morrowind.esm" } },
		{ "Source.esp", { "Morrowind.esm", "Tribunal.esm" } },
		{ "Active.esp", {} },
		{ "Broken.esp", { "Missing.esm" } },
	};
}

cell_ref_localization::owner_filter_fn_t no_exclusion()
{
	return {};
}

} // namespace

TEST_CASE("cell_ref_localization::localize_refs, appends a missing owner and rewrites the master byte", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const auto content = make_cell(make_frmr(raw_reference(2, 5)) + make_frmr(raw_reference(0, 6)));
	std::vector<std::string> active_masters;
	const auto excluded = no_exclusion();

	const auto result = cell_ref_localization::localize_refs({ { lookup, 2 }, content, active_masters, excluded });

	REQUIRE(active_masters == std::vector<std::string> { "Source.esp", "Tribunal.esm" });
	REQUIRE(result.size() == content.size());
	REQUIRE(read_uint32(result, record_header_size + 8) == raw_reference(2, 5));
	REQUIRE(read_uint32(result, record_header_size + 12 + 8) == raw_reference(1, 6));
}

TEST_CASE("cell_ref_localization::localize_refs, reuses a master already in the active list", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const auto content = make_cell(make_frmr(raw_reference(2, 5)));
	std::vector<std::string> active_masters { "Morrowind.esm", "tribunal.ESM" };
	const auto excluded = no_exclusion();

	const auto result = cell_ref_localization::localize_refs({ { lookup, 2 }, content, active_masters, excluded });

	REQUIRE(active_masters.size() == 2);
	REQUIRE(read_uint32(result, record_header_size + 8) == raw_reference(2, 5));
}

TEST_CASE("cell_ref_localization::localize_refs, excluded owner span is removed and body size rewritten", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const auto name_sub_record = make_sub_record("NAME", std::string("abc\0", 4));
	const auto content = make_cell(make_frmr(raw_reference(2, 5)) + name_sub_record + make_frmr(raw_reference(0, 6)));
	std::vector<std::string> active_masters;
	const cell_ref_localization::owner_filter_fn_t excluded = [](const std::string & owner_file)
	{ return owner_file == "Tribunal.esm"; };

	const auto result = cell_ref_localization::localize_refs({ { lookup, 2 }, content, active_masters, excluded });

	REQUIRE(active_masters == std::vector<std::string> { "Source.esp" });
	REQUIRE(result.size() == record_header_size + 12);
	REQUIRE(read_uint32(result, 4) == 12);
	REQUIRE(read_uint32(result, record_header_size + 8) == raw_reference(1, 6));
}

TEST_CASE("cell_ref_localization::localize_refs, broken reference is left untouched", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const auto content = make_cell(make_frmr(raw_reference(1, 5)));
	std::vector<std::string> active_masters;
	const auto excluded = no_exclusion();

	const auto result = cell_ref_localization::localize_refs({ { lookup, 4 }, content, active_masters, excluded });

	REQUIRE(result == content);
	REQUIRE(active_masters.empty());
}

TEST_CASE("cell_ref_localization::active_ref_owner_files, lists each foreign owner once", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	merge_patch_store_t store;
	store.update_or_add(
	    "CELL",
	    "Seyda Neen",
	    make_cell(make_frmr(raw_reference(2, 5)) + make_frmr(raw_reference(0, 6)) + make_frmr(raw_reference(2, 7))));
	const auto owners = cell_ref_localization::active_ref_owner_files(store, { lookup, 2 });
	REQUIRE(owners == std::vector<std::string> { "Tribunal.esm" });
}

TEST_CASE("cell_ref_localization::rebase_active_masters, maps references to the new master positions", "[u]")
{
	merge_patch_store_t store;
	store.update_or_add(
	    "CELL", "Seyda Neen", make_cell(make_frmr(raw_reference(1, 5)) + make_frmr(raw_reference(2, 6))));
	std::vector<std::string> active_masters { "Morrowind.esm", "Tribunal.esm" };
	const std::vector<std::string> new_masters { "tribunal.esm", "Bloodmoon.esm", "Morrowind.ESM" };

	cell_ref_localization::rebase_active_masters({ store, active_masters, new_masters });

	REQUIRE(active_masters == new_masters);
	const auto & content = store.record_content(0);
	REQUIRE(read_uint32(content, record_header_size + 8) == raw_reference(3, 5));
	REQUIRE(read_uint32(content, record_header_size + 12 + 8) == raw_reference(1, 6));
}

TEST_CASE("cell_ref_localization::rebase_active_masters, owner missing from the new list stays unchanged", "[u]")
{
	merge_patch_store_t store;
	const auto original = make_cell(make_frmr(raw_reference(1, 5)));
	store.update_or_add("CELL", "Seyda Neen", original);
	std::vector<std::string> active_masters { "Morrowind.esm" };
	const std::vector<std::string> new_masters { "Tribunal.esm" };

	cell_ref_localization::rebase_active_masters({ store, active_masters, new_masters });

	REQUIRE(store.record_content(0) == original);
	REQUIRE(active_masters == new_masters);
}
