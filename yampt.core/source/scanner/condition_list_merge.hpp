#pragma once
#include "record_text_equality.hpp"
#include "sub_record_merge.hpp"
#include <string>
#include <vector>

namespace condition_list_merge {

struct condition_list_t
{
	std::string record_type;
	sub_record_sequence_t entries;
	size_t insert_position = 0;
};

condition_list_t collect_conditions(const sub_record_sequence_t & sequence, const std::string & record_type);
bool condition_lists_equal(const value_pair_t<condition_list_t> & lists);
const condition_list_t & select_condition_list(const std::vector<condition_list_t> & version_lists);
sub_record_sequence_t replace_conditions(const sub_record_sequence_t & output, const condition_list_t & selected);

} // namespace condition_list_merge
