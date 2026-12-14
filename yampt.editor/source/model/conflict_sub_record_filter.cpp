#include "conflict_sub_record_filter.hpp"

namespace conflict_sub_record_filter {

enum class hidden_row_t
{
	keep,
	omit
};

struct filter_rule_t
{
	const char * record_type;
	const char * sub_type;
	bool nav_tree_filter_t::filter_state_t::* show_flag;
	hidden_row_t hidden_row;
};

static constexpr filter_rule_t filter_rules[] = {
	{ "CELL", "NAM0", &nav_tree_filter_t::filter_state_t::show_cell_nam0_conflicts, hidden_row_t::omit },
	{ "LTEX", "INTV", &nav_tree_filter_t::filter_state_t::show_ltex_intv_conflicts, hidden_row_t::keep },
};

display_scope_t scope_for(const nav_tree_filter_t::filter_state_t & state)
{
	display_scope_t scope;
	for (const auto & rule : filter_rules)
	{
		if (state.*rule.show_flag)
			continue;

		scope.ignored.insert({ rule.record_type, rule.sub_type });
		if (rule.hidden_row == hidden_row_t::omit)
			scope.omitted_rows.insert({ rule.record_type, rule.sub_type });
	}

	return scope;
}

} // namespace conflict_sub_record_filter
