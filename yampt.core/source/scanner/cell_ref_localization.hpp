#pragma once

#include "frmr_resolution.hpp"
#include "merge_patch_store.hpp"
#include <functional>
#include <string>
#include <vector>

namespace cell_ref_localization {

using owner_filter_fn_t = std::function<bool(const std::string & owner_file)>;

struct localize_request_t
{
	frmr_resolution::plugin_ref_t source;
	const std::string & content;
	std::vector<std::string> & active_masters;
	const owner_filter_fn_t & is_owner_excluded;
};

struct rebase_request_t
{
	merge_patch_store_t & active_store;
	std::vector<std::string> & active_masters;
	const std::vector<std::string> & new_masters;
};

// Rewrites the master byte of every placed reference in the CELL content to a master number of the active plugin,
// appending a missing owner to active_masters. References of an excluded owner are removed with their span.
std::string localize_refs(const localize_request_t & request);

std::vector<std::string> active_ref_owner_files(
    const merge_patch_store_t & active_store,
    const frmr_resolution::plugin_ref_t & active_plugin);

void rebase_active_masters(const rebase_request_t & request);

} // namespace cell_ref_localization
