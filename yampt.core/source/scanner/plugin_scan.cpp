#include "plugin_scan.hpp"
#include "../decoder/record_header_flags.hpp"
#include "../decoder/sub_record_iter.hpp"
#include "../decoder/sub_record_schema.hpp"
#include "../decoder/view_tree_format.hpp"
#include "../utility/app_logger.hpp"
#include "../utility/string_utils.hpp"
#include "record_conflict.hpp"
#include "sub_record_merge.hpp"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <memory>
#include <set>
#include <thread>

bool plugin_scan_t::load_plugin(const std::string & path)
{
	auto p = std::make_unique<loaded_plugin_t>(path);
	if (!p->esm.is_loaded())
		return false;

	m_plugins.push_back(std::move(p));
	return true;
}

void plugin_scan_t::loaded_plugin_t::parse_master_list()
{
	if (!esm.is_loaded() || esm.get_records().empty())
		return;

	esm.select_record(0);
	const auto & content = esm.get_record().content;
	sub_record_iter_t iter(content);
	sub_record_view_t sub;

	while (iter.next(sub))
	{
		if (sub.type != "MAST")
			continue;

		std::string master_name(sub.data, sub.size);
		master_name = string_utils::erase_null_chars(master_name);
		master_files.push_back(std::move(master_name));
	}
}

const std::vector<std::string> & plugin_scan_t::master_list(int idx) const
{
	return m_plugins[idx]->master_files;
}

std::vector<std::string> plugin_scan_t::missing_masters(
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

uint64_t plugin_scan_t::resolve_frmr(int plugin_idx, uint32_t raw_frmr) const
{
	const uint32_t local_master = (raw_frmr & 0xFF000000) >> 24;
	const uint32_t ref_index = raw_frmr & 0x00FFFFFF;

	if (local_master == 0)
		return (static_cast<uint64_t>(plugin_idx) << 32) | ref_index;

	const auto & masters = m_plugins[plugin_idx]->master_files;
	const size_t master_array_idx = local_master - 1;
	if (master_array_idx >= masters.size())
	{
		app_logger_t::add_log(
		    "[error] resolve_frmr: plugin_idx=" + std::to_string(plugin_idx) + " raw_frmr=" + std::to_string(raw_frmr) +
		    " references local master index " + std::to_string(local_master) + " but the plugin declares only " +
		    std::to_string(masters.size()) + " masters\r\n");
		return frmr_unresolved_identity;
	}

	const auto & master_filename = masters[master_array_idx];
	for (int i = 0; i < static_cast<int>(m_plugins.size()); ++i)
	{
		if (plugin_filename(i) == master_filename)
			return (static_cast<uint64_t>(i) << 32) | ref_index;
	}

	return (static_cast<uint64_t>(plugin_idx) << 32) | ref_index;
}

void plugin_scan_t::insert_or_update_version(version_descriptor_t desc)
{
	std::string key = desc.rec_type + std::string(1, '\0') + desc.record_id;
	auto it = m_entry_lookup.find(key);

	if (it == m_entry_lookup.end())
	{
		conflict_entry_t entry;
		entry.rec_type = std::move(desc.rec_type);
		entry.record_id = std::move(desc.record_id);
		entry.display_name = std::move(desc.display_name);
		entry.dial_name = std::move(desc.dial_name);
		entry.conflict_all = conflict_all_t::only_one;

		desc.version.status = conflict_this_t::master;
		entry.versions.push_back(desc.version);

		m_entry_lookup[key] = m_entries.size();
		m_entries.push_back(std::move(entry));
		return;
	}

	auto & entry = m_entries[it->second];
	desc.version.status = conflict_this_t::unknown;
	entry.versions.push_back(desc.version);

	if (entry.display_name.empty() && !desc.display_name.empty())
		entry.display_name = std::move(desc.display_name);
}

void plugin_scan_t::rebuild_conflicts(const conflict_progress_fn_t & progress_fn)
{
	m_entries.clear();
	m_entry_lookup.clear();
	m_conflict_policy_cache.clear();

	for (int pi = 0; pi < static_cast<int>(m_plugins.size()); ++pi)
	{
		if (pi == m_active_plugin_idx)
			continue;

		const auto & idx = m_plugins[pi]->index;
		for (const auto & rec : idx.entries())
		{
			record_version_t ver;
			ver.plugin_idx = pi;
			ver.record_index = rec.record_index;

			auto record_id = rec.record_id;
			if (rec.rec_type == "TES3")
				record_id = plugin_filename(pi);

			insert_or_update_version({ rec.rec_type, record_id, rec.display_name, rec.dial_name, ver });

			if (rec.has_dele)
			{
				const std::string lookup_key = rec.rec_type + std::string(1, '\0') + record_id;
				auto it_entry = m_entry_lookup.find(lookup_key);
				if (it_entry != m_entry_lookup.end())
					m_entries[it_entry->second].has_dele = true;
			}
		}
	}

	if (m_active_plugin_idx >= 0)
	{
		const auto & store_records = m_active_store.records();
		for (size_t mi = 0; mi < store_records.size(); ++mi)
		{
			const auto & active_rec = store_records[mi];
			record_version_t ver;
			ver.plugin_idx = m_active_plugin_idx;
			ver.record_index = mi;
			insert_or_update_version({ active_rec.rec_type, active_rec.record_id, "", "", ver });
		}
	}

	compute_all_conflicts(progress_fn);
}

static std::string describe_entry_versions(const conflict_entry_t & entry)
{
	std::string description = entry.rec_type + " \"" + entry.record_id + "\"";
	for (const auto & ver : entry.versions)
		description += " [plugin_idx=" + std::to_string(ver.plugin_idx) +
		               " record_index=" + std::to_string(ver.record_index) + "]";

	return description;
}

bool plugin_scan_t::guard_entry_computation(
    const conflict_entry_t & entry,
    const std::function<void()> & work,
    std::vector<std::string> & error_log)
{
	try
	{
		work();
		return true;
	}
	catch (const std::exception & error)
	{
		error_log.push_back(
		    "[error] skipped conflict computation for " + describe_entry_versions(entry) + ": " + error.what() +
		    "\r\n");

		return false;
	}
	catch (...)
	{
		error_log.push_back(
		    "[error] unknown exception computing conflict for " + describe_entry_versions(entry) + "\r\n");

		return false;
	}
}

void plugin_scan_t::process_entry_range(size_t begin_index, size_t end_index, std::vector<std::string> & error_log)
{
	for (size_t entry_index = begin_index; entry_index < end_index; ++entry_index)
	{
		auto & entry = m_entries[entry_index];

		guard_entry_computation(
		    entry,
		    [this, &entry]
		{
			std::sort(
			    entry.versions.begin(),
			    entry.versions.end(),
			    [](const record_version_t & lhs, const record_version_t & rhs)
			{ return lhs.plugin_idx < rhs.plugin_idx; });

			if (entry.versions.size() >= 2)
				compute_conflict(entry);
		},
		    error_log);
	}
}

void plugin_scan_t::compute_all_conflicts(const conflict_progress_fn_t & progress_fn)
{
	const size_t total_entries = m_entries.size();

	const unsigned int hardware_threads = std::thread::hardware_concurrency();
	const size_t worker_count = hardware_threads == 0 ? 1 : static_cast<size_t>(hardware_threads);

	constexpr size_t min_entries_per_batch = 512;
	const size_t batch_size = std::max(min_entries_per_batch, worker_count * min_entries_per_batch);

	for (size_t batch_start = 0; batch_start < total_entries; batch_start += batch_size)
	{
		const size_t batch_end = std::min(batch_start + batch_size, total_entries);
		const size_t batch_count = batch_end - batch_start;
		const size_t chunk = (batch_count + worker_count - 1) / worker_count;

		const size_t worker_count_for_batch = (batch_count + chunk - 1) / chunk;
		std::vector<std::vector<std::string>> worker_errors(worker_count_for_batch);

		std::vector<std::thread> workers;
		size_t worker_slot = 0;
		for (size_t chunk_start = batch_start; chunk_start < batch_end; chunk_start += chunk)
		{
			const size_t chunk_end = std::min(chunk_start + chunk, batch_end);
			auto & slot = worker_errors[worker_slot];
			workers.emplace_back([this, chunk_start, chunk_end, &slot]
			{ process_entry_range(chunk_start, chunk_end, slot); });

			++worker_slot;
		}

		for (auto & worker : workers)
			worker.join();

		for (const auto & slot : worker_errors)
		{
			for (const auto & message : slot)
				app_logger_t::add_log(message);
		}

		if (progress_fn)
			progress_fn(batch_end, total_entries);
	}

	if (progress_fn)
		progress_fn(total_entries, total_entries);
}

struct conflict_accumulator_t
{
	conflict_all_t worst_all = conflict_all_t::only_one;
	std::vector<std::vector<conflict_this_t>> per_slot_this;

	void accumulate(const std::vector<std::string> & values, bool skip_non_existent = false)
	{
		const auto level = skip_non_existent ? record_conflict::compute_conflict_all_skip_empty(values)
		                                     : record_conflict::compute_conflict_all(values);

		if (level > worst_all)
			worst_all = level;

		per_slot_this.push_back(
		    skip_non_existent ? record_conflict::compute_conflict_this_skip_empty(values)
		                      : record_conflict::compute_conflict_this(values));
	}
};

static size_t flag_byte_width(field_type_t field_type)
{
	if (field_type == field_type_t::flags_u8)
		return 1;

	if (field_type == field_type_t::flags_u16)
		return 2;

	return 4;
}

struct slot_eval_context_t
{
	const aligned_slot_t & slot;
	const slot_result_t & sr;
	const std::vector<bool> & is_deleted;
	conflict_accumulator_t & accum;
	bool skip_non_existent = false;
};

static void evaluate_flag_bits(const field_def_t & fdef, const slot_eval_context_t & ctx)
{
	const size_t ver_count = ctx.is_deleted.size();
	const size_t bytes = flag_byte_width(fdef.type);

	for (int bit = 0; bit < fdef.flag_count; ++bit)
	{
		if (fdef.flag_names[bit][0] == '_')
			continue;

		std::vector<std::string> bit_values(ver_count);
		for (size_t vi = 0; vi < ver_count; ++vi)
		{
			if (ctx.is_deleted[vi] || ctx.slot.indices[vi] == SIZE_MAX)
			{
				if (ctx.skip_non_existent)
					bit_values[vi] = non_existent_value;

				continue;
			}

			const auto & sv = ctx.sr.parsed[vi][ctx.slot.indices[vi]];
			if (fdef.offset >= sv.size)
				continue;

			uint32_t val = 0;
			std::memcpy(&val, sv.data + fdef.offset, std::min(bytes, sv.size - fdef.offset));
			bit_values[vi] = (val & (1u << bit)) ? "1" : "0";
		}

		ctx.accum.accumulate(bit_values, ctx.skip_non_existent);
	}
}

static void evaluate_schema_fields(const sub_record_schema_t * schema, const slot_eval_context_t & ctx)
{
	const size_t ver_count = ctx.is_deleted.size();

	for (size_t fi = 0; fi < schema->field_count; ++fi)
	{
		const auto & fdef = schema->fields[fi];

		const bool is_flags =
		    (fdef.type == field_type_t::flags_u8 || fdef.type == field_type_t::flags_u16 ||
		     fdef.type == field_type_t::flags_u32);

		if (is_flags && fdef.flag_names && fdef.flag_count > 0)
		{
			evaluate_flag_bits(fdef, ctx);
			continue;
		}

		std::vector<std::string> field_values(ver_count);
		for (size_t vi = 0; vi < ver_count; ++vi)
		{
			if (ctx.is_deleted[vi] || ctx.slot.indices[vi] == SIZE_MAX)
			{
				if (ctx.skip_non_existent)
					field_values[vi] = non_existent_value;

				continue;
			}

			const auto & sv = ctx.sr.parsed[vi][ctx.slot.indices[vi]];
			field_values[vi] = decode_field(fdef, sv.data, sv.size);
		}

		ctx.accum.accumulate(field_values, ctx.skip_non_existent);
	}
}

static void apply_worst_this(conflict_entry_t & entry, const conflict_accumulator_t & accum)
{
	const size_t ver_count = entry.versions.size();
	const auto worst_this = record_conflict::combine_worst_this(ver_count, accum.per_slot_this);

	for (size_t i = 1; i < ver_count; ++i)
		entry.versions[i].status = worst_this[i];
}

slot_result_t plugin_scan_t::build_slot_result(const conflict_entry_t & entry)
{
	const size_t ver_count = entry.versions.size();

	std::vector<std::string> contents(ver_count);
	std::vector<bool> is_deleted(ver_count, false);

	for (size_t i = 0; i < ver_count; ++i)
	{
		const auto & ver = entry.versions[i];

		if (ver.plugin_idx == m_active_plugin_idx)
		{
			contents[i] = m_active_store.record_content(ver.record_index);
			continue;
		}

		contents[i] = m_plugins[ver.plugin_idx]->esm.record_content_at(ver.record_index);

		const auto & plugin_entries = m_plugins[ver.plugin_idx]->index.entries();
		if (ver.record_index < plugin_entries.size() && plugin_entries[ver.record_index].has_dele)
			is_deleted[i] = true;
	}

	if (entry.rec_type != "CELL")
		return conflict_slots::build(entry.rec_type, std::move(contents), is_deleted);

	const auto ref_identities = build_cell_ref_identities(entry, contents);
	return conflict_slots::build(entry.rec_type, contents, is_deleted, ref_identities);
}

std::vector<uint64_t> plugin_scan_t::cell_ref_identities(int plugin_idx, const std::string & content) const
{
	std::vector<uint64_t> identities;
	sub_record_iter_t iter(content);
	sub_record_view_t sub_view;

	while (iter.next(sub_view))
	{
		if (sub_view.type != "FRMR")
			continue;

		const uint32_t raw_frmr = read_frmr_raw_index(sub_view.data, sub_view.size);
		identities.push_back(resolve_frmr(plugin_idx, raw_frmr));
	}

	return identities;
}

std::vector<std::vector<uint64_t>> plugin_scan_t::build_cell_ref_identities(
    const conflict_entry_t & entry,
    const std::vector<std::string> & contents) const
{
	std::vector<std::vector<uint64_t>> identities(contents.size());

	for (size_t i = 0; i < contents.size(); ++i)
		identities[i] = cell_ref_identities(entry.versions[i].plugin_idx, contents[i]);

	return identities;
}

std::unique_ptr<slot_result_t> plugin_scan_t::build_slot_result_for(const conflict_entry_t & entry)
{
	return std::make_unique<slot_result_t>(build_slot_result(entry));
}

const conflict_policy_t & plugin_scan_t::cached_conflict_policy(
    const std::string & rec_type,
    const std::string & sub_type)
{
	const std::string cache_key = rec_type + std::string(1, '\0') + sub_type;

	{
		std::shared_lock<std::shared_mutex> read_lock(*m_conflict_policy_mutex);
		auto it = m_conflict_policy_cache.find(cache_key);
		if (it != m_conflict_policy_cache.end())
			return it->second;
	}

	const auto policy = record_conflict::find_conflict_policy(rec_type, sub_type);

	std::unique_lock<std::shared_mutex> write_lock(*m_conflict_policy_mutex);
	return m_conflict_policy_cache.emplace(cache_key, policy).first->second;
}

static void accumulate_header_flags(
    const slot_result_t & sr,
    const std::vector<bool> & is_deleted,
    conflict_accumulator_t & accum)
{
	constexpr uint32_t meaningful_flags = record_header_flags::persistent | record_header_flags::blocked;

	std::vector<std::string> flag_values(sr.contents.size());
	for (size_t vi = 0; vi < sr.contents.size(); ++vi)
	{
		if (is_deleted[vi])
		{
			flag_values[vi] = non_existent_value;
			continue;
		}

		const uint32_t flags = record_header_flags::read_flags(sr.contents[vi]) & meaningful_flags;
		flag_values[vi] = std::to_string(flags);
	}

	accum.accumulate(flag_values, true);
}

void plugin_scan_t::compute_conflict(conflict_entry_t & entry)
{
	const size_t ver_count = entry.versions.size();

	const slot_result_t sr = build_slot_result(entry);
	const auto & is_deleted = sr.is_deleted;

	conflict_accumulator_t accum;

	for (const auto & slot : sr.aligned)
	{
		const auto & policy = cached_conflict_policy(entry.rec_type, slot.key.type);

		if (!m_ignored_conflict_sub_records.empty() &&
		    m_ignored_conflict_sub_records.contains({ entry.rec_type, slot.key.type }))
			continue;

		std::vector<std::string> slot_values(ver_count);
		const char * first_data = nullptr;
		size_t first_size = 0;

		for (size_t vi = 0; vi < ver_count; ++vi)
		{
			if (is_deleted[vi] || slot.indices[vi] == SIZE_MAX)
			{
				if (policy.skip_non_existent)
					slot_values[vi] = non_existent_value;

				continue;
			}

			const auto & sv = sr.parsed[vi][slot.indices[vi]];
			slot_values[vi] = format_value(sv.data, sv.size);
			if (!first_data)
			{
				first_data = sv.data;
				first_size = sv.size;
			}
		}

		const auto * schema = find_schema(entry.rec_type, slot.key.type, first_size);
		slot_eval_context_t ctx { slot, sr, is_deleted, accum, policy.skip_non_existent };
		if (schema && schema->field_count > 0 && first_data)
			evaluate_schema_fields(schema, ctx);
		else
			accum.accumulate(slot_values, policy.skip_non_existent);
	}

	accumulate_header_flags(sr, is_deleted, accum);

	entry.conflict_all = accum.worst_all;

	apply_worst_this(entry, accum);
}

size_t plugin_scan_t::plugin_count() const
{
	return m_plugins.size();
}

const std::string & plugin_scan_t::plugin_path(int idx) const
{
	return m_plugins[idx]->path;
}

std::string plugin_scan_t::plugin_filename(int idx) const
{
	return std::filesystem::path(m_plugins[idx]->path).filename().string();
}

const esm_reader_t & plugin_scan_t::plugin(int idx) const
{
	return m_plugins[idx]->esm;
}

esm_reader_t & plugin_scan_t::mutable_plugin(int idx)
{
	return m_plugins[idx]->esm;
}

const plugin_index_t & plugin_scan_t::index(int idx) const
{
	return m_plugins[idx]->index;
}

bool plugin_scan_t::is_active_plugin(int idx) const
{
	return idx == m_active_plugin_idx;
}

int plugin_scan_t::active_plugin_index() const
{
	return m_active_plugin_idx;
}

const std::vector<conflict_entry_t> & plugin_scan_t::entries() const
{
	return m_entries;
}

const conflict_entry_t * plugin_scan_t::find(const std::string & type, const std::string & id) const
{
	std::string key = type + std::string(1, '\0') + id;
	auto it = m_entry_lookup.find(key);
	if (it == m_entry_lookup.end())
		return nullptr;

	return &m_entries[it->second];
}

std::vector<std::string> plugin_scan_t::all_types() const
{
	std::set<std::string> unique;
	for (const auto & entry : m_entries)
		unique.insert(entry.rec_type);

	return std::vector<std::string>(unique.begin(), unique.end());
}

void plugin_scan_t::set_active_plugin(const std::string & filename)
{
	m_active_plugin_idx = static_cast<int>(m_plugins.size());

	auto plugin = std::make_unique<loaded_plugin_t>();
	plugin->path = filename;
	m_plugins.push_back(std::move(plugin));

	m_active_store.clear();
}

void plugin_scan_t::set_active_from_loaded(int plugin_idx)
{
	if (plugin_idx < 0 || plugin_idx >= static_cast<int>(m_plugins.size()))
		return;

	m_active_plugin_idx = plugin_idx;
	m_active_store.clear();

	auto & plugin = *m_plugins[plugin_idx];
	const auto & entries = plugin.index.entries();

	for (size_t i = 0; i < entries.size(); ++i)
	{
		plugin.esm.select_record(entries[i].record_index);
		const auto & rec = plugin.esm.get_record();
		m_active_store.add(entries[i].rec_type, entries[i].record_id, rec.content);
	}
}

void plugin_scan_t::clear_active_records()
{
	m_active_store.clear();
}

void plugin_scan_t::reload_active_plugin(const std::string & path)
{
	if (m_active_plugin_idx < 0 || m_active_plugin_idx >= static_cast<int>(m_plugins.size()))
		return;

	m_plugins[m_active_plugin_idx] = std::make_unique<loaded_plugin_t>(path);
	set_active_from_loaded(m_active_plugin_idx);
}

void plugin_scan_t::copy_record_to_active(int source_plugin, size_t record_index)
{
	if (m_active_plugin_idx < 0)
		return;

	m_plugins[source_plugin]->esm.select_record(record_index);
	const auto & rec = m_plugins[source_plugin]->esm.get_record();

	const auto & plugin_entries = m_plugins[source_plugin]->index.entries();
	if (record_index >= plugin_entries.size())
		return;

	const auto & indexed = plugin_entries[record_index];
	copy_record_to_active_raw(indexed.rec_type, indexed.record_id, rec.content);
}

void plugin_scan_t::copy_record_to_active_raw(
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & content)
{
	if (m_active_plugin_idx < 0)
		return;

	m_active_store.update_or_add(rec_type, record_id, content);
}

void plugin_scan_t::add_active_lock(const merge_lock_t & lock)
{
	for (auto & existing : m_merge_locks)
	{
		if (existing.same_target(lock))
		{
			existing = lock;
			return;
		}
	}

	m_merge_locks.push_back(lock);
}

void plugin_scan_t::remove_active_lock(const merge_lock_t & lock)
{
	auto it = std::remove_if(m_merge_locks.begin(), m_merge_locks.end(), [&](const merge_lock_t & existing) {
		return existing.same_target(lock);
	});
	m_merge_locks.erase(it, m_merge_locks.end());
}

bool plugin_scan_t::has_active_lock(const merge_lock_t & lock) const
{
	for (const auto & existing : m_merge_locks)
	{
		if (existing.same_target(lock))
			return true;
	}

	return false;
}

std::vector<merge_lock_t> plugin_scan_t::active_locks_for(const std::string & rec_type, const std::string & record_id)
    const
{
	std::vector<merge_lock_t> result;
	for (const auto & lock : m_merge_locks)
	{
		if (lock.rec_type == rec_type && lock.record_id == record_id)
			result.push_back(lock);
	}

	return result;
}

const std::vector<merge_lock_t> & plugin_scan_t::active_locks() const
{
	return m_merge_locks;
}

void plugin_scan_t::set_active_locks(const std::vector<merge_lock_t> & locks)
{
	m_merge_locks = locks;
}

const std::string * plugin_scan_t::find_active_content(const std::string & rec_type, const std::string & record_id)
    const
{
	return m_active_store.find_content(rec_type, record_id);
}

bool plugin_scan_t::resync_locks_to_active(const std::string & rec_type, const std::string & record_id)
{
	const auto * active_content = find_active_content(rec_type, record_id);
	if (active_content == nullptr)
		return false;

	bool any_lock_resynced = false;

	for (auto & lock : m_merge_locks)
	{
		if (lock.rec_type != rec_type || lock.record_id != record_id)
			continue;

		lock.frozen_content = *active_content;
		any_lock_resynced = true;

		if (lock.scope == lock_scope_t::group)
			lock.group_members =
			    sub_record_merge_t::group_members_in_range(lock.frozen_content, lock.group_start, lock.group_end);
	}

	return any_lock_resynced;
}

void plugin_scan_t::remove_from_active(const std::string & type, const std::string & id)
{
	m_active_store.remove(type, id);
}

void plugin_scan_t::recompute_single_conflict(const std::string & rec_type, const std::string & record_id)
{
	const std::string lookup_key = rec_type + std::string(1, '\0') + record_id;
	auto it_entry = m_entry_lookup.find(lookup_key);
	if (it_entry == m_entry_lookup.end())
	{
		const auto & store_records = m_active_store.records();
		for (size_t mi = 0; mi < store_records.size(); ++mi)
		{
			const auto & active_rec = store_records[mi];
			if (active_rec.rec_type != rec_type || active_rec.record_id != record_id)
				continue;

			record_version_t ver;
			ver.plugin_idx = m_active_plugin_idx;
			ver.record_index = mi;
			insert_or_update_version({ rec_type, record_id, "", "", ver });
			break;
		}

		return;
	}

	auto & entry = m_entries[it_entry->second];

	entry.versions.erase(
	    std::remove_if(
	        entry.versions.begin(),
	        entry.versions.end(),
	        [this](const record_version_t & ver) { return ver.plugin_idx == m_active_plugin_idx; }),
	    entry.versions.end());

	const auto & store_records = m_active_store.records();
	for (size_t mi = 0; mi < store_records.size(); ++mi)
	{
		const auto & active_rec = store_records[mi];
		if (active_rec.rec_type != rec_type || active_rec.record_id != record_id)
			continue;

		record_version_t ver;
		ver.plugin_idx = m_active_plugin_idx;
		ver.record_index = mi;
		entry.versions.push_back(ver);
		break;
	}

	std::sort(
	    entry.versions.begin(), entry.versions.end(), [](const record_version_t & lhs, const record_version_t & rhs) {
		return lhs.plugin_idx < rhs.plugin_idx;
	});

	entry.conflict_all = conflict_all_t::only_one;

	if (entry.versions.size() >= 2)
		compute_conflict(entry);
}

void plugin_scan_t::set_ignored_conflict_sub_records(const sub_record_key_set_t & ignored)
{
	const auto changed_types = record_conflict::changed_record_types(m_ignored_conflict_sub_records, ignored);
	m_ignored_conflict_sub_records = ignored;

	std::vector<size_t> entry_indices;
	for (size_t entry_index = 0; entry_index < m_entries.size(); ++entry_index)
	{
		const auto & entry = m_entries[entry_index];
		if (entry.versions.size() >= 2 && changed_types.contains(entry.rec_type))
			entry_indices.push_back(entry_index);
	}

	recompute_entries(entry_indices);
}

const sub_record_key_set_t & plugin_scan_t::ignored_conflict_sub_records() const
{
	return m_ignored_conflict_sub_records;
}

void plugin_scan_t::recompute_entries(const std::vector<size_t> & entry_indices)
{
	if (entry_indices.empty())
		return;

	const unsigned int hardware_threads = std::thread::hardware_concurrency();
	const size_t worker_count = hardware_threads == 0 ? 1 : static_cast<size_t>(hardware_threads);
	const size_t chunk = (entry_indices.size() + worker_count - 1) / worker_count;

	std::vector<std::vector<std::string>> worker_errors((entry_indices.size() + chunk - 1) / chunk);
	std::vector<std::thread> workers;
	for (size_t worker_index = 0; worker_index < worker_errors.size(); ++worker_index)
	{
		const size_t begin_pos = worker_index * chunk;
		const size_t end_pos = std::min(begin_pos + chunk, entry_indices.size());
		auto & error_log = worker_errors[worker_index];
		workers.emplace_back(
		    [this, &entry_indices, begin_pos, end_pos, &error_log]
		{
			for (size_t pos = begin_pos; pos < end_pos; ++pos)
			{
				auto & entry = m_entries[entry_indices[pos]];
				guard_entry_computation(entry, [this, &entry] { compute_conflict(entry); }, error_log);
			}
		});
	}

	for (auto & worker : workers)
		worker.join();

	for (const auto & error_log : worker_errors)
	{
		for (const auto & message : error_log)
			app_logger_t::add_log(message);
	}
}

std::string plugin_scan_t::read_record_content(int plugin_idx, size_t record_index)
{
	if (plugin_idx == m_active_plugin_idx)
	{
		if (record_index < m_active_store.count())
			return m_active_store.record_content(record_index);

		return {};
	}

	if (plugin_idx < 0 || plugin_idx >= static_cast<int>(m_plugins.size()))
		return {};

	m_plugins[plugin_idx]->esm.select_record(record_index);
	return m_plugins[plugin_idx]->esm.get_record().content;
}

bool plugin_scan_t::has_active() const
{
	return m_active_plugin_idx >= 0;
}

size_t plugin_scan_t::active_record_count() const
{
	return m_active_store.count();
}

const std::string & plugin_scan_t::active_record_content(size_t index) const
{
	return m_active_store.record_content(index);
}

const std::string & plugin_scan_t::active_record_type(size_t index) const
{
	return m_active_store.record_type(index);
}

const std::string & plugin_scan_t::active_record_id(size_t index) const
{
	return m_active_store.record_id(index);
}

size_t plugin_scan_t::itm_count(int plugin_idx) const
{
	size_t count = 0;
	for (const auto & entry : m_entries)
	{
		for (const auto & ver : entry.versions)
		{
			if (ver.plugin_idx == plugin_idx && ver.status == conflict_this_t::identical_to_master)
			{
				++count;
				break;
			}
		}
	}
	return count;
}

std::vector<const conflict_entry_t *> plugin_scan_t::itm_entries(int plugin_idx) const
{
	std::vector<const conflict_entry_t *> result;
	for (const auto & entry : m_entries)
	{
		for (const auto & ver : entry.versions)
		{
			if (ver.plugin_idx == plugin_idx && ver.status == conflict_this_t::identical_to_master)
			{
				result.push_back(&entry);
				break;
			}
		}
	}
	return result;
}
