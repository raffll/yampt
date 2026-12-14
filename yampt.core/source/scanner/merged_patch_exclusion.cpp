#include "merged_patch_exclusion.hpp"
#include "../utility/string_utils.hpp"

namespace merged_patch_exclusion {
exclusion_mark_t plugin_mark(const merge_exclusions_t & exclusions, const std::string & filename)
{
	exclusion_mark_t mark;
	const auto lowered = string_utils::to_lower(filename);
	for (const auto & rule : exclusions.rules())
	{
		if (rule.kind == exclude_kind_t::file && string_utils::to_lower(rule.target) == lowered)
			mark.hits.push_back({ exclusion_reason_t::rule_file, rule.target });
	}
	return mark;
}

exclusion_mark_t record_type_mark(const merge_exclusions_t & exclusions, const std::string & rec_type)
{
	exclusion_mark_t mark;
	if (exclusions.is_type_excluded(rec_type))
		mark.hits.push_back({ exclusion_reason_t::rule_record_type, rec_type });
	return mark;
}

exclusion_mark_t record_mark(
    const merge_exclusions_t & exclusions,
    const std::string & rec_type,
    const std::string & record_id)
{
	auto mark = record_type_mark(exclusions, rec_type);
	for (const auto & pattern : exclusions.matching_id_patterns(record_id))
		mark.hits.push_back({ exclusion_reason_t::rule_record_id, pattern });
	return mark;
}

exclusion_mark_t sub_record_mark(
    const merge_exclusions_t & exclusions,
    const std::string & rec_type,
    const std::string & sub_type)
{
	exclusion_mark_t mark;
	const auto target = rec_type + ":" + sub_type;
	for (const auto & rule : exclusions.rules())
	{
		if (rule.kind == exclude_kind_t::sub_record && rule.target == target)
			mark.hits.push_back({ exclusion_reason_t::rule_sub_record, target });
	}
	return mark;
}
} // namespace merged_patch_exclusion
