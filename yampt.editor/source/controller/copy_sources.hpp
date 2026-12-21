#pragma once

#include "../patcher/patch_builder.hpp"
#include <scanner/plugin_scan.hpp>
#include <map>
#include <set>
#include <string>
#include <vector>

class copy_sources_t
{
public:
	void note(const plugin_scan_t & scan, int plugin_idx);
	void clear();
	std::vector<patch_builder_t::master_entry_t> masters(const plugin_scan_t & scan) const;

private:
	std::map<std::string, std::set<std::string>> m_copy_sources;
};
