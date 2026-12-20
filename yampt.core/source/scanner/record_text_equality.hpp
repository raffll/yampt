#pragma once
#include "sub_record_merge.hpp"
#include <string>

template <typename value_t>
struct value_pair_t
{
	const value_t & left;
	const value_t & right;
};

namespace record_text_equality {

bool is_text_sub_record(const std::string & rec_type, const std::string & sub_type);
bool entries_equal_by_text(const std::string & rec_type, const value_pair_t<sub_record_entry_t> & entries);
bool sequences_equal_by_text(const std::string & rec_type, const value_pair_t<sub_record_sequence_t> & sequences);
bool records_equal_by_text(const std::string & rec_type, const value_pair_t<std::string> & contents);

} // namespace record_text_equality
