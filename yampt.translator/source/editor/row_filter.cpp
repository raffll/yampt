#include "row_filter.hpp"
#include <utility/string_utils.hpp>
#include <algorithm>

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

std::vector<match_range_t> case_sensitive_ranges(std::string_view text, std::string_view query)
{
	std::vector<match_range_t> ranges;
	size_t position = text.find(query);
	while (position != std::string_view::npos)
	{
		ranges.push_back({ position, query.size() });
		position = text.find(query, position + query.size());
	}
	return ranges;
}

std::vector<match_range_t> case_insensitive_ranges(std::string_view text, std::string_view query)
{
	std::vector<match_range_t> ranges;
	const auto text_characters = string_utils::split_utf8_characters(text);
	const auto lower_text = lower_characters(text);
	const auto lower_query = lower_characters(query);
	size_t byte_offset = 0;
	size_t position = 0;
	while (position + lower_query.size() <= lower_text.size())
	{
		const auto window_begin = lower_text.begin() + static_cast<std::ptrdiff_t>(position);
		if (!std::equal(lower_query.begin(), lower_query.end(), window_begin))
		{
			byte_offset += text_characters[position].size();
			++position;
			continue;
		}

		const auto match_length = byte_length_of(text_characters, position, lower_query.size());
		ranges.push_back({ byte_offset, match_length });
		byte_offset += match_length;
		position += lower_query.size();
	}
	return ranges;
}

} // namespace

void row_filter_t::set_config(const config_t & cfg)
{
	m_config = cfg;
	m_compiled_regex = std::nullopt;
	m_query_lower = cfg.case_sensitive ? cfg.query : string_utils::to_lower_utf8(cfg.query);

	if (!m_config.regex_mode || m_config.query.empty())
		return;

	try
	{
		auto flags = std::regex_constants::ECMAScript;
		if (!m_config.case_sensitive)
			flags |= std::regex_constants::icase;

		m_compiled_regex = std::regex(m_config.query, flags);
	}
	catch (const std::regex_error &)
	{}
}

bool row_filter_t::has_query() const
{
	return !m_config.query.empty();
}

bool row_filter_t::searches_column(search_column_t column) const
{
	return m_config.columns.count(column) > 0;
}

std::vector<match_range_t> row_filter_t::match_ranges(std::string_view text) const
{
	if (m_config.query.empty())
		return {};

	if (m_config.regex_mode)
		return regex_match_ranges(text);

	return literal_match_ranges(text);
}

std::vector<match_range_t> row_filter_t::literal_match_ranges(std::string_view text) const
{
	if (m_config.case_sensitive)
		return case_sensitive_ranges(text, m_config.query);

	return case_insensitive_ranges(text, m_config.query);
}

std::vector<match_range_t> row_filter_t::regex_match_ranges(std::string_view text) const
{
	std::vector<match_range_t> ranges;
	if (!m_compiled_regex)
		return ranges;

	const std::string subject(text);
	std::sregex_iterator it_match(subject.begin(), subject.end(), *m_compiled_regex);
	for (const std::sregex_iterator it_end; it_match != it_end; ++it_match)
	{
		if (it_match->length() == 0)
			continue;

		ranges.push_back({ static_cast<size_t>(it_match->position()), static_cast<size_t>(it_match->length()) });
	}
	return ranges;
}

bool row_filter_t::matches(const table_row_t & row) const
{
	if (m_config.query.empty())
		return true;

	auto test_column = [&](search_column_t col) -> const std::string *
	{
		switch (col)
		{
		case search_column_t::key:
			return &row.key_text;
		case search_column_t::original:
			return &row.old_text;
		case search_column_t::translation:
			return &row.new_text;
		}
		return nullptr;
	};

	if (m_config.regex_mode)
	{
		if (!m_compiled_regex)
			return false;

		for (const auto & col : m_config.columns)
		{
			const auto * text = test_column(col);
			if (!text)
				continue;

			try
			{
				if (std::regex_search(*text, *m_compiled_regex))
					return true;
			}
			catch (const std::regex_error &)
			{}
		}
		return false;
	}

	const auto & query = m_query_lower;

	for (const auto & col : m_config.columns)
	{
		const auto * text = test_column(col);
		if (!text)
			continue;

		const auto haystack = m_config.case_sensitive ? *text : string_utils::to_lower_utf8(*text);
		if (haystack.find(query) != std::string::npos)
			return true;
	}

	return false;
}
