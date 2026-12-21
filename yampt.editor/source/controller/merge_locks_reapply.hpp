#pragma once

#include <scanner/merge_lock_set.hpp>
#include <scanner/merge_patch_store.hpp>
#include <scanner/plugin_scan.hpp>
#include <string>

namespace merge_locks_reapply {

void reapply(plugin_scan_t & scan, const merge_lock_set_t & locks);
std::string capture_content(const plugin_scan_t & scan, const merge_lock_t & lock);

} // namespace merge_locks_reapply
