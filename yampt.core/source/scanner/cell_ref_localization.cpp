#include "cell_ref_localization.hpp"
#include "../decoder/sub_record_iter.hpp"
#include "../utility/app_logger.hpp"
#include "../utility/string_utils.hpp"
#include <cstring>

namespace cell_ref_localization {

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

std::string localize_refs(const localize_request_t & request)
{
	const auto & content = request.content;
	auto & active_masters = request.active_masters;

	const auto spans = collect_ref_spans(content);

	std::string result = content;
	for (auto it_span = spans.rbegin(); it_span != spans.rend(); ++it_span)
	{
		// A record with a broken reference is blocked before it gets here (record_broken_reason). The master byte of
		// such a reference names no owner, so it is left as it is.
		if (!frmr_resolution::broken_ref_reason(request.source, it_span->raw_frmr).empty())
			continue;

		const auto owner = frmr_resolution::owner_file(request.source, it_span->raw_frmr);
		if (request.is_owner_excluded && request.is_owner_excluded(owner))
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

std::vector<std::string> active_ref_owner_files(
    const merge_patch_store_t & active_store,
    const frmr_resolution::plugin_ref_t & active_plugin)
{
	std::vector<std::string> owners;

	for (size_t i = 0; i < active_store.count(); ++i)
	{
		if (active_store.record_type(i) != "CELL")
			continue;

		const auto & content = active_store.record_content(i);
		sub_record_iter_t iter(content);
		sub_record_view_t view;
		while (iter.next(view))
		{
			if (!is_ref_number_sub(view.type))
				continue;

			const uint32_t raw_frmr = read_frmr_raw_index(view.data, view.size);
			if ((raw_frmr >> 24) == 0)
				continue;

			const auto owner = frmr_resolution::owner_file(active_plugin, raw_frmr);
			if (!owner.empty() && find_master_position(owners, owner) < 0)
				owners.push_back(owner);
		}
	}

	return owners;
}

void rebase_active_masters(const rebase_request_t & request)
{
	auto & active_store = request.active_store;
	auto & active_masters = request.active_masters;
	const auto & new_masters = request.new_masters;

	std::vector<std::pair<std::string, std::string>> rebased;
	for (size_t i = 0; i < active_store.count(); ++i)
	{
		if (active_store.record_type(i) != "CELL")
			continue;

		std::string content = active_store.record_content(i);
		bool changed = false;
		sub_record_iter_t iter(active_store.record_content(i));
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
				    "[error] rebase masters: CELL \"" + active_store.record_id(i) + "\" reference " +
				    std::to_string(raw_frmr & 0x00FFFFFF) + " names master " + std::to_string(local_master) +
				    " but the active plugin has " + std::to_string(active_masters.size()) + " masters\r\n");
				continue;
			}

			const int position = find_master_position(new_masters, active_masters[local_master - 1]);
			if (position < 0)
			{
				app_logger_t::add_log(
				    "[error] rebase masters: CELL \"" + active_store.record_id(i) + "\" reference owner \"" +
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
			rebased.emplace_back(active_store.record_id(i), std::move(content));
	}

	for (const auto & [record_id, content] : rebased)
		active_store.update_or_add("CELL", record_id, content);

	active_masters = new_masters;
}

} // namespace cell_ref_localization
