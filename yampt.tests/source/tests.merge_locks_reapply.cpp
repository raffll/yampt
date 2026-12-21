#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/merge_locks_reapply.hpp>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result = type;
	const auto size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	return result + data;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header = rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(8, '\0');
	return header + subs;
}

std::string make_acti(const std::string & record_id, const std::string & display_name)
{
	return make_record("ACTI", make_sub("NAME", record_id + '\0') + make_sub("FNAM", display_name + '\0'));
}

merge_lock_t make_lock(lock_scope_t scope, const std::string & frozen_content)
{
	merge_lock_t lock;
	lock.rec_type = "ACTI";
	lock.record_id = "lock_acti";
	lock.scope = scope;
	lock.sub_type = "FNAM";
	lock.frozen_content = frozen_content;
	return lock;
}

std::string active_content_of(const plugin_scan_t & scan)
{
	const auto * content = scan.find_active_content("ACTI", "lock_acti");
	REQUIRE(content != nullptr);
	return *content;
}

std::string make_cell_data(int32_t grid_x, int32_t grid_y)
{
	std::string result(12, '\0');
	const uint32_t flags = 1;
	std::memcpy(result.data(), &flags, 4);
	std::memcpy(result.data() + 4, &grid_x, 4);
	std::memcpy(result.data() + 8, &grid_y, 4);
	return result;
}

std::string make_cell(int32_t grid_x, int32_t grid_y)
{
	return make_record(
	    "CELL",
	    make_sub("NAME", "lock_cell" + std::string(1, '\0')) + make_sub("DATA", make_cell_data(grid_x, grid_y)));
}

std::string make_body(char flag_byte)
{
	std::string data(4, '\0');
	data[2] = flag_byte;
	return make_record("BODY", make_sub("NAME", "lock_body" + std::string(1, '\0')) + make_sub("BYDT", data));
}

std::string make_armor(const std::string & male_part, const std::string & female_part)
{
	return make_record(
	    "ARMO",
	    make_sub("NAME", "lock_armo" + std::string(1, '\0')) + make_sub("BNAM", male_part + std::string(1, '\0')) +
	        make_sub("CNAM", female_part + std::string(1, '\0')));
}

merge_lock_t make_typed_lock(
    const std::string & rec_type,
    const std::string & record_id,
    lock_scope_t scope,
    const std::string & frozen_content)
{
	merge_lock_t lock;
	lock.rec_type = rec_type;
	lock.record_id = record_id;
	lock.scope = scope;
	lock.frozen_content = frozen_content;
	return lock;
}
} // namespace

TEST_CASE("merge_locks_reapply::reapply, whole record lock restores the frozen record", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ACTI", "lock_acti", make_acti("lock_acti", "Changed"));
	locks.replace_all({ make_lock(lock_scope_t::whole_record, make_acti("lock_acti", "Frozen")) });

	merge_locks_reapply::reapply(scan, locks);

	REQUIRE(active_content_of(scan) == make_acti("lock_acti", "Frozen"));
}

TEST_CASE("merge_locks_reapply::reapply, sub-record lock restores that sub-record only", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ACTI", "lock_acti", make_acti("lock_acti", "Changed"));
	locks.replace_all({ make_lock(lock_scope_t::sub_record, make_acti("lock_acti", "Frozen")) });

	merge_locks_reapply::reapply(scan, locks);

	REQUIRE(active_content_of(scan) == make_acti("lock_acti", "Frozen"));
}

TEST_CASE("merge_locks_reapply::reapply, sub-record lock without the active record changes nothing", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	locks.replace_all({ make_lock(lock_scope_t::sub_record, make_acti("lock_acti", "Frozen")) });

	merge_locks_reapply::reapply(scan, locks);

	REQUIRE(scan.find_active_content("ACTI", "lock_acti") == nullptr);
}

TEST_CASE("merge_locks_reapply::reapply, sub-record lock missing from the frozen record changes nothing", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ACTI", "lock_acti", make_acti("lock_acti", "Changed"));
	locks.replace_all({ make_lock(lock_scope_t::sub_record, make_record("ACTI", make_sub("NAME", "lock_acti\0"))) });

	merge_locks_reapply::reapply(scan, locks);

	REQUIRE(active_content_of(scan) == make_acti("lock_acti", "Changed"));
}

TEST_CASE("merge_locks_reapply::capture_content, returns the active record content", "[i]")
{
	plugin_scan_t scan;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ACTI", "lock_acti", make_acti("lock_acti", "Changed"));

	const auto lock = make_lock(lock_scope_t::whole_record, "");

	REQUIRE(merge_locks_reapply::capture_content(scan, lock) == make_acti("lock_acti", "Changed"));
}

TEST_CASE("merge_locks_reapply::capture_content, record not in the active plugin gives empty content", "[i]")
{
	plugin_scan_t scan;
	scan.set_active_plugin("Merged Patch.esp");

	REQUIRE(merge_locks_reapply::capture_content(scan, make_lock(lock_scope_t::whole_record, "")).empty());
}

TEST_CASE("merge_locks_reapply::reapply, field lock restores that field only", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("CELL", "lock_cell", make_cell(5, 10));
	auto lock = make_typed_lock("CELL", "lock_cell", lock_scope_t::field, make_cell(99, 77));
	lock.sub_type = "DATA";
	lock.sub_size = 12;
	lock.field_index = 1;
	locks.replace_all({ lock });
	merge_locks_reapply::reapply(scan, locks);
	const auto * content = scan.find_active_content("CELL", "lock_cell");
	REQUIRE(content != nullptr);
	REQUIRE(*content == make_cell(99, 10));
}

TEST_CASE("merge_locks_reapply::reapply, bit lock restores that bit only", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("BODY", "lock_body", make_body(static_cast<char>(0x02)));
	auto lock = make_typed_lock("BODY", "lock_body", lock_scope_t::bit, make_body(static_cast<char>(0x01)));
	lock.sub_type = "BYDT";
	lock.sub_size = 4;
	lock.field_index = 2;
	lock.bit_index = 0;
	locks.replace_all({ lock });
	merge_locks_reapply::reapply(scan, locks);
	const auto * content = scan.find_active_content("BODY", "lock_body");
	REQUIRE(content != nullptr);
	REQUIRE(*content == make_body(static_cast<char>(0x03)));
}

TEST_CASE("merge_locks_reapply::reapply, group lock restores the group members", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	scan.copy_record_to_active_raw("ARMO", "lock_armo", make_armor("old_male", "old_female"));
	auto lock = make_typed_lock("ARMO", "lock_armo", lock_scope_t::group, make_armor("new_male", "new_female"));
	lock.group_members = { { "BNAM", 1 }, { "CNAM", 2 } };
	locks.replace_all({ lock });
	merge_locks_reapply::reapply(scan, locks);
	const auto * content = scan.find_active_content("ARMO", "lock_armo");
	REQUIRE(content != nullptr);
	REQUIRE(*content == make_armor("new_male", "new_female"));
}

TEST_CASE("merge_locks_reapply::reapply, group lock without the active record changes nothing", "[i]")
{
	plugin_scan_t scan;
	merge_lock_set_t locks;
	scan.set_active_plugin("Merged Patch.esp");
	auto lock = make_typed_lock("ARMO", "lock_armo", lock_scope_t::group, make_armor("new_male", "new_female"));
	lock.group_members = { { "BNAM", 1 }, { "CNAM", 2 } };
	locks.replace_all({ lock });
	merge_locks_reapply::reapply(scan, locks);
	REQUIRE(scan.find_active_content("ARMO", "lock_armo") == nullptr);
}
