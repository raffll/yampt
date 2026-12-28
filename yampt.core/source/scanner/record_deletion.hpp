#pragma once
#include "sub_record_merge.hpp"
#include <optional>
#include <string>
#include <vector>
namespace record_deletion {
bool is_deleted(const std::string & content);
bool any_deleted(const std::vector<std::string> & versions);
std::optional<size_t> latest_changer(const std::string & rec_type, const std::vector<std::string> & versions);
merge_input_t without_deleted(const merge_input_t & input);
using version_merge_t = merge_result_t (*)(const merge_input_t & input);
merge_result_t merge_as_presence_unit(const merge_input_t & input, version_merge_t merge_versions);
} // namespace record_deletion
