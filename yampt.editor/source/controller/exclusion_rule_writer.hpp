#pragma once
#include <scanner/merge_exclusions.hpp>
#include <cstddef>
class settings_store_t;
namespace exclusion_rule_writer {
struct rule_change_t
{
	exclude_rule_t exclusion_rule;
	bool add_rule = true;
};
std::size_t apply_change(settings_store_t & settings, const rule_change_t & change);
}
