#pragma once
#include "merge_patch_store.hpp"
#include <string>
#include <vector>

class merge_lock_set_t
{
public:
	void add(const merge_lock_t & lock);
	void remove(const merge_lock_t & lock);
	bool has(const merge_lock_t & lock) const;
	std::vector<merge_lock_t> locks_for(const std::string & rec_type, const std::string & record_id) const;
	const std::vector<merge_lock_t> & all() const;
	void replace_all(const std::vector<merge_lock_t> & locks);
	bool resync_to_content(const std::string & rec_type, const std::string & record_id, const std::string & content);

private:
	std::vector<merge_lock_t> m_locks;
};