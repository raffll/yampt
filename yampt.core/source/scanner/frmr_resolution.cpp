#include "frmr_resolution.hpp"
#include "../decoder/sub_record_iter.hpp"
#include "../utility/string_utils.hpp"
#include <algorithm>

namespace frmr_resolution {

master_lookup_t make_master_lookup(const std::vector<loaded_master_list_t> & loaded_plugins)
{
	return { [&loaded_plugins](int plugin_idx) -> const std::vector<std::string> &
	{ return loaded_plugins[plugin_idx].master_files; },
		     [&loaded_plugins](int plugin_idx) { return loaded_plugins[plugin_idx].plugin_filename; } };
}

std::vector<std::string> missing_masters(
    const std::vector<std::string> & declared_masters,
    const std::vector<std::string> & loaded_filenames)
{
	std::vector<std::string> missing;

	for (const auto & declared : declared_masters)
	{
		const bool present =
		    std::any_of(loaded_filenames.begin(), loaded_filenames.end(), [&declared](const std::string & loaded) {
			return string_utils::case_insensitive_equal(declared, loaded);
		});

		if (!present)
			missing.push_back(declared);
	}

	return missing;
}

int find_master_loaded_before(const plugin_ref_t & plugin, const std::string & master_filename)
{
	for (int i = 0; i < plugin.plugin_idx; ++i)
	{
		if (string_utils::case_insensitive_equal(plugin.lookup.plugin_filename(i), master_filename))
			return i;
	}

	return -1;
}

frmr_master_state_t master_state(const plugin_ref_t & plugin, uint32_t raw_frmr)
{
	const uint32_t local_master = raw_frmr >> 24;
	if (local_master == 0)
		return frmr_master_state_t::own;

	const auto & masters = plugin.lookup.master_files(plugin.plugin_idx);
	if (local_master > masters.size())
		return frmr_master_state_t::invalid_master;

	if (find_master_loaded_before(plugin, masters[local_master - 1]) < 0)
		return frmr_master_state_t::master_not_loaded_before;

	return frmr_master_state_t::master;
}

uint64_t resolve_identity(const plugin_ref_t & plugin, uint32_t raw_frmr)
{
	const uint64_t own_owner = static_cast<uint64_t>(plugin.plugin_idx) << 32;

	switch (master_state(plugin, raw_frmr))
	{
	case frmr_master_state_t::own:
	case frmr_master_state_t::master_not_loaded_before:
		return own_owner | (raw_frmr & 0x00FFFFFF);
	case frmr_master_state_t::invalid_master:
		return own_owner | raw_frmr;
	case frmr_master_state_t::master:
		break;
	}

	const auto & master_filename = plugin.lookup.master_files(plugin.plugin_idx)[(raw_frmr >> 24) - 1];
	return (static_cast<uint64_t>(find_master_loaded_before(plugin, master_filename)) << 32) | (raw_frmr & 0x00FFFFFF);
}

std::string owner_file(const plugin_ref_t & plugin, uint32_t raw_frmr)
{
	const uint32_t local_master = raw_frmr >> 24;
	if (local_master == 0)
		return plugin.lookup.plugin_filename(plugin.plugin_idx);

	const auto & masters = plugin.lookup.master_files(plugin.plugin_idx);
	if (local_master - 1 >= masters.size())
		return {};

	return masters[local_master - 1];
}

std::string broken_ref_reason(const plugin_ref_t & plugin, uint32_t raw_frmr)
{
	const auto state = master_state(plugin, raw_frmr);
	std::string reason;
	if (state == frmr_master_state_t::master_not_loaded_before)
		reason = "the placed reference names a master that is not loaded before it";
	else if (state == frmr_master_state_t::invalid_master)
		reason = "the placed reference has an invalid master number";
	else
		return {};
	return "reference " + std::to_string(raw_frmr & 0x00FFFFFF) + " of " +
	       plugin.lookup.plugin_filename(plugin.plugin_idx) + ": " + reason +
	       " (the load order is wrong or a master is missing)";
}

std::string first_broken_ref_reason(const plugin_ref_t & plugin, const std::string & content)
{
	sub_record_iter_t iter(content);
	sub_record_view_t sub_view;
	while (iter.next(sub_view))
	{
		if (sub_view.type != "FRMR")
			continue;
		auto reason = broken_ref_reason(plugin, read_frmr_raw_index(sub_view.data, sub_view.size));
		if (!reason.empty())
			return reason;
	}
	return {};
}

frmr_master_problems_t count_master_problems(const plugin_ref_t & plugin, const std::string & content)
{
	frmr_master_problems_t problems;
	sub_record_iter_t iter(content);
	sub_record_view_t sub_view;

	while (iter.next(sub_view))
	{
		if (sub_view.type != "FRMR")
			continue;

		const auto state = master_state(plugin, read_frmr_raw_index(sub_view.data, sub_view.size));
		if (state == frmr_master_state_t::master_not_loaded_before)
			++problems.master_not_loaded_before;
		else if (state == frmr_master_state_t::invalid_master)
			++problems.invalid_master;
	}

	return problems;
}

} // namespace frmr_resolution
