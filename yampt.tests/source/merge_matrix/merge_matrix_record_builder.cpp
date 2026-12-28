#include "merge_matrix/merge_matrix_record_builder.hpp"
#include "merge_matrix/merge_matrix_patterns.hpp"
#include "sub_record_order/sub_record_order_table.hpp"
#include <decoder/record_header_flags.hpp>
#include <decoder/sub_record_schema.hpp>
#include <utility/record_behavior.hpp>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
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
}
void write_little_endian(std::string & payload, size_t offset, size_t size, uint32_t value)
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
void set_linked_bit(std::string & payload, unsigned bit_mask, bool bit_on)
{
	unsigned flag_value = 0;
	std::memcpy(&flag_value, payload.data(), sizeof(flag_value));
	flag_value = bit_on ? (flag_value | bit_mask) : (flag_value & ~bit_mask);
	std::memcpy(payload.data(), &flag_value, sizeof(flag_value));
}
std::string slot_payload(const merge_unit_t & unit, int symbol)
{
	if (symbol == merge_matrix_patterns::empty_symbol)
		return std::string(1, '\0');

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
payload_overrides_t single_override(const merge_unit_t & unit, int symbol)
{
	if (symbol == merge_matrix_patterns::absent_symbol)
		return { { unit.sub_type, std::nullopt } };

	return { { unit.sub_type, slot_payload(unit, symbol) } };
}
bool is_alternative_row(const sub_record_order::order_row_t & row)
{
	if (row.one_of)
		return true;
	return row.group == sub_record_order::bound_group_t::condition && !sub_record_order::is_repeating(row.occurrence);
}
std::vector<std::string> alternatives_of(const std::string & record_type, const std::string & sub_type)
{
	const auto * order = sub_record_order::find_record_order(record_type);
	if (!order)
		return {};
	const auto row_position = sub_record_order::find_row_position(*order, sub_type);
	if (row_position < 0)
		return {};
	const auto & row = order->rows[static_cast<size_t>(row_position)];
	if (!is_alternative_row(row))
		return {};
	std::vector<std::string> alternatives;
	for (const auto & candidate : order->rows)
	{
		if (candidate.group != row.group || !is_alternative_row(candidate))
			continue;
		if (row.group == sub_record_order::bound_group_t::none && &candidate != &row)
			continue;
		for (const auto candidate_type : candidate.sub_types)
			alternatives.emplace_back(candidate_type);
	}
	return alternatives;
}
bool is_condition_member(const std::string & record_type, const std::string & sub_type)
{
	const auto * order = sub_record_order::find_record_order(record_type);
	if (!order)
		return false;
	const auto row_position = sub_record_order::find_row_position(*order, sub_type);
	return row_position >= 0 &&
	       order->rows[static_cast<size_t>(row_position)].group == sub_record_order::bound_group_t::condition;
}
bool drops_condition(const build_request_t & request)
{
	const auto & unit = request.unit;
	const auto override_found = request.overrides.find(unit.sub_type);
	return override_found != request.overrides.end() && !override_found->second.has_value() &&
	       is_condition_member(unit.record_type, unit.sub_type);
}
bool is_unchosen_alternative(const merge_unit_t & unit, const std::string & sub_type)
{
	const auto alternatives = alternatives_of(unit.record_type, sub_type);
	if (alternatives.empty())
		return false;
	const bool unit_is_alternative =
	    std::find(alternatives.begin(), alternatives.end(), unit.sub_type) != alternatives.end();
	const auto & chosen = unit_is_alternative ? unit.sub_type : alternatives.front();
	return sub_type != chosen;
}
} // namespace
bool is_linked_flag_unit(const merge_unit_t & unit)
{
	const auto * rule = size_linked_bit_rule_for(unit.record_type);
	return rule && unit.sub_type == rule->flag_sub_type;
}
std::string unit_payload(const merge_unit_t & unit, int symbol)
{
	return slot_payload(unit, symbol);
}
std::string base_payload(const merge_unit_t & unit)
{
	if (is_linked_flag_unit(unit))
		return bystander_payload(unit, unit.sub_type);

	return slot_payload(unit, 0);
}
std::string build_with_payloads(const build_request_t & request)
{
	const auto & unit = request.unit;
	const bool condition_dropped = drops_condition(request);
	std::string body;
	for (const auto & sub_record : record_composition(unit.record_type))
	{
		const std::string sub_type = sub_record.sub_type;
		const auto override_found = request.overrides.find(sub_type);
		if (override_found == request.overrides.end() && is_unchosen_alternative(unit, sub_type))
			continue;
		if (override_found == request.overrides.end() && condition_dropped &&
		    is_condition_member(unit.record_type, sub_type))
			continue;
		if (override_found == request.overrides.end())
			body += make_sub_record(sub_type, bystander_payload(unit, sub_type));
		else if (override_found->second.has_value())
			body += make_sub_record(sub_type, *override_found->second);
	}
	return make_record(unit.record_type, body);
}
std::string build_version(const merge_unit_t & unit, int symbol)
{
	return build_with_payloads({ unit, single_override(unit, symbol) });
}
void apply_field_symbol(std::string & payload, const field_variant_t & variant)
{
	if (variant.symbol != 0)
		fill_value_bytes(payload, variant.offset, variant.length, variant.symbol);
}
std::string field_variant_payload(const field_variant_t & variant)
{
	auto payload = base_payload(variant.unit);
	apply_field_symbol(payload, variant);
	return payload;
}
std::string splice_variant_payload(const field_variant_t & variant)
{
	auto payload = base_payload(variant.unit);
	if (variant.symbol == 0)
		return payload;

	const auto changed_offset = variant.offset + static_cast<size_t>(variant.symbol - 1) % variant.length;
	payload[changed_offset] = static_cast<char>(payload[changed_offset] + variant.symbol);
	return payload;
}
void apply_bit_value(std::string & payload, const bit_variant_t & variant)
{
	const auto mask = static_cast<char>(1u << variant.bit_index);
	if (variant.bit_on)
		payload[variant.offset] = static_cast<char>(payload[variant.offset] | mask);
	else
		payload[variant.offset] = static_cast<char>(payload[variant.offset] & ~mask);
}
std::string bit_variant_payload(const bit_variant_t & variant)
{
	auto payload = base_payload(variant.unit);
	apply_bit_value(payload, variant);
	return payload;
}
std::string version_with_flags(const merge_unit_t & unit, uint32_t flags)
{
	auto content = build_version(unit, 0);
	std::memcpy(content.data() + record_header_flags::flags_offset, &flags, record_header_flags::flags_length);
	return content;
}
} // namespace merge_matrix_record_builder
