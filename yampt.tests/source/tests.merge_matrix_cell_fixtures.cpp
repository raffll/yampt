#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
#include "merge_matrix/merge_matrix_record_builder.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
namespace {
using merge_matrix_cell_builder::built_version_t;
using merge_matrix_cell_builder::cell_version_t;
using merge_matrix_cell_builder::group_spec_t;
constexpr uint32_t shared_object_index = 5;
constexpr size_t word_size = 4;
std::string header_payload(const std::string & sub_type, int symbol)
{
	return merge_matrix_record_builder::unit_payload(merge_matrix_cell_builder::header_unit(sub_type), symbol);
}
group_spec_t reference(uint64_t identity, uint32_t raw_reference, std::optional<int> owner)
{
	group_spec_t group;
	group.identity = identity;
	group.raw_reference = raw_reference;
	group.owner_symbol = owner;
	return group;
}
merge_result_t merge_cell(const std::vector<built_version_t> & versions, bool with_identities = true)
{
	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "matrix_record";
	for (const auto & version : versions)
	{
		input.version_contents.push_back(version.content);
		if (with_identities)
			input.ref_identities.push_back(version.identities);
	}
	return sub_record_merge_t::merge(input);
}
std::optional<std::string> entry_data(const sub_record_sequence_t & entries, const std::string & sub_type)
{
	for (const auto & entry : entries)
	{
		if (entry.type == sub_type)
			return entry.data;
	}
	return std::nullopt;
}
std::vector<std::string> entry_types(const sub_record_sequence_t & entries)
{
	std::vector<std::string> types;
	for (const auto & entry : entries)
		types.push_back(entry.type);

	return types;
}
std::string info_record(const std::string & response)
{
	const auto response_unit = merge_matrix_list_support::list_unit("INFO", "NAME", 0);
	return merge_matrix_record_builder::build_with_payloads({ response_unit, { { "NAME", merge_matrix_list_support::make_text(response) } } });
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, old fixture cell_absent_subrecords later CELL omitting water height and ambient light keeps the earlier ones", "[u][matrix][matrix_cells]")
{
	cell_version_t master_version;
	master_version.header = { { "INTV", header_payload("INTV", 0) }, { "WHGT", std::nullopt }, { "AMBI", header_payload("AMBI", 0) }, { "NAM0", std::nullopt } };
	cell_version_t middle_version;
	middle_version.header = { { "INTV", std::nullopt }, { "WHGT", header_payload("WHGT", 0) }, { "AMBI", header_payload("AMBI", 1) } };
	cell_version_t last_version;
	last_version.header = { { "INTV", std::nullopt }, { "WHGT", std::nullopt }, { "AMBI", std::nullopt } };
	const std::vector<built_version_t> versions {
		merge_matrix_cell_builder::build_version(master_version),
		merge_matrix_cell_builder::build_version(middle_version),
		merge_matrix_cell_builder::build_version(last_version),
	};
	const auto result = merge_cell(versions);
	CHECK_FALSE(result.changed);
	CHECK(result.content == versions.back().content);
}
TEST_CASE("sub_record_merge_t::merge, old fixture Ref Test Interior reference added only by an intermediate is left to load order", "[u][matrix][matrix_cells]")
{
	const auto override_one = merge_matrix_cell_builder::override_reference(1, 1);
	const auto override_two = merge_matrix_cell_builder::override_reference(2, 1);
	const auto master_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, 1, std::nullopt), reference(2, 2, std::nullopt) } });
	const auto middle_version = merge_matrix_cell_builder::build_version(
	    { {}, { reference(1, override_one, std::nullopt), reference(2, override_two, std::nullopt), reference(3, 3, std::nullopt) } });
	const auto last_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, override_one, std::nullopt), reference(2, override_two, std::nullopt) } });
	const auto result = merge_cell({ master_version, middle_version, last_version });
	CHECK_FALSE(result.changed);
	CHECK(result.content == last_version.content);
}
TEST_CASE("sub_record_merge_t::merge, old fixture Background INFO response edited by an intermediate survives an unchanged winner", "[u][matrix][matrix_cells]")
{
	const std::string original = "Original background response.";
	const std::string edited = "Edited background response from esp1.";
	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_bg_1";
	input.version_contents = { info_record(original), info_record(edited), info_record(original) };
	const auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	const auto response = entry_data(sub_record_merge_t::parse_sub_records(result.content), "NAME");
	REQUIRE(response.has_value());
	CHECK(merge_matrix_list_support::trim_at_null(*response) == edited);
}
TEST_CASE("sub_record_merge_t::merge, old fixture Background DIAL topic identical in every plugin is not written", "[u][matrix][matrix_cells]")
{
	const auto unit = merge_matrix_list_support::list_unit("DIAL", "DATA", 1);
	const auto topic = merge_matrix_record_builder::build_version(unit, 0);
	merge_input_t input;
	input.rec_type = "DIAL";
	input.record_id = "Background";
	input.version_contents = { topic, topic, topic };
	const auto result = sub_record_merge_t::merge(input);
	CHECK_FALSE(result.changed);
	CHECK(result.content == topic);
}
TEST_CASE("sub_record_merge_t::merge, CELL references with the same object index and different owners stay separate", "[u][matrix][matrix_cells]")
{
	const auto master_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, shared_object_index, 0) } });
	const auto middle_override = merge_matrix_cell_builder::override_reference(shared_object_index, 1);
	const auto last_override = merge_matrix_cell_builder::override_reference(shared_object_index, 2);
	const auto middle_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, middle_override, 1), reference(3, shared_object_index, 2) } });
	const auto last_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, last_override, 0), reference(2, shared_object_index, 0) } });
	const auto result = merge_cell({ master_version, middle_version, last_version });
	REQUIRE(result.changed);
	const auto groups = sub_record_merge_t::partition_cell(result.content).groups;
	REQUIRE(groups.size() == 1);
	CHECK(entry_data(groups.front().sub_records, "ANAM") == merge_matrix_cell_builder::owner_payload(1));
	CHECK(entry_data(groups.front().sub_records, "FRMR") == merge_matrix_list_support::little_endian(last_override, word_size));
}
TEST_CASE("sub_record_merge_t::merge, CELL without reference identities merges no reference and logs an error", "[u][matrix][matrix_cells]")
{
	const auto master_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, 1, 0) } });
	const auto middle_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, 1, 1) } });
	const auto last_version = merge_matrix_cell_builder::build_version({ {}, { reference(1, 1, 0) } });
	app_logger_t::reset_log();
	const auto result = merge_cell({ master_version, middle_version, last_version }, false);
	CHECK_FALSE(result.changed);
	CHECK(app_logger_t::get_log().find("[error] frmr merge") != std::string::npos);
	app_logger_t::reset_log();
}
TEST_CASE("sub_record_merge_t::merge, CELL NAM0 differences never reach the merged record", "[u][matrix][matrix_cells]")
{
	cell_version_t master_version;
	master_version.header = { { "DATA", header_payload("DATA", 0) }, { "NAM0", header_payload("NAM0", 0) } };
	cell_version_t middle_version;
	middle_version.header = { { "DATA", header_payload("DATA", 1) }, { "NAM0", header_payload("NAM0", 1) } };
	cell_version_t last_version;
	last_version.header = { { "DATA", header_payload("DATA", 0) }, { "NAM0", header_payload("NAM0", 2) } };
	const auto result = merge_cell({ merge_matrix_cell_builder::build_version(master_version),
	                                 merge_matrix_cell_builder::build_version(middle_version),
	                                 merge_matrix_cell_builder::build_version(last_version) });
	REQUIRE(result.changed);
	const auto header = sub_record_merge_t::partition_cell(result.content).header;
	CHECK(entry_data(header, "DATA") == header_payload("DATA", 1));
	CHECK_FALSE(entry_data(header, "NAM0").has_value());
}
TEST_CASE("sub_record_merge_t::merge, CELL moved reference keeps the winner marker with its reference when the owner is merged", "[u][matrix][matrix_cells]")
{
	auto master_group = reference(1, 1, 0);
	auto middle_group = reference(1, merge_matrix_cell_builder::override_reference(1, 1), 1);
	middle_group.marker_symbol = 1;
	auto last_group = reference(1, merge_matrix_cell_builder::override_reference(1, 2), 0);
	last_group.marker_symbol = 2;
	const auto result = merge_cell({ merge_matrix_cell_builder::build_version({ {}, { master_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { middle_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { last_group } }) });
	REQUIRE(result.changed);
	const auto groups = sub_record_merge_t::partition_cell(result.content).groups;
	REQUIRE(groups.size() == 1);
	const auto types = entry_types(groups.front().sub_records);
	REQUIRE(types.size() >= 3);
	CHECK(types[0] == "MVRF");
	CHECK(types[1] == "CNDT");
	CHECK(types[2] == "FRMR");
	CHECK(entry_data(groups.front().sub_records, "MVRF") == merge_matrix_list_support::little_endian(102, word_size));
	CHECK(entry_data(groups.front().sub_records, "ANAM") == merge_matrix_cell_builder::owner_payload(1));
}
TEST_CASE("sub_record_merge_t::merge, CELL marker of an intermediate is not copied to an unmoved winner reference", "[u][matrix][matrix_cells]")
{
	auto master_group = reference(1, 1, 0);
	auto middle_group = reference(1, merge_matrix_cell_builder::override_reference(1, 1), 1);
	middle_group.marker_symbol = 1;
	const auto last_group = reference(1, merge_matrix_cell_builder::override_reference(1, 2), 0);
	const auto result = merge_cell({ merge_matrix_cell_builder::build_version({ {}, { master_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { middle_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { last_group } }) });
	REQUIRE(result.changed);
	const auto groups = sub_record_merge_t::partition_cell(result.content).groups;
	REQUIRE(groups.size() == 1);
	CHECK_FALSE(entry_data(groups.front().sub_records, "MVRF").has_value());
	CHECK_FALSE(entry_data(groups.front().sub_records, "CNDT").has_value());
}
TEST_CASE("sub_record_merge_t::merge, CELL reference deleted by the winner stays deleted when the owner is merged", "[u][matrix][matrix_cells]")
{
	const auto master_group = reference(1, 1, 0);
	const auto middle_group = reference(1, merge_matrix_cell_builder::override_reference(1, 1), 1);
	auto last_group = reference(1, merge_matrix_cell_builder::override_reference(1, 2), 0);
	last_group.deleted = true;
	const auto result = merge_cell({ merge_matrix_cell_builder::build_version({ {}, { master_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { middle_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { last_group } }) });
	REQUIRE(result.changed);
	const auto groups = sub_record_merge_t::partition_cell(result.content).groups;
	REQUIRE(groups.size() == 1);
	CHECK(entry_data(groups.front().sub_records, "DELE").has_value());
	CHECK(entry_data(groups.front().sub_records, "ANAM") == merge_matrix_cell_builder::owner_payload(1));
}
TEST_CASE("sub_record_merge_t::merge, CELL reference keeps the winner scale and position when the owner is merged", "[u][matrix][matrix_cells]")
{
	auto master_group = reference(1, 1, 0);
	auto middle_group = reference(1, merge_matrix_cell_builder::override_reference(1, 1), 1);
	middle_group.scale_symbol = 1;
	auto last_group = reference(1, merge_matrix_cell_builder::override_reference(1, 2), 0);
	last_group.scale_symbol = 2;
	const auto result = merge_cell({ merge_matrix_cell_builder::build_version({ {}, { master_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { middle_group } }),
	                                 merge_matrix_cell_builder::build_version({ {}, { last_group } }) });
	REQUIRE(result.changed);
	const auto groups = sub_record_merge_t::partition_cell(result.content).groups;
	REQUIRE(groups.size() == 1);
	CHECK(entry_data(groups.front().sub_records, "XSCL") == merge_matrix_list_support::little_endian(1002, word_size));
}
