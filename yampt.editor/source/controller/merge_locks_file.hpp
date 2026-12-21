#pragma once

#include <scanner/merge_patch_store.hpp>
#include <string>
#include <vector>

namespace merge_locks_file {

std::string path_in_directory(const std::string & output_directory);
void save(const std::string & path, const std::vector<merge_lock_t> & locks);
std::vector<merge_lock_t> load(const std::string & path);

} // namespace merge_locks_file
