#include "merge_locks_reapply.hpp"
#include <scanner/merge_patch_ops.hpp>
#include <scanner/sub_record_merge.hpp>
#include <optional>

namespace merge_locks_reapply {

namespace {

int frozen_sub_record_index(const merge_lock_t & lock)
{
	const auto frozen_subs = sub_record_merge_t::parse_sub_records(lock.frozen_content);
	return sub_record_merge_t::find_by_type_and_occurrence(frozen_subs, lock.sub_type, lock.occurrence);
}

patch_result_t patch_field_lock(const std::string & merge_content, const merge_lock_t & lock, int frozen_idx)
{
	return merge_patch_ops_t::patch_field(
	    merge_content, lock.frozen_content, lock.rec_type, lock.sub_type, lock.sub_size, frozen_idx, lock.field_index);
}

patch_result_t patch_bit_lock(const std::string & merge_content, const merge_lock_t & lock, int frozen_idx)
{
	merge_patch_ops_t::bit_patch_params_t params;
	params.record_type = lock.rec_type;
	params.sub_type = lock.sub_type;
	params.sub_size = lock.sub_size;
	params.binary_idx = frozen_idx;
	params.field_idx = lock.field_index;
	params.bit_index = lock.bit_index;
	return merge_patch_ops_t::patch_bit(merge_content, lock.frozen_content, params);
}

std::optional<patch_result_t> patch_for_lock(const std::string & merge_content, const merge_lock_t & lock)
{
	if (merge_content.empty())
		return std::nullopt;

	if (lock.scope == lock_scope_t::group)
		return merge_patch_ops_t::patch_group(merge_content, lock.frozen_content, lock.group_members);

	const int frozen_idx = frozen_sub_record_index(lock);
	if (frozen_idx < 0)
		return std::nullopt;

	switch (lock.scope)
	{
	case lock_scope_t::sub_record:
		return merge_patch_ops_t::patch_sub_record(merge_content, lock.frozen_content, lock.sub_type, frozen_idx);

	case lock_scope_t::field:
		return patch_field_lock(merge_content, lock, frozen_idx);

	case lock_scope_t::bit:
		return patch_bit_lock(merge_content, lock, frozen_idx);

	case lock_scope_t::whole_record:
	case lock_scope_t::group:
		break;
	}

	return std::nullopt;
}

} // namespace

void reapply(plugin_scan_t & scan, const merge_lock_set_t & locks)
{
	for (const auto & lock : locks.all())
	{
		if (lock.scope == lock_scope_t::whole_record)
		{
			scan.copy_record_to_active_raw(lock.rec_type, lock.record_id, lock.frozen_content);
			continue;
		}

		const auto * current = scan.find_active_content(lock.rec_type, lock.record_id);
		const std::string merge_content = current ? *current : std::string {};

		const auto result = patch_for_lock(merge_content, lock);
		if (result && result->success)
			scan.copy_record_to_active_raw(lock.rec_type, lock.record_id, result->content);
	}
}

std::string capture_content(const plugin_scan_t & scan, const merge_lock_t & lock)
{
	const auto * active_content = scan.find_active_content(lock.rec_type, lock.record_id);
	if (active_content == nullptr)
		return {};

	return *active_content;
}

} // namespace merge_locks_reapply
