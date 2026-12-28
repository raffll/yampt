#include "merge_patch_ops.hpp"
#include <algorithm>
#include <cstring>
#include <optional>
#include <set>

static std::string record_type_of(const std::string & content)
{
	constexpr size_t record_type_size = 4;
	return content.substr(0, std::min(content.size(), record_type_size));
}

static size_t insert_group_member(
    sub_record_sequence_t & merge_subs,
    const sub_record_entry_t & entry,
    const std::set<std::string> & group_types,
    const std::string & rec_type)
{
	const auto last_same_type =
	    std::find_if(merge_subs.rbegin(), merge_subs.rend(), [&](const sub_record_entry_t & existing) {
		return existing.type == entry.type;
	});
	if (last_same_type == merge_subs.rend())
		return sub_record_merge_t::insert_at_composition_slot(merge_subs, entry, rec_type);

	const auto & composition = record_composition(rec_type);
	const auto entry_slot = sub_record_merge_t::composition_slot(rec_type, entry.type);
	const auto continues_group = [&](const std::string & sub_type)
	{
		if (group_types.contains(sub_type))
			return true;
		const auto slot = sub_record_merge_t::composition_slot(rec_type, sub_type);
		return entry_slot && slot && *slot > *entry_slot && composition[*slot].kind == sub_record_kind_t::repeatable;
	};

	auto position = static_cast<size_t>(std::distance(merge_subs.begin(), last_same_type.base()));
	while (position < merge_subs.size() && merge_subs[position].type != entry.type &&
	       continues_group(merge_subs[position].type))
		++position;
	merge_subs.insert(merge_subs.begin() + static_cast<std::ptrdiff_t>(position), entry);
	return position;
}

patch_result_t merge_patch_ops_t::patch_sub_record(
    const std::string & merge_content,
    const std::string & source_content,
    const std::string & sub_type,
    int binary_idx)
{
	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	if (binary_idx < 0 || binary_idx >= static_cast<int>(source_subs.size()))
		return { false, {}, "binary_idx out of range" };

	const auto & source_sub = source_subs[binary_idx];

	bool is_multi_occurrence = is_content_matched_type(sub_type);

	if (is_multi_occurrence)
	{
		for (const auto & existing : merge_subs)
		{
			if (existing.type == sub_type && existing.data == source_sub.data)
				return { true, merge_content, sub_type };
		}

		sub_record_merge_t::insert_at_composition_slot(merge_subs, source_sub, record_type_of(merge_content));
	}
	else
	{
		int source_occurrence = 0;
		for (int s = 0; s < binary_idx; ++s)
		{
			if (source_subs[s].type == sub_type)
				++source_occurrence;
		}

		const auto merge_idx = sub_record_merge_t::find_by_type_and_occurrence(merge_subs, sub_type, source_occurrence);
		if (merge_idx >= 0)
		{
			merge_subs[merge_idx].data = source_sub.data;
		}
		else
		{
			sub_record_merge_t::insert_at_composition_slot(merge_subs, source_sub, record_type_of(merge_content));
		}
	}

	auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	return { true, std::move(patched), sub_type };
}

bool merge_patch_ops_t::is_content_matched_type(const std::string & sub_type)
{
	return sub_type == "NPCS" || sub_type == "NPCO";
}

patch_result_t merge_patch_ops_t::patch_group(
    const std::string & merge_content,
    const std::string & source_content,
    const std::vector<std::pair<std::string, int>> & group_binary_indices)
{
	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);
	const auto rec_type = record_type_of(merge_content);
	std::set<std::string> group_types;
	for (const auto & member : group_binary_indices)
		group_types.insert(member.first);
	std::optional<size_t> previous_member;

	for (const auto & [child_sub_type, child_binary_idx] : group_binary_indices)
	{
		if (child_binary_idx < 0 || child_binary_idx >= static_cast<int>(source_subs.size()))
			continue;

		const auto & source_sub = source_subs[child_binary_idx];
		int source_occurrence = 0;
		for (int s = 0; s < child_binary_idx; ++s)
		{
			if (source_subs[s].type == child_sub_type)
				++source_occurrence;
		}

		const auto merge_idx =
		    sub_record_merge_t::find_by_type_and_occurrence(merge_subs, child_sub_type, source_occurrence);
		if (merge_idx >= 0)
		{
			merge_subs[merge_idx].data = source_sub.data;
			previous_member = static_cast<size_t>(merge_idx);
		}
		else if (previous_member)
		{
			previous_member = *previous_member + 1;
			merge_subs.insert(merge_subs.begin() + static_cast<std::ptrdiff_t>(*previous_member), source_sub);
		}
		else
		{
			previous_member = insert_group_member(merge_subs, source_sub, group_types, rec_type);
		}
	}

	auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	return { true, std::move(patched), "group" };
}

patch_result_t merge_patch_ops_t::patch_field(
    const std::string & merge_content,
    const std::string & source_content,
    const std::string & record_type,
    const std::string & sub_type,
    size_t sub_size,
    int binary_idx,
    int field_idx)
{
	const auto * schema = find_schema(record_type, sub_type, sub_size);
	if (!schema)
		return { false, {}, "no schema found" };

	if (field_idx < 0 || field_idx >= static_cast<int>(schema->field_count))
		return { false, {}, "field_idx out of range" };

	const auto & field = schema->fields[field_idx];

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	if (binary_idx < 0 || binary_idx >= static_cast<int>(source_subs.size()))
		return { false, {}, "binary_idx out of range" };

	int source_occurrence = 0;
	for (int s = 0; s < binary_idx; ++s)
	{
		if (source_subs[s].type == sub_type)
			++source_occurrence;
	}

	const auto merge_idx = sub_record_merge_t::find_by_type_and_occurrence(merge_subs, sub_type, source_occurrence);
	if (merge_idx < 0)
	{
		sub_record_merge_t::insert_at_composition_slot(merge_subs, source_subs[binary_idx], record_type);
	}
	else if (field.type == field_type_t::bool_bit)
	{
		const auto & source_data = source_subs[binary_idx].data;
		auto & merge_data = merge_subs[merge_idx].data;

		if (field.offset >= source_data.size() || field.offset >= merge_data.size())
			return { false, {}, "data too small for bit field" };

		const unsigned char bit_mask = static_cast<unsigned char>(1u << (field.size % 8));

		if (static_cast<unsigned char>(source_data[field.offset]) & bit_mask)
			merge_data[field.offset] =
			    static_cast<char>(static_cast<unsigned char>(merge_data[field.offset]) | bit_mask);
		else
			merge_data[field.offset] =
			    static_cast<char>(static_cast<unsigned char>(merge_data[field.offset]) & ~bit_mask);
	}
	else if (field.size == 0)
	{
		const auto & source_data = source_subs[binary_idx].data;
		auto & merge_data = merge_subs[merge_idx].data;

		if (field.offset > source_data.size() || field.offset > merge_data.size())
			return { false, {}, "data too small for field" };

		merge_data.resize(field.offset);
		merge_data.append(source_data, field.offset, std::string::npos);
	}
	else
	{
		const auto & source_data = source_subs[binary_idx].data;
		auto & merge_data = merge_subs[merge_idx].data;

		if (field.offset + field.size > source_data.size())
			return { false, {}, "source data too small for field" };

		if (field.offset + field.size > merge_data.size())
			return { false, {}, "merge data too small for field" };

		std::memcpy(&merge_data[field.offset], &source_data[field.offset], field.size);
	}

	auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	return { true, std::move(patched), std::string(field.name) };
}

patch_result_t merge_patch_ops_t::patch_bit(
    const std::string & merge_content,
    const std::string & source_content,
    const bit_patch_params_t & params)
{
	const auto * schema = find_schema(params.record_type, params.sub_type, params.sub_size);
	if (!schema)
		return { false, {}, "no schema found" };

	if (params.field_idx < 0 || params.field_idx >= static_cast<int>(schema->field_count))
		return { false, {}, "field_idx out of range" };

	const auto & field = schema->fields[params.field_idx];
	if (params.bit_index < 0 || params.bit_index >= static_cast<int>(field.size) * 8)
		return { false, {}, "bit_index out of range" };

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	if (params.binary_idx < 0 || params.binary_idx >= static_cast<int>(source_subs.size()))
		return { false, {}, "binary_idx out of range" };

	int source_occurrence = 0;
	for (int s = 0; s < params.binary_idx; ++s)
	{
		if (source_subs[s].type == params.sub_type)
			++source_occurrence;
	}

	const auto merge_idx =
	    sub_record_merge_t::find_by_type_and_occurrence(merge_subs, params.sub_type, source_occurrence);
	if (merge_idx < 0)
	{
		merge_subs.push_back(source_subs[params.binary_idx]);
		auto appended = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
		return { true, std::move(appended), std::string(field.name) };
	}

	const auto & source_data = source_subs[params.binary_idx].data;
	auto & merge_data = merge_subs[merge_idx].data;

	const size_t byte_offset = field.offset + static_cast<size_t>(params.bit_index) / 8;
	const unsigned char bit_mask = static_cast<unsigned char>(1u << (params.bit_index % 8));

	if (byte_offset >= source_data.size() || byte_offset >= merge_data.size())
		return { false, {}, "data too small for bit" };

	if (static_cast<unsigned char>(source_data[byte_offset]) & bit_mask)
		merge_data[byte_offset] = static_cast<char>(static_cast<unsigned char>(merge_data[byte_offset]) | bit_mask);
	else
		merge_data[byte_offset] = static_cast<char>(static_cast<unsigned char>(merge_data[byte_offset]) & ~bit_mask);

	auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);
	return { true, std::move(patched), std::string(field.name) };
}

std::string merge_patch_ops_t::extract_sub_type_from_field_name(const std::string & field_name)
{
	if (field_name.size() < 4)
		return {};

	auto space_pos = field_name.find(' ');
	if (space_pos == std::string::npos)
		return field_name.substr(0, 4);

	return field_name.substr(0, space_pos);
}
