#pragma once

#include "../decoder/conflict_slots.hpp"
#include "conflict_enums.hpp"
#include "merge_patch_store.hpp"
#include "plugin_index.hpp"
#include "record_conflict.hpp"
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct record_version_t
{
	int plugin_idx;
	size_t record_index;
	conflict_this_t status = conflict_this_t::unknown;
};

struct conflict_entry_t
{
	std::string rec_type;
	std::string record_id;
	std::string display_name;
	std::string dial_name;
	conflict_all_t conflict_all = conflict_all_t::unknown;
	bool has_dele = false;
	std::vector<record_version_t> versions;
};

class plugin_scan_t
{
public:
	static constexpr uint64_t frmr_unresolved_identity = 0xFFFFFFFFFFFFFFFFull;

	bool load_plugin(const std::string & path);
	void set_active_plugin(const std::string & filename);
	void set_active_from_loaded(int plugin_idx);
	void reload_active_plugin(const std::string & path);
	void clear_active_records();

	using conflict_progress_fn_t = std::function<void(size_t done, size_t total)>;
	void rebuild_conflicts(const conflict_progress_fn_t & progress_fn = {});

	size_t plugin_count() const;
	const std::string & plugin_path(int idx) const;
	std::string plugin_filename(int idx) const;
	const esm_reader_t & plugin(int idx) const;
	esm_reader_t & mutable_plugin(int idx);
	const plugin_index_t & index(int idx) const;
	bool is_active_plugin(int idx) const;
	int active_plugin_index() const;
	const std::vector<std::string> & master_list(int idx) const;
	static std::vector<std::string> missing_masters(
	    const std::vector<std::string> & declared_masters,
	    const std::vector<std::string> & loaded_filenames);
	static bool guard_entry_computation(
	    const conflict_entry_t & entry,
	    const std::function<void()> & work,
	    std::vector<std::string> & error_log);
	uint64_t resolve_frmr(int plugin_idx, uint32_t raw_frmr) const;
	std::vector<uint64_t> cell_ref_identities(int plugin_idx, const std::string & content) const;
	using owner_filter_fn_t = std::function<bool(const std::string & owner_file)>;
	std::string frmr_owner_file(int plugin_idx, uint32_t raw_frmr) const;
	std::string localize_cell_refs_to_active(
	    int source_plugin,
	    const std::string & content,
	    const owner_filter_fn_t & is_owner_excluded);
	std::vector<std::string> active_ref_owner_files() const;
	void rebase_active_masters(const std::vector<std::string> & new_masters);

	const std::vector<conflict_entry_t> & entries() const;
	const conflict_entry_t * find(const std::string & type, const std::string & id) const;
	std::unique_ptr<slot_result_t> build_slot_result_for(const conflict_entry_t & entry);
	std::vector<std::string> all_types() const;

	void copy_record_to_active(int source_plugin, size_t record_index);
	void copy_record_to_active_raw(
	    const std::string & rec_type,
	    const std::string & record_id,
	    const std::string & content);

	void add_active_lock(const merge_lock_t & lock);
	void remove_active_lock(const merge_lock_t & lock);
	bool has_active_lock(const merge_lock_t & lock) const;
	std::vector<merge_lock_t> active_locks_for(const std::string & rec_type, const std::string & record_id) const;
	const std::vector<merge_lock_t> & active_locks() const;
	void set_active_locks(const std::vector<merge_lock_t> & locks);
	const std::string * find_active_content(const std::string & rec_type, const std::string & record_id) const;
	bool resync_locks_to_active(const std::string & rec_type, const std::string & record_id);
	std::string read_record_content(int plugin_idx, size_t record_index);
	void remove_from_active(const std::string & type, const std::string & id);
	void recompute_single_conflict(const std::string & rec_type, const std::string & record_id);
	void set_ignored_conflict_sub_records(const sub_record_key_set_t & ignored);
	const sub_record_key_set_t & ignored_conflict_sub_records() const;
	bool has_active() const;
	size_t active_record_count() const;
	const std::string & active_record_content(size_t index) const;
	const std::string & active_record_type(size_t index) const;
	const std::string & active_record_id(size_t index) const;

	merge_patch_store_t & active_store()
	{
		return m_active_store;
	}

	const merge_patch_store_t & active_store() const
	{
		return m_active_store;
	}

	// Other copies of a plugin that the load order skipped (MO2 priority), keyed by lower-case file name.
	using shadowed_copies_t = std::unordered_map<std::string, std::vector<std::string>>;
	void set_shadowed_copies(const shadowed_copies_t & copies);
	const std::vector<std::string> & shadowed_copies(const std::string & filename) const;
	void replace_listed_copy(const std::string & filename, const std::string & old_path, const std::string & new_path);

	size_t itm_count(int plugin_idx) const;
	std::vector<const conflict_entry_t *> itm_entries(int plugin_idx) const;

private:
	struct version_descriptor_t
	{
		std::string rec_type;
		std::string record_id;
		std::string display_name;
		std::string dial_name;
		record_version_t version;
	};

	void compute_conflict(conflict_entry_t & entry);
	void recompute_entries(const std::vector<size_t> & entry_indices);
	void compute_all_conflicts(const conflict_progress_fn_t & progress_fn);
	void process_entry_range(size_t begin_index, size_t end_index, std::vector<std::string> & error_log);
	const conflict_policy_t & cached_conflict_policy(const std::string & rec_type, const std::string & sub_type);

	slot_result_t build_slot_result(const conflict_entry_t & entry);
	std::vector<std::vector<uint64_t>> build_cell_ref_identities(
	    const conflict_entry_t & entry,
	    const std::vector<std::string> & contents) const;
	void insert_or_update_version(version_descriptor_t desc);

	struct loaded_plugin_t
	{
		loaded_plugin_t() = default;

		explicit loaded_plugin_t(const std::string & file_path)
		    : path(file_path)
		    , esm(file_path)
		    , index(esm)
		{
			parse_master_list();
		}

		std::string path;
		esm_reader_t esm;
		plugin_index_t index { esm };
		std::vector<std::string> master_files;

	private:
		void parse_master_list();
	};

	std::vector<std::unique_ptr<loaded_plugin_t>> m_plugins;
	int m_active_plugin_idx = -1;

	merge_patch_store_t m_active_store;
	std::vector<merge_lock_t> m_merge_locks;

	std::vector<conflict_entry_t> m_entries;
	std::unordered_map<std::string, size_t> m_entry_lookup;
	sub_record_key_set_t m_ignored_conflict_sub_records;
	shadowed_copies_t m_shadowed_copies;
	std::unordered_map<std::string, conflict_policy_t> m_conflict_policy_cache;
	std::unique_ptr<std::shared_mutex> m_conflict_policy_mutex = std::make_unique<std::shared_mutex>();
};
