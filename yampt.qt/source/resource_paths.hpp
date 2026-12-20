#pragma once

#include <utility/language_config.hpp>
#include <string>

namespace resource_paths {

// Shared read-only data
// Linux: ~/.yampt/ -> /usr/share/yampt/ -> exe dir
// Windows: exe dir
std::string languages_file();
const std::vector<language_entry_t> & shipped_languages();
std::string providers_dir();
std::string dictionaries_dir();
std::string translations_dir();

// User-writable data
// Linux: ~/.yampt/
// Windows: exe dir
std::string config_dir();
std::string workspace_dir();
std::string models_dir();

} // namespace resource_paths
