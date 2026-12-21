#include "other_dictionary_rows.hpp"

namespace other_dictionary_rows {

std::vector<table_row_t> build(const std::vector<other_dictionary_t> & others, const table_filter_params_t & params)
{
	std::vector<table_row_t> rows;
	if (!params.search.has_query())
		return rows;

	for (const auto & other : others)
	{
		auto result = build_filtered_rows(*other.records, params);
		for (auto & row : result.rows)
		{
			row.source_path = other.source_path;
			rows.push_back(std::move(row));
		}
	}
	return rows;
}

} // namespace other_dictionary_rows
