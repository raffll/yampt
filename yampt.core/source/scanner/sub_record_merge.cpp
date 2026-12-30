#include "sub_record_merge.hpp"
#include "../decoder/record_header_flags.hpp"
#include "../decoder/sub_record_iter.hpp"
#include "../decoder/sub_record_schema.hpp"
#include "../utility/app_logger.hpp"
#include "../utility/record_behavior.hpp"
#include "../utility/string_utils.hpp"
#include "../utility/version_range.hpp"
#include "condition_list_merge.hpp"
#include "record_deletion.hpp"
#include "record_text_equality.hpp"
#include <algorithm>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string_view>

static constexpr size_t record_header_size = record_layout::header_size;
static constexpr size_t record_size_field_offset = record_layout::size_field_offset;
static constexpr size_t record_size_field_length = record_layout::size_field_length;
static constexpr size_t object_index_size = object_index_layout::index_size;
static constexpr size_t armor_part_index_size = armor_part_layout::index_size;

sub_record_sequence_t sub_record_merge_t::parse_sub_records(const std::string & content)
{
	sub_record_sequence_t sequence;
	sub_record_iter_t iter(content);
	sub_record_view_t view;

	while (iter.next(view))
		sequence.push_back({ view.type, std::string(view.data, view.size) });

	return sequence;
}

std::string sub_record_merge_t::serialize_sub_record(const sub_record_entry_t & entry)
{
	const auto size_bytes = domain_types::convert_uint_to_string_byte_array(entry.data.size());
	return entry.type + size_bytes + entry.data;
}

std::string sub_record_merge_t::reconstruct_record(
    const std::string & winner_content,
    const sub_record_sequence_t & output)
{
	std::string body;
	for (const auto & entry : output)
		body += serialize_sub_record(entry);

	std::string result = winner_content.substr(0, record_header_size);
	const auto body_size = domain_types::convert_uint_to_string_byte_array(body.size());
	result.replace(record_size_field_offset, record_size_field_length, body_size);
	result += body;
	return result;
}

std::string sub_record_merge_t::recompute_leveled_indx(const std::string & rec_type, const std::string & content)
{
	if (decode_mode_for(rec_type) != decode_mode_t::leveled)
		return content;

	const char * const item_sub_type_name = leveled_item_sub_type_for(rec_type);
	if (item_sub_type_name == nullptr)
		return content;

	const std::string item_sub_type = item_sub_type_name;

	auto output = parse_sub_records(content);

	uint32_t item_count = 0;
	bool has_indx = false;
	for (const auto & entry : output)
	{
		if (entry.type == item_sub_type)
			++item_count;
		else if (entry.type == "INDX")
			has_indx = true;
	}

	if (!has_indx)
		return content;

	std::string count_bytes(reinterpret_cast<const char *>(&item_count), 4);
	for (auto & entry : output)
	{
		if (entry.type == "INDX")
			entry.data = count_bytes;
	}

	return reconstruct_record(content, output);
}

std::string sub_record_merge_t::filter_sub_records_by_rules(
    const std::string & rec_type,
    const std::string & content,
    const std::set<std::string> & ignored_sub_records)
{
	if (ignored_sub_records.empty())
		return content;

	const auto subs = parse_sub_records(content);
	sub_record_sequence_t filtered;
	bool in_reference_group = false;

	const auto specific_key = rec_type + ":";

	for (const auto & entry : subs)
	{
		if (entry.type == "FRMR")
			in_reference_group = true;

		if (in_reference_group)
		{
			filtered.push_back(entry);
			continue;
		}

		if (ignored_sub_records.count(specific_key + entry.type) > 0)
			continue;

		filtered.push_back(entry);
	}

	if (filtered.size() == subs.size())
		return content;

	return reconstruct_record(content, filtered);
}

std::vector<std::pair<std::string, int>> sub_record_merge_t::group_members_in_range(
    const std::string & content,
    int group_start,
    int group_end)
{
	std::vector<std::pair<std::string, int>> members;
	const auto subs = parse_sub_records(content);

	if (group_start < 0 || group_end > static_cast<int>(subs.size()))
		return members;

	for (int index = group_start; index < group_end; ++index)
		members.emplace_back(subs[static_cast<size_t>(index)].type, index);

	return members;
}

size_t sub_record_merge_t::find_occurrence_index(const sub_record_sequence_t & sequence, size_t index)
{
	size_t count = 0;
	const auto & target_type = sequence[index].type;

	for (size_t i = 0; i < index; ++i)
	{
		if (sequence[i].type == target_type)
			++count;
	}

	return count;
}

int sub_record_merge_t::find_by_type_and_occurrence(
    const sub_record_sequence_t & sequence,
    const std::string & type,
    size_t occurrence)
{
	size_t count = 0;

	for (size_t i = 0; i < sequence.size(); ++i)
	{
		if (sequence[i].type != type)
			continue;

		if (count == occurrence)
			return static_cast<int>(i);

		++count;
	}

	return -1;
}

static bool is_flags_field(const field_def_t & field)
{
	return field.type == field_type_t::flags_u8 || field.type == field_type_t::flags_u16 ||
	       field.type == field_type_t::flags_u32;
}

static size_t flag_byte_width(const field_def_t & field)
{
	if (field.type == field_type_t::flags_u8)
		return 1;

	if (field.type == field_type_t::flags_u16)
		return 2;

	return 4;
}

static bool intermediate_claims_bit(
    unsigned char first_byte,
    unsigned char inter_byte,
    unsigned char winner_byte,
    unsigned char current_byte,
    unsigned char mask)
{
	const bool inter_changed = (inter_byte & mask) != (first_byte & mask);
	const bool winner_unchanged = (winner_byte & mask) == (first_byte & mask);
	const bool current_unclaimed = (current_byte & mask) == (first_byte & mask);

	return inter_changed && winner_unchanged && current_unclaimed;
}

static bool span_differs(const char * lhs, const char * rhs, size_t offset, size_t length)
{
	return std::memcmp(lhs + offset, rhs + offset, length) != 0;
}

static bool intermediate_claims_span(
    const sub_record_merge_t::field_merge_input_t & input,
    size_t offset,
    size_t length)
{
	const bool inter_changed = span_differs(input.inter, input.first, offset, length);
	const bool winner_unchanged = !span_differs(input.winner, input.first, offset, length);
	const bool current_unclaimed = !span_differs(input.current, input.first, offset, length);

	return inter_changed && winner_unchanged && current_unclaimed;
}

static void merge_field_bits(
    std::string & result,
    const sub_record_merge_t::field_merge_input_t & input,
    const field_def_t & field)
{
	const size_t width = flag_byte_width(field);

	for (size_t byte_index = 0; byte_index < width; ++byte_index)
	{
		const size_t offset = field.offset + byte_index;
		if (offset >= input.size)
			return;

		const unsigned char first_byte = static_cast<unsigned char>(input.first[offset]);
		const unsigned char inter_byte = static_cast<unsigned char>(input.inter[offset]);
		const unsigned char winner_byte = static_cast<unsigned char>(input.winner[offset]);
		const unsigned char current_byte = static_cast<unsigned char>(input.current[offset]);

		unsigned char merged = current_byte;
		for (int bit = 0; bit < 8; ++bit)
		{
			const unsigned char mask = static_cast<unsigned char>(1u << bit);
			if (intermediate_claims_bit(first_byte, inter_byte, winner_byte, current_byte, mask))
				merged = static_cast<unsigned char>((merged & ~mask) | (inter_byte & mask));
		}

		result[offset] = static_cast<char>(merged);
	}
}

static void merge_bool_bit(
    std::string & result,
    const sub_record_merge_t::field_merge_input_t & input,
    const field_def_t & field)
{
	const size_t offset = field.offset;
	if (offset >= input.size)
		return;

	const int bit = static_cast<int>(field.size);
	const unsigned char mask = static_cast<unsigned char>(1u << bit);
	const unsigned char first_byte = static_cast<unsigned char>(input.first[offset]);
	const unsigned char inter_byte = static_cast<unsigned char>(input.inter[offset]);
	const unsigned char winner_byte = static_cast<unsigned char>(input.winner[offset]);
	const unsigned char current_byte = static_cast<unsigned char>(input.current[offset]);

	if (intermediate_claims_bit(first_byte, inter_byte, winner_byte, current_byte, mask))
		result[offset] = static_cast<char>((current_byte & ~mask) | (inter_byte & mask));
}

static size_t field_span(const field_def_t & field, size_t size)
{
	if (field.size == 0)
		return size > field.offset ? size - field.offset : 0;

	return field.size;
}

static void merge_value_field(
    std::string & result,
    const sub_record_merge_t::field_merge_input_t & input,
    const field_def_t & field)
{
	const size_t length = field_span(field, input.size);
	if (length == 0 || field.offset + length > input.size)
		return;

	if (intermediate_claims_span(input, field.offset, length))
		std::memcpy(result.data() + field.offset, input.inter + field.offset, length);
}

static bool unit_claimed_by_intermediate(
    const sub_record_merge_t::field_merge_input_t & input,
    const sub_record_schema_t & schema,
    size_t merge_unit)
{
	bool inter_changed = false;
	for (size_t field_index = 0; field_index < schema.field_count; ++field_index)
	{
		const auto & field = schema.fields[field_index];
		if (field.merge_unit != merge_unit)
			continue;
		const size_t length = field_span(field, input.size);
		if (length == 0 || field.offset + length > input.size)
			return false;
		if (span_differs(input.winner, input.first, field.offset, length))
			return false;
		if (span_differs(input.current, input.first, field.offset, length))
			return false;
		inter_changed = inter_changed || span_differs(input.inter, input.first, field.offset, length);
	}
	return inter_changed;
}

static void merge_unit_fields(
    std::string & result,
    const sub_record_merge_t::field_merge_input_t & input,
    const sub_record_schema_t & schema,
    size_t merge_unit)
{
	if (!unit_claimed_by_intermediate(input, schema, merge_unit))
		return;
	for (size_t field_index = 0; field_index < schema.field_count; ++field_index)
	{
		const auto & field = schema.fields[field_index];
		if (field.merge_unit != merge_unit)
			continue;
		const size_t length = field_span(field, input.size);
		std::memcpy(result.data() + field.offset, input.inter + field.offset, length);
	}
}

static bool first_field_of_unit(const sub_record_schema_t & schema, size_t field_index)
{
	for (size_t earlier = 0; earlier < field_index; ++earlier)
	{
		if (schema.fields[earlier].merge_unit == schema.fields[field_index].merge_unit)
			return false;
	}
	return true;
}

bool sub_record_merge_t::has_schema(const std::string & rec_type, const std::string & sub_type)
{
	return find_largest_schema(rec_type, sub_type) != nullptr;
}

std::string sub_record_merge_t::merge_fields_three_way(const field_merge_input_t & input)
{
	std::string result(input.current, input.size);

	const auto * schema = find_schema(input.rec_type, input.sub_type, input.size);
	if (!schema)
	{
		app_logger_t::add_log("[error] no schema for " + input.rec_type + ":" + input.sub_type + "\r\n", true);
		return result;
	}

	for (size_t field_index = 0; field_index < schema->field_count; ++field_index)
	{
		const auto & field = schema->fields[field_index];

		if (field.merge_unit != 0)
		{
			if (first_field_of_unit(*schema, field_index))
				merge_unit_fields(result, input, *schema, field.merge_unit);
			continue;
		}

		if (is_flags_field(field))
		{
			merge_field_bits(result, input, field);
			continue;
		}

		if (field.type == field_type_t::bool_bit)
		{
			merge_bool_bit(result, input, field);
			continue;
		}

		merge_value_field(result, input, field);
	}

	return result;
}

std::vector<sub_record_merge_t::keyed_item_t> sub_record_merge_t::keyed_list_merge(
    const std::vector<std::vector<keyed_item_t>> & versions)
{
	if (versions.empty())
		return {};

	const auto & master = versions.front();

	std::map<std::string, std::string> master_data;
	for (const auto & item : master)
		master_data.emplace(item.key, item.data);

	auto find_in_version = [](const std::vector<keyed_item_t> & version,
	                          const std::string & key) -> const keyed_item_t *
	{
		for (const auto & item : version)
		{
			if (item.key == key)
				return &item;
		}

		return nullptr;
	};

	auto resolve_master_item = [&](const std::string & key) -> std::optional<std::string>
	{
		std::optional<std::string> decision = master_data.at(key);

		for (size_t version_index = 1; version_index < versions.size(); ++version_index)
		{
			const auto * present = find_in_version(versions[version_index], key);

			if (present == nullptr)
			{
				decision = std::nullopt;
				continue;
			}

			if (present->data != master_data.at(key))
				decision = present->data;
		}

		return decision;
	};

	auto highest_addition_data = [&](const std::string & key) -> std::string
	{
		for (size_t version_index = versions.size(); version_index-- > 1;)
		{
			const auto * present = find_in_version(versions[version_index], key);
			if (present != nullptr)
				return present->data;
		}

		return {};
	};

	std::vector<keyed_item_t> result;

	for (const auto & item : master)
	{
		const auto decision = resolve_master_item(item.key);
		if (decision.has_value())
			result.push_back({ item.key, *decision });
	}

	std::set<std::string> emitted_keys;
	for (const auto & item : result)
		emitted_keys.insert(item.key);

	for (const auto & version : versions)
	{
		for (const auto & item : version)
		{
			if (master_data.count(item.key) > 0 || emitted_keys.count(item.key) > 0)
				continue;

			result.push_back({ item.key, highest_addition_data(item.key) });
			emitted_keys.insert(item.key);
		}
	}

	return result;
}

std::vector<std::string> sub_record_merge_t::collect_enam_data(const sub_record_sequence_t & sequence)
{
	std::vector<std::string> slots;

	for (const auto & entry : sequence)
	{
		if (entry.type == "ENAM")
			slots.push_back(entry.data);
	}

	return slots;
}

static bool field_changed(const std::string & source, const std::string & base, size_t offset, size_t length)
{
	return source.compare(offset, length, base, offset, length) != 0;
}

static void fix_paired_fields(
    std::string & merged,
    const std::string & first,
    const std::string & inter,
    const std::string & winner,
    const field_pair_rule_t * pairs,
    size_t pair_count)
{
	for (size_t pair_idx = 0; pair_idx < pair_count; ++pair_idx)
	{
		const auto & pair = pairs[pair_idx];
		const bool inter_changed_min = field_changed(inter, first, pair.min_offset, pair.field_size);
		const bool inter_changed_max = field_changed(inter, first, pair.max_offset, pair.field_size);
		const bool winner_changed_min = field_changed(winner, first, pair.min_offset, pair.field_size);
		const bool winner_changed_max = field_changed(winner, first, pair.max_offset, pair.field_size);

		if (winner_changed_min || winner_changed_max)
		{
			merged.replace(pair.min_offset, pair.field_size, winner, pair.min_offset, pair.field_size);
			merged.replace(pair.max_offset, pair.field_size, winner, pair.max_offset, pair.field_size);
			continue;
		}

		if (inter_changed_min || inter_changed_max)
		{
			merged.replace(pair.min_offset, pair.field_size, inter, pair.min_offset, pair.field_size);
			merged.replace(pair.max_offset, pair.field_size, inter, pair.max_offset, pair.field_size);
		}
	}
}

const std::vector<std::string> & sub_record_merge_t::select_effect_list(
    const std::vector<std::vector<std::string>> & version_lists)
{
	for (size_t version_idx = version_lists.size() - 1; version_idx > 0; --version_idx)
	{
		if (version_lists[version_idx] != version_lists.front())
			return version_lists[version_idx];
	}

	return version_lists.front();
}

bool sub_record_merge_t::is_enam_record_type(const std::string & rec_type)
{
	return is_enam_effect_list(rec_type);
}

sub_record_sequence_t sub_record_merge_t::replace_enam_entries(
    const sub_record_sequence_t & output,
    const std::vector<std::string> & effects)
{
	sub_record_sequence_t result;

	for (const auto & entry : output)
	{
		if (entry.type != "ENAM")
			result.push_back(entry);
	}

	for (const auto & effect : effects)
		result.push_back({ "ENAM", effect });

	return result;
}

void sub_record_merge_t::apply_paired_rules(
    std::string & merged_data,
    const std::string & first_data,
    const sub_record_entry_t & intermediate_entry,
    const std::string & winner_data,
    const std::string & rec_type)
{
	const auto * behavior = find_record_behavior(rec_type);
	if (!behavior || !behavior->paired_rules)
		return;

	for (size_t r = 0; r < behavior->paired_rule_count; ++r)
	{
		const auto & paired = behavior->paired_rules[r];
		if (intermediate_entry.type != paired.sub_type)
			continue;

		if (first_data.size() != paired.expected_size)
			continue;

		fix_paired_fields(
		    merged_data, first_data, intermediate_entry.data, winner_data, paired.pairs, paired.pair_count);
	}
}

static bool is_keyed_list_spec_sub_type(const std::string & rec_type, const std::string & sub_type);

static bool is_variable_size_sub_type(const std::string & rec_type, const std::string & sub_type)
{
	const auto * behavior = find_record_behavior(rec_type);
	if (!behavior)
		return false;

	for (size_t rule_idx = 0; rule_idx < behavior->sub_rule_count; ++rule_idx)
	{
		const auto & rule = behavior->sub_rules[rule_idx];
		if (sub_type == rule.sub_type && has_flag(rule.flags, sub_rule_flag_t::skip_if_size_differs))
			return true;
	}

	return false;
}

static const char * carry_group_of(const record_behavior_t * behavior, const sub_record_entry_t & entry)
{
	const auto * rule = find_sub_record_rule(behavior, entry.type, entry.data.size());
	if (!rule || !has_flag(rule->flags, sub_rule_flag_t::carry_over))
		return nullptr;

	return rule->carry_group;
}

static bool has_carry_group(
    const sub_record_sequence_t & sequence,
    const record_behavior_t * behavior,
    const char * group)
{
	for (const auto & entry : sequence)
	{
		const auto * entry_group = carry_group_of(behavior, entry);
		if (entry_group && std::string_view(entry_group) == group)
			return true;
	}

	return false;
}

static sub_record_sequence_t fill_carried_sub_records(
    const sub_record_sequence_t & current,
    const sub_record_sequence_t & previous,
    const record_behavior_t * behavior)
{
	auto result = current;

	for (const auto & entry : previous)
	{
		const auto * group = carry_group_of(behavior, entry);
		if (group && !has_carry_group(current, behavior, group))
			result.push_back(entry);
	}

	return result;
}

static bool is_generically_merged_sub_record(const std::string & rec_type, const sub_record_entry_t & entry)
{
	const auto * behavior = find_record_behavior(rec_type);
	const auto * rule = find_sub_record_rule(behavior, entry.type, entry.data.size());
	if (rule && has_flag(rule->flags, sub_rule_flag_t::skip_merge))
		return false;

	if (sub_record_merge_t::is_enam_record_type(rec_type) && entry.type == "ENAM")
		return false;

	if (is_variable_size_sub_type(rec_type, entry.type))
		return false;

	if (is_keyed_list_spec_sub_type(rec_type, entry.type))
		return false;

	if (whole_list_group_of(rec_type, entry.type))
		return false;

	return !is_keyed_list_sub_type(rec_type, entry.type);
}

struct dropped_sub_records_input_t
{
	const sub_record_sequence_t & first;
	const sub_record_sequence_t & intermediate;
	const sub_record_sequence_t & winner;
	const std::string & rec_type;
};

static bool is_dropped_by_intermediate(
    const dropped_sub_records_input_t & input,
    const sub_record_sequence_t & output,
    size_t first_index)
{
	const auto & first_entry = input.first[first_index];
	if (!is_generically_merged_sub_record(input.rec_type, first_entry))
		return false;

	const auto occurrence = sub_record_merge_t::find_occurrence_index(input.first, first_index);
	if (sub_record_merge_t::find_by_type_and_occurrence(input.intermediate, first_entry.type, occurrence) >= 0)
		return false;

	const auto winner_idx = sub_record_merge_t::find_by_type_and_occurrence(input.winner, first_entry.type, occurrence);
	if (winner_idx < 0)
		return false;

	const auto output_idx = sub_record_merge_t::find_by_type_and_occurrence(output, first_entry.type, occurrence);
	if (output_idx < 0)
		return false;

	const auto & winner_entry = input.winner[static_cast<size_t>(winner_idx)];
	const auto & output_entry = output[static_cast<size_t>(output_idx)];
	return record_text_equality::entries_equal_by_text(input.rec_type, { winner_entry, first_entry }) &&
	       record_text_equality::entries_equal_by_text(input.rec_type, { output_entry, first_entry });
}

static void remove_sub_records_dropped_by_intermediate(
    sub_record_sequence_t & output,
    const dropped_sub_records_input_t & input)
{
	std::vector<size_t> output_indices;
	for (size_t first_index = 0; first_index < input.first.size(); ++first_index)
	{
		if (!is_dropped_by_intermediate(input, output, first_index))
			continue;

		const auto occurrence = sub_record_merge_t::find_occurrence_index(input.first, first_index);
		const auto output_idx =
		    sub_record_merge_t::find_by_type_and_occurrence(output, input.first[first_index].type, occurrence);
		output_indices.push_back(static_cast<size_t>(output_idx));
	}

	std::sort(output_indices.begin(), output_indices.end(), std::greater<size_t>());
	for (const auto output_idx : output_indices)
		output.erase(output.begin() + static_cast<std::ptrdiff_t>(output_idx));
}

std::optional<size_t> sub_record_merge_t::composition_slot(const std::string & rec_type, const std::string & sub_type)
{
	const auto & composition = record_composition(rec_type);
	for (size_t slot = 0; slot < composition.size(); ++slot)
	{
		if (sub_type != composition[slot].sub_type)
			continue;

		if (composition[slot].slot_with != nullptr)
			return composition_slot(rec_type, composition[slot].slot_with);

		return slot;
	}

	return std::nullopt;
}

size_t sub_record_merge_t::insert_at_composition_slot(
    sub_record_sequence_t & output,
    const sub_record_entry_t & entry,
    const std::string & rec_type)
{
	const auto entry_slot = composition_slot(rec_type, entry.type);
	if (!entry_slot)
	{
		output.push_back(entry);
		return output.size() - 1;
	}

	const auto later = std::find_if(output.begin(), output.end(), [&](const sub_record_entry_t & other) {
		const auto other_slot = composition_slot(rec_type, other.type);
		return other_slot && *other_slot > *entry_slot;
	});
	return static_cast<size_t>(std::distance(output.begin(), output.insert(later, entry)));
}

void sub_record_merge_t::apply_intermediate(
    sub_record_sequence_t & output,
    const sub_record_sequence_t & first,
    const sub_record_sequence_t & intermediate,
    const sub_record_sequence_t & winner,
    const std::string & rec_type)
{
	remove_sub_records_dropped_by_intermediate(output, { first, intermediate, winner, rec_type });

	for (size_t i = 0; i < intermediate.size(); ++i)
	{
		const auto * behavior = find_record_behavior(rec_type);
		if (!is_generically_merged_sub_record(rec_type, intermediate[i]))
			continue;
		const auto occurrence = find_occurrence_index(intermediate, i);
		const auto first_idx = find_by_type_and_occurrence(first, intermediate[i].type, occurrence);

		if (first_idx < 0)
		{
			const auto * carry_group = carry_group_of(behavior, intermediate[i]);
			if (carry_group && has_carry_group(winner, behavior, carry_group))
				continue;

			const auto winner_idx = find_by_type_and_occurrence(winner, intermediate[i].type, occurrence);
			if (winner_idx < 0)
			{
				const auto output_idx = find_by_type_and_occurrence(output, intermediate[i].type, occurrence);
				if (output_idx < 0)
					insert_at_composition_slot(output, intermediate[i], rec_type);
			}

			continue;
		}

		const auto & first_entry = first[static_cast<size_t>(first_idx)];
		if (record_text_equality::entries_equal_by_text(rec_type, { intermediate[i], first_entry }))
			continue;

		const auto winner_idx = find_by_type_and_occurrence(winner, intermediate[i].type, occurrence);

		if (winner_idx < 0)
			continue;

		const auto output_idx = find_by_type_and_occurrence(output, intermediate[i].type, occurrence);

		if (output_idx < 0)
			continue;

		const matched_entry_t entries { first[static_cast<size_t>(first_idx)],
			                            intermediate[i],
			                            winner[static_cast<size_t>(winner_idx)],
			                            output[static_cast<size_t>(output_idx)] };

		merge_matched_entry(entries, rec_type);
	}
}

void sub_record_merge_t::merge_matched_entry(const matched_entry_t & entries, const std::string & rec_type)
{
	const auto & first_data = entries.first_entry.data;
	const auto & inter_data = entries.inter_entry.data;
	const auto & winner_data = entries.winner_entry.data;

	const bool same_size = inter_data.size() == first_data.size() &&
	                       entries.output_entry.data.size() == first_data.size() &&
	                       winner_data.size() == first_data.size();

	if (same_size && has_schema(rec_type, entries.inter_entry.type))
	{
		const field_merge_input_t input { rec_type,          entries.inter_entry.type, first_data.data(),
			                              inter_data.data(), winner_data.data(),       entries.output_entry.data.data(),
			                              first_data.size() };

		const auto claimed_data = entries.output_entry.data;
		entries.output_entry.data = merge_fields_three_way(input);
		apply_paired_rules(entries.output_entry.data, first_data, entries.inter_entry, claimed_data, rec_type);

		return;
	}

	const bool inter_changed =
	    !record_text_equality::entries_equal_by_text(rec_type, { entries.inter_entry, entries.first_entry });
	const bool winner_unchanged =
	    record_text_equality::entries_equal_by_text(rec_type, { entries.winner_entry, entries.first_entry });
	const bool output_unclaimed =
	    record_text_equality::entries_equal_by_text(rec_type, { entries.output_entry, entries.winner_entry });

	if (inter_changed && winner_unchanged && output_unclaimed)
		entries.output_entry.data = inter_data;
}

merge_result_t sub_record_merge_t::merge(const merge_input_t & input)
{
	return record_deletion::merge_as_presence_unit(input, merge_by_strategy);
}

merge_result_t sub_record_merge_t::merge_by_strategy(const merge_input_t & input)
{
	switch (merge_strategy_for(input.rec_type))
	{
	case merge_strategy_t::armor_parts:
		return merge_armor_parts(input);

	case merge_strategy_t::generic:
		return merge_generic(input);
	}

	return merge_generic(input);
}

uint32_t sub_record_merge_t::read_frmr_index(const sub_record_entry_t & frmr_entry)
{
	return static_cast<uint32_t>(
	    domain_types::convert_string_byte_array_to_uint(frmr_entry.data.substr(0, object_index_size)));
}

namespace {

void append_to_open_part(cell_partition_t & partition, sub_record_entry_t entry)
{
	if (partition.groups.empty())
		partition.header.push_back(std::move(entry));
	else
		partition.groups.back().sub_records.push_back(std::move(entry));
}

void flush_moved_marker(cell_partition_t & partition, std::vector<sub_record_entry_t> & moved_marker)
{
	for (auto & entry : moved_marker)
		append_to_open_part(partition, std::move(entry));

	moved_marker.clear();
}

} // namespace

cell_partition_t sub_record_merge_t::partition_cell(const std::string & content)
{
	cell_partition_t result;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	std::vector<sub_record_entry_t> moved_marker;

	while (iter.next(view))
	{
		sub_record_entry_t entry { view.type, std::string(view.data, view.size) };

		if (view.type == "FRMR")
		{
			frmr_group_t group;
			group.frmr_index = read_frmr_index(entry);
			group.sub_records = std::move(moved_marker);
			group.sub_records.push_back(std::move(entry));
			result.groups.push_back(std::move(group));
			moved_marker.clear();

			continue;
		}

		const bool continues_marker = view.type == "CNDT" && !moved_marker.empty();
		if (!continues_marker)
			flush_moved_marker(result, moved_marker);

		if (view.type == "MVRF" || continues_marker)
			moved_marker.push_back(std::move(entry));
		else
			append_to_open_part(result, std::move(entry));
	}

	flush_moved_marker(result, moved_marker);

	return result;
}

frmr_map_t sub_record_merge_t::build_frmr_map(const std::vector<frmr_group_t> & groups)
{
	frmr_map_t result;

	for (const auto & group : groups)
		result.emplace(group.frmr_index, group);

	return result;
}

namespace {

struct anam_state_t
{
	bool present = false;
	std::string data;

	bool operator==(const anam_state_t & other) const = default;
};

anam_state_t read_group_anam(const frmr_group_t & group, const std::string & key_sub_type)
{
	for (const auto & entry : group.sub_records)
	{
		if (entry.type == key_sub_type)
			return { true, entry.data };
	}

	return {};
}

using identity_group_map_t = std::map<uint64_t, frmr_group_t>;

const frmr_group_t * find_group(const identity_group_map_t & groups_by_identity, uint64_t identity)
{
	const auto it_group = groups_by_identity.find(identity);
	if (it_group == groups_by_identity.end())
		return nullptr;

	return &it_group->second;
}

identity_group_map_t build_identity_group_map(
    const cell_partition_t & partition,
    const std::vector<uint64_t> & identities)
{
	identity_group_map_t result;

	for (size_t group_idx = 0; group_idx < partition.groups.size(); ++group_idx)
	{
		if (group_idx >= identities.size())
		{
			app_logger_t::add_log(
			    "[error] frmr merge: missing identity for group " + std::to_string(group_idx) + "\r\n");

			break;
		}

		frmr_group_t group = partition.groups[group_idx];
		group.identity = identities[group_idx];
		result.emplace(group.identity, std::move(group));
	}

	return result;
}

std::optional<anam_state_t> resolve_anam_override(
    const std::vector<identity_group_map_t> & version_groups,
    uint64_t identity,
    const std::string & key_sub_type)
{
	const auto * master_group = find_group(version_groups.front(), identity);
	const auto * winner_group = find_group(version_groups.back(), identity);
	if (!master_group || !winner_group)
		return std::nullopt;

	const auto master_anam = read_group_anam(*master_group, key_sub_type);
	const auto winner_anam = read_group_anam(*winner_group, key_sub_type);
	if (winner_anam != master_anam)
		return std::nullopt;

	std::optional<anam_state_t> override_anam;

	for (size_t version_idx = 1; version_idx + 1 < version_groups.size(); ++version_idx)
	{
		const auto * inter_group = find_group(version_groups[version_idx], identity);
		if (!inter_group)
			continue;

		const auto inter_anam = read_group_anam(*inter_group, key_sub_type);
		if (inter_anam != master_anam)
			override_anam = inter_anam;
	}

	return override_anam;
}

frmr_group_t apply_anam_override(
    const frmr_group_t & winner_group,
    const anam_state_t & override_anam,
    const std::string & key_sub_type)
{
	frmr_group_t result;
	result.frmr_index = winner_group.frmr_index;

	for (const auto & entry : winner_group.sub_records)
	{
		if (entry.type == key_sub_type)
			continue;

		result.sub_records.push_back(entry);
	}

	if (!override_anam.present)
		return result;

	sub_record_entry_t anam_entry { key_sub_type, override_anam.data };
	const auto it_anam = std::find_if(
	    winner_group.sub_records.begin(),
	    winner_group.sub_records.end(),
	    [&key_sub_type](const sub_record_entry_t & entry) { return entry.type == key_sub_type; });

	if (it_anam != winner_group.sub_records.end())
	{
		const auto position = static_cast<size_t>(it_anam - winner_group.sub_records.begin());
		result.sub_records.insert(result.sub_records.begin() + static_cast<long>(position), anam_entry);

		return result;
	}

	result.sub_records.push_back(anam_entry);

	return result;
}

} // namespace

sub_record_sequence_t sub_record_merge_t::merge_frmr_groups_phase(
    const std::vector<std::string> & versions,
    const std::vector<std::vector<uint64_t>> & ref_identities,
    const sub_record_sequence_t & output,
    const std::string & rec_type)
{
	const auto * rule = frmr_group_merge_rule_for(rec_type);
	if (!rule)
		return output;

	if (ref_identities.size() != versions.size())
	{
		app_logger_t::add_log("[error] frmr merge: ref identities missing for CELL\r\n");

		return output;
	}

	std::vector<identity_group_map_t> version_groups;
	for (size_t version_idx = 0; version_idx < versions.size(); ++version_idx)
		version_groups.push_back(
		    build_identity_group_map(partition_cell(versions[version_idx]), ref_identities[version_idx]));

	const auto & winner_identities = ref_identities.back();
	const auto winner_partition = partition_cell(versions.back());
	auto result = output;

	for (size_t group_idx = 0; group_idx < winner_partition.groups.size(); ++group_idx)
	{
		if (group_idx >= winner_identities.size())
			break;

		const uint64_t identity = winner_identities[group_idx];
		const auto override_anam = resolve_anam_override(version_groups, identity, rule->key_sub_type);
		if (!override_anam.has_value())
			continue;

		const auto merged_group =
		    apply_anam_override(winner_partition.groups[group_idx], *override_anam, rule->key_sub_type);
		result.insert(result.end(), merged_group.sub_records.begin(), merged_group.sub_records.end());
	}

	return result;
}

armor_partition_t sub_record_merge_t::partition_armor(const std::string & content, const std::string & rec_type)
{
	armor_partition_t result;
	const auto subs = parse_sub_records(content);

	bool in_body_part = false;

	for (const auto & entry : subs)
	{
		const bool starts_body_part = entry.type == "INDX" && entry.data.size() == armor_part_index_size;

		if (starts_body_part)
		{
			if (result.groups.empty())
				result.parts_offset = result.header.size();

			in_body_part = true;

			armor_part_group_t group;
			group.armor_index = static_cast<uint8_t>(entry.data.front());
			group.sub_records.push_back(entry);
			result.groups.push_back(std::move(group));

			continue;
		}

		const bool part_member = in_body_part && is_armor_part_sub_type(rec_type, entry.type);

		if (part_member)
		{
			result.groups.back().sub_records.push_back(entry);

			continue;
		}

		in_body_part = false;
		result.header.push_back(entry);
	}

	if (result.groups.empty())
		result.parts_offset = result.header.size();

	return result;
}

armor_part_map_t sub_record_merge_t::build_armor_part_map(const std::vector<armor_part_group_t> & groups)
{
	armor_part_map_t result;

	for (const auto & group : groups)
		result.emplace(group.armor_index, group);

	return result;
}

static size_t armor_part_member_rank(const record_behavior_t & behavior, const std::string & sub_type)
{
	if (sub_type == "INDX")
		return 0;

	for (size_t rank = 0; rank < behavior.armor_part_sub_type_count; ++rank)
	{
		if (sub_type == behavior.armor_part_sub_types[rank])
			return rank + 1;
	}

	return behavior.armor_part_sub_type_count + 1;
}

static void order_armor_group(armor_part_group_t & group, const std::string & rec_type)
{
	const auto * behavior = find_record_behavior(rec_type);

	std::stable_sort(
	    group.sub_records.begin(),
	    group.sub_records.end(),
	    [behavior](const sub_record_entry_t & lhs, const sub_record_entry_t & rhs) {
		    return armor_part_member_rank(*behavior, lhs.type) < armor_part_member_rank(*behavior, rhs.type);
	    });
}

std::string sub_record_merge_t::reconstruct_armor(
    const std::string & winner_content,
    const armor_partition_t & merged_partition)
{
	const auto & header = merged_partition.header;
	std::string body;

	for (size_t header_idx = 0; header_idx < merged_partition.parts_offset; ++header_idx)
		body += serialize_sub_record(header[header_idx]);

	for (const auto & group : merged_partition.groups)
	{
		for (const auto & entry : group.sub_records)
			body += serialize_sub_record(entry);
	}

	for (size_t header_idx = merged_partition.parts_offset; header_idx < header.size(); ++header_idx)
		body += serialize_sub_record(header[header_idx]);

	std::string result = winner_content.substr(0, record_header_size);
	const auto body_size = domain_types::convert_uint_to_string_byte_array(body.size());
	result.replace(record_size_field_offset, record_size_field_length, body_size);
	result += body;
	return result;
}

// A part the winner leaves as the master has it is removed when the last plugin before the winner that changed the
// part removed it (merge-truth-table.md, "Removal From Master Is Intentional").
bool sub_record_merge_t::is_armor_part_removed_by_intermediate(
    const armor_merge_context_t & context,
    uint8_t armor_index,
    const armor_part_group_t & first_group,
    const armor_part_group_t & winner_group)
{
	if (winner_group.sub_records != first_group.sub_records)
		return false;

	for (const auto version_idx : version_range::intermediate_indices_descending(context.versions.size()))
	{
		const auto inter_part = partition_armor(context.versions[version_idx], context.rec_type);
		const auto inter_map = build_armor_part_map(inter_part.groups);
		const auto it_inter = inter_map.find(armor_index);

		if (it_inter == inter_map.end())
			return true;

		if (it_inter->second.sub_records != first_group.sub_records)
			return false;
	}

	return false;
}

void sub_record_merge_t::merge_winner_armor_groups(const armor_merge_context_t & context)
{
	for (const auto & [armor_index, winner_group] : context.winner_map)
	{
		auto it_first = context.first_map.find(armor_index);

		if (it_first == context.first_map.end())
		{
			context.merged_groups.push_back(winner_group);

			continue;
		}

		if (is_armor_part_removed_by_intermediate(context, armor_index, it_first->second, winner_group))
			continue;

		auto merged_subs = winner_group.sub_records;

		for (const auto version_idx : version_range::intermediate_indices_descending(context.versions.size()))
		{
			const auto inter_part = partition_armor(context.versions[version_idx], context.rec_type);
			const auto inter_map = build_armor_part_map(inter_part.groups);
			auto it_inter = inter_map.find(armor_index);

			if (it_inter == inter_map.end())
				continue;

			apply_intermediate(
			    merged_subs,
			    it_first->second.sub_records,
			    it_inter->second.sub_records,
			    winner_group.sub_records,
			    context.rec_type);
		}

		context.merged_groups.push_back({ armor_index, std::move(merged_subs) });
	}
}

void sub_record_merge_t::collect_intermediate_armor_additions(const armor_merge_context_t & context)
{
	for (const auto version_idx : version_range::intermediate_indices_descending(context.versions.size()))
	{
		const auto inter_part = partition_armor(context.versions[version_idx], context.rec_type);

		for (const auto & group : inter_part.groups)
		{
			if (context.first_map.count(group.armor_index) > 0)
				continue;

			if (context.winner_map.count(group.armor_index) > 0)
				continue;

			const bool already_added = std::any_of(
			    context.merged_groups.begin(), context.merged_groups.end(), [&](const armor_part_group_t & existing) {
				return existing.armor_index == group.armor_index;
			});

			if (!already_added)
				context.merged_groups.push_back(group);
		}
	}
}

static size_t winner_part_rank(const std::vector<armor_part_group_t> & winner_groups, uint32_t armor_index)
{
	const auto it_winner =
	    std::find_if(winner_groups.begin(), winner_groups.end(), [armor_index](const armor_part_group_t & group) {
		return group.armor_index == armor_index;
	});

	return static_cast<size_t>(std::distance(winner_groups.begin(), it_winner));
}

static void order_armor_groups_like_winner(
    std::vector<armor_part_group_t> & merged_groups,
    const std::vector<armor_part_group_t> & winner_groups)
{
	std::stable_sort(
	    merged_groups.begin(),
	    merged_groups.end(),
	    [&winner_groups](const armor_part_group_t & lhs, const armor_part_group_t & rhs)
	{
		const auto lhs_rank = winner_part_rank(winner_groups, lhs.armor_index);
		const auto rhs_rank = winner_part_rank(winner_groups, rhs.armor_index);
		if (lhs_rank != rhs_rank)
			return lhs_rank < rhs_rank;

		return lhs.armor_index < rhs.armor_index;
	});
}

static size_t merged_armor_parts_offset(
    const sub_record_sequence_t & merged_header,
    const armor_partition_t & winner_part,
    const std::string & rec_type)
{
	const auto parts_slot = sub_record_merge_t::composition_slot(rec_type, "INDX");
	const auto offset_by_slot = [&]()
	{
		const auto it_after_parts = std::find_if(
		    merged_header.begin(),
		    merged_header.end(),
		    [&](const sub_record_entry_t & entry)
		{
			const auto entry_slot = sub_record_merge_t::composition_slot(rec_type, entry.type);
			return parts_slot && entry_slot && *entry_slot > *parts_slot;
		});
		return static_cast<size_t>(std::distance(merged_header.begin(), it_after_parts));
	};

	if (winner_part.parts_offset == winner_part.header.size())
		return offset_by_slot();

	const auto & first_trailing_type = winner_part.header[winner_part.parts_offset].type;
	const auto it_trailing = std::find_if(
	    merged_header.begin(), merged_header.end(), [&first_trailing_type](const sub_record_entry_t & entry) {
		return entry.type == first_trailing_type;
	});

	if (it_trailing != merged_header.end())
		return static_cast<size_t>(std::distance(merged_header.begin(), it_trailing));

	return offset_by_slot();
}

merge_result_t sub_record_merge_t::merge_armor_parts(const merge_input_t & input)
{
	const auto & versions = input.version_contents;

	if (versions.size() < 3)
		return { false, versions.back() };

	const auto & first_content = versions.front();
	const auto & winner_content = versions.back();

	const auto first_part = partition_armor(first_content, input.rec_type);
	const auto winner_part = partition_armor(winner_content, input.rec_type);

	auto merged_header = winner_part.header;

	for (const auto version_idx : version_range::intermediate_indices_descending(versions.size()))
	{
		const auto inter_part = partition_armor(versions[version_idx], input.rec_type);
		apply_intermediate(merged_header, first_part.header, inter_part.header, winner_part.header, input.rec_type);
	}

	const auto first_map = build_armor_part_map(first_part.groups);
	const auto winner_map = build_armor_part_map(winner_part.groups);

	std::vector<armor_part_group_t> merged_groups;
	const armor_merge_context_t armor_context { merged_groups, versions, first_map, winner_map, input.rec_type };
	merge_winner_armor_groups(armor_context);
	collect_intermediate_armor_additions(armor_context);

	order_armor_groups_like_winner(merged_groups, winner_part.groups);

	for (auto & group : merged_groups)
		order_armor_group(group, input.rec_type);

	const auto parts_offset = merged_armor_parts_offset(merged_header, winner_part, input.rec_type);
	auto result =
	    reconstruct_armor(winner_content, { std::move(merged_header), std::move(merged_groups), parts_offset });

	const uint32_t merged_flags = record_header_flags::merge_flags(versions);
	record_header_flags::write_flags(result, merged_flags);

	if (result == winner_content)
		return { false, winner_content };

	return { true, result };
}

static std::string extract_keyed_list_key(const sub_record_entry_t & entry, const keyed_list_spec_t & spec)
{
	if (entry.data.size() < spec.minimum_record_size)
		return {};

	auto key = spec.key_length == 0 ? entry.data : entry.data.substr(spec.key_offset, spec.key_length);

	auto null_pos = key.find('\0');
	if (null_pos != std::string::npos)
		key.resize(null_pos);

	return key;
}

static bool is_keyed_list_spec_sub_type(const std::string & rec_type, const std::string & sub_type)
{
	size_t spec_count = 0;
	const auto * specs = keyed_list_specs_for(rec_type, spec_count);

	for (size_t spec_idx = 0; spec_idx < spec_count; ++spec_idx)
	{
		if (sub_type == specs[spec_idx].sub_type)
			return true;
	}

	return false;
}

static std::string strip_trailing_null(const std::string & value)
{
	auto result = value;
	auto null_pos = result.find('\0');
	if (null_pos != std::string::npos)
		result.resize(null_pos);

	return result;
}

static std::vector<sub_record_merge_t::keyed_item_t> collect_faction_reactions(
    const sub_record_sequence_t & sequence,
    const reaction_pair_t & pair)
{
	std::map<std::string, std::string> lowest_by_faction;
	std::vector<std::string> order;

	for (size_t i = 0; i + 1 < sequence.size(); ++i)
	{
		if (sequence[i].type != pair.key_sub_type || sequence[i + 1].type != pair.value_sub_type)
			continue;

		const auto faction = strip_trailing_null(sequence[i].data);
		const auto & value = sequence[i + 1].data;

		auto it_existing = lowest_by_faction.find(faction);
		if (it_existing == lowest_by_faction.end())
		{
			lowest_by_faction.emplace(faction, value);
			order.push_back(faction);
			continue;
		}

		int32_t existing_value = 0;
		int32_t new_value = 0;
		std::memcpy(
		    &existing_value,
		    it_existing->second.data(),
		    std::min<size_t>(fact_layout::reaction_value_size, it_existing->second.size()));
		std::memcpy(&new_value, value.data(), std::min<size_t>(fact_layout::reaction_value_size, value.size()));

		if (new_value < existing_value)
			it_existing->second = value;
	}

	std::vector<sub_record_merge_t::keyed_item_t> result;
	for (const auto & faction : order)
		result.push_back({ faction, lowest_by_faction.at(faction) });

	return result;
}

static sub_record_sequence_t replace_faction_reactions(
    const sub_record_sequence_t & output,
    const std::vector<sub_record_merge_t::keyed_item_t> & merged_reactions,
    const reaction_pair_t & pair)
{
	sub_record_sequence_t result;

	for (const auto & entry : output)
	{
		if (entry.type != pair.key_sub_type && entry.type != pair.value_sub_type)
			result.push_back(entry);
	}

	for (const auto & reaction : merged_reactions)
	{
		result.push_back({ pair.key_sub_type, reaction.key + '\0' });
		result.push_back({ pair.value_sub_type, reaction.data });
	}

	return result;
}

static std::vector<sub_record_entry_t> collect_entries_of_type(
    const sub_record_sequence_t & sequence,
    const std::string & sub_type)
{
	std::vector<sub_record_entry_t> result;

	for (const auto & entry : sequence)
	{
		if (entry.type == sub_type)
			result.push_back(entry);
	}

	return result;
}

static bool has_entries_of_type(const sub_record_sequence_t & sequence, const std::string & sub_type)
{
	for (const auto & entry : sequence)
	{
		if (entry.type == sub_type)
			return true;
	}

	return false;
}

static bool any_version_has_entries_of_type(const merge_input_t & input, const std::string & sub_type)
{
	for (const auto & content : input.version_contents)
	{
		if (has_entries_of_type(sub_record_merge_t::parse_sub_records(content), sub_type))
			return true;
	}

	return false;
}

static sub_record_sequence_t replace_entries_of_type(
    const sub_record_sequence_t & output,
    const std::vector<sub_record_entry_t> & merged_items,
    const std::string & sub_type,
    const std::string & rec_type)
{
	sub_record_sequence_t result;
	std::optional<size_t> list_position;

	for (const auto & entry : output)
	{
		if (entry.type != sub_type)
			result.push_back(entry);
		else if (!list_position)
			list_position = result.size();
	}

	if (!list_position)
	{
		const auto list_slot = sub_record_merge_t::composition_slot(rec_type, sub_type);
		const auto later = std::find_if(result.begin(), result.end(), [&](const sub_record_entry_t & entry) {
			const auto entry_slot = sub_record_merge_t::composition_slot(rec_type, entry.type);
			return list_slot && entry_slot && *entry_slot > *list_slot;
		});
		list_position = static_cast<size_t>(std::distance(result.begin(), later));
	}

	result.insert(
	    result.begin() + static_cast<std::ptrdiff_t>(*list_position), merged_items.begin(), merged_items.end());

	return result;
}

static sub_record_sequence_t filter_for_merge(
    const sub_record_sequence_t & sequence,
    const record_behavior_t * behavior)
{
	sub_record_sequence_t result;

	for (const auto & entry : sequence)
	{
		const auto * rule = find_sub_record_rule(behavior, entry.type, entry.data.size());

		if (rule && has_flag(rule->flags, sub_rule_flag_t::merge_boundary))
			break;

		if (rule && has_flag(rule->flags, sub_rule_flag_t::skip_emit))
			continue;

		result.push_back(entry);
	}

	return result;
}

static std::vector<std::string> collect_sub_type_occurrence(
    const std::vector<std::string> & versions,
    const std::string & sub_type,
    size_t occurrence)
{
	std::vector<std::string> values;

	for (const auto & content : versions)
	{
		const auto subs = sub_record_merge_t::parse_sub_records(content);
		const auto index = sub_record_merge_t::find_by_type_and_occurrence(subs, sub_type, occurrence);
		values.push_back(index < 0 ? std::string() : subs[static_cast<size_t>(index)].data);
	}

	return values;
}

static size_t resolve_winning_index(const std::vector<std::string> & values)
{
	const auto & master = values.front();
	size_t winning_index = 0;

	for (size_t version_idx = 1; version_idx < values.size(); ++version_idx)
	{
		if (!values[version_idx].empty() && values[version_idx] != master)
			winning_index = version_idx;
	}

	return winning_index;
}

static std::string field_merge_same_size(
    const std::string & rec_type,
    const std::string & sub_type,
    const std::vector<std::string> & values,
    size_t winning_index)
{
	const std::string & winner_value = values[winning_index];
	const size_t winning_size = winner_value.size();

	std::string master = values.front();
	if (master.size() != winning_size)
		master.assign(winning_size, '\0');

	if (!sub_record_merge_t::has_schema(rec_type, sub_type))
		return winner_value;

	std::string result = winner_value;

	for (size_t version_idx = winning_index; version_idx-- > 1;)
	{
		const std::string & inter = values[version_idx];
		if (inter.size() != winning_size || inter == master)
			continue;

		const sub_record_merge_t::field_merge_input_t field_input {
			rec_type, sub_type, master.data(), inter.data(), winner_value.data(), result.data(), winning_size
		};

		result = sub_record_merge_t::merge_fields_three_way(field_input);
	}

	return result;
}

static std::string resolve_variable_size_value(
    const std::string & rec_type,
    const std::string & sub_type,
    const std::vector<std::string> & values)
{
	const size_t winning_index = resolve_winning_index(values);
	return field_merge_same_size(rec_type, sub_type, values, winning_index);
}

variable_size_merge_result_t sub_record_merge_t::merge_variable_size_phase(
    const merge_input_t & input,
    const sub_record_sequence_t & winner_subs,
    const sub_record_sequence_t & output)
{
	const auto * behavior = find_record_behavior(input.rec_type);
	if (!behavior)
		return { output, false };

	variable_size_merge_result_t phase_result { output, false };
	std::set<std::string> processed_sub_types;

	for (size_t rule_idx = 0; rule_idx < behavior->sub_rule_count; ++rule_idx)
	{
		const auto & rule = behavior->sub_rules[rule_idx];
		if (!has_flag(rule.flags, sub_rule_flag_t::skip_if_size_differs))
			continue;

		const std::string sub_type = rule.sub_type;
		if (!processed_sub_types.insert(sub_type).second)
			continue;

		size_t occurrence = 0;

		while (true)
		{
			const auto winner_index = find_by_type_and_occurrence(winner_subs, sub_type, occurrence);
			if (winner_index < 0)
				break;

			const auto values = collect_sub_type_occurrence(input.version_contents, sub_type, occurrence);
			const auto merged = resolve_variable_size_value(input.rec_type, sub_type, values);

			if (merged.size() != values.back().size())
				phase_result.merged_size_differing = true;

			const auto output_index = find_by_type_and_occurrence(phase_result.output, sub_type, occurrence);
			if (output_index >= 0)
				phase_result.output[static_cast<size_t>(output_index)].data = merged;

			++occurrence;
		}
	}

	return phase_result;
}

static bool size_linked_bit_target(
    const size_linked_bit_rule_t & rule,
    size_t size_value,
    bool & bit_on)
{
	if (size_value == rule.bit_set_size)
	{
		bit_on = true;
		return true;
	}
	if (size_value == rule.bit_clear_size)
	{
		bit_on = false;
		return true;
	}
	return false;
}

static sub_record_sequence_t apply_size_linked_bit(
    const sub_record_sequence_t & output,
    const size_linked_bit_rule_t & rule)
{
	const auto size_index = sub_record_merge_t::find_by_type_and_occurrence(output, rule.size_sub_type, 0);
	const auto flag_index = sub_record_merge_t::find_by_type_and_occurrence(output, rule.flag_sub_type, 0);
	if (size_index < 0 || flag_index < 0)
		return output;

	bool bit_on = false;
	if (!size_linked_bit_target(rule, output[static_cast<size_t>(size_index)].data.size(), bit_on))
		return output;

	auto result = output;
	auto & flag_data = result[static_cast<size_t>(flag_index)].data;
	if (flag_data.size() != sizeof(unsigned))
		return output;

	unsigned flag_value = 0;
	std::memcpy(&flag_value, flag_data.data(), sizeof(flag_value));
	flag_value = bit_on ? (flag_value | rule.bit_mask) : (flag_value & ~rule.bit_mask);
	std::memcpy(flag_data.data(), &flag_value, sizeof(flag_value));
	return result;
}

static std::vector<std::string_view> multi_member_carry_groups(const record_behavior_t * behavior)
{
std::map<std::string_view, std::set<std::string_view>> members_by_group;
for (size_t rule_idx = 0; behavior && rule_idx < behavior->sub_rule_count; ++rule_idx)
{
const auto & rule = behavior->sub_rules[rule_idx];
if (!rule.carry_group || !has_flag(rule.flags, sub_rule_flag_t::carry_over))
continue;

members_by_group[rule.carry_group].insert(rule.sub_type);
}
std::vector<std::string_view> groups;
for (const auto & [group_name, member_types] : members_by_group)
{
if (member_types.size() > 1)
groups.push_back(group_name);
}
return groups;
}
struct carry_group_input_t
{
const std::vector<sub_record_sequence_t> & effective_versions;
const sub_record_sequence_t & raw_winner;
const record_behavior_t * behavior;
std::string_view group_name;
};
static bool is_member_of_group(const carry_group_input_t & input, const sub_record_entry_t & entry)
{
const auto * entry_group = carry_group_of(input.behavior, entry);
return entry_group && std::string_view(entry_group) == input.group_name;
}
static sub_record_sequence_t members_of_group(const carry_group_input_t & input, const sub_record_sequence_t & sequence)
{
sub_record_sequence_t members;
for (const auto & entry : sequence)
{
if (is_member_of_group(input, entry))
members.push_back(entry);
}
return members;
}
static bool same_sub_records(const sub_record_sequence_t & first_sequence, const sub_record_sequence_t & second_sequence)
{
if (first_sequence.size() != second_sequence.size())
return false;
for (size_t index = 0; index < first_sequence.size(); ++index)
{
if (first_sequence[index].type != second_sequence[index].type || first_sequence[index].data != second_sequence[index].data)
return false;
}
return true;
}
static bool adds_member_kind(const sub_record_sequence_t & candidate, const sub_record_sequence_t & winner)
{
for (const auto & entry : candidate)
{
const auto same_kind = [&entry](const sub_record_entry_t & other) { return other.type == entry.type; };
if (std::none_of(winner.begin(), winner.end(), same_kind))
return true;
}
return false;
}
static sub_record_sequence_t resolved_carry_group(const carry_group_input_t & input)
{
std::vector<sub_record_sequence_t> group_versions;
for (const auto & version : input.effective_versions)
group_versions.push_back(members_of_group(input, version));
const auto & first_group = group_versions.front();
const auto & winner_group = group_versions.back();
const bool winner_holds_member = !members_of_group(input, input.raw_winner).empty();
for (size_t version_idx = group_versions.size() - 1; version_idx > 0; --version_idx)
{
if (same_sub_records(group_versions[version_idx], first_group))
continue;

if (winner_holds_member && adds_member_kind(group_versions[version_idx], winner_group))
return winner_group;

return group_versions[version_idx];
}
return first_group;
}
static void apply_carry_group(sub_record_sequence_t & output, const carry_group_input_t & input)
{
const auto resolved = resolved_carry_group(input);
if (same_sub_records(members_of_group(input, output), resolved))
return;

const auto first_member = std::find_if(output.begin(), output.end(), [&input](const sub_record_entry_t & entry) {
return is_member_of_group(input, entry);
});
const auto insert_index = static_cast<size_t>(std::distance(output.begin(), first_member));
output.erase(
    std::remove_if(output.begin(), output.end(), [&input](const sub_record_entry_t & entry) {
    return is_member_of_group(input, entry);
    }),
    output.end());
output.insert(output.begin() + static_cast<std::ptrdiff_t>(insert_index), resolved.begin(), resolved.end());
}
static void apply_multi_member_carry_groups(sub_record_sequence_t & output, const carry_group_input_t & input)
{
for (const auto group_name : multi_member_carry_groups(input.behavior))
{
auto group_input = input;
group_input.group_name = group_name;
apply_carry_group(output, group_input);
}
}
static std::optional<sub_record_entry_t> first_entry_of_type(const sub_record_sequence_t & sequence, const std::string & sub_type)
{
	for (const auto & entry : sequence)
	{
		if (entry.type == sub_type)
			return entry;
	}

	return std::nullopt;
}

static uint32_t flag_bits_of(const sub_record_sequence_t & sequence, const coupled_unit_t & unit)
{
	const auto flag = first_entry_of_type(sequence, unit.flag_sub_type);
	if (!flag || flag->data.size() != sizeof(uint32_t))
		return 0;

	uint32_t value = 0;
	std::memcpy(&value, flag->data.data(), sizeof(value));
	return value & unit.flag_mask;
}

static bool coupled_unit_equal(
    const std::string & rec_type,
    const coupled_unit_t & unit,
    const value_pair_t<sub_record_sequence_t> & sequences)
{
	for (size_t i = 0; i < unit.sub_type_count; ++i)
	{
		const auto left = first_entry_of_type(sequences.left, unit.sub_types[i]);
		const auto right = first_entry_of_type(sequences.right, unit.sub_types[i]);
		if (left.has_value() != right.has_value())
			return false;
		if (left && !record_text_equality::entries_equal_by_text(rec_type, { *left, *right }))
			return false;
	}

	return flag_bits_of(sequences.left, unit) == flag_bits_of(sequences.right, unit);
}

static void set_coupled_member(
    sub_record_sequence_t & output,
    const std::string & sub_type,
    const std::optional<sub_record_entry_t> & wanted,
    const std::string & rec_type)
{
	const auto found = std::find_if(output.begin(), output.end(), [&](const sub_record_entry_t & entry) { return entry.type == sub_type; });
	if (found != output.end() && wanted)
		found->data = wanted->data;
	else if (found != output.end())
		output.erase(found);
	else if (wanted)
		sub_record_merge_t::insert_at_composition_slot(output, *wanted, rec_type);
}

static void set_coupled_flag_bits(sub_record_sequence_t & output, const coupled_unit_t & unit, uint32_t bits)
{
	const auto found = std::find_if(output.begin(), output.end(), [&](const sub_record_entry_t & entry) { return entry.type == unit.flag_sub_type; });
	if (found == output.end() || found->data.size() != sizeof(uint32_t))
		return;

	uint32_t value = 0;
	std::memcpy(&value, found->data.data(), sizeof(value));
	value = (value & ~unit.flag_mask) | bits;
	std::memcpy(found->data.data(), &value, sizeof(value));
}

static sub_record_sequence_t apply_coupled_unit(
    const merge_input_t & input,
    const sub_record_sequence_t & output,
    const coupled_unit_t & unit)
{
	std::vector<sub_record_sequence_t> versions;
	for (const auto & content : input.version_contents)
		versions.push_back(sub_record_merge_t::parse_sub_records(content));

	size_t source_idx = 0;
	for (size_t version_idx = versions.size() - 1; version_idx > 0; --version_idx)
	{
		if (!coupled_unit_equal(input.rec_type, unit, { versions[version_idx], versions.front() }))
		{
			source_idx = version_idx;
			break;
		}
	}

	const auto & source = versions[source_idx];
	if (coupled_unit_equal(input.rec_type, unit, { source, output }))
		return output;

	auto result = output;
	for (size_t i = 0; i < unit.sub_type_count; ++i)
		set_coupled_member(result, unit.sub_types[i], first_entry_of_type(source, unit.sub_types[i]), input.rec_type);
	set_coupled_flag_bits(result, unit, flag_bits_of(source, unit));
	return result;
}

static size_t effect_list_source_index(const std::vector<std::vector<std::string>> & version_lists)
{
	for (size_t version_idx = version_lists.size() - 1; version_idx > 0; --version_idx)
	{
		if (version_lists[version_idx] != version_lists.front())
			return version_idx;
	}

	return 0;
}

static sub_record_sequence_t apply_effect_cost(
    const std::vector<std::string> & versions,
    const sub_record_sequence_t & output,
    const effect_cost_field_t & cost_field)
{
	std::vector<std::vector<std::string>> version_effects;
	for (const auto & content : versions)
		version_effects.push_back(sub_record_merge_t::collect_enam_data(sub_record_merge_t::parse_sub_records(content)));

	const auto source_idx = effect_list_source_index(version_effects);
	if (source_idx == 0)
		return output;

	const auto source = first_entry_of_type(sub_record_merge_t::parse_sub_records(versions[source_idx]), cost_field.sub_type);
	auto result = output;
	const auto target = std::find_if(result.begin(), result.end(), [&](const sub_record_entry_t & entry) { return entry.type == cost_field.sub_type; });
	if (!source || target == result.end())
		return output;
	if (source->data.size() < cost_field.offset + cost_field.size || target->data.size() < cost_field.offset + cost_field.size)
		return output;

	target->data.replace(cost_field.offset, cost_field.size, source->data, cost_field.offset, cost_field.size);
	return result;
}

merge_result_t sub_record_merge_t::merge_generic(const merge_input_t & input)
{
	const auto & versions = input.version_contents;

	if (versions.size() < 3)
		return { false, versions.back() };

	const auto & first_content = versions.front();
	const auto & winner_content = versions.back();

	const auto * behavior = find_record_behavior(input.rec_type);

	std::vector<sub_record_sequence_t> effective_versions;
	sub_record_sequence_t raw_winner;
	for (const auto & content : versions)
	{
		auto subs = filter_for_merge(parse_sub_records(content), behavior);
		raw_winner = subs;
		if (!effective_versions.empty())
			subs = fill_carried_sub_records(subs, effective_versions.back(), behavior);

		effective_versions.push_back(std::move(subs));
	}

	const auto & first_subs = effective_versions.front();
	const auto & winner_subs = effective_versions.back();
	auto output = winner_subs;

	for (const auto version_idx : version_range::intermediate_indices_descending(versions.size()))
		apply_intermediate(output, first_subs, effective_versions[version_idx], winner_subs, input.rec_type);
	apply_multi_member_carry_groups(output, { effective_versions, raw_winner, behavior, {} });

	const auto variable_size_result = merge_variable_size_phase(input, winner_subs, output);
	output = variable_size_result.output;
	if (const auto * size_linked_rule = size_linked_bit_rule_for(input.rec_type))
		output = apply_size_linked_bit(output, *size_linked_rule);
	const bool variable_size_merged = variable_size_result.merged_size_differing;

	if (is_enam_record_type(input.rec_type))
		output = merge_enam_phase(versions, output);

	if (const auto * cost_field = effect_cost_field_for(input.rec_type))
		output = apply_effect_cost(versions, output, *cost_field);

	if (const auto * coupled_unit = coupled_unit_for(input.rec_type))
		output = apply_coupled_unit(input, output, *coupled_unit);

	if (has_condition_list(input.rec_type))
		output = merge_condition_list_phase(input, output);

	if (has_single_choice(input.rec_type))
		output = merge_single_choice_phase(input, output);

	size_t keyed_list_spec_count = 0;
	const auto * keyed_list_specs = keyed_list_specs_for(input.rec_type, keyed_list_spec_count);
	for (size_t spec_idx = 0; spec_idx < keyed_list_spec_count; ++spec_idx)
	{
		const auto & spec = keyed_list_specs[spec_idx];
		if (!any_version_has_entries_of_type(input, spec.sub_type))
			continue;

		output = merge_keyed_list_phase(input, first_subs, winner_subs, output, spec);
	}

	size_t whole_list_group_count = 0;
	const auto * whole_list_groups = whole_list_groups_for(input.rec_type, whole_list_group_count);
	for (size_t group_idx = 0; group_idx < whole_list_group_count; ++group_idx)
		output = merge_whole_list_phase(input, output, whole_list_groups[group_idx]);

	if (const auto * reaction_pair = reaction_pair_for(input.rec_type))
	{
		std::vector<std::vector<keyed_item_t>> reaction_versions;
		reaction_versions.push_back(collect_faction_reactions(first_subs, *reaction_pair));
		for (size_t version_idx = 1; version_idx < versions.size(); ++version_idx)
			reaction_versions.push_back(
			    collect_faction_reactions(parse_sub_records(versions[version_idx]), *reaction_pair));

		const auto merged_reactions = keyed_list_merge(reaction_versions);
		output = replace_faction_reactions(output, merged_reactions, *reaction_pair);
	}

	const auto output_before_frmr = output;
	output = merge_frmr_groups_phase(versions, input.ref_identities, output, input.rec_type);
	const bool frmr_groups_added = output != output_before_frmr;

	const uint32_t merged_flags = record_header_flags::merge_flags(versions);
	const bool header_flags_changed = merged_flags != record_header_flags::read_flags(winner_content);

	const bool output_is_winner =
	    record_text_equality::sequences_equal_by_text(input.rec_type, { output, winner_subs });
	if (output_is_winner && !variable_size_merged && !frmr_groups_added && !header_flags_changed)
		return { false, winner_content };

	auto result = reconstruct_record(winner_content, output);
	record_header_flags::write_flags(result, merged_flags);
	return { true, result };
}

sub_record_sequence_t sub_record_merge_t::merge_enam_phase(
    const std::vector<std::string> & versions,
    const sub_record_sequence_t & output)
{
	std::vector<std::vector<std::string>> version_effects;
	for (const auto & content : versions)
		version_effects.push_back(collect_enam_data(parse_sub_records(content)));

	const auto & selected_effects = select_effect_list(version_effects);
	if (selected_effects == version_effects.back())
		return output;

	return replace_enam_entries(output, selected_effects);
}

sub_record_sequence_t sub_record_merge_t::merge_condition_list_phase(
    const merge_input_t & input,
    const sub_record_sequence_t & output)
{
	std::vector<condition_list_merge::condition_list_t> version_lists;
	for (const auto & content : input.version_contents)
		version_lists.push_back(condition_list_merge::collect_conditions(parse_sub_records(content), input.rec_type));

	const auto & selected_list = condition_list_merge::select_condition_list(version_lists);
	if (condition_list_merge::condition_lists_equal({ selected_list, version_lists.back() }))
		return output;

	return condition_list_merge::replace_conditions(output, selected_list);
}

static std::optional<sub_record_entry_t> read_single_choice(
    const sub_record_sequence_t & sequence,
    const std::string & rec_type)
{
	std::optional<sub_record_entry_t> choice;
	for (const auto & entry : sequence)
	{
		if (is_single_choice_sub_type(rec_type, entry.type))
			choice = entry;
	}

	return choice;
}

sub_record_sequence_t sub_record_merge_t::merge_single_choice_phase(
    const merge_input_t & input,
    const sub_record_sequence_t & output)
{
	std::vector<std::optional<sub_record_entry_t>> choices;
	for (const auto & content : input.version_contents)
		choices.push_back(read_single_choice(parse_sub_records(content), input.rec_type));

	auto selected = choices.front();
	for (size_t version_idx = choices.size() - 1; version_idx > 0; --version_idx)
	{
		if (choices[version_idx] != choices.front())
		{
			selected = choices[version_idx];
			break;
		}
	}

	if (selected == read_single_choice(output, input.rec_type))
		return output;

	sub_record_sequence_t result;
	for (const auto & entry : output)
	{
		if (!is_single_choice_sub_type(input.rec_type, entry.type))
			result.push_back(entry);
	}

	if (selected)
		insert_at_composition_slot(result, *selected, input.rec_type);

	return result;
}

static bool is_whole_list_member(const whole_list_group_t & group, const std::string & sub_type)
{
	for (size_t i = 0; i < group.sub_type_count; ++i)
	{
		if (sub_type == group.sub_types[i])
			return true;
	}

	return false;
}

static sub_record_sequence_t collect_whole_list(const sub_record_sequence_t & sequence, const whole_list_group_t & group)
{
	sub_record_sequence_t members;
	for (const auto & entry : sequence)
	{
		if (is_whole_list_member(group, entry.type))
			members.push_back(entry);
	}

	return members;
}

sub_record_sequence_t sub_record_merge_t::merge_whole_list_phase(
    const merge_input_t & input,
    const sub_record_sequence_t & output,
    const whole_list_group_t & group)
{
	std::vector<sub_record_sequence_t> version_lists;
	for (const auto & content : input.version_contents)
		version_lists.push_back(collect_whole_list(parse_sub_records(content), group));

	const auto * selected = &version_lists.front();
	for (size_t version_idx = version_lists.size() - 1; version_idx > 0; --version_idx)
	{
		if (!record_text_equality::sequences_equal_by_text(input.rec_type, { version_lists[version_idx], version_lists.front() }))
		{
			selected = &version_lists[version_idx];
			break;
		}
	}

	if (record_text_equality::sequences_equal_by_text(input.rec_type, { *selected, collect_whole_list(output, group) }))
		return output;

	sub_record_sequence_t result;
	std::optional<size_t> list_position;
	for (const auto & entry : output)
	{
		if (!is_whole_list_member(group, entry.type))
			result.push_back(entry);
		else if (!list_position)
			list_position = result.size();
	}

	if (selected->empty())
		return result;

	size_t first_position = 0;
	if (list_position)
	{
		first_position = *list_position;
		result.insert(result.begin() + static_cast<std::ptrdiff_t>(first_position), selected->front());
	}
	else
	{
		first_position = insert_at_composition_slot(result, selected->front(), input.rec_type);
	}

	result.insert(result.begin() + static_cast<std::ptrdiff_t>(first_position + 1), selected->begin() + 1, selected->end());
	return result;
}

sub_record_sequence_t sub_record_merge_t::merge_keyed_list_phase(
    const merge_input_t & input,
    const sub_record_sequence_t & first_subs,
    const sub_record_sequence_t & winner_subs,
    const sub_record_sequence_t & output,
    const keyed_list_spec_t & spec)
{
	const std::string sub_type = spec.sub_type;
	const auto & versions = input.version_contents;
	const auto winner_items = collect_entries_of_type(winner_subs, sub_type);

	size_t first_contributing = 1;
	for (const auto version_idx : version_range::non_first_indices_descending(versions.size()))
	{
		if (input.patch_version_indices.count(version_idx))
		{
			first_contributing = version_idx;
			break;
		}
	}

	auto to_keyed = [&spec](const std::vector<sub_record_entry_t> & items)
	{
		std::vector<keyed_item_t> result;
		std::map<std::string, size_t> occurrence_counts;
		for (const auto & item : items)
		{
			auto key = extract_keyed_list_key(item, spec);
			if (spec.key_by_occurrence)
				key += '#' + std::to_string(occurrence_counts[key]++);
			result.push_back({ key, item.data });
		}

		return result;
	};

	std::vector<std::vector<keyed_item_t>> keyed_versions;
	keyed_versions.push_back(to_keyed(collect_entries_of_type(first_subs, sub_type)));

	for (size_t version_idx = first_contributing; version_idx < versions.size(); ++version_idx)
	{
		const auto version_subs = parse_sub_records(versions[version_idx]);
		keyed_versions.push_back(to_keyed(collect_entries_of_type(version_subs, sub_type)));
	}

	const auto merged_keyed = keyed_list_merge(keyed_versions);

	std::vector<sub_record_entry_t> merged_items;
	for (const auto & item : merged_keyed)
		merged_items.push_back({ sub_type, item.data });

	if (merged_items != winner_items)
		return replace_entries_of_type(output, merged_items, sub_type, input.rec_type);

	return output;
}
