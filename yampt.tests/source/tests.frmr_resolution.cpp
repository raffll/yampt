#include <catch2/catch_all.hpp>
#include <scanner/frmr_resolution.hpp>
#include <string>
#include <vector>

namespace {

using frmr_resolution::frmr_master_state_t;
using frmr_resolution::loaded_master_list_t;

std::vector<loaded_master_list_t> make_load_order()
{
	return {
		{ "Morrowind.esm", {} },
		{ "Tribunal.esm", { "Morrowind.esm" } },
		{ "Patch.esp", { "morrowind.ESM", "Missing.esm", "Tribunal.esm" } },
		{ "Early.esp", { "Late.esp" } },
		{ "Late.esp", {} },
	};
}

constexpr uint32_t master_byte_shift = 24;

uint32_t raw_reference(uint32_t master_byte, uint32_t reference_number)
{
	return (master_byte << master_byte_shift) | reference_number;
}

} // namespace

TEST_CASE("frmr_resolution::master_state, master byte zero is own", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	REQUIRE(frmr_resolution::master_state({ lookup, 2 }, raw_reference(0, 7)) == frmr_master_state_t::own);
}

TEST_CASE("frmr_resolution::master_state, master loaded before matches in any letter case", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	REQUIRE(frmr_resolution::master_state({ lookup, 2 }, raw_reference(1, 7)) == frmr_master_state_t::master);
	REQUIRE(frmr_resolution::master_state({ lookup, 2 }, raw_reference(3, 7)) == frmr_master_state_t::master);
}

TEST_CASE("frmr_resolution::master_state, master missing or loaded later is not loaded before", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	REQUIRE(
	    frmr_resolution::master_state({ lookup, 2 }, raw_reference(2, 7)) ==
	    frmr_master_state_t::master_not_loaded_before);
	REQUIRE(
	    frmr_resolution::master_state({ lookup, 3 }, raw_reference(1, 7)) ==
	    frmr_master_state_t::master_not_loaded_before);
}

TEST_CASE("frmr_resolution::master_state, master byte above the master count is invalid", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	REQUIRE(frmr_resolution::master_state({ lookup, 2 }, raw_reference(4, 7)) == frmr_master_state_t::invalid_master);
}

TEST_CASE("frmr_resolution::resolve_identity, each state picks its owner", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const frmr_resolution::plugin_ref_t patch { lookup, 2 };
	constexpr int owner_shift = 32;
	REQUIRE(frmr_resolution::resolve_identity(patch, raw_reference(0, 7)) == (uint64_t { 2 } << owner_shift | 7));
	REQUIRE(frmr_resolution::resolve_identity(patch, raw_reference(1, 7)) == (uint64_t { 0 } << owner_shift | 7));
	REQUIRE(frmr_resolution::resolve_identity(patch, raw_reference(3, 7)) == (uint64_t { 1 } << owner_shift | 7));
	REQUIRE(frmr_resolution::resolve_identity(patch, raw_reference(2, 7)) == (uint64_t { 2 } << owner_shift | 7));
	REQUIRE(
	    frmr_resolution::resolve_identity(patch, raw_reference(4, 7)) ==
	    (uint64_t { 2 } << owner_shift | raw_reference(4, 7)));
}

TEST_CASE("frmr_resolution::owner_file, names the plugin itself or the declared master", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const frmr_resolution::plugin_ref_t patch { lookup, 2 };
	REQUIRE(frmr_resolution::owner_file(patch, raw_reference(0, 7)) == "Patch.esp");
	REQUIRE(frmr_resolution::owner_file(patch, raw_reference(3, 7)) == "Tribunal.esm");
	REQUIRE(frmr_resolution::owner_file(patch, raw_reference(4, 7)).empty());
}

TEST_CASE("frmr_resolution::broken_ref_reason, empty for resolvable and worded for broken", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const frmr_resolution::plugin_ref_t patch { lookup, 2 };
	REQUIRE(frmr_resolution::broken_ref_reason(patch, raw_reference(1, 7)).empty());
	REQUIRE(
	    frmr_resolution::broken_ref_reason(patch, raw_reference(2, 7)) ==
	    "reference 7 of Patch.esp: the placed reference names a master that is not loaded before it (the load order "
	    "is wrong or a master is missing)");
	REQUIRE(
	    frmr_resolution::broken_ref_reason(patch, raw_reference(4, 9)) ==
	    "reference 9 of Patch.esp: the placed reference has an invalid master number (the load order is wrong or a "
	    "master is missing)");
}

TEST_CASE("frmr_resolution::missing_masters, compares file names in any letter case", "[u]")
{
	const auto missing =
	    frmr_resolution::missing_masters({ "Morrowind.esm", "Absent.esm" }, { "morrowind.ESM", "Other.esp" });
	REQUIRE(missing == std::vector<std::string> { "Absent.esm" });
}

namespace {

std::string make_frmr_sub_record(uint32_t raw_frmr)
{
	std::string sub_record = "FRMR";
	sub_record.append("\x04\x00\x00\x00", 4);
	sub_record.append(reinterpret_cast<const char *>(&raw_frmr), sizeof(raw_frmr));
	return sub_record;
}

std::string make_cell_content(const std::string & sub_records)
{
	std::string content = "CELL";
	const uint32_t body_size = static_cast<uint32_t>(sub_records.size());
	content.append(reinterpret_cast<const char *>(&body_size), sizeof(body_size));
	content.append(8, '\0');
	return content + sub_records;
}

} // namespace

TEST_CASE("frmr_resolution::first_broken_ref_reason, reports the first broken reference only", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const frmr_resolution::plugin_ref_t patch { lookup, 2 };
	const auto resolvable = make_frmr_sub_record(raw_reference(1, 5));
	const auto not_loaded = make_frmr_sub_record(raw_reference(2, 6));
	const auto invalid = make_frmr_sub_record(raw_reference(4, 8));
	REQUIRE(frmr_resolution::first_broken_ref_reason(patch, make_cell_content(resolvable)).empty());
	REQUIRE(
	    frmr_resolution::first_broken_ref_reason(patch, make_cell_content(resolvable + not_loaded + invalid)) ==
	    frmr_resolution::broken_ref_reason(patch, raw_reference(2, 6)));
}

TEST_CASE("frmr_resolution::count_master_problems, counts each unresolved state", "[u]")
{
	const auto load_order = make_load_order();
	const auto lookup = frmr_resolution::make_master_lookup(load_order);
	const frmr_resolution::plugin_ref_t patch { lookup, 2 };
	const auto content = make_frmr_sub_record(raw_reference(1, 5)) + make_frmr_sub_record(raw_reference(2, 6)) +
	                     make_frmr_sub_record(raw_reference(2, 7)) + make_frmr_sub_record(raw_reference(4, 8));
	const auto problems = frmr_resolution::count_master_problems(patch, make_cell_content(content));
	REQUIRE(problems.master_not_loaded_before == 2);
	REQUIRE(problems.invalid_master == 1);
}
