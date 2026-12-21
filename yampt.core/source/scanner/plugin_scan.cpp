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
#include <exception>
#include <filesystem>
#include <memory>
#include <set>
#include <stdexcept>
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

int plugin_scan_t::find_master_loaded_before(int plugin_idx, const std::string & master_filename) const
{
	for (int i = 0; i < plugin_idx; ++i)
	{
		if (string_utils::case_insensitive_equal(plugin_filename(i), master_filename))
			return i;
	}

	return -1;
}

plugin_scan_t::frmr_master_state_t plugin_scan_t::frmr_master_state(int plugin_idx, uint32_t raw_frmr) const
{
	const uint32_t local_master = raw_frmr >> 24;
	if (local_master == 0)
		return frmr_master_state_t::own;

	const auto & masters = m_plugins[plugin_idx]->master_files;
	if (local_master > masters.size())
		return frmr_master_state_t::invalid_master;

	if (find_master_loaded_before(plugin_idx, masters[local_master - 1]) < 0)
		return frmr_master_state_t::master_not_loaded_before;

	return frmr_master_state_t::master;
}

uint64_t plugin_scan_t::resolve_frmr(int plugin_idx, uint32_t raw_frmr) const
{
	const uint64_t own_owner = static_cast<uint64_t>(plugin_idx) << 32;

	switch (frmr_master_state(plugin_idx, raw_frmr))
	{
	case frmr_master_state_t::own:
	case frmr_master_state_t::master_not_loaded_before:
		return own_owner | (raw_frmr & 0x00FFFFFF);
	case frmr_master_state_t::invalid_master:
		return own_owner | raw_frmr;
	case frmr_master_state_t::master:
		break;
	}

	const auto & master_filename = m_plugins[plugin_idx]->master_files[(raw_frmr >> 24) - 1];
	return (static_cast<uint64_t>(find_master_loaded_before(plugin_idx, master_filename)) << 32) |
	       (raw_frmr & 0x00FFFFFF);
}

std::vector<plugin_scan_t::frmr_master_problems_t> plugin_scan_t::count_frmr_master_problems()
{
	std::vector<frmr_master_problems_t> problems(m_plugins.size());

	for (int plugin_idx = 0; plugin_idx < static_cast<int>(m_plugins.size()); ++plugin_idx)
	{
		for (const auto & rec : m_plugins[plugin_idx]->index.entries())
		{
			if (rec.rec_type != "CELL")
				continue;

			const auto content = read_record_content(plugin_idx, rec.record_index);
			sub_record_iter_t iter(content);
			sub_record_view_t sub_view;

			while (iter.next(sub_view))
			{
				if (sub_view.type != "FRMR")
					continue;

				const auto state = frmr_master_state(plugin_idx, read_frmr_raw_index(sub_view.data, sub_view.size));
				if (state == frmr_master_state_t::master_not_loaded_before)
					++problems[plugin_idx].master_not_loaded_before;
				else if (state == frmr_master_state_t::invalid_master)
					++problems[plugin_idx].invalid_master;
			}
		}
	}

	return problems;
}

std::string plugin_scan_t::broken_ref_reason(int plugin_idx, uint32_t raw_frmr) const
{
	const auto state = frmr_master_state(plugin_idx, raw_frmr);
	std::string reason;
	if (state == frmr_master_state_t::master_not_loaded_before)
		reason = "the placed reference names a master that is not loaded before it";
	else if (state == frmr_master_state_t::invalid_master)
		reason = "the placed reference has an invalid master number";
	else
		return {};
	return "reference " + std::to_string(raw_frmr & 0x00FFFFFF) + " of " + plugin_filename(plugin_idx) + ": " + reason +
	       " (the load order is wrong or a master is missing)";
}

std::string plugin_scan_t::first_broken_ref_reason(int plugin_idx, const std::string & content) const
{
	sub_record_iter_t iter(content);
	sub_record_view_t sub_view;
	while (iter.next(sub_view))
	{
		if (sub_view.type != "FRMR")
			continue;
		auto reason = broken_ref_reason(plugin_idx, read_frmr_raw_index(sub_view.data, sub_view.size));
		if (!reason.empty())
			return reason;
	}
	return {};
}

std::string plugin_scan_t::record_broken_reason(const std::string & rec_type, const std::string & record_id)
{
	if (rec_type != "CELL")
		return {};

	std::string result;
	for (int plugin_idx = 0; plugin_idx < static_cast<int>(m_plugins.size()); ++plugin_idx)
	{
		if (plugin_idx == m_active_plugin_idx)
			continue;

		const auto * indexed = m_plugins[plugin_idx]->index.find(rec_type, record_id);
		if (!indexed)
			continue;

		const auto reason = first_broken_ref_reason(plugin_idx, read_record_content(plugin_idx, indexed->record_index));
		if (reason.empty())
			continue;

		if (!result.empty())
			result += "; ";
		result += reason;
	}
	return result;
}

std::string plugin_scan_t::frmr_owner_file(int plugin_idx, uint32_t raw_frmr) const
{
	const uint32_t local_master = raw_frmr >> 24;
	if (local_master == 0)
		return plugin_filename(plugin_idx);

	const auto & masters = m_plugins[plugin_idx]->master_files;
	if (local_master - 1 >= masters.size())
		return {};

	return masters[local_master - 1];
}

static bool is_ref_group_end(const std::string & sub_type)
{
	return sub_type == "FRMR" || sub_type == "NAM0" || sub_type == "MVRF";
}

static bool is_ref_number_sub(const std::string & sub_type)
{
	return sub_type == "FRMR" || sub_type == "MVRF";
}

static void write_record_body_size(std::string & content)
{
	const auto body_size = domain_types::convert_uint_to_string_byte_array(content.size() - 16);
	content.replace(4, 4, body_size);
}

static int find_master_position(const std::vector<std::string> & masters, const std::string & filename)
{
	for (size_t i = 0; i < masters.size(); ++i)
	{
		if (string_utils::case_insensitive_equal(masters[i], filename))
			return static_cast<int>(i);
	}

	return -1;
}

namespace {
struct ref_span_t
{
	size_t start_offset;
	size_t frmr_offset;
	size_t end_offset;
	uint32_t raw_frmr;
};
} // namespace

static std::vector<ref_span_t> collect_ref_spans(const std::string & content)
{
	std::vector<ref_span_t> spans;
	size_t marker_offset = std::string::npos;
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	while (iter.next(view))
	{
		if (!spans.empty() && spans.back().end_offset == 0 && is_ref_group_end(view.type))
			spans.back().end_offset = view.offset;

		if (view.type == "MVRF")
			marker_offset = view.offset;
		else if (view.type != "CNDT" && view.type != "FRMR")
			marker_offset = std::string::npos;

		if (view.type != "FRMR")
			continue;

		const auto start_offset = marker_offset == std::string::npos ? view.offset : marker_offset;
		spans.push_back({ start_offset, view.offset, 0, read_frmr_raw_index(view.data, view.size) });
		marker_offset = std::string::npos;
	}
	if (!spans.empty() && spans.back().end_offset == 0)
		spans.back().end_offset = content.size();
	return spans;
}

std::string plugin_scan_t::localize_cell_refs_to_active(
    int source_plugin,
    const std::string & content,
    const owner_filter_fn_t & is_owner_excluded)
{
	if (m_active_plugin_idx < 0 || source_plugin == m_active_plugin_idx)
		return content;

	auto & active_masters = m_plugins[m_active_plugin_idx]->master_files;

	const auto spans = collect_ref_spans(content);

	std::string result = content;
	for (auto it_span = spans.rbegin(); it_span != spans.rend(); ++it_span)
	{
		// A record with a broken reference is blocked before it gets here (record_broken_reason). The master byte of
		// such a reference names no owner, so it is left as it is.
		if (!broken_ref_reason(source_plugin, it_span->raw_frmr).empty())
			continue;

		const auto owner = frmr_owner_file(source_plugin, it_span->raw_frmr);
		if (is_owner_excluded && is_owner_excluded(owner))
		{
			app_logger_t::add_log(
			    "[debug] cell reference " + std::to_string(it_span->raw_frmr & 0x00FFFFFF) + " of \"" + owner +
			        "\" left out of the active plugin\n",
			    true);
			result.erase(it_span->start_offset, it_span->end_offset - it_span->start_offset);
			continue;
		}

		int position = find_master_position(active_masters, owner);
		if (position < 0)
		{
			active_masters.push_back(owner);
			position = static_cast<int>(active_masters.size()) - 1;
		}

		const uint32_t localized = (static_cast<uint32_t>(position + 1) << 24) | (it_span->raw_frmr & 0x00FFFFFF);
		std::memcpy(&result[it_span->frmr_offset + 8], &localized, sizeof(uint32_t));

		if (it_span->start_offset != it_span->frmr_offset)
			std::memcpy(&result[it_span->start_offset + 8], &localized, sizeof(uint32_t));
	}

	if (result.size() != content.size())
		write_record_body_size(result);

	return result;
}

patch_result_t plugin_scan_t::patch_sub_record_from_plugin(int source_plugin, const sub_record_copy_t & copy)
{
	const auto localized_source = localize_cell_refs_to_active(source_plugin, copy.source_content, {});
	return merge_patch_ops_t::patch_sub_record(
	    copy.merge_content, localized_source, copy.sub_type, copy.binary_idx);
}

patch_result_t plugin_scan_t::patch_field_from_plugin(int source_plugin, const field_copy_t & copy)
{
	const auto & sub_record = copy.sub_record;
	const auto localized_source = localize_cell_refs_to_active(source_plugin, sub_record.source_content, {});
	return merge_patch_ops_t::patch_field(
	    sub_record.merge_content,
	    localized_source,
	    copy.record_type,
	    sub_record.sub_type,
	    copy.sub_size,
	    sub_record.binary_idx,
	    copy.field_idx);
}

std::vector<std::string> plugin_scan_t::active_ref_owner_files() const
{
	std::vector<std::string> owners;
	if (m_active_plugin_idx < 0)
		return owners;

	for (size_t i = 0; i < m_active_store.count(); ++i)
	{
		if (m_active_store.record_type(i) != "CELL")
			continue;

		const auto & content = m_active_store.record_content(i);
		sub_record_iter_t iter(content);
		sub_record_view_t view;
		while (iter.next(view))
		{
			if (!is_ref_number_sub(view.type))
				continue;

			const uint32_t raw_frmr = read_frmr_raw_index(view.data, view.size);
			if ((raw_frmr >> 24) == 0)
				continue;

			const auto owner = frmr_owner_file(m_active_plugin_idx, raw_frmr);
			if (!owner.empty() && find_master_position(owners, owner) < 0)
				owners.push_back(owner);
		}
	}

	return owners;
}

void plugin_scan_t::rebase_active_masters(const std::vector<std::string> & new_masters)
{
	if (m_active_plugin_idx < 0)
		return;

	auto & active_masters = m_plugins[m_active_plugin_idx]->master_files;

	std::vector<std::pair<std::string, std::string>> rebased;
	for (size_t i = 0; i < m_active_store.count(); ++i)
	{
		if (m_active_store.record_type(i) != "CELL")
			continue;

		std::string content = m_active_store.record_content(i);
		bool changed = false;
		sub_record_iter_t iter(m_active_store.record_content(i));
		sub_record_view_t view;
		while (iter.next(view))
		{
			if (!is_ref_number_sub(view.type))
				continue;

			const uint32_t raw_frmr = read_frmr_raw_index(view.data, view.size);
			const uint32_t local_master = raw_frmr >> 24;
			if (local_master == 0)
				continue;

			if (local_master - 1 >= active_masters.size())
			{
				app_logger_t::add_log(
				    "[error] rebase masters: CELL \"" + m_active_store.record_id(i) + "\" reference " +
				    std::to_string(raw_frmr & 0x00FFFFFF) + " names master " + std::to_string(local_master) +
				    " but the active plugin has " + std::to_string(active_masters.size()) + " masters\r\n");
				continue;
			}

			const int position = find_master_position(new_masters, active_masters[local_master - 1]);
			if (position < 0)
			{
				app_logger_t::add_log(
				    "[error] rebase masters: CELL \"" + m_active_store.record_id(i) + "\" reference owner \"" +
				    active_masters[local_master - 1] + "\" is not in the new master list\r\n");
				continue;
			}

			const uint32_t rebased_frmr = (static_cast<uint32_t>(position + 1) << 24) | (raw_frmr & 0x00FFFFFF);
			if (rebased_frmr == raw_frmr)
				continue;

			std::memcpy(&content[view.offset + 8], &rebased_frmr, sizeof(uint32_t));
			changed = true;
		}

		if (changed)
			rebased.emplace_back(m_active_store.record_id(i), std::move(content));
	}

	for (const auto & [record_id, content] : rebased)
		m_active_store.update_or_add("CELL", record_id, content);

	active_masters = new_masters;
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

void plugin_scan_t::run_entry_computation(const conflict_entry_t & entry, const std::function<void()> & work)
{
	try
	{
		work();
	}
	catch (const std::exception & error)
	{
		throw std::runtime_error(
		    "conflict computation failed for " + describe_entry_versions(entry) + ": " + error.what());
	}
}
std::string plugin_scan_t::capture_computation_failure(const std::function<void()> & computation)
{
	try
	{
		computation();
		return {};
	}
	catch (const std::exception & error)
	{
		return std::string("[error] ") + error.what();
	}
}
static void run_worker_capturing_failure(std::exception_ptr & failure, const std::function<void()> & worker_body)
{
	try
	{
		worker_body();
	}
	catch (...)
	{
		failure = std::current_exception();
	}
}
static void rethrow_first_failure(const std::vector<std::exception_ptr> & failures)
{
	for (const auto & failure : failures)
	{
		if (failure)
			std::rethrow_exception(failure);
	}
}
void plugin_scan_t::process_entry_range(size_t begin_index, size_t end_index)
{
	for (size_t entry_index = begin_index; entry_index < end_index; ++entry_index)
	{
		auto & entry = m_entries[entry_index];
		run_entry_computation(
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
		});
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
		std::vector<std::exception_ptr> worker_failures(worker_count_for_batch);

		std::vector<std::thread> workers;
		size_t worker_slot = 0;
		for (size_t chunk_start = batch_start; chunk_start < batch_end; chunk_start += chunk)
		{
			const size_t chunk_end = std::min(chunk_start + chunk, batch_end);
			auto & failure = worker_failures[worker_slot];
			workers.emplace_back([this, chunk_start, chunk_end, &failure]
			{
				run_worker_capturing_failure(
				    failure,
				    [this, chunk_start, chunk_end] { process_entry_range(chunk_start, chunk_end); });
			});

			++worker_slot;
		}

		for (auto & worker : workers)
			worker.join();

		rethrow_first_failure(worker_failures);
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
	if (indexed.rec_type == "CELL")
	{
		const auto blocked = record_broken_reason(indexed.rec_type, indexed.record_id);
		if (!blocked.empty())
		{
			app_logger_t::add_log("[warning] CELL \"" + indexed.record_id + "\" not copied, " + blocked + "\n");
			return;
		}

		copy_record_to_active_raw(
		    indexed.rec_type, indexed.record_id, localize_cell_refs_to_active(source_plugin, rec.content, {}));
		return;
	}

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

	std::vector<std::exception_ptr> worker_failures((entry_indices.size() + chunk - 1) / chunk);
	std::vector<std::thread> workers;
	for (size_t worker_index = 0; worker_index < worker_failures.size(); ++worker_index)
	{
		const size_t begin_pos = worker_index * chunk;
		const size_t end_pos = std::min(begin_pos + chunk, entry_indices.size());
		auto & failure = worker_failures[worker_index];
		workers.emplace_back([this, &entry_indices, begin_pos, end_pos, &failure]
		{
			run_worker_capturing_failure(
			    failure,
			    [this, &entry_indices, begin_pos, end_pos]
			{
				for (size_t pos = begin_pos; pos < end_pos; ++pos)
				{
					auto & entry = m_entries[entry_indices[pos]];
					run_entry_computation(entry, [this, &entry] { compute_conflict(entry); });
				}
			});
		});
	}

	for (auto & worker : workers)
		worker.join();

	rethrow_first_failure(worker_failures);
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
