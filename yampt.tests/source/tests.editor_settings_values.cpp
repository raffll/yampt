#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <controller/editor_settings.hpp>
#include <controller/exclusion_rule_writer.hpp>
#include <settings_store.hpp>
#include <string>
#include <QFile>
#include <QSettings>

namespace {

const QString editor_values_filename =
    QString::fromStdString((test_temp::dir() / "yampt_settings_editor_values_test.ini").string());

void write_editor_values_file()
{
QFile::remove(editor_values_filename);
QSettings writer(editor_values_filename, QSettings::IniFormat);
writer.setValue("Editor/DisplayCodepage", 1251);
writer.setValue("merge/excludes", "file:a.esp;type:NPC_");
writer.setValue("merge/fog_fix", false);
writer.setValue("merge/summon_fix", false);
writer.setValue("merge/cell_name_fix", false);
writer.setValue("Paths/OutputDirFolder", "folder_out");
writer.setValue("Paths/OutputDirMo2", "mo2_out");
writer.setValue("Paths/OutputDirOpenmw", "openmw_out");
writer.setValue("Cleaning/EvilGmst", false);
writer.setValue("Cleaning/JunkCell", false);
writer.setValue("Cleaning/UpdateMasterSizes", true);
writer.setValue("Cleaning/UpdateVersion", true);
writer.sync();
}

} // namespace

TEST_CASE("settings_store_t::merge_excludes, merge consumers read these keys", "[i]")
{
write_editor_values_file();
const settings_store_t store(editor_values_filename);
REQUIRE(store.merge_excludes() == "file:a.esp;type:NPC_");
REQUIRE_FALSE(store.merge_fog_fix_enabled());
REQUIRE_FALSE(store.merge_summon_fix_enabled());
REQUIRE_FALSE(store.merge_cell_name_fix_enabled());
QFile::remove(editor_values_filename);
}

TEST_CASE("settings_store_t::output_dir_folder, output folder consumers read these keys", "[i]")
{
write_editor_values_file();
const settings_store_t store(editor_values_filename);
REQUIRE(store.output_dir_folder() == "folder_out");
REQUIRE(store.output_dir_mo2() == "mo2_out");
REQUIRE(store.output_dir_openmw() == "openmw_out");
QFile::remove(editor_values_filename);
}

TEST_CASE("settings_store_t::display_codepage, view and cleaning consumers read these keys", "[i]")
{
write_editor_values_file();
const settings_store_t store(editor_values_filename);
REQUIRE(store.display_codepage() == 1251);
REQUIRE_FALSE(store.clean_evil_gmst_enabled());
REQUIRE_FALSE(store.clean_junk_cell_enabled());
REQUIRE(store.clean_update_master_sizes());
REQUIRE(store.clean_update_version());
QFile::remove(editor_values_filename);
}

TEST_CASE("settings_store_t::merge_excludes, defaults of every editor consumer value", "[i]")
{
QFile::remove(editor_values_filename);
const settings_store_t store(editor_values_filename);
REQUIRE(store.merge_excludes().empty());
REQUIRE(store.merge_fog_fix_enabled());
REQUIRE(store.merge_summon_fix_enabled());
REQUIRE(store.merge_cell_name_fix_enabled());
REQUIRE(store.output_dir_folder().empty());
REQUIRE(store.output_dir_mo2() == "../../overwrite");
REQUIRE(store.output_dir_openmw() == "data");
REQUIRE(store.display_codepage() == 1252);
REQUIRE(store.clean_evil_gmst_enabled());
REQUIRE(store.clean_junk_cell_enabled());
REQUIRE_FALSE(store.clean_update_master_sizes());
REQUIRE_FALSE(store.clean_update_version());
QFile::remove(editor_values_filename);
}

TEST_CASE("editor_settings::read, every value comes from its key in the file", "[i]")
{
write_editor_values_file();
const settings_store_t store(editor_values_filename);
const auto values = editor_settings::read(store);
REQUIRE(values.display_codepage == 1251);
REQUIRE(values.merge_excludes == "file:a.esp;type:NPC_");
REQUIRE_FALSE(values.merge_fog_fix_enabled);
REQUIRE_FALSE(values.merge_summon_fix_enabled);
REQUIRE_FALSE(values.merge_cell_name_fix_enabled);
REQUIRE(values.output_dir_folder == "folder_out");
REQUIRE(values.output_dir_mo2 == "mo2_out");
REQUIRE(values.output_dir_openmw == "openmw_out");
REQUIRE_FALSE(values.clean_evil_gmst_enabled);
REQUIRE_FALSE(values.clean_junk_cell_enabled);
REQUIRE(values.clean_update_master_sizes);
REQUIRE(values.clean_update_version);
QFile::remove(editor_values_filename);
}

TEST_CASE("editor_settings::read, an empty file gives the store defaults", "[i]")
{
QFile::remove(editor_values_filename);
const settings_store_t store(editor_values_filename);
const auto values = editor_settings::read(store);
REQUIRE(values.display_codepage == 1252);
REQUIRE(values.merge_excludes.empty());
REQUIRE(values.merge_fog_fix_enabled);
REQUIRE(values.merge_summon_fix_enabled);
REQUIRE(values.merge_cell_name_fix_enabled);
REQUIRE(values.output_dir_folder.empty());
REQUIRE(values.output_dir_mo2 == "../../overwrite");
REQUIRE(values.output_dir_openmw == "data");
REQUIRE(values.clean_evil_gmst_enabled);
REQUIRE(values.clean_junk_cell_enabled);
REQUIRE_FALSE(values.clean_update_master_sizes);
REQUIRE_FALSE(values.clean_update_version);
QFile::remove(editor_values_filename);
}

TEST_CASE("editor_settings::read, a rule written after the first read shows in the next read", "[i]")
{
QFile::remove(editor_values_filename);
settings_store_t store(editor_values_filename);
const auto before = editor_settings::read(store);
REQUIRE(before.merge_excludes.empty());
exclusion_rule_writer::apply_change(store, { { exclude_kind_t::sub_record, "WEAP:FNAM" }, true });
const auto after = editor_settings::read(store);
REQUIRE(after.merge_excludes == store.merge_excludes());
REQUIRE(after.merge_excludes.find("WEAP:FNAM") != std::string::npos);
QFile::remove(editor_values_filename);
}