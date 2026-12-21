#include "merge_lock_set.hpp"
#include "sub_record_merge.hpp"
#include <algorithm>

void merge_lock_set_t::add(const merge_lock_t & lock)
{
	for (auto & existing : m_locks)
	{
		if (existing.same_target(lock))
		{
			existing = lock;
			return;
		}
	}
	m_locks.push_back(lock);
}

void merge_lock_set_t::remove(const merge_lock_t & lock)
{
	auto it = std::remove_if(
	    m_locks.begin(), m_locks.end(), [&](const merge_lock_t & existing) { return existing.same_target(lock); });
	m_locks.erase(it, m_locks.end());
}

bool merge_lock_set_t::has(const merge_lock_t & lock) const
{
	for (const auto & existing : m_locks)
	{
		if (existing.same_target(lock))
			return true;
	}
	return false;
}

std::vector<merge_lock_t> merge_lock_set_t::locks_for(const std::string & rec_type, const std::string & record_id) const
{
	std::vector<merge_lock_t> result;
	for (const auto & lock : m_locks)
	{
		if (lock.rec_type == rec_type && lock.record_id == record_id)
			result.push_back(lock);
	}
	return result;
}

const std::vector<merge_lock_t> & merge_lock_set_t::all() const
{
	return m_locks;
}

void merge_lock_set_t::replace_all(const std::vector<merge_lock_t> & locks)
{
	m_locks = locks;
}

bool merge_lock_set_t::resync_to_content(
    const std::string & rec_type,
    const std::string & record_id,
    const std::string & content)
{
	bool any_lock_resynced = false;
	for (auto & lock : m_locks)
	{
		if (lock.rec_type != rec_type || lock.record_id != record_id)
			continue;
		lock.frozen_content = content;
		any_lock_resynced = true;
		if (lock.scope == lock_scope_t::group)
			lock.group_members =
			    sub_record_merge_t::group_members_in_range(lock.frozen_content, lock.group_start, lock.group_end);
	}
	return any_lock_resynced;
}