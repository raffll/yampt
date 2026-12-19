#include "exclusion_rule_writer.hpp"
#include <algorithm>
#include <settings_store.hpp>
namespace exclusion_rule_writer {
std::size_t apply_change(settings_store_t & settings, const rule_change_t & change)
{
	auto rules = merge_exclusions_t::parse(settings.merge_excludes());
	const auto & rule = change.exclusion_rule;
	if (change.add_rule)
	{
		const bool present =
		    std::any_of(rules.begin(), rules.end(), [&rule](const exclude_rule_t & other) { return other == rule; });
		if (!present)
			rules.push_back(rule);
	}
	else
	{
		rules.erase(std::remove(rules.begin(), rules.end(), rule), rules.end());
	}
	settings.set_merge_excludes(merge_exclusions_t::serialize(rules));
	settings.sync();
	return rules.size();
}
}
