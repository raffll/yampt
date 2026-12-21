#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <io/dict_writer.hpp>
#include <model/dict_document.hpp>
#include <model/record_table_model.hpp>
#include <session/shortcuts_controller.hpp>
#include <utility/app_logger.hpp>
#include <utility/string_utils.hpp>
#include <filesystem>

namespace {
std::string create_dict(const dict_t & data)
{
	namespace fs = std::filesystem;
	auto path = (test_temp::dir() / "yampt_sc_test.json").string();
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

dict_t make_dial_dict(status_t status)
{
	dict_t data;
	record_entry_t entry;
	entry.key_text = "kwama forager";
	entry.old_text = "kwama forager";
	entry.new_text = "zwiadowca kwama";
	entry.status = status;
	data[rec_type_t::dial].records.push_back(std::move(entry));
	return data;
}

struct fixture_t
{
	explicit fixture_t(status_t status)
	    : path(create_dict(make_dial_dict(status)))
	    , doc(path, codepage_t::windows_1252, dict_kind_t::user)
	    , editor_controller(glossary)
	    , controller(shortcuts_deps_t { editor_controller, table_model, glossary, [this]() -> document_t * {
		                                   return &doc;
	                                   }, [](bool) {}, []() {}, [](int) {}, []() { return QList<int> { 0 }; } })
	{
		glossary.rebuild({ { &doc.data(), doc.path() } });
		table_model.rebuild(doc.build_rows());
	}

	~fixture_t()
	{
		cleanup(path);
	}

	std::string path;
	dict_document_t doc;
	glossary_t glossary;
	editor_controller_t editor_controller;
	record_table_model_t table_model;
	shortcuts_controller_t controller;
};
} // anonymous namespace

TEST_CASE("shortcuts_controller_t::commit_status, topic set to Translated is hyperlinked at once", "[i][qt]")
{
	fixture_t fixture(status_t::in_progress);
	REQUIRE(fixture.glossary.annotate("I saw a kwama forager today").empty());

	fixture.controller.commit_status(status_t::translated);

	const auto results = fixture.glossary.annotate("I saw a kwama forager today");
	REQUIRE(results.size() == 1);
	REQUIRE(results[0].kind == annotation_t::dial_topic);
	REQUIRE(results[0].new_text == "zwiadowca kwama");
}

TEST_CASE("shortcuts_controller_t::commit_status, topic set to In Progress stops being hyperlinked", "[i][qt]")
{
	fixture_t fixture(status_t::translated);
	REQUIRE(fixture.glossary.annotate("I saw a kwama forager today").size() == 1);

	fixture.controller.commit_status(status_t::in_progress);

	REQUIRE(fixture.glossary.annotate("I saw a kwama forager today").empty());
}

TEST_CASE("shortcuts_controller_t::reset_to_original, untranslated topic stops being hyperlinked", "[i][qt]")
{
	fixture_t fixture(status_t::translated);
	REQUIRE(fixture.glossary.annotate("I saw a kwama forager today").size() == 1);

	fixture.controller.reset_to_original({ 0 });

	REQUIRE(fixture.glossary.annotate("I saw a kwama forager today").empty());
}

TEST_CASE("shortcuts_controller_t::commit_status, read-only row of another dictionary stays unchanged", "[i][qt]")
{
	fixture_t fixture(status_t::in_progress);
	auto rows = fixture.doc.build_rows();
	rows[0].source_path = "other.json";
	fixture.table_model.rebuild(rows);

	fixture.controller.commit_status(status_t::translated);

	REQUIRE(fixture.doc.data().at(rec_type_t::dial).records[0].status == status_t::in_progress);
	REQUIRE(fixture.table_model.row_at(0)->status == status_t::in_progress);
}