#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/exclusion_rule_writer.hpp>
#include <settings_store.hpp>
#include <string>
#include <QByteArray>
#include <QFile>
namespace {
const QString writer_filename =
    QString::fromStdString((test_temp::dir() / "yampt_exclusion_rule_writer_test.ini").string());
const exclude_rule_t weapon_name_rule { exclude_kind_t::sub_record, "WEAP:FNAM" };
bool saved_file_has_rule()
{
	QFile file(writer_filename);
	if (!file.open(QIODevice::ReadOnly))
		return false;

	return file.readAll().contains("WEAP:FNAM");
}
} // namespace
TEST_CASE("exclusion_rule_writer::apply_change, added rule is in the file before the store closes", "[i]")
{
	QFile::remove(writer_filename);
	settings_store_t store(writer_filename);
	const auto count = exclusion_rule_writer::apply_change(store, { weapon_name_rule, true });
	REQUIRE(count == 1);
	REQUIRE(saved_file_has_rule());
	QFile::remove(writer_filename);
}
TEST_CASE("exclusion_rule_writer::apply_change, removed rule leaves the file before the store closes", "[i]")
{
	QFile::remove(writer_filename);
	settings_store_t store(writer_filename);
	exclusion_rule_writer::apply_change(store, { weapon_name_rule, true });
	REQUIRE(saved_file_has_rule());
	const auto count = exclusion_rule_writer::apply_change(store, { weapon_name_rule, false });
	REQUIRE(count == 0);
	REQUIRE_FALSE(saved_file_has_rule());
	QFile::remove(writer_filename);
}
TEST_CASE("exclusion_rule_writer::apply_change, adding a present rule keeps one copy", "[i]")
{
	QFile::remove(writer_filename);
	settings_store_t store(writer_filename);
	exclusion_rule_writer::apply_change(store, { weapon_name_rule, true });
	REQUIRE(exclusion_rule_writer::apply_change(store, { weapon_name_rule, true }) == 1);
	QFile::remove(writer_filename);
}
