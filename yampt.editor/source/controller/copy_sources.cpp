#include "copy_sources.hpp"
#include "save_routing.hpp"
#include "save_target.hpp"

void copy_sources_t::note(const plugin_scan_t & scan, int plugin_idx)
{
	if (!scan.has_active() || scan.is_active_plugin(plugin_idx))
		return;

	const auto & active_filename = scan.plugin_filename(scan.active_plugin_index());
	m_copy_sources[active_filename].insert(scan.plugin_filename(plugin_idx));
}

void copy_sources_t::clear()
{
	m_copy_sources.clear();
}

std::vector<patch_builder_t::master_entry_t> copy_sources_t::masters(const plugin_scan_t & scan) const
{
	std::vector<patch_builder_t::master_entry_t> masters;

	const auto it_sources = m_copy_sources.find(scan.plugin_filename(scan.active_plugin_index()));
	if (it_sources == m_copy_sources.end())
		return masters;

	std::vector<std::string> plugin_filenames;
	for (int i = 0; i < static_cast<int>(scan.plugin_count()); ++i)
		plugin_filenames.push_back(scan.plugin_filename(i));

	const save_routing::master_selection_input_t selection { plugin_filenames,
		                                                     it_sources->second,
		                                                     scan.active_plugin_index() };
	for (const int plugin_idx : save_routing::select_copy_source_indices(selection))
		masters.push_back(save_target::master_entry_for_plugin(scan, plugin_idx));

	return masters;
}
