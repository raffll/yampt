#pragma once

#include "../patcher/patch_builder.hpp"
#include "../session/plugin_session.hpp"
#include <scanner/merge_exclusions.hpp>
#include <scanner/plugin_scan.hpp>
#include <string>
#include <vector>

struct editor_settings_t;

namespace save_target {

std::string relative_output_directory(plugin_session_t::load_source_t load_source, const editor_settings_t & settings);
std::string output_directory(const std::string & load_base_path, const std::string & relative_directory);
std::string output_path(const plugin_scan_t & scan, const std::string & output_directory_path);
patch_builder_t::master_entry_t master_entry_for_plugin(const plugin_scan_t & scan, int plugin_idx);
std::vector<patch_builder_t::master_entry_t> master_list(
    const plugin_scan_t & scan,
    const merge_exclusions_t & exclusions);

} // namespace save_target
