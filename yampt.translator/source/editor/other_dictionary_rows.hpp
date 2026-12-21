#pragma once
#include "../model/table_builder.hpp"
#include <utility/domain_types.hpp>
#include <string>
#include <vector>

struct other_dictionary_t
{
	std::string source_path;
	const dict_t * records = nullptr;
};

namespace other_dictionary_rows {

std::vector<table_row_t> build(const std::vector<other_dictionary_t> & others, const table_filter_params_t & params);

} // namespace other_dictionary_rows
