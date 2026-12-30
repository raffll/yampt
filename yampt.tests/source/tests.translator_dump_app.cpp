#include "translator_dump_scenario.hpp"

#include <catch2/catch_all.hpp>

#include <filesystem>
#include <string>

namespace {

using translator_dump::dictionary_entry;
using translator_dump::json;
using translator_dump::snapshot_of;

json balmora_dictionary()
{
	return {
		{ "CELL",
		  { dictionary_entry({ "Balmora", "Balmora", "", "untranslated" }),
		    dictionary_entry({ "Caldera", "Caldera", "Kaldera", "translated" }),
		    dictionary_entry({ "Guard Post", "Guard Post", "", "untranslated" }) } },
		{ "GMST", { dictionary_entry({ "sGold", "Gold", "", "untranslated" }) } },
	};
}

json vivec_dictionary()
{
	return {
		{ "CELL", { dictionary_entry({ "Vivec Guard Tower", "Vivec Guard Tower", "", "untranslated" }) } },
	};
}

json guard_topic_dictionary()
{
	return {
		{ "DIAL", { dictionary_entry({ "guard", "guard", "straznik", "translated" }) } },
		{ "INFO", { dictionary_entry({ "INFO_GUARD", "The guard is here", "", "untranslated" }) } },
	};
}

json open_step(const std::string & path)
{
	return { { "step", "open" }, { "path", path } };
}

json select_step(const std::string & row)
{
	return { { "step", "select" }, { "row", row } };
}

json dump_step(const std::string & name)
{
	return { { "step", "dump" }, { "name", name } };
}

json simple_step(const std::string & name)
{
	return { { "step", name } };
}

json text_step(const std::string & name, const std::string & text)
{
	return { { "step", name }, { "text", text } };
}

json label_step(const std::string & name, const std::string & label)
{
	return { { "step", name }, { "label", label } };
}

json status_step(const std::string & status)
{
	return { { "step", "set_status" }, { "status", status } };
}

bool has_suffix(const std::string & text, const std::string & suffix)
{
	return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

json row_with_key(const json & snapshot, const std::string & key_text)
{
	for (const auto & row : snapshot.at("table").at("rows"))
	{
		if (row.at("key") == key_text)
			return row;
	}

	FAIL("no row with key " << key_text);
	return {};
}

json filter_row(const json & filter, const std::string & label)
{
	for (const auto & row : filter.at("rows"))
	{
		if (row.at("label") == label)
			return row;
	}

	FAIL("no filter row " << label);
	return {};
}

json row_keys(const json & snapshot)
{
	json keys = json::array();
	for (const auto & row : snapshot.at("table").at("rows"))
		keys.push_back(row.at("key"));

	return keys;
}

} // namespace

TEST_CASE("translator_state_dump::run, open a dictionary lists it and shows its rows", "[app]")
{
	translator_dump::scenario_t scenario("open_dictionary");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path), dump_step("opened") });
	REQUIRE(result.process.exit_code == 0);
	CHECK(result.output.at("context").at("window").at("visible") == false);
	const auto snapshot = snapshot_of(result.output, "opened");
	const auto & items = snapshot.at("sidebar").at("roots").at(0).at("items");
	REQUIRE(items.size() == 1);
	CHECK(has_suffix(items.at(0).at("path"), "/balmora.json"));
	CHECK(items.at(0).at("type") == "user_dict");
	CHECK(snapshot.at("sidebar").at("active_path") == items.at(0).at("path"));
	CHECK(snapshot.at("sidebar").at("has_unsaved") == false);
	CHECK(snapshot.at("sidebar").at("window_title") == "yTranslator");
	CHECK(snapshot.at("table").at("row_count") == 4);
	CHECK(snapshot.at("table").at("columns") == json::array({ "ID", "Key", "Original", "Translation", "Status" }));
	CHECK(snapshot.at("table").at("current_row") == -1);
	CHECK(filter_row(snapshot.at("filter_tree"), "All").at("counter") == "1/4");
	CHECK(filter_row(snapshot.at("filter_tree"), "Cells").at("counter") == "1/3");
	CHECK(filter_row(snapshot.at("filter_tree"), "Topics").at("hidden") == true);
	CHECK(filter_row(snapshot.at("status_filter"), "Untranslated").at("counter") == "3");
	CHECK(filter_row(snapshot.at("status_filter"), "Translated").at("counter") == "1");
	CHECK(snapshot.at("status_bar").at("progress") == "1 / 4 (25%) | 4 shown");
	CHECK(snapshot.at("status_bar").at("active_file") == items.at(0).at("path"));
}

TEST_CASE("translator_state_dump::run, select an entry loads it into the editor", "[app]")
{
	translator_dump::scenario_t scenario("select_entry");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path), select_step("CELL:Caldera"), dump_step("selected") });
	REQUIRE(result.process.exit_code == 0);
	const auto snapshot = snapshot_of(result.output, "selected");
	CHECK(snapshot.at("table").at("current_row") == 1);
	CHECK(snapshot.at("table").at("selected_rows") == json::array({ 1 }));
	CHECK(snapshot.at("editor").at("original") == "Caldera");
	CHECK(snapshot.at("editor").at("translation") == "Kaldera");
	CHECK(snapshot.at("editor").at("loaded_text") == "Kaldera");
	CHECK(snapshot.at("editor").at("read_only") == false);
	CHECK(snapshot.at("validation").at("text") == "| chars: 7 / 63");
	CHECK(snapshot.at("history").at("rows").empty());
}

TEST_CASE("translator_state_dump::run, a typed translation is committed with status in progress", "[app]")
{
	translator_dump::scenario_t scenario("type_and_commit");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path),
	                                   select_step("CELL:Balmora"),
	                                   text_step("type", "Balmora PL"),
	                                   dump_step("typed"),
	                                   simple_step("commit"),
	                                   dump_step("committed"),
	                                   select_step("CELL:Balmora"),
	                                   dump_step("reselected") });
	REQUIRE(result.process.exit_code == 0);
	const auto typed = snapshot_of(result.output, "typed");
	CHECK(typed.at("sidebar").at("has_unsaved") == true);
	CHECK(typed.at("sidebar").at("window_title") == "yTranslator *");
	CHECK(typed.at("sidebar").at("unsaved_paths").size() == 1);
	CHECK(typed.at("editor").at("translation") == "Balmora PL");
	CHECK(row_with_key(typed, "Balmora").at("new") == "");
	CHECK(row_with_key(typed, "Balmora").at("status") == "untranslated");
	const auto committed = snapshot_of(result.output, "committed");
	CHECK(row_with_key(committed, "Balmora").at("new") == "Balmora PL");
	CHECK(row_with_key(committed, "Balmora").at("status") == "in_progress");
	CHECK(row_with_key(committed, "Balmora").at("cells").at(3) == "Balmora PL");
	CHECK(committed.at("sidebar").at("has_unsaved") == true);
	const auto reselected = snapshot_of(result.output, "reselected");
	CHECK(reselected.at("history").at("rows").size() == 1);
	CHECK(reselected.at("editor").at("translation") == "Balmora PL");
}

TEST_CASE("translator_state_dump::run, set status, copy original and set untranslated change the row", "[app]")
{
	translator_dump::scenario_t scenario("set_status");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path),
	                                   select_step("CELL:Caldera"),
	                                   status_step("in_progress"),
	                                   dump_step("in_progress"),
	                                   status_step("translated"),
	                                   dump_step("translated"),
	                                   select_step("CELL:Balmora"),
	                                   simple_step("copy_original"),
	                                   dump_step("copied"),
	                                   simple_step("set_untranslated"),
	                                   dump_step("reset") });
	REQUIRE(result.process.exit_code == 0);
	CHECK(row_with_key(snapshot_of(result.output, "in_progress"), "Caldera").at("status") == "in_progress");
	CHECK(row_with_key(snapshot_of(result.output, "in_progress"), "Caldera").at("new") == "Kaldera");
	CHECK(row_with_key(snapshot_of(result.output, "translated"), "Caldera").at("status") == "translated");
	const auto copied = snapshot_of(result.output, "copied");
	CHECK(row_with_key(copied, "Balmora").at("new") == "Balmora");
	CHECK(row_with_key(copied, "Balmora").at("status") == "in_progress");
	CHECK(copied.at("editor").at("translation") == "Balmora");
	const auto reset = snapshot_of(result.output, "reset");
	CHECK(row_with_key(reset, "Balmora").at("status") == "untranslated");
	CHECK(reset.at("sidebar").at("has_unsaved") == true);
}

TEST_CASE("translator_state_dump::run, the type and status filters narrow the rows and All restores them", "[app]")
{
	translator_dump::scenario_t scenario("filters");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path),
	                                   label_step("type_filter", "Cells"),
	                                   dump_step("cells"),
	                                   label_step("status_filter", "Translated"),
	                                   dump_step("cells_translated"),
	                                   label_step("type_filter", "All"),
	                                   dump_step("all_types"),
	                                   label_step("status_filter", "All"),
	                                   dump_step("everything") });
	REQUIRE(result.process.exit_code == 0);
	const auto cells = snapshot_of(result.output, "cells");
	CHECK(row_keys(cells) == json::array({ "Balmora", "Caldera", "Guard Post" }));
	CHECK(cells.at("table").at("filters").at("types") == json::array({ "CELL" }));
	CHECK(filter_row(cells.at("filter_tree"), "Cells").at("selected") == true);
	CHECK(filter_row(cells.at("filter_tree"), "Settings").at("selected") == false);
	const auto narrowed = snapshot_of(result.output, "cells_translated");
	CHECK(row_keys(narrowed) == json::array({ "Caldera" }));
	CHECK(narrowed.at("table").at("filters").at("statuses") == json::array({ "translated" }));
	CHECK(filter_row(narrowed.at("status_filter"), "Translated").at("selected") == true);
	CHECK(filter_row(narrowed.at("status_filter"), "Untranslated").at("selected") == false);
	CHECK(row_keys(snapshot_of(result.output, "all_types")) == json::array({ "Caldera" }));
	CHECK(row_keys(snapshot_of(result.output, "everything")).size() == 4);
	CHECK(snapshot_of(result.output, "everything").at("table").at("filters").at("statuses").empty());
}

TEST_CASE("translator_state_dump::run, the toolbar search with All Dicts adds rows of the other dictionaries", "[app]")
{
	translator_dump::scenario_t scenario("search_all_dicts");
	const auto vivec_path = scenario.write_dictionary("vivec.json", vivec_dictionary());
	const auto balmora_path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	json search_all = { { "step", "search" }, { "all_dicts", true } };
	json search_active = { { "step", "search" }, { "all_dicts", false } };
	const auto result = scenario.run({ open_step(vivec_path),
	                                   open_step(balmora_path),
	                                   text_step("search", "guard"),
	                                   dump_step("active_only"),
	                                   search_all,
	                                   dump_step("all_dicts"),
	                                   search_active,
	                                   text_step("search", ""),
	                                   dump_step("cleared") });
	REQUIRE(result.process.exit_code == 0);
	const auto active_only = snapshot_of(result.output, "active_only");
	CHECK(row_keys(active_only) == json::array({ "Guard Post" }));
	CHECK(active_only.at("table").at("search").at("query") == "guard");
	CHECK(active_only.at("table").at("search").at("all_dicts_active") == false);
	CHECK(row_with_key(active_only, "Guard Post").at("source_path") == "");
	const auto all_dicts = snapshot_of(result.output, "all_dicts");
	CHECK(all_dicts.at("table").at("search").at("all_dicts_active") == true);
	CHECK(all_dicts.at("table").at("columns").back() == "Dictionary");
	REQUIRE(all_dicts.at("table").at("row_count") == 2);
	const auto other_row = row_with_key(all_dicts, "Vivec Guard Tower");
	CHECK(has_suffix(other_row.at("source_path"), "/vivec.json"));
	CHECK(other_row.at("cells").back() == "vivec.json");
	CHECK(row_with_key(all_dicts, "Guard Post").at("source_path") == "");
	const auto cleared = snapshot_of(result.output, "cleared");
	CHECK(cleared.at("table").at("row_count") == 4);
	CHECK(cleared.at("table").at("search").at("all_dicts_active") == false);
}

TEST_CASE("translator_state_dump::run, search columns and case sensitivity limit the matches", "[app]")
{
	translator_dump::scenario_t scenario("search_options");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	json keys_only = { { "step", "search" }, { "text", "kaldera" }, { "columns", json::array({ "key" }) } };
	json translation_only = { { "step", "search" }, { "columns", json::array({ "translation" }) } };
	json case_sensitive = { { "step", "search" }, { "case_sensitive", true } };
	const auto result = scenario.run({ open_step(path),
	                                   keys_only,
	                                   dump_step("by_key"),
	                                   translation_only,
	                                   dump_step("by_translation"),
	                                   case_sensitive,
	                                   dump_step("by_case") });
	REQUIRE(result.process.exit_code == 0);
	CHECK(snapshot_of(result.output, "by_key").at("table").at("row_count") == 0);
	CHECK(row_keys(snapshot_of(result.output, "by_translation")) == json::array({ "Caldera" }));
	const auto by_case = snapshot_of(result.output, "by_case");
	CHECK(by_case.at("table").at("row_count") == 0);
	CHECK(by_case.at("table").at("search").at("case_sensitive") == true);
	CHECK(by_case.at("table").at("search").at("columns") == json::array({ "translation" }));
}

TEST_CASE("translator_state_dump::run, the editor highlights the topic in the original and the translation", "[app]")
{
	translator_dump::scenario_t scenario("highlight_spans");
	const auto path = scenario.write_dictionary("topics.json", guard_topic_dictionary());
	const auto result = scenario.run({ open_step(path),
	                                   select_step("INFO:INFO_GUARD"),
	                                   dump_step("selected"),
	                                   text_step("type", "Straznik jest tutaj"),
	                                   dump_step("typed") });
	REQUIRE(result.process.exit_code == 0);
	const auto selected = snapshot_of(result.output, "selected");
	const auto & original_spans = selected.at("editor").at("highlights").at("original").at("annotations");
	REQUIRE(original_spans.size() == 1);
	CHECK(original_spans.at(0).at("start") == 4);
	CHECK(original_spans.at(0).at("end") == 9);
	CHECK(original_spans.at(0).at("text") == "guard");
	CHECK(original_spans.at(0).at("kind") == "hyperlink");
	CHECK(selected.at("editor").at("highlights").at("translation").at("annotations").empty());
	const auto typed = snapshot_of(result.output, "typed");
	const auto & translation_spans = typed.at("editor").at("highlights").at("translation").at("annotations");
	REQUIRE(translation_spans.size() == 1);
	CHECK(translation_spans.at(0).at("start") == 0);
	CHECK(translation_spans.at(0).at("end") == 8);
	CHECK(translation_spans.at(0).at("text") == "Straznik");
	CHECK(translation_spans.at(0).at("kind") == "hyperlink");
	CHECK(typed.at("annotations").at("rows").size() >= 2);
}

TEST_CASE("translator_state_dump::run, Auto Translate lists its providers and sends no request", "[app]")
{
	translator_dump::scenario_t scenario("auto_translate");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(path), select_step("CELL:Balmora"), dump_step("selected") });
	REQUIRE(result.process.exit_code == 0);
	const auto snapshot = snapshot_of(result.output, "selected");
	CHECK(snapshot.at("auto_translate").at("providers").at(0) == "CTranslate2");
	CHECK(snapshot.at("auto_translate").at("providers").size() > 1);
	CHECK(snapshot.at("auto_translate").at("active_available") == false);
}

TEST_CASE("translator_state_dump::run, Auto Translate shows every message in its message box", "[app]")
{
	translator_dump::scenario_t scenario("auto_translate_messages");
	const auto dictionary_path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto result = scenario.run({ open_step(dictionary_path), select_step("CELL:Balmora"), dump_step("selected") });
	REQUIRE(result.process.exit_code == 0);
	const auto snapshot = snapshot_of(result.output, "selected").at("auto_translate");
	CHECK(snapshot.at("message_box").get<std::string>().find("CTranslate2: no model") != std::string::npos);
	CHECK(snapshot.at("text_outside_box").empty());
}
TEST_CASE("translator_state_dump::run, bad options and failed steps give the documented exit codes", "[app]")
{
	translator_dump::scenario_t scenario("exit_codes");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());

	SECTION("a missing --steps option is exit code 2")
	{
		const auto result = scenario.run_arguments({ "--dump-state", scenario.output_path() });
		CHECK(result.process.exit_code == 2);
		CHECK_FALSE(std::filesystem::exists(scenario.output_path()));
	}

	SECTION("an unknown step is exit code 2 and no file is written")
	{
		const auto result = scenario.run({ simple_step("explode") });
		CHECK(result.process.exit_code == 2);
		CHECK_FALSE(std::filesystem::exists(scenario.output_path()));
	}

	SECTION("a missing settings file is exit code 1")
	{
		scenario.run({ dump_step("only") });
		const auto result = scenario.run_arguments({ "--dump-state",
		                                             scenario.output_path(),
		                                             "--steps",
		                                             scenario.steps_path(),
		                                             "--settings",
		                                             scenario.settings_path() + ".missing" });
		CHECK(result.process.exit_code == 1);
	}

	SECTION("opening a missing file fails the step and still writes the file")
	{
		const auto result = scenario.run({ open_step(path + ".missing"), dump_step("never") });
		CHECK(result.process.exit_code == 1);
		REQUIRE(result.output.at("steps").size() == 1);
		CHECK(result.output.at("steps").at(0).at("ok") == false);
		CHECK(result.output.at("steps").at(0).at("step") == "open");
	}

	SECTION("selecting a row that does not exist fails the step")
	{
		const auto result = scenario.run({ open_step(path), select_step("CELL:Nowhere"), dump_step("never") });
		CHECK(result.process.exit_code == 1);
		REQUIRE(result.output.at("steps").size() == 2);
		CHECK(result.output.at("steps").at(1).at("ok") == false);
		CHECK(result.output.at("steps").at(1).at("error") == "row not found CELL:Nowhere");
	}

	SECTION("a filter row that does not exist fails the step")
	{
		const auto result = scenario.run({ open_step(path), label_step("type_filter", "Nothing") });
		CHECK(result.process.exit_code == 1);
		CHECK(result.output.at("steps").at(1).at("error") == "no filter row Nothing");
	}
}

TEST_CASE("translator_state_dump::run, a full editing flow leaves the settings and dictionaries untouched", "[app]")
{
	translator_dump::scenario_t scenario("untouched");
	const auto path = scenario.write_dictionary("balmora.json", balmora_dictionary());
	const auto settings_time = std::filesystem::last_write_time(scenario.settings_path());
	const auto dictionary_time = std::filesystem::last_write_time(path);
	const auto result = scenario.run({ open_step(path),
	                                   select_step("CELL:Balmora"),
	                                   text_step("type", "Balmora PL"),
	                                   simple_step("commit"),
	                                   status_step("translated"),
	                                   label_step("type_filter", "Cells"),
	                                   text_step("search", "bal"),
	                                   dump_step("end") });
	REQUIRE(result.process.exit_code == 0);
	CHECK(snapshot_of(result.output, "end").at("sidebar").at("has_unsaved") == true);
	CHECK(std::filesystem::last_write_time(scenario.settings_path()) == settings_time);
	CHECK(std::filesystem::last_write_time(path) == dictionary_time);
}
