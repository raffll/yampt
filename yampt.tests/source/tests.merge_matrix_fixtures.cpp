#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_value_case.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/record_header_flags.hpp>
#include <decoder/sub_record_schema.hpp>
#include <scanner/sub_record_merge.hpp>
#include <cstring>
namespace {
using merge_matrix_unit_list::merge_unit_t;
constexpr uint32_t first_value = 25;
constexpr float second_speed = 2.5f;
constexpr uint16_t base_health = 0x0100;
constexpr uint16_t low_byte_health = 0x01FF;
constexpr uint16_t high_byte_health = 0x6400;
merge_unit_t find_unit(const std::string & record_type, const std::string & sub_type, size_t payload_size)
{
	for (const auto & unit : merge_matrix_unit_list::list_units(record_type))
	{
		if (unit.sub_type == sub_type && unit.payload_size == payload_size)
			return unit;
	}
	FAIL("unit not found " + record_type + " " + sub_type);
	return {};
}
size_t field_offset(const merge_unit_t & unit, const char * field_name)
{
	const auto * schema = find_schema(unit.record_type, unit.sub_type, unit.payload_size);
	REQUIRE(schema != nullptr);
	const auto * field = find_field_by_name(*schema, field_name);
	REQUIRE(field != nullptr);
	return field->offset;
}
template <typename value_t>
void write_value(std::string & payload, size_t offset, value_t value)
{
	std::memcpy(payload.data() + offset, &value, sizeof(value));
}
template <typename value_t>
value_t read_value(const std::string & payload, size_t offset)
{
	value_t value {};
	std::memcpy(&value, payload.data() + offset, sizeof(value));
	return value;
}
std::string record_with_payload(const merge_unit_t & unit, const std::string & payload)
{
	return merge_matrix_record_builder::build_with_payloads({ unit, { { unit.sub_type, payload } } });
}
std::string merged_payload(const merge_unit_t & unit, const std::vector<std::string> & payloads)
{
	merge_input_t input;
	input.rec_type = unit.record_type;
	input.record_id = "matrix_record";
	for (const auto & payload : payloads)
		input.version_contents.push_back(record_with_payload(unit, payload));

	const auto result = sub_record_merge_t::merge(input);
	const auto & content = result.changed ? result.content : input.version_contents.back();
	return merge_matrix_value_case::sub_record_value(content, unit.sub_type).value_or(std::string());
}
std::string flags_record(const merge_unit_t & unit, uint32_t flags)
{
	return merge_matrix_record_builder::version_with_flags(unit, flags);
}
uint32_t merged_flags(const std::vector<uint32_t> & versions_flags)
{
	const auto unit = merge_matrix_unit_list::list_units("BOOK").front();
	merge_input_t input;
	input.rec_type = "BOOK";
	input.record_id = "matrix_record";
	for (const auto flags : versions_flags)
		input.version_contents.push_back(flags_record(unit, flags));

	const auto result = sub_record_merge_t::merge(input);
	return record_header_flags::read_flags(result.changed ? result.content : input.version_contents.back());
}
} // namespace
TEST_CASE("sub_record_merge_t::merge, WEAP WPDT Value from one plugin and Speed from another both survive", "[u][matrix]")
{
	const auto unit = find_unit("WEAP", "WPDT", 32);
	const auto value_offset = field_offset(unit, "Value");
	const auto speed_offset = field_offset(unit, "Speed");
	const auto base = merge_matrix_record_builder::base_payload(unit);
	auto value_plugin = base;
	write_value<uint32_t>(value_plugin, value_offset, first_value);
	auto speed_plugin = base;
	write_value<float>(speed_plugin, speed_offset, second_speed);
	const auto merged = merged_payload(unit, { base, value_plugin, speed_plugin });
	CHECK(read_value<uint32_t>(merged, value_offset) == first_value);
	CHECK(read_value<float>(merged, speed_offset) == second_speed);
	CHECK(merged.substr(0, value_offset) == base.substr(0, value_offset));
}
TEST_CASE("sub_record_merge_t::merge, NPC_ NPDT 52 Strength from one plugin and Health from another both survive", "[u][matrix]")
{
	const auto unit = find_unit("NPC_", "NPDT", 52);
	const auto strength_offset = field_offset(unit, "Strength");
	const auto health_offset = field_offset(unit, "Health");
	const auto base = merge_matrix_record_builder::base_payload(unit);
	auto strength_plugin = base;
	write_value<uint8_t>(strength_plugin, strength_offset, 99);
	auto health_plugin = base;
	write_value<uint16_t>(health_plugin, health_offset, 150);
	const auto merged = merged_payload(unit, { base, strength_plugin, health_plugin });
	CHECK(read_value<uint8_t>(merged, strength_offset) == 99);
	CHECK(read_value<uint16_t>(merged, health_offset) == 150);
}
TEST_CASE("sub_record_merge_t::merge, WEAP WPDT Health changed in different bytes by two plugins is never spliced", "[u][matrix]")
{
	const auto unit = find_unit("WEAP", "WPDT", 32);
	const auto health_offset = field_offset(unit, "Health");
	auto base = merge_matrix_record_builder::base_payload(unit);
	write_value<uint16_t>(base, health_offset, base_health);
	auto low_plugin = base;
	write_value<uint16_t>(low_plugin, health_offset, low_byte_health);
	auto high_plugin = base;
	write_value<uint16_t>(high_plugin, health_offset, high_byte_health);
	const auto high_wins = merged_payload(unit, { base, low_plugin, high_plugin });
	const auto low_wins = merged_payload(unit, { base, high_plugin, low_plugin });
	CHECK(read_value<uint16_t>(high_wins, health_offset) == high_byte_health);
	CHECK(read_value<uint16_t>(low_wins, health_offset) == low_byte_health);
}
TEST_CASE("sub_record_merge_t::merge, NPC_ NPDT 12 byte intermediate wins over an unchanged 52 byte winner", "[u][matrix]")
{
	const auto full_unit = find_unit("NPC_", "NPDT", 52);
	const auto short_unit = find_unit("NPC_", "NPDT", 12);
	const auto base = merge_matrix_record_builder::base_payload(full_unit);
	const auto short_payload = merge_matrix_record_builder::unit_payload(short_unit, 1);
	const auto merged = merged_payload(full_unit, { base, short_payload, base });
	CHECK(merged == short_payload);
}
TEST_CASE("sub_record_merge_t::merge, NPC_ NPDT 12 byte winner over 52 byte base is not reported as changed", "[u][matrix]")
{
	const auto full_unit = find_unit("NPC_", "NPDT", 52);
	const auto short_unit = find_unit("NPC_", "NPDT", 12);
	const auto base = merge_matrix_record_builder::base_payload(full_unit);
	const auto short_payload = merge_matrix_record_builder::unit_payload(short_unit, 1);
	merge_input_t input;
	input.rec_type = full_unit.record_type;
	input.record_id = "matrix_record";
	input.version_contents = { record_with_payload(full_unit, base), record_with_payload(full_unit, base),
		record_with_payload(short_unit, short_payload) };
	const auto result = sub_record_merge_t::merge(input);
	CHECK_FALSE(result.changed);
}
TEST_CASE("sub_record_merge_t::merge, BOOK blocked flag survives when every version carries it", "[u][matrix]")
{
	const auto blocked = record_header_flags::blocked;
	CHECK(merged_flags({ blocked, blocked, blocked }) == blocked);
}
TEST_CASE("sub_record_merge_t::merge, BOOK blocked flag set by an intermediate survives an unchanged winner", "[u][matrix]")
{
	const auto blocked = record_header_flags::blocked;
	CHECK(merged_flags({ 0, blocked, 0 }) == blocked);
}
TEST_CASE("sub_record_merge_t::merge, BOOK blocked flag cleared by an intermediate stays cleared", "[u][matrix]")
{
	const auto blocked = record_header_flags::blocked;
	CHECK(merged_flags({ blocked, 0, blocked }) == 0);
}
