#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <editor/commit_orchestrator.hpp>
#include <io/dict_writer.hpp>
#include <model/dict_document.hpp>
#include <model/yaml_document.hpp>
#include <utility/app_logger.hpp>
#include <utility/string_utils.hpp>
#include <filesystem>
#include <fstream>

namespace {

std::string create_dict(const dict_t & data)
{
	namespace fs = std::filesystem;
	auto path = (test_temp::dir() / "yampt_co_test.json").string();
	path = string_utils::normalize_path(path);
	app_logger_t::reset_log();
	dict_writer_t::write(data, path);
	app_logger_t::reset_log();
	return path;
}

void cleanup(const std::string & path)
{
	app_logger_t::reset_log();
	std::error_code error_code;
	std::filesystem::remove(path, error_code);
}

dict_t make_dict_with_entry(const std::string & old_text, status_t status)
{
	dict_t data;
	auto & chapter = data[rec_type_t::cell];
	record_entry_t entry;
	entry.key_text = "test_key";
	entry.old_text = old_text;
	entry.new_text = old_text;
	entry.status = status;
	chapter.records.push_back(std::move(entry));
	return data;
}

table_row_t make_row(const std::string & old_text, status_t status)
{
	table_row_t row;
	row.type = rec_type_t::cell;
	row.key_text = "test_key";
	row.old_text = old_text;
	row.new_text = old_text;
	row.status = status;
	row.record_index = 0;
	return row;
}

} // anonymous namespace

TEST_CASE("commit_orchestrator::execute, records history", "[i][qt]")
{
	auto data = make_dict_with_entry("Original", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Original", status_t::untranslated);
	const auto output = commit_orchestrator::execute(
	    { row, "Original", "Translated", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);

	const auto entries = history.get_history(rec_type_t::cell, "test_key");
	REQUIRE(entries.size() == 1);
	REQUIRE(entries[0].value == "Original");

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, validation overrides to error", "[i][qt]")
{
	auto data = make_dict_with_entry("Old", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	validator.set_codepage(codepage_t::windows_1252);
	glossary_t glossary;

	const auto row = make_row("Old", status_t::untranslated);

	std::string long_text(600, 'A');
	const auto output = commit_orchestrator::execute(
	    { row, "Old", long_text, status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.status == status_t::error);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, intent model preserved when valid", "[i][qt]")
{
	auto data = make_dict_with_entry("Hello", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Hello", status_t::untranslated);
	const auto output =
	    commit_orchestrator::execute({ row, "Hello", "Czesc", status_t::model }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.status == status_t::model);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, updates glossary for dict", "[i][qt]")
{
	auto data = make_dict_with_entry("Sword", status_t::untranslated);
	auto & chapter = data[rec_type_t::fnam];
	record_entry_t fnam_entry;
	fnam_entry.key_text = "fnam_key";
	fnam_entry.old_text = "Sword";
	fnam_entry.new_text = "Sword";
	fnam_entry.status = status_t::untranslated;
	chapter.records.push_back(std::move(fnam_entry));

	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	table_row_t row;
	row.type = rec_type_t::fnam;
	row.key_text = "fnam_key";
	row.old_text = "Sword";
	row.new_text = "Sword";
	row.status = status_t::untranslated;
	row.record_index = 0;

	const auto output = commit_orchestrator::execute(
	    { row, "Sword", "Miecz", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.glossary_updated);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, does not update glossary for yaml", "[i][qt]")
{
	namespace fs = std::filesystem;
	const auto temp_dir = test_temp::dir() / "yampt_co_yaml_test";
	fs::create_directories(temp_dir);

	const auto en_path = (temp_dir / "en.yaml").string();
	std::ofstream(en_path) << "greeting: Hello\n";

	const auto pl_path = string_utils::normalize_path((temp_dir / "pl.yaml").string());
	std::ofstream(pl_path) << "";

	yaml_document_t doc(pl_path, "pl");

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	table_row_t row;
	row.type = rec_type_t::yaml;
	row.key_text = "greeting";
	row.old_text = "Hello";
	row.new_text = "";
	row.status = status_t::untranslated;
	row.record_index = 0;

	const auto output =
	    commit_orchestrator::execute({ row, "", "Czesc", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE_FALSE(output.glossary_updated);

	std::error_code ec;
	fs::remove_all(temp_dir, ec);
}

TEST_CASE("commit_orchestrator::execute, propagates for dict in_progress", "[i][qt]")
{
	dict_t data;
	auto & chapter = data[rec_type_t::cell];

	record_entry_t entry_a;
	entry_a.key_text = "key_a";
	entry_a.old_text = "Same";
	entry_a.new_text = "Same";
	entry_a.status = status_t::untranslated;
	chapter.records.push_back(std::move(entry_a));

	record_entry_t entry_b;
	entry_b.key_text = "key_b";
	entry_b.old_text = "Same";
	entry_b.new_text = "Same";
	entry_b.status = status_t::untranslated;
	chapter.records.push_back(std::move(entry_b));

	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	table_row_t row;
	row.type = rec_type_t::cell;
	row.key_text = "key_a";
	row.old_text = "Same";
	row.new_text = "Same";
	row.status = status_t::untranslated;
	row.record_index = 0;

	const auto output = commit_orchestrator::execute(
	    { row, "Same", "New Value", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.propagated_count == 1);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, skips propagation for model intent", "[i][qt]")
{
	dict_t data;
	auto & chapter = data[rec_type_t::cell];

	record_entry_t entry_a;
	entry_a.key_text = "key_a";
	entry_a.old_text = "Same";
	entry_a.new_text = "Same";
	entry_a.status = status_t::untranslated;
	chapter.records.push_back(std::move(entry_a));

	record_entry_t entry_b;
	entry_b.key_text = "key_b";
	entry_b.old_text = "Same";
	entry_b.new_text = "Same";
	entry_b.status = status_t::untranslated;
	chapter.records.push_back(std::move(entry_b));

	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	table_row_t row;
	row.type = rec_type_t::cell;
	row.key_text = "key_a";
	row.old_text = "Same";
	row.new_text = "Same";
	row.status = status_t::untranslated;
	row.record_index = 0;

	const auto output = commit_orchestrator::execute(
	    { row, "Same", "Model Result", status_t::model }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.propagated_count == 0);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, empty text commits successfully", "[i][qt]")
{
	auto data = make_dict_with_entry("Hello", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Hello", status_t::untranslated);
	const auto output =
	    commit_orchestrator::execute({ row, "Hello", "", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.new_text.empty());

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, same text as old still commits", "[i][qt]")
{
	auto data = make_dict_with_entry("Same", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Same", status_t::untranslated);
	const auto output =
	    commit_orchestrator::execute({ row, "Same", "Same", status_t::in_progress }, doc, history, validator, glossary);

	REQUIRE(output.result.success);
	REQUIRE(output.result.propagated_count == 0);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, history records old text not new", "[i][qt]")
{
	auto data = make_dict_with_entry("Original", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Original", status_t::untranslated);
	commit_orchestrator::execute({ row, "Previous", "New", status_t::in_progress }, doc, history, validator, glossary);

	const auto entries = history.get_history(rec_type_t::cell, "test_key");
	REQUIRE(entries.size() == 1);
	REQUIRE(entries[0].value == "Previous");
	REQUIRE(entries[0].status == status_t::untranslated);

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, multiple commits build history", "[i][qt]")
{
	auto data = make_dict_with_entry("Start", status_t::untranslated);
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);

	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;

	const auto row = make_row("Start", status_t::untranslated);

	commit_orchestrator::execute({ row, "Start", "Middle", status_t::in_progress }, doc, history, validator, glossary);

	table_row_t row2;
	row2.type = rec_type_t::cell;
	row2.key_text = "test_key";
	row2.old_text = "Start";
	row2.status = status_t::in_progress;
	row2.record_index = 0;

	commit_orchestrator::execute({ row2, "Middle", "Final", status_t::model }, doc, history, validator, glossary);

	const auto entries = history.get_history(rec_type_t::cell, "test_key");
	REQUIRE(entries.size() == 2);
	REQUIRE(entries[0].value == "Start");
	REQUIRE(entries[1].value == "Middle");

	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, hyperlinks a topic only once it is Translated", "[i][qt]")
{
	dict_t data;
	record_entry_t entry;
	entry.key_text = "kwama forager";
	entry.old_text = "kwama forager";
	entry.new_text = "kwama forager";
	entry.status = status_t::untranslated;
	data[rec_type_t::dial].records.push_back(std::move(entry));
	const auto path = create_dict(data);
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);
	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;
	glossary.rebuild({ { &doc.data(), doc.path() } });
	auto row = doc.build_rows().at(0);

	commit_orchestrator::execute(
	    { row, "kwama forager", "zwiadowca kwama", status_t::in_progress }, doc, history, validator, glossary);
	REQUIRE(glossary.annotate("I saw a kwama forager today").empty());

	commit_orchestrator::execute(
	    { row, "zwiadowca kwama", "zwiadowca kwama", status_t::translated }, doc, history, validator, glossary);
	const auto results = glossary.annotate("I saw a kwama forager today");
	REQUIRE(results.size() == 1);
	REQUIRE(results[0].new_text == "zwiadowca kwama");
	REQUIRE(results[0].source == doc.path());
	cleanup(path);
}

TEST_CASE("commit_orchestrator::execute, non-propagating Translated commit adds the term to the glossary", "[i][qt]")
{
	const auto path = create_dict(make_dict_with_entry("Sword", status_t::untranslated));
	dict_document_t doc(path, codepage_t::windows_1252, dict_kind_t::user);
	edit_history_t history;
	byte_limit_validator_t validator;
	glossary_t glossary;
	glossary.rebuild({ { &doc.data(), doc.path() } });
	const auto row = make_row("Sword", status_t::untranslated);
	const auto output = commit_orchestrator::execute(
	    { row, "Sword", "Miecz", status_t::translated }, doc, history, validator, glossary);
	REQUIRE(output.result.propagated_count == 0);
	REQUIRE(glossary.annotate("a Sword here").size() == 1);
	cleanup(path);
}
