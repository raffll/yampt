#pragma once

#include "merge_exclusions.hpp"
#include "sub_record_merge.hpp"
#include <functional>
#include <set>
#include <string>
#include <vector>

class plugin_scan_t;

struct merge_config_t
{
	std::set<std::string> patch_plugins;
	merge_exclusions_t exclusions;
	bool fog_fix_enabled = true;
	bool summon_fix_enabled = true;
	bool cell_name_fix_enabled = true;
};

struct merge_counters_t
{
	int three_way = 0;
	int lists = 0;
	int fixes = 0;
};

struct merge_log_entry_t
{
	std::string message;
};

class auto_merge_t
{
public:
	using progress_fn_t = std::function<void(int done, int total)>;

	explicit auto_merge_t(plugin_scan_t & scan);

	void set_config(const merge_config_t & config);
	void set_progress_callback(progress_fn_t progress_fn);
	merge_counters_t execute();

	const std::vector<merge_log_entry_t> & log_entries() const;

private:
	struct version_ref_t
	{
		int plugin_idx;
		size_t record_index;
	};

	struct record_group_t
	{
		std::string rec_type;
		std::string record_id;
		std::vector<version_ref_t> versions;
	};

	void build_record_groups();
	void leave_out_blocked_cells();
	void process_groups(merge_counters_t & counters);
	bool should_skip_group(const record_group_t & group) const;
	void dispatch_group(const record_group_t & group, merge_counters_t & counters);
	void process_leveled_list(const record_group_t & group, merge_counters_t & counters);
	void process_three_way(const record_group_t & group, merge_counters_t & counters);
	size_t apply_patch_priority(
	    const record_group_t & group,
	    std::vector<std::string> & contents,
	    std::vector<std::vector<uint64_t>> & ref_identities);

	void apply_fixes(merge_counters_t & counters);
	void apply_fog_fixes(merge_counters_t & counters);
	void apply_summon_fixes(merge_counters_t & counters);
	void apply_cell_name_fixes(merge_counters_t & counters);

	void prune_unchanged();

	std::vector<std::string> read_version_contents(const record_group_t & group);

	bool is_plugin_included(int plugin_idx) const;
	bool is_type_enabled(const std::string & rec_type) const;
	bool is_group_excluded(const record_group_t & group) const;
	std::string filter_ignored_sub_records(const std::string & rec_type, const std::string & content) const;

	std::string localize_cell_refs(int source_plugin, const std::string & content);
	void log_three_way(const record_group_t & group, const std::string & merged_content);
	void add_log(const std::string & message);

	plugin_scan_t & m_scan;
	merge_config_t m_config;
	std::vector<record_group_t> m_groups;
	std::vector<merge_log_entry_t> m_log;
	progress_fn_t m_progress_fn;
};
