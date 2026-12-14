#pragma once
#include "nav_tree_filter.hpp"
#include <scanner/record_conflict.hpp>

namespace conflict_sub_record_filter {

struct display_scope_t
{
	sub_record_key_set_t ignored;
	sub_record_key_set_t omitted_rows;

	bool operator==(const display_scope_t &) const = default;
};

display_scope_t scope_for(const nav_tree_filter_t::filter_state_t & state);

} // namespace conflict_sub_record_filter
