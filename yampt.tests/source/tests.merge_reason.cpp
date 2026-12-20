#include <catch2/catch_all.hpp>
#include <scanner/merge_reason.hpp>
#include <scanner/sub_record_merge.hpp>

namespace
{
std::string make_content(const sub_record_sequence_t & sequence)
{
	const std::string record_header("MISC\0\0\0\0\0\0\0\0\0\0\0\0", 16);
	return sub_record_merge_t::reconstruct_record(record_header, sequence);
}

merge_reason_input_t make_input(
    const std::vector<sub_record_sequence_t> & versions,
    const sub_record_sequence_t & merged)
{
	merge_reason_input_t input;
	for (size_t index = 0; index < versions.size(); ++index)
	{
		input.version_contents.push_back(make_content(versions[index]));
		input.plugin_names.push_back("Plugin" + std::to_string(index) + ".esp");
	}

	input.merged_content = make_content(merged);
	return input;
}
} // namespace

TEST_CASE("merge_reason::describe, merged record equal to the winner is the same as winner", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "FNAM", "old" } };
	const sub_record_sequence_t winner = { { "NAME", "item" }, { "FNAM", "new" } };

	const auto input = make_input({ first, first, winner }, winner);

	REQUIRE(merge_reason::describe(input) == "same as winner");
}

TEST_CASE("merge_reason::describe, a sub-record taken from an intermediate plugin names that plugin", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "FNAM", "old" }, { "MODL", "a.nif" } };
	const sub_record_sequence_t inter = { { "NAME", "item" }, { "FNAM", "old" }, { "MODL", "b.nif" } };
	const sub_record_sequence_t winner = { { "NAME", "item" }, { "FNAM", "new" }, { "MODL", "a.nif" } };
	const sub_record_sequence_t merged = { { "NAME", "item" }, { "FNAM", "new" }, { "MODL", "b.nif" } };

	const auto input = make_input({ first, inter, winner }, merged);

	REQUIRE(merge_reason::describe(input) == "MODL: Plugin1.esp");
}

TEST_CASE("merge_reason::describe, sub-records of one plugin join with a slash in record order", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "INDX", "1" }, { "BNAM", "x" } };
	const sub_record_sequence_t inter = { { "NAME", "item" }, { "INDX", "2" }, { "BNAM", "y" } };
	const sub_record_sequence_t winner = { { "NAME", "item" }, { "INDX", "1" }, { "BNAM", "x" } };

	const auto input = make_input({ first, inter, winner }, inter);

	REQUIRE(merge_reason::describe(input) == "INDX/BNAM: Plugin1.esp");
}

TEST_CASE("merge_reason::describe, entries of different plugins are separated by a semicolon in load order", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "AODT", "0" }, { "INDX", "0" } };
	const sub_record_sequence_t early = { { "NAME", "item" }, { "AODT", "0" }, { "INDX", "7" } };
	const sub_record_sequence_t late = { { "NAME", "item" }, { "AODT", "9" }, { "INDX", "0" } };
	const sub_record_sequence_t winner = first;
	const sub_record_sequence_t merged = { { "NAME", "item" }, { "AODT", "9" }, { "INDX", "7" } };

	const auto input = make_input({ first, early, late, winner }, merged);

	REQUIRE(merge_reason::describe(input) == "INDX: Plugin1.esp; AODT: Plugin2.esp");
}

TEST_CASE("merge_reason::describe, a repeated sub-record name from one plugin is listed once", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "ENAM", "a" }, { "ENAM", "b" } };
	const sub_record_sequence_t inter = { { "NAME", "item" }, { "ENAM", "c" }, { "ENAM", "d" } };

	const auto input = make_input({ first, inter, first }, inter);

	REQUIRE(merge_reason::describe(input) == "ENAM: Plugin1.esp");
}

TEST_CASE("merge_reason::describe, a field-level merge names every plugin that contributed bytes", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "AODT", std::string("\x00\x00\x00", 3) } };
	const sub_record_sequence_t early = { { "NAME", "item" }, { "AODT", std::string("\x01\x00\x00", 3) } };
	const sub_record_sequence_t late = { { "NAME", "item" }, { "AODT", std::string("\x00\x02\x00", 3) } };
	const sub_record_sequence_t winner = { { "NAME", "item" }, { "AODT", std::string("\x00\x00\x03", 3) } };
	const sub_record_sequence_t merged = { { "NAME", "item" }, { "AODT", std::string("\x01\x02\x03", 3) } };

	const auto input = make_input({ first, early, late, winner }, merged);

	REQUIRE(merge_reason::describe(input) == "AODT: Plugin1.esp; AODT: Plugin2.esp");
}

TEST_CASE("merge_reason::describe, the real three-way merge result is attributed to the intermediate plugin", "[u]")
{
	const sub_record_sequence_t first = { { "NAME", "item" }, { "FNAM", "old" }, { "MODL", "a.nif" } };
	const sub_record_sequence_t inter = { { "NAME", "item" }, { "FNAM", "old" }, { "MODL", "b.nif" } };
	const sub_record_sequence_t winner = { { "NAME", "item" }, { "FNAM", "new" }, { "MODL", "a.nif" } };
	auto input = make_input({ first, inter, winner }, {});

	merge_input_t merge_input;
	merge_input.rec_type = "MISC";
	merge_input.record_id = "item";
	merge_input.version_contents = input.version_contents;
	const auto result = sub_record_merge_t::merge(merge_input);
	input.merged_content = result.content;

	REQUIRE(result.changed);
	REQUIRE(merge_reason::describe(input) == "MODL: Plugin1.esp");
}
