#pragma once
#include "merge_exclusions.hpp"
#include <string>
#include <vector>

enum class exclusion_reason_t
{
	rule_file,
	rule_record_id,
	rule_record_type,
	rule_sub_record
};

struct exclusion_hit_t
{
	exclusion_reason_t reason = exclusion_reason_t::rule_record_id;
	std::string rule_target;
};

struct exclusion_mark_t
{
	std::vector<exclusion_hit_t> hits;

	bool is_marked() const
	{
		return !hits.empty();
	}
};

namespace merged_patch_exclusion {
exclusion_mark_t plugin_mark(const merge_exclusions_t & exclusions, const std::string & filename);
exclusion_mark_t record_type_mark(const merge_exclusions_t & exclusions, const std::string & rec_type);
exclusion_mark_t record_mark(
    const merge_exclusions_t & exclusions,
    const std::string & rec_type,
    const std::string & record_id);
exclusion_mark_t sub_record_mark(
    const merge_exclusions_t & exclusions,
    const std::string & rec_type,
    const std::string & sub_type);
} // namespace merged_patch_exclusion
