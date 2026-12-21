#pragma once

#include "../model/table_row.hpp"
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

enum class search_column_t
{
	key,
	original,
	translation
};

struct match_range_t
{
	size_t byte_offset = 0;
	size_t byte_length = 0;
};

class row_filter_t
{
public:
	struct config_t
	{
		std::string query;
		bool case_sensitive = false;
		bool regex_mode = false;
		std::set<search_column_t> columns = { search_column_t::key,
			                                  search_column_t::original,
			                                  search_column_t::translation };
	};

	void set_config(const config_t & cfg);
	bool matches(const table_row_t & row) const;
	bool has_query() const;
	bool searches_column(search_column_t column) const;
	std::vector<match_range_t> match_ranges(std::string_view text) const;

private:
	std::vector<match_range_t> literal_match_ranges(std::string_view text) const;
	std::vector<match_range_t> regex_match_ranges(std::string_view text) const;

	config_t m_config;
	std::string m_query_lower;
	std::optional<std::regex> m_compiled_regex;
};
