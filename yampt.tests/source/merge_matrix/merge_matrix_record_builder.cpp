#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <cstdint>
#include <cstring>
namespace merge_matrix_record_builder {
using merge_matrix_unit_list::merge_unit_t;
using merge_matrix_unit_list::payload_kind_t;
namespace {
constexpr uint8_t byte_floor = 0x10;
constexpr uint8_t slot_stride = 0x11;
constexpr uint8_t position_stride = 3;
constexpr uint8_t byte_span = 0x50;
constexpr uint8_t pair_maximum_offset = 0x20;
constexpr size_t record_header_size = 16;
constexpr size_t unsigned_size_field = 4;
void append_uint32(std::string & target, uint32_t value)
{
	target.append(reinterpret_cast<const char *>(&value), unsigned_size_field);
}
std::string make_sub_record(const std::string & sub_type, const std::string & payload)
{
	std::string result = sub_type;
	append_uint32(result, static_cast<uint32_t>(payload.size()));
	return result + payload;
}
std::string make_record(const std::string & record_type, const std::string & body)
{
	std::string result = record_type;
	append_uint32(result, static_cast<uint32_t>(body.size()));
	result.resize(record_header_size, '\0');
	return result + body;
}
std::string text_payload(int symbol)
{
	return "value_" + std::to_string(symbol) + std::string(1, '\0');
}
void fill_value_bytes(std::string & payload, size_t offset, size_t length, int symbol)
{
for (size_t position = offset; position < offset + length; ++position)
{
const auto pattern = static_cast<size_t>(symbol) * slot_stride + position * position_stride;
payload[position] = static_cast<char>(byte_floor + pattern % byte_span);
}
}
size_t flags_width(field_type_t type)
{
switch (type)
{
case field_type_t::flags_u8:
return 1;
case field_type_t::flags_u16:
return 2;
case field_type_t::flags_u32:
return 4;
default:
return 0;
}
}
size_t value_span(const field_def_t & field, size_t payload_size)
{
return field.size == 0 ? payload_size - field.offset : field.size;
}
void fill_field(std::string & payload, const field_def_t & field, int symbol)
{
if (const auto width = flags_width(field.type))
{
payload.replace(field.offset, width, std::string(width, symbol == 0 ? '\0' : '\xFF'));
return;
}
if (field.type == field_type_t::bool_bit)
{
payload[field.offset] = static_cast<char>(symbol == 0 ? 0 : 1u << field.size);
return;
}
fill_value_bytes(payload, field.offset, value_span(field, payload.size()), symbol);
}
std::string byte_payload(const merge_unit_t & unit, int symbol)
{
std::string payload(unit.payload_size, '\0');
const auto * schema = find_schema(unit.record_type, unit.sub_type, unit.payload_size);
if (!schema)
{
fill_value_bytes(payload, 0, payload.size(), symbol);
return payload;
}
for (size_t field_index = 0; field_index < schema->field_count; ++field_index)
fill_field(payload, schema->fields[field_index], symbol);
return payload;
}void write_little_endian(std::string & payload, size_t offset, size_t size, uint32_t value)
{
	std::memcpy(payload.data() + offset, &value, size);
}
void apply_pair_constraints(std::string & payload, const merge_unit_t & unit, int symbol)
{
	const auto * behavior = find_record_behavior(unit.record_type);
	if (!behavior)
		return;
	for (size_t rule_index = 0; rule_index < behavior->paired_rule_count; ++rule_index)
	{
		const auto & rule = behavior->paired_rules[rule_index];
		if (unit.sub_type != rule.sub_type || unit.payload_size != rule.expected_size)
			continue;
		for (size_t pair_index = 0; pair_index < rule.pair_count; ++pair_index)
		{
			const auto & pair = rule.pairs[pair_index];
			const auto minimum = static_cast<uint32_t>(symbol + 1);
			write_little_endian(payload, pair.min_offset, pair.field_size, minimum);
			write_little_endian(payload, pair.max_offset, pair.field_size, minimum + pair_maximum_offset);
		}
	}
}
bool is_linked_flag_unit(const merge_unit_t & unit)
{
	const auto * rule = size_linked_bit_rule_for(unit.record_type);
	return rule && unit.sub_type == rule->flag_sub_type;
}
void set_linked_bit(std::string & payload, unsigned bit_mask, bool bit_on)
{
	unsigned flag_value = 0;
	std::memcpy(&flag_value, payload.data(), sizeof(flag_value));
	flag_value = bit_on ? (flag_value | bit_mask) : (flag_value & ~bit_mask);
	std::memcpy(payload.data(), &flag_value, sizeof(flag_value));
}
std::string slot_payload(const merge_unit_t & unit, int symbol)
{
	if (unit.kind == payload_kind_t::text)
		return text_payload(symbol);
	auto payload = byte_payload(unit, symbol);
	apply_pair_constraints(payload, unit, symbol);
	if (is_linked_flag_unit(unit))
		set_linked_bit(payload, size_linked_bit_rule_for(unit.record_type)->bit_mask, false);
	return payload;
}
size_t linked_size_sub_type_size(const merge_unit_t & unit, const size_linked_bit_rule_t & rule)
{
	if (unit.sub_type == rule.size_sub_type)
		return unit.payload_size;
	return merge_matrix_unit_list::bystander_unit(unit.record_type, rule.size_sub_type).payload_size;
}
std::string bystander_payload(const merge_unit_t & unit, const std::string & sub_type)
{
	const auto bystander = merge_matrix_unit_list::bystander_unit(unit.record_type, sub_type);
	auto payload = slot_payload(bystander, 0);
	const auto * rule = size_linked_bit_rule_for(unit.record_type);
	if (rule && sub_type == rule->flag_sub_type)
		set_linked_bit(payload, rule->bit_mask, linked_size_sub_type_size(unit, *rule) == rule->bit_set_size);
	return payload;
}
} // namespace
std::string unit_payload(const merge_unit_t & unit, int symbol)
{
	return slot_payload(unit, symbol);
}
std::string build_version(const merge_unit_t & unit, int symbol)
{
	std::string body;
	for (const auto & sub_record : record_composition(unit.record_type))
	{
		const std::string sub_type = sub_record.sub_type;
		if (sub_type != unit.sub_type)
			body += make_sub_record(sub_type, bystander_payload(unit, sub_type));
		else if (symbol != merge_matrix_patterns::absent_symbol)
			body += make_sub_record(sub_type, slot_payload(unit, symbol));
	}
	return make_record(unit.record_type, body);
}
} // namespace merge_matrix_record_builder
