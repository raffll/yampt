#pragma once
#include "conflict_enums.hpp"
#include <set>
#include <string>
#include <utility>
#include <vector>

inline const std::string non_existent_value { "\x00_NE", 4 };

struct conflict_policy_t
{
	bool skip_non_existent = false;
};

using sub_record_key_t = std::pair<std::string, std::string>;
using sub_record_key_set_t = std::set<sub_record_key_t>;

namespace record_conflict {

conflict_all_t compute_conflict_all(const std::vector<std::string> & values);
conflict_all_t compute_conflict_all_skip_empty(const std::vector<std::string> & values);
std::vector<conflict_this_t> compute_conflict_this(const std::vector<std::string> & values);
std::vector<conflict_this_t> compute_conflict_this_skip_empty(const std::vector<std::string> & values);
std::vector<conflict_this_t> combine_worst_this(
    size_t version_count,
    const std::vector<std::vector<conflict_this_t>> & per_slot_this);
conflict_policy_t find_conflict_policy(const std::string & record_type, const std::string & sub_type);
std::set<std::string> changed_record_types(const sub_record_key_set_t & before, const sub_record_key_set_t & after);

} // namespace record_conflict
