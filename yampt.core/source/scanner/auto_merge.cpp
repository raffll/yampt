#include "auto_merge.hpp"
#include "../utility/record_behavior.hpp"
#include "../utility/version_range.hpp"
#include "cell_name_fixer.hpp"
#include "fog_fixer.hpp"
#include "leveled_list_merge.hpp"
#include "merge_reason.hpp"
#include "plugin_scan.hpp"
#include "record_key.hpp"
#include "record_text_equality.hpp"
#include "summon_fixer.hpp"
#include <algorithm>
#include <map>

auto_merge_t::auto_merge_t(plugin_scan_t & scan)
    : m_scan(scan)
{}

void auto_merge_t::set_config(const merge_config_t & config)
{
	m_config = config;
}

void auto_merge_t::set_progress_callback(progress_fn_t progress_fn)
{
	m_progress_fn = std::move(progress_fn);
}

merge_counters_t auto_merge_t::execute()
{
	m_log.clear();
	m_scan.clear_active_records();

	merge_counters_t counters {};
	build_record_groups();
	leave_out_blocked_cells();
	process_groups(counters);
	apply_fixes(counters);
	prune_unchanged();

	add_log(
	    "[info] merge: " + std::to_string(counters.three_way) + " merged, " + std::to_string(counters.lists) +
	    " lists, " + std::to_string(counters.fixes) + " fixes");

	return counters;
}

const std::vector<merge_log_entry_t> & auto_merge_t::log_entries() const
{
	return m_log;
}

void auto_merge_t::build_record_groups()
{
	m_groups.clear();
	std::map<record_key_t, size_t> lookup;

	int guard_index = -1;
	for (int i = 0; i < static_cast<int>(m_scan.plugin_count()); ++i)
	{
		if (m_config.patch_plugins.count(m_scan.plugin_filename(i)) > 0)
			guard_index = i;
	}

	std::set<record_key_t> guard_records;
	if (guard_index >= 0)
	{
		const auto & guard_idx = m_scan.index(guard_index);
		for (const auto & rec : guard_idx.entries())
		{
			if (rec.rec_type == "TES3")
				continue;

			guard_records.insert(record_key::make_record_key(rec.rec_type, rec.record_id));
		}
	}

	for (int pi = 0; pi < static_cast<int>(m_scan.plugin_count()); ++pi)
	{
		if (!is_plugin_included(pi))
			continue;

		const auto & idx = m_scan.index(pi);
		for (const auto & rec : idx.entries())
		{
			if (rec.rec_type == "TES3")
				continue;

			const auto key = record_key::make_record_key(rec.rec_type, rec.record_id);

			if (guard_index >= 0 && pi < guard_index && guard_records.count(key) > 0)
				continue;

			auto it_found = lookup.find(key);

			if (it_found == lookup.end())
			{
				lookup[key] = m_groups.size();
				m_groups.push_back({ rec.rec_type, rec.record_id, { { pi, rec.record_index } } });
			}
			else
			{
				m_groups[it_found->second].versions.push_back({ pi, rec.record_index });
			}
		}
	}
}

void auto_merge_t::leave_out_blocked_cells()
{
	// A CELL with a broken placed reference in any version is left to the load order: nothing of it is merged, fixed
	// or written to the patch.
	std::erase_if(
	    m_groups,
	    [this](const record_group_t & group)
	{
		const auto reason = m_scan.record_broken_reason(group.rec_type, group.record_id);
		if (reason.empty())
			return false;

		add_log("[warning] CELL \"" + group.record_id + "\" left out of the merge, " + reason);
		return true;
	});
}

void auto_merge_t::process_groups(merge_counters_t & counters)
{
	const int total_groups = static_cast<int>(m_groups.size());
	int processed_groups = 0;

	for (const auto & group : m_groups)
	{
		++processed_groups;
		if (m_progress_fn)
			m_progress_fn(processed_groups, total_groups);

		if (should_skip_group(group))
			continue;

		try
		{
			dispatch_group(group, counters);
		}
		catch (const std::exception & error)
		{
			add_log("[error] merge " + group.rec_type + " \"" + group.record_id + "\": " + error.what());
		}
		catch (...)
		{
			add_log("[error] merge " + group.rec_type + " \"" + group.record_id + "\"");
		}
	}
}

bool auto_merge_t::should_skip_group(const record_group_t & group) const
{
	if (group.versions.size() < 2)
		return true;

	if (is_group_excluded(group))
		return true;

	const auto decode_mode = decode_mode_for(group.rec_type);

	const bool is_leveled = decode_mode == decode_mode_t::leveled;

	if (!is_leveled && group.versions.size() < 3)
		return true;

	if (is_leveled)
	{
		const auto & first_ver = group.versions.front();
		const auto first_content = m_scan.read_record_content(first_ver.plugin_idx, first_ver.record_index);

		const bool any_version_differs =
		    std::any_of(group.versions.begin() + 1, group.versions.end(), [&](const version_ref_t & ver) {
			return m_scan.read_record_content(ver.plugin_idx, ver.record_index) != first_content;
		});

		if (!any_version_differs)
			return true;
	}

	return false;
}

void auto_merge_t::dispatch_group(const record_group_t & group, merge_counters_t & counters)
{
	const auto decode_mode = decode_mode_for(group.rec_type);

	if (decode_mode == decode_mode_t::leveled)
		process_leveled_list(group, counters);
	else
		process_three_way(group, counters);
}

void auto_merge_t::process_leveled_list(const record_group_t & group, merge_counters_t & counters)
{
	auto contents = read_version_contents(group);

	merge_input_t input;
	input.rec_type = group.rec_type;
	input.record_id = group.record_id;
	input.version_contents = std::move(contents);

	const auto result = leveled_list_merge_t::merge(input);
	if (!result.changed)
		return;

	m_scan.copy_record_to_active_raw(group.rec_type, group.record_id, result.content);
	++counters.lists;
}

size_t auto_merge_t::apply_patch_priority(
    const record_group_t & group,
    std::vector<std::string> & contents,
    std::vector<std::vector<uint64_t>> & ref_identities)
{
	const size_t winner_version = contents.size() - 1;

	if (m_config.patch_plugins.empty())
		return winner_version;

	if (contents.size() < 3)
		return winner_version;

	const auto & first = contents.front();
	const auto & winner = contents.back();

	if (winner != first)
		return winner_version;

	for (const auto v : version_range::intermediate_indices_descending(contents.size()))
	{
		const auto & filename = m_scan.plugin_filename(group.versions[v].plugin_idx);
		if (!m_config.patch_plugins.count(filename))
			continue;

		if (contents[v] == first)
			continue;

		contents.back() = contents[v];
		if (!ref_identities.empty())
			ref_identities.back() = ref_identities[v];

		add_log("[info] patch priority: " + group.rec_type + " \"" + group.record_id + "\" (" + filename + ")");
		return v;
	}

	return winner_version;
}

void auto_merge_t::process_three_way(const record_group_t & group, merge_counters_t & counters)
{
	auto contents = read_version_contents(group);

	std::vector<std::vector<uint64_t>> ref_identities;
	if (group.rec_type == "CELL")
	{
		ref_identities.resize(contents.size());
		for (size_t v = 0; v < contents.size(); ++v)
			ref_identities[v] = m_scan.cell_ref_identities(group.versions[v].plugin_idx, contents[v]);
	}

	const size_t source_version = apply_patch_priority(group, contents, ref_identities);

	merge_input_t input;
	input.rec_type = group.rec_type;
	input.record_id = group.record_id;
	input.version_contents = std::move(contents);
	input.ref_identities = std::move(ref_identities);

	for (size_t v = 1; v < group.versions.size() - 1; ++v)
	{
		const auto & filename = m_scan.plugin_filename(group.versions[v].plugin_idx);
		if (m_config.patch_plugins.count(filename))
			input.patch_version_indices.insert(v);
	}

	const auto result = sub_record_merge_t::merge(input);

	if (!result.changed)
		return;

	const auto merged_content = filter_ignored_sub_records(group.rec_type, result.content);
	auto filtered = merged_content;
	if (group.rec_type == "CELL")
		filtered = localize_cell_refs(group.versions[source_version].plugin_idx, filtered);

	m_scan.copy_record_to_active_raw(group.rec_type, group.record_id, filtered);
	++counters.three_way;

	log_three_way(group, merged_content);
}

void auto_merge_t::log_three_way(const record_group_t & group, const std::string & merged_content)
{
	merge_reason_input_t reason_input;
	reason_input.version_contents = read_version_contents(group);
	reason_input.merged_content = merged_content;
	for (const auto & ver : group.versions)
		reason_input.plugin_names.push_back(m_scan.plugin_filename(ver.plugin_idx));

	add_log(
	    "[info] merge 3-way: " + group.rec_type + " \"" + group.record_id + "\" (" +
	    merge_reason::describe(reason_input) + ")");
}

void auto_merge_t::apply_fixes(merge_counters_t & counters)
{
	if (m_config.fog_fix_enabled)
		apply_fog_fixes(counters);

	if (m_config.summon_fix_enabled)
		apply_summon_fixes(counters);

	if (m_config.cell_name_fix_enabled)
		apply_cell_name_fixes(counters);
}

void auto_merge_t::apply_fog_fixes(merge_counters_t & counters)
{
	for (const auto & group : m_groups)
	{
		if (group.rec_type != "CELL" || is_group_excluded(group))
			continue;

		const auto * merge_content = m_scan.find_active_content("CELL", group.record_id);
		const auto & last_ver = group.versions.back();
		const auto content =
		    merge_content ? *merge_content : m_scan.read_record_content(last_ver.plugin_idx, last_ver.record_index);

		if (content.empty())
			continue;

		const auto fixed = merge_content ? fog_fixer_t::apply_keeping_references(content) : fog_fixer_t::apply(content);
		if (fixed.empty())
			continue;

		m_scan.copy_record_to_active_raw("CELL", group.record_id, fixed);
		add_log("[info] fog fix: \"" + group.record_id + "\"");
		++counters.fixes;
	}
}

void auto_merge_t::apply_summon_fixes(merge_counters_t & counters)
{
	for (const auto & group : m_groups)
	{
		if (group.rec_type != "CREA" || is_group_excluded(group))
			continue;

		const auto * merge_content = m_scan.find_active_content("CREA", group.record_id);
		const auto & last_ver = group.versions.back();
		const auto content =
		    merge_content ? *merge_content : m_scan.read_record_content(last_ver.plugin_idx, last_ver.record_index);

		if (content.empty())
			continue;

		const auto fixed = summon_fixer_t::apply(group.record_id, content);
		if (fixed.empty())
			continue;

		m_scan.copy_record_to_active_raw("CREA", group.record_id, fixed);
		add_log("[info] summon fix: \"" + group.record_id + "\"");
		++counters.fixes;
	}
}

void auto_merge_t::apply_cell_name_fixes(merge_counters_t & counters)
{
	for (const auto & group : m_groups)
	{
		if (group.rec_type != "CELL" || is_group_excluded(group))
			continue;

		if (group.versions.size() < 3)
			continue;

		auto version_contents = read_version_contents(group);

		const auto * merge_content = m_scan.find_active_content("CELL", group.record_id);
		if (merge_content)
			version_contents.back() = *merge_content;

		auto fixed = cell_name_fixer_t::apply(version_contents);
		if (fixed.empty())
			continue;

		if (!merge_content)
			fixed = localize_cell_refs(group.versions.back().plugin_idx, fixed);

		m_scan.copy_record_to_active_raw("CELL", group.record_id, fixed);
		add_log("[info] cell name fix: \"" + group.record_id + "\"");
		++counters.fixes;
	}
}

void auto_merge_t::prune_unchanged()
{
	std::map<record_key_t, const record_group_t *> group_lookup;
	for (const auto & group : m_groups)
		group_lookup[record_key::make_record_key(group.rec_type, group.record_id)] = &group;

	std::vector<std::pair<std::string, std::string>> to_remove;

	for (size_t i = 0; i < m_scan.active_record_count(); ++i)
	{
		const auto & rec_type = m_scan.active_record_type(i);
		const auto & record_id = m_scan.active_record_id(i);
		const auto & merge_content = m_scan.active_record_content(i);

		const auto key = record_key::make_record_key(rec_type, record_id);
		auto it_found = group_lookup.find(key);
		if (it_found == group_lookup.end())
			continue;

		const auto & last_ver = it_found->second->versions.back();
		const auto winning = m_scan.read_record_content(last_ver.plugin_idx, last_ver.record_index);
		const auto filtered_winning = filter_ignored_sub_records(rec_type, winning);

		if (record_text_equality::records_equal_by_text(rec_type, { merge_content, filtered_winning }))
			to_remove.emplace_back(rec_type, record_id);
	}

	for (const auto & [rec_type, record_id] : to_remove)
		m_scan.remove_from_active(rec_type, record_id);
}

std::vector<std::string> auto_merge_t::read_version_contents(const record_group_t & group)
{
	std::vector<std::string> result;
	result.reserve(group.versions.size());

	for (const auto & ver : group.versions)
		result.push_back(m_scan.read_record_content(ver.plugin_idx, ver.record_index));

	return result;
}

bool auto_merge_t::is_plugin_included(int plugin_idx) const
{
	if (m_scan.is_active_plugin(plugin_idx))
		return false;

	const auto & filename = m_scan.plugin_filename(plugin_idx);
	return !m_config.exclusions.is_file_excluded(filename);
}

bool auto_merge_t::is_group_excluded(const record_group_t & group) const
{
	return !is_type_enabled(group.rec_type) || m_config.exclusions.is_record_excluded(group.rec_type, group.record_id);
}

bool auto_merge_t::is_type_enabled(const std::string & rec_type) const
{
	if (is_merge_excluded(rec_type))
		return false;

	return !m_config.exclusions.is_type_excluded(rec_type);
}

std::string auto_merge_t::localize_cell_refs(int source_plugin, const std::string & content)
{
	return m_scan.localize_cell_refs_to_active(source_plugin, content, [this](const std::string & owner_file) {
		return m_config.exclusions.is_file_excluded(owner_file);
	});
}

void auto_merge_t::add_log(const std::string & message)
{
	m_log.push_back({ message });
}

std::string auto_merge_t::filter_ignored_sub_records(const std::string & rec_type, const std::string & content) const
{
	return sub_record_merge_t::filter_sub_records_by_rules(
	    rec_type, content, m_config.exclusions.ignored_sub_records());
}
