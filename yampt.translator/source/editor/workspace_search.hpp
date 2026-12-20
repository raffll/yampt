#pragma once
#include "../model/row_source.hpp"
#include "../model/table_row.hpp"
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace workspace_search {
struct match_range_t
{
	size_t byte_offset = 0;
	size_t byte_length = 0;
};

struct searchable_document_t
{
	std::string document_path;
	std::vector<table_row_t> rows;
};

struct search_query_t
{
	std::string phrase;
	size_t max_hit_count = 0;
};

struct search_hit_t
{
	std::string document_path;
	table_row_t row;
};

struct search_result_t
{
	std::vector<search_hit_t> hits;
	bool truncated = false;
};

std::vector<match_range_t> find_match_ranges(std::string_view text, std::string_view phrase);
search_result_t search_documents(const std::vector<searchable_document_t> & documents, const search_query_t & query);
int find_row_index(const row_source_t & rows, const table_row_t & wanted);
} // namespace workspace_search