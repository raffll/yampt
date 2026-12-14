#pragma once

#include <scanner/conflict_detector.hpp>
#include <scanner/plugin_scan.hpp>
#include <functional>
#include <set>
#include <string>

class nav_tree_filter_t
{
public:
	using record_predicate_t = std::function<bool(const std::string & rec_type, const std::string & record_id)>;
	using locked_predicate_t =
	    std::function<bool(const std::string & rec_type, const std::string & record_id, int plugin_idx)>;

	struct filter_state_t
	{
		bool filter_conflict_all = false;
		std::set<conflict_all_t> conflict_all_set;
		bool filter_conflict_this = false;
		std::set<conflict_this_t> conflict_this_set;
		bool filter_by_type = false;
		std::set<std::string> type_set;
		bool filter_by_id = false;
		std::string id_text;
		bool filter_by_name = false;
		std::string name_text;
		bool search_case_sensitive = false;
		bool search_regex = false;
		bool filter_deleted = false;
		bool filter_locked_only = false;
		bool filter_excluded_only = false;
		bool filter_lua_severity = false;
		std::set<conflict_severity_t> lua_severity_set;
		bool filter_lua_interface = false;
		std::set<std::string> lua_interface_set;
		bool show_cell_nam0_conflicts = false;
		bool show_ltex_intv_conflicts = false;

		bool operator==(const filter_state_t &) const = default;
	};

	void set_filter(const filter_state_t & state);
	void clear();
	void set_hide_duplicates(bool hide);
	void set_hide_openmw_stubs(bool hide);
	void set_patch_plugins(const std::set<std::string> * patch);
	void set_locked_resolver(locked_predicate_t resolver);
	void set_excluded_resolver(record_predicate_t resolver);

	// Whether a record counts as locked for the Locked Only filter, given its locks in the merged patch.
	static bool matches_locked_only(bool is_merged_patch_active, const std::vector<merge_lock_t> & record_locks);

	bool passes(const conflict_entry_t & entry, int plugin_idx) const;
	bool passes_lua_conflict(const handler_conflict_t & conflict) const;
	bool has_active_filter() const;
	bool hide_duplicates() const;
	bool hide_openmw_stubs() const;
	bool show_file_node(const std::string & plugin_filename) const;
	const std::set<std::string> * patch_plugins() const;

private:
	filter_state_t m_filter;
	bool m_has_filter = false;
	bool m_hide_duplicates = false;
	bool m_hide_openmw_stubs = false;
	const std::set<std::string> * m_patch_plugins = nullptr;
	locked_predicate_t m_locked_resolver;
	record_predicate_t m_excluded_resolver;

	static bool contains_case_insensitive(const std::string & haystack, const std::string & needle);
	static bool has_version_status(const conflict_entry_t & entry, int plugin_idx, conflict_this_t status);
	bool matches_text(const std::string & haystack, const std::string & needle) const;
};
