#include "workspace_search.hpp"
#include <utility/string_utils.hpp>

namespace workspace_search {
namespace {
std::vector<std::string> lower_characters(std::string_view text)
{
	auto characters = string_utils::split_utf8_characters(text);
	for (auto & character : characters)
		character = string_utils::to_lower_utf8(character);
	return characters;
}

size_t byte_length_of(const std::vector<std::string> & characters, size_t first, size_t count)
{
	size_t length = 0;
	for (size_t index = first; index < first + count; ++index)
		length += characters[index].size();
	return length;
}

bool row_contains_phrase(const table_row_t & row, const std::string & lower_phrase)
{
	for (const auto * text : { &row.key_text, &row.old_text, &row.new_text })
	{
		if (string_utils::to_lower_utf8(*text).find(lower_phrase) != std::string::npos)
			return true;
	}
	return false;
}
} // namespace

std::vector<match_range_t> find_match_ranges(std::string_view text, std::string_view phrase)
{
	std::vector<match_range_t> ranges;
	if (phrase.empty())
		return ranges;
	const auto text_characters = string_utils::split_utf8_characters(text);
	const auto lower_text = lower_characters(text);
	const auto lower_phrase = lower_characters(phrase);
	size_t byte_offset = 0;
	size_t position = 0;
	while (position + lower_phrase.size() <= lower_text.size())
	{
		const auto window_begin = lower_text.begin() + static_cast<std::ptrdiff_t>(position);
		if (!std::equal(lower_phrase.begin(), lower_phrase.end(), window_begin))
		{
			byte_offset += text_characters[position].size();
			++position;
			continue;
		}
		const auto match_length = byte_length_of(text_characters, position, lower_phrase.size());
		ranges.push_back({ byte_offset, match_length });
		byte_offset += match_length;
		position += lower_phrase.size();
	}
	return ranges;
}

search_result_t search_documents(const std::vector<searchable_document_t> & documents, const search_query_t & query)
{
	search_result_t result;
	if (query.phrase.empty())
		return result;
	const auto lower_phrase = string_utils::to_lower_utf8(query.phrase);
	for (const auto & document : documents)
	{
		for (const auto & row : document.rows)
		{
			if (!row_contains_phrase(row, lower_phrase))
				continue;

			if (result.hits.size() >= query.max_hit_count)
			{
				result.truncated = true;
				return result;
			}
			result.hits.push_back({ document.document_path, row });
		}
	}
	return result;
}

int find_row_index(const row_source_t & rows, const table_row_t & wanted)
{
	for (int index = 0; index < rows.row_count(); ++index)
	{
		const auto * candidate = rows.row_at(index);
		if (candidate->type == wanted.type && candidate->record_index == wanted.record_index)
			return index;
	}
	return -1;
}
} // namespace workspace_search