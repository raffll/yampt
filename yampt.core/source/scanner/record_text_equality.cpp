#include "record_text_equality.hpp"
#include "../decoder/sub_record_schema.hpp"
#include <string_view>

static constexpr size_t record_header_size = record_layout::header_size;
static constexpr size_t record_size_field_offset = record_layout::size_field_offset;
static constexpr size_t record_size_field_length = record_layout::size_field_length;

static std::string_view text_without_trailing_nulls(const std::string & data)
{
	const auto last_text_char = data.find_last_not_of('\0');
	if (last_text_char == std::string::npos)
		return {};

	return std::string_view(data).substr(0, last_text_char + 1);
}

static bool headers_equal_ignoring_size(const std::string & left, const std::string & right)
{
	if (left.size() < record_header_size || right.size() < record_header_size)
		return left == right;

	const std::string_view left_view(left);
	const std::string_view right_view(right);
	const auto after_size_field = record_size_field_offset + record_size_field_length;

	return left_view.substr(0, record_size_field_offset) == right_view.substr(0, record_size_field_offset) &&
	       left_view.substr(after_size_field, record_header_size - after_size_field) ==
	           right_view.substr(after_size_field, record_header_size - after_size_field);
}

bool record_text_equality::is_text_sub_record(const std::string & rec_type, const std::string & sub_type)
{
	const auto * schema = find_largest_schema(rec_type, sub_type);
	if (schema == nullptr || schema->field_count != 1)
		return false;

	return schema->fields[0].type == field_type_t::string_var;
}

bool record_text_equality::entries_equal_by_text(
    const std::string & rec_type,
    const value_pair_t<sub_record_entry_t> & entries)
{
	if (entries.left.type != entries.right.type)
		return false;

	if (entries.left.data == entries.right.data)
		return true;

	if (!is_text_sub_record(rec_type, entries.left.type))
		return false;

	return text_without_trailing_nulls(entries.left.data) == text_without_trailing_nulls(entries.right.data);
}

bool record_text_equality::sequences_equal_by_text(
    const std::string & rec_type,
    const value_pair_t<sub_record_sequence_t> & sequences)
{
	if (sequences.left.size() != sequences.right.size())
		return false;

	for (size_t position = 0; position < sequences.left.size(); ++position)
	{
		const value_pair_t<sub_record_entry_t> entries { sequences.left[position], sequences.right[position] };
		if (!entries_equal_by_text(rec_type, entries))
			return false;
	}

	return true;
}

bool record_text_equality::records_equal_by_text(
    const std::string & rec_type,
    const value_pair_t<std::string> & contents)
{
	if (contents.left == contents.right)
		return true;

	if (!headers_equal_ignoring_size(contents.left, contents.right))
		return false;

	const auto left_sequence = sub_record_merge_t::parse_sub_records(contents.left);
	const auto right_sequence = sub_record_merge_t::parse_sub_records(contents.right);

	return sequences_equal_by_text(rec_type, { left_sequence, right_sequence });
}
