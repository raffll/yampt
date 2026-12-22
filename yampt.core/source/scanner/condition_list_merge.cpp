#include "condition_list_merge.hpp"
#include "../decoder/sub_record_schema.hpp"
#include "../utility/record_behavior.hpp"
#include <string_view>

namespace condition_list_merge {

static std::string_view text_without_trailing_nulls(const std::string & data)
{
	const auto last_text_char = data.find_last_not_of('\0');
	if (last_text_char == std::string::npos)
		return {};

	return std::string_view(data).substr(0, last_text_char + 1);
}

static bool condition_entries_equal(const std::string & record_type, const value_pair_t<sub_record_entry_t> & entries)
{
	if (entries.left.type != entries.right.type)
		return false;

	if (entries.left.data == entries.right.data)
		return true;

	if (!is_condition_list_text_sub_type(record_type, entries.left.type))
		return false;

	return text_without_trailing_nulls(entries.left.data) == text_without_trailing_nulls(entries.right.data);
}

condition_list_t collect_conditions(const sub_record_sequence_t & sequence, const std::string & record_type)
{
	condition_list_t result;
	result.record_type = record_type;

	size_t other_count = 0;
	for (const auto & entry : sequence)
	{
		if (!is_condition_list_sub_type(record_type, entry.type))
		{
			++other_count;

			continue;
		}

		if (result.entries.empty())
			result.insert_position = other_count;

		result.entries.push_back(entry);
	}

	return result;
}

bool condition_lists_equal(const value_pair_t<condition_list_t> & lists)
{
	if (lists.left.entries.size() != lists.right.entries.size())
		return false;

	for (size_t position = 0; position < lists.left.entries.size(); ++position)
	{
		const value_pair_t<sub_record_entry_t> entries { lists.left.entries[position], lists.right.entries[position] };
		if (!condition_entries_equal(lists.left.record_type, entries))
			return false;
	}

	return true;
}

const condition_list_t & select_condition_list(const std::vector<condition_list_t> & version_lists)
{
	for (size_t version_idx = version_lists.size() - 1; version_idx > 0; --version_idx)
	{
		if (!condition_lists_equal({ version_lists[version_idx], version_lists.front() }))
			return version_lists[version_idx];
	}

	return version_lists.front();
}

static bool follows_condition_slot(const std::string & record_type, const std::string & sub_type)
{
	bool past_conditions = false;
	for (const auto & composed : record_composition(record_type))
	{
		if (is_condition_list_sub_type(record_type, composed.sub_type))
		{
			past_conditions = true;
			continue;
		}

		if (past_conditions && sub_type == composed.sub_type)
			return true;
	}

	return false;
}

static sub_record_sequence_t insert_at_composition_slot(const sub_record_sequence_t & output, const condition_list_t & selected)
{
	sub_record_sequence_t result;
	bool inserted = false;
	for (const auto & entry : output)
	{
		if (!inserted && follows_condition_slot(selected.record_type, entry.type))
		{
			result.insert(result.end(), selected.entries.begin(), selected.entries.end());
			inserted = true;
		}
		result.push_back(entry);
	}

	if (!inserted)
		result.insert(result.end(), selected.entries.begin(), selected.entries.end());

	return result;
}

sub_record_sequence_t replace_conditions(const sub_record_sequence_t & output, const condition_list_t & selected)
{
	const auto current = collect_conditions(output, selected.record_type);
	if (current.entries.empty())
		return insert_at_composition_slot(output, selected);

	sub_record_sequence_t result;
	size_t other_count = 0;
	for (const auto & entry : output)
	{
		if (is_condition_list_sub_type(selected.record_type, entry.type))
			continue;

		if (other_count == current.insert_position)
			result.insert(result.end(), selected.entries.begin(), selected.entries.end());

		result.push_back(entry);
		++other_count;
	}

	if (other_count <= current.insert_position)
		result.insert(result.end(), selected.entries.begin(), selected.entries.end());

	return result;
}

} // namespace condition_list_merge
