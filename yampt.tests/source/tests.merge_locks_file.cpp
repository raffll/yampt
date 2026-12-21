#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/merge_locks_file.hpp>
#include <filesystem>
#include <string>
#include <vector>
#include <QSettings>

namespace {

std::string locks_path(const std::string & filename)
{
	return (test_temp::dir() / filename).string();
}

merge_lock_t make_field_lock()
{
	merge_lock_t lock;
	lock.rec_type = "NPC_";
	lock.record_id = "lock_npc";
	lock.scope = lock_scope_t::field;
	lock.sub_type = "NPDT";
	lock.occurrence = 1;
	lock.field_index = 3;
	lock.bit_index = 2;
	lock.sub_size = 52;
	lock.group_start = 4;
	lock.group_end = 6;
	lock.frozen_content = std::string("ab\0cd", 5);
	return lock;
}

} // namespace

TEST_CASE("merge_locks_file::path_in_directory, joins the locks file name", "[u]")
{
	REQUIRE(merge_locks_file::path_in_directory("/output") == "/output/Merged Patch.esp.locks");
}

TEST_CASE("merge_locks_file::path_in_directory, empty directory gives empty path", "[u]")
{
	REQUIRE(merge_locks_file::path_in_directory("").empty());
}

TEST_CASE("merge_locks_file::save, writes one array entry per lock under its keys", "[i]")
{
	const auto path = locks_path("yampt_locks_keys.locks");
	merge_locks_file::save(path, { make_field_lock() });

	QSettings sidecar(QString::fromStdString(path), QSettings::IniFormat);
	REQUIRE(sidecar.beginReadArray("locks") == 1);
	sidecar.setArrayIndex(0);
	REQUIRE(sidecar.value("rec_type").toString() == "NPC_");
	REQUIRE(sidecar.value("record_id").toString() == "lock_npc");
	REQUIRE(sidecar.value("scope").toInt() == 2);
	REQUIRE(sidecar.value("sub_type").toString() == "NPDT");
	REQUIRE(sidecar.value("occurrence").toInt() == 1);
	REQUIRE(sidecar.value("field_index").toInt() == 3);
	REQUIRE(sidecar.value("bit_index").toInt() == 2);
	REQUIRE(sidecar.value("sub_size").toInt() == 52);
	REQUIRE(sidecar.value("group_start").toInt() == 4);
	REQUIRE(sidecar.value("group_end").toInt() == 6);
	REQUIRE(sidecar.value("frozen").toString() == "YWIAY2Q=");
	sidecar.endArray();

	std::filesystem::remove(path);
}

TEST_CASE("merge_locks_file::load, round-trips every saved field", "[i]")
{
	const auto path = locks_path("yampt_locks_round.locks");
	const auto saved = make_field_lock();
	merge_locks_file::save(path, { saved, saved });

	const auto loaded = merge_locks_file::load(path);
	REQUIRE(loaded.size() == 2);
	REQUIRE(loaded[1].rec_type == "NPC_");
	REQUIRE(loaded[1].record_id == "lock_npc");
	REQUIRE(loaded[1].scope == lock_scope_t::field);
	REQUIRE(loaded[1].sub_type == "NPDT");
	REQUIRE(loaded[1].occurrence == 1);
	REQUIRE(loaded[1].field_index == 3);
	REQUIRE(loaded[1].bit_index == 2);
	REQUIRE(loaded[1].sub_size == 52);
	REQUIRE(loaded[1].group_start == 4);
	REQUIRE(loaded[1].group_end == 6);
	REQUIRE(loaded[1].frozen_content == saved.frozen_content);

	std::filesystem::remove(path);
}

TEST_CASE("merge_locks_file::save, no locks removes the file", "[i]")
{
	const auto path = locks_path("yampt_locks_empty.locks");
	merge_locks_file::save(path, { make_field_lock() });
	REQUIRE(std::filesystem::exists(path));

	merge_locks_file::save(path, {});
	REQUIRE_FALSE(std::filesystem::exists(path));
}

TEST_CASE("merge_locks_file::save, empty path writes nothing", "[i]")
{
	merge_locks_file::save("", { make_field_lock() });
	REQUIRE(merge_locks_file::load("").empty());
}

TEST_CASE("merge_locks_file::load, missing file gives no locks", "[i]")
{
	REQUIRE(merge_locks_file::load(locks_path("yampt_locks_missing.locks")).empty());
}

TEST_CASE("merge_locks_file::load, skips a lock with an invalid scope", "[i]")
{
	const auto path = locks_path("yampt_locks_scope.locks");
	std::filesystem::remove(path);
	{
		QSettings sidecar(QString::fromStdString(path), QSettings::IniFormat);
		sidecar.beginWriteArray("locks");
		sidecar.setArrayIndex(0);
		sidecar.setValue("rec_type", "ACTI");
		sidecar.setValue("scope", 99);
		sidecar.setArrayIndex(1);
		sidecar.setValue("rec_type", "BOOK");
		sidecar.setValue("record_id", "kept");
		sidecar.setValue("scope", 0);
		sidecar.endArray();
	}

	const auto loaded = merge_locks_file::load(path);
	REQUIRE(loaded.size() == 1);
	REQUIRE(loaded[0].rec_type == "BOOK");
	REQUIRE(loaded[0].record_id == "kept");
	REQUIRE(loaded[0].scope == lock_scope_t::whole_record);
	REQUIRE(loaded[0].field_index == -1);
	REQUIRE(loaded[0].group_start == -1);

	std::filesystem::remove(path);
}
