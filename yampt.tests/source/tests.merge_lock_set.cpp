#include <catch2/catch_all.hpp>
#include <scanner/merge_lock_set.hpp>
#include <scanner/sub_record_merge.hpp>
#include <session/plugin_session.hpp>
#include <string>

namespace {

merge_lock_t make_whole_record_lock(const std::string & record_id, const std::string & frozen_content)
{
	merge_lock_t lock;
	lock.rec_type = "WEAP";
	lock.record_id = record_id;
	lock.scope = lock_scope_t::whole_record;
	lock.frozen_content = frozen_content;
	return lock;
}

merge_lock_t make_sub_record_lock(const std::string & record_id, const std::string & sub_type)
{
	merge_lock_t lock;
	lock.rec_type = "WEAP";
	lock.record_id = record_id;
	lock.scope = lock_scope_t::sub_record;
	lock.sub_type = sub_type;
	return lock;
}

std::string build_sub_record(const std::string & sub_id, const std::string & content)
{
	std::string size_bytes(4, '\0');
	size_bytes[0] = static_cast<char>(content.size());
	return sub_id + size_bytes + content;
}

} // namespace

TEST_CASE("merge_lock_set_t::add, same target replaces the existing lock", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	locks.add(make_whole_record_lock("iron_helm", "second"));
	REQUIRE(locks.all().size() == 1);
	REQUIRE(locks.all()[0].frozen_content == "second");
}

TEST_CASE("merge_lock_set_t::add, different targets are both kept", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	locks.add(make_sub_record_lock("iron_helm", "FNAM"));
	locks.add(make_whole_record_lock("steel_helm", "third"));
	REQUIRE(locks.all().size() == 3);
}

TEST_CASE("merge_lock_set_t::remove, removes only the lock with the same target", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	locks.add(make_whole_record_lock("steel_helm", "second"));
	locks.remove(make_whole_record_lock("iron_helm", "other content"));
	REQUIRE(locks.all().size() == 1);
	REQUIRE(locks.all()[0].record_id == "steel_helm");
}

TEST_CASE("merge_lock_set_t::has, matches on target and not on frozen content", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	REQUIRE(locks.has(make_whole_record_lock("iron_helm", "other content")));
	REQUIRE_FALSE(locks.has(make_whole_record_lock("steel_helm", "first")));
	REQUIRE_FALSE(locks.has(make_sub_record_lock("iron_helm", "FNAM")));
}

TEST_CASE("merge_lock_set_t::locks_for, returns the locks of one record in insertion order", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	locks.add(make_whole_record_lock("steel_helm", "second"));
	locks.add(make_sub_record_lock("iron_helm", "FNAM"));
	const auto found = locks.locks_for("WEAP", "iron_helm");
	REQUIRE(found.size() == 2);
	REQUIRE(found[0].scope == lock_scope_t::whole_record);
	REQUIRE(found[1].scope == lock_scope_t::sub_record);
	REQUIRE(locks.locks_for("ARMO", "iron_helm").empty());
}

TEST_CASE("merge_lock_set_t::replace_all, replaces every lock and empty clears them", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "first"));
	locks.replace_all({ make_whole_record_lock("steel_helm", "a"), make_whole_record_lock("glass_helm", "b") });
	REQUIRE(locks.all().size() == 2);
	REQUIRE(locks.all()[0].record_id == "steel_helm");
	locks.replace_all({});
	REQUIRE(locks.all().empty());
}

TEST_CASE("merge_lock_set_t::resync_to_content, record lock takes the new content and reports a change", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "old"));
	locks.add(make_whole_record_lock("steel_helm", "untouched"));
	REQUIRE(locks.resync_to_content("WEAP", "iron_helm", "new"));
	REQUIRE(locks.all()[0].frozen_content == "new");
	REQUIRE(locks.all()[1].frozen_content == "untouched");
}

TEST_CASE("merge_lock_set_t::resync_to_content, record without a lock reports no change", "[u]")
{
	merge_lock_set_t locks;
	locks.add(make_whole_record_lock("iron_helm", "old"));
	REQUIRE_FALSE(locks.resync_to_content("WEAP", "steel_helm", "new"));
	REQUIRE(locks.all()[0].frozen_content == "old");
}

TEST_CASE("merge_lock_set_t::resync_to_content, group lock recomputes its members from the new content", "[u]")
{
	const auto sub_records =
	    build_sub_record("NAME", "a") + build_sub_record("FNAM", "b") + build_sub_record("DATA", "c");
	std::string content = "WEAP" + std::string(4, '\0') + std::string(8, '\0') + sub_records;
	content[4] = static_cast<char>(sub_records.size());
	merge_lock_t lock;
	lock.rec_type = "WEAP";
	lock.record_id = "glass_helm";
	lock.scope = lock_scope_t::group;
	lock.group_start = 0;
	lock.group_end = 2;
	merge_lock_set_t locks;
	locks.add(lock);
	REQUIRE(locks.resync_to_content("WEAP", "glass_helm", content));
	REQUIRE(locks.all()[0].group_members == sub_record_merge_t::group_members_in_range(content, 0, 2));
	REQUIRE(locks.all()[0].group_members.size() == 2);
}

TEST_CASE("plugin_session_t::unload_all, empties the merge locks", "[u][qt]")
{
	plugin_session_t session;
	session.locks().add(make_whole_record_lock("iron_helm", "first"));
	session.unload_all();
	REQUIRE(session.locks().all().empty());
}

TEST_CASE("plugin_session_t::resync_locks_to_active, record absent from the active plugin reports no change", "[u][qt]")
{
	plugin_session_t session;
	session.scan().set_active_plugin("Merged Patch.esp");
	session.locks().add(make_whole_record_lock("iron_helm", "frozen"));
	REQUIRE_FALSE(session.resync_locks_to_active("WEAP", "iron_helm"));
	REQUIRE(session.locks().all()[0].frozen_content == "frozen");
}

TEST_CASE("plugin_session_t::resync_locks_to_active, active record content refreshes the lock", "[u][qt]")
{
	plugin_session_t session;
	session.scan().set_active_plugin("Merged Patch.esp");
	session.scan().copy_record_to_active_raw("WEAP", "iron_helm", "current");
	session.locks().add(make_whole_record_lock("iron_helm", "frozen"));
	REQUIRE(session.resync_locks_to_active("WEAP", "iron_helm"));
	REQUIRE(session.locks().all()[0].frozen_content == "current");
}