#pragma once

#include "../decoder/conflict_slots.hpp"
#include "conflict_enums.hpp"
#include "merge_patch_ops.hpp"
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
	// Identity (owner plugin << 32 | reference number) the way OpenMW builds its RefNum: master names match in any
	// letter case and only among plugins loaded before this one; an out-of-range master byte keeps the whole raw
	// value under the plugin itself.
	uint64_t resolve_frmr(int plugin_idx, uint32_t raw_frmr) const;
	frmr_master_state_t frmr_master_state(int plugin_idx, uint32_t raw_frmr) const;
	// Per plugin, how many placed references in its CELL records have a master byte OpenMW cannot resolve.
	std::vector<frmr_master_problems_t> count_frmr_master_problems();
	std::vector<uint64_t> cell_ref_identities(int plugin_idx, const std::string & content) const;
	// Empty when OpenMW can resolve the master byte of this placed reference. Otherwise "reference <n> of <plugin>:"
	// and why it cannot (frmr_master_state master_not_loaded_before or invalid_master).
	std::string broken_ref_reason(int plugin_idx, uint32_t raw_frmr) const;
	// The first broken_ref_reason of a placed reference in this CELL content, empty when there is none.
	std::string first_broken_ref_reason(int plugin_idx, const std::string & content) const;
	// Record-level block. Empty unless any version of this CELL in any loaded plugin (not only the winning one) has a
	// broken placed reference. Otherwise one first_broken_ref_reason per such plugin, joined with "; ". The CELL is
	// then neither merged nor copied: the load order is wrong or a master is missing. Other record types: empty.
	std::string record_broken_reason(const std::string & rec_type, const std::string & record_id);
	using owner_filter_fn_t = std::function<bool(const std::string & owner_file)>;
	std::string frmr_owner_file(int plugin_idx, uint32_t raw_frmr) const;
	std::string localize_cell_refs_to_active(
	    int source_plugin,
	    const std::string & content,
	    const owner_filter_fn_t & is_owner_excluded);
	struct sub_record_copy_t
	{
		std::string merge_content;
		std::string source_content;
		std::string sub_type;
		int binary_idx = -1;
	};
	// Copies one sub-record of a source record into the active record. The copied references get the master
	// numbers localize_cell_refs_to_active gives them for a whole CELL.
	patch_result_t patch_sub_record_from_plugin(int source_plugin, const sub_record_copy_t & copy);
	struct field_copy_t
	{
		sub_record_copy_t sub_record;
		std::string record_type;
		size_t sub_size = 0;
		int field_idx = -1;
	};
	// Copies one field of a source record into the active record. The copied references get the master
	// numbers localize_cell_refs_to_active gives them for a whole CELL.
	patch_result_t patch_field_from_plugin(int source_plugin, const field_copy_t & copy);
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
	int find_master_loaded_before(int plugin_idx, const std::string & master_filename) const;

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
	std::unordered_map<std::string, conflict_policy_t> m_conflict_policy_cache;
	std::unique_ptr<std::shared_mutex> m_conflict_policy_mutex = std::make_unique<std::shared_mutex>();
};
