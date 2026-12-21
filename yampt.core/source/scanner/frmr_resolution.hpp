#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace frmr_resolution {

// How the master byte of a placed reference resolves, following OpenMW (components/esm3/loadcell.cpp
// adjustRefNum and esmreader.cpp resolveParentFileIndices).
enum class frmr_master_state_t
{
	own,                      // master byte 0: a new reference of the plugin itself
	master,                   // names a master loaded before the plugin: a change to that master's reference
	master_not_loaded_before, // names a master that is not loaded before the plugin: OpenMW treats it as own
	invalid_master            // master byte larger than the plugin's master count: OpenMW treats it as own
};

struct frmr_master_problems_t
{
	size_t master_not_loaded_before = 0;
	size_t invalid_master = 0;
};

struct loaded_master_list_t
{
	std::string plugin_filename;
	std::vector<std::string> master_files;
};

struct master_lookup_t
{
	std::function<const std::vector<std::string> &(int plugin_idx)> master_files;
	std::function<std::string(int plugin_idx)> plugin_filename;
};

struct plugin_ref_t
{
	const master_lookup_t & lookup;
	int plugin_idx;
};

master_lookup_t make_master_lookup(const std::vector<loaded_master_list_t> & loaded_plugins);

std::vector<std::string> missing_masters(
    const std::vector<std::string> & declared_masters,
    const std::vector<std::string> & loaded_filenames);

int find_master_loaded_before(const plugin_ref_t & plugin, const std::string & master_filename);

frmr_master_state_t master_state(const plugin_ref_t & plugin, uint32_t raw_frmr);

// Identity (owner plugin << 32 | reference number) the way OpenMW builds its RefNum: master names match in any
// letter case and only among plugins loaded before this one; an out-of-range master byte keeps the whole raw
// value under the plugin itself.
uint64_t resolve_identity(const plugin_ref_t & plugin, uint32_t raw_frmr);

std::string owner_file(const plugin_ref_t & plugin, uint32_t raw_frmr);

// Empty when OpenMW can resolve the master byte of this placed reference. Otherwise "reference <n> of <plugin>:"
// and why it cannot (master_not_loaded_before or invalid_master).
std::string broken_ref_reason(const plugin_ref_t & plugin, uint32_t raw_frmr);

// The first broken_ref_reason of a placed reference in this CELL content, empty when there is none.
std::string first_broken_ref_reason(const plugin_ref_t & plugin, const std::string & content);

// How many placed references in this CELL content have a master byte OpenMW cannot resolve.
frmr_master_problems_t count_master_problems(const plugin_ref_t & plugin, const std::string & content);

} // namespace frmr_resolution
