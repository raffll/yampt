#include <catch2/catch_all.hpp>
#include <controller/translator_state_dump.hpp>
#include <string>
#include <vector>

namespace {

using translator_state_dump::step_kind_t;

std::string steps_json(const std::string & step_objects)
{
	return "{\"steps\":[" + step_objects + "]}";
}

} // namespace

TEST_CASE("translator_state_dump::parse, without --dump-state nothing is requested", "[u]")
{
	const auto result = translator_state_dump::parse({ "yTranslator.exe", "--console", "--debug" });

	CHECK_FALSE(result.requested);
	CHECK_FALSE(result.options.has_value());
	CHECK(result.error.empty());
}

TEST_CASE("translator_state_dump::parse, reads output, steps and settings", "[u]")
{
	const auto result = translator_state_dump::parse(
	    { "yTranslator.exe", "--dump-state", "out.json", "--steps", "steps.json", "--settings", "test.ini", "--debug" });

	REQUIRE(result.requested);
	REQUIRE(result.options.has_value());
	CHECK(result.options->output_path == "out.json");
	CHECK(result.options->steps_path == "steps.json");
	CHECK(result.options->settings_path == "test.ini");
}

TEST_CASE("translator_state_dump::parse, settings stay empty when not given", "[u]")
{
	const auto result =
	    translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "out.json", "--steps", "steps.json" });

	REQUIRE(result.options.has_value());
	CHECK(result.options->settings_path.empty());
}

TEST_CASE("translator_state_dump::parse, missing --steps is an error", "[u]")
{
	const auto result = translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "out.json" });

	CHECK(result.requested);
	CHECK_FALSE(result.options.has_value());
	CHECK(result.error == "--dump-state needs --steps <file>");
}

TEST_CASE("translator_state_dump::parse, an option without value is an error", "[u]")
{
	CHECK(translator_state_dump::parse({ "yTranslator.exe", "--dump-state" }).error == "--dump-state needs a value");
	CHECK(
	    translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "o.json", "--steps", "s.json", "--settings" })
	        .error == "--settings needs a value");
	CHECK(
	    translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "o.json", "--steps", "--settings", "t.ini" })
	        .error == "--steps needs a value");
}

TEST_CASE("translator_state_dump::parse, unknown option and stray argument are errors", "[u]")
{
	CHECK(
	    translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "o.json", "--steps", "s.json", "--bogus" })
	        .error == "unknown option --bogus");
	CHECK(
	    translator_state_dump::parse({ "yTranslator.exe", "--dump-state", "o.json", "--steps", "s.json", "extra" })
	        .error == "unexpected argument extra");
}

TEST_CASE("translator_state_dump::parse_steps, every step kind parses to its typed fields", "[u]")
{
	const auto result = translator_state_dump::parse_steps(steps_json(
	    R"({"step":"open","path":"C:/x/a.json"},)"
	    R"({"step":"select","row":"CELL:Balmora, Temple"},)"
	    R"({"step":"type","text":"Nowy"},)"
	    R"({"step":"commit"},)"
	    R"({"step":"copy_original"},)"
	    R"({"step":"set_status","status":"translated"},)"
	    R"({"step":"set_untranslated"},)"
	    R"({"step":"type_filter","label":"Cells"},)"
	    R"({"step":"status_filter","label":"Untranslated"},)"
	    R"({"step":"search","text":"guard","case_sensitive":true,"regex":false,"all_dicts":true,"columns":["key","translation"]},)"
	    R"({"step":"dump","name":"after"})"));

	REQUIRE(result.error.empty());
	REQUIRE(result.steps.size() == 11);
	CHECK(result.steps[0].step_kind == step_kind_t::open);
	CHECK(result.steps[0].file_path == "C:/x/a.json");
	CHECK(result.steps[1].step_kind == step_kind_t::select);
	CHECK(result.steps[1].row_type == rec_type_t::cell);
	CHECK(result.steps[1].row_key == "Balmora, Temple");
	CHECK(result.steps[2].text_value == "Nowy");
	CHECK(result.steps[3].step_kind == step_kind_t::commit);
	CHECK(result.steps[4].step_kind == step_kind_t::copy_original);
	CHECK(result.steps[5].status == status_t::translated);
	CHECK(result.steps[6].step_kind == step_kind_t::set_untranslated);
	CHECK(result.steps[7].label == "Cells");
	CHECK(result.steps[8].step_kind == step_kind_t::status_filter);
	CHECK(result.steps[8].label == "Untranslated");
	REQUIRE(result.steps[9].text_value.has_value());
	CHECK(*result.steps[9].text_value == "guard");
	CHECK(result.steps[9].case_sensitive == std::optional<bool> { true });
	CHECK(result.steps[9].regex == std::optional<bool> { false });
	CHECK(result.steps[9].all_dicts == std::optional<bool> { true });
	CHECK(
	    result.steps[9].columns == std::optional<std::set<search_column_t>> { std::set<search_column_t> {
	                                   search_column_t::key, search_column_t::translation } });
	CHECK(result.steps[10].dump_name == "after");
}

TEST_CASE("translator_state_dump::parse_steps, optional search fields stay unset when omitted", "[u]")
{
	const auto result = translator_state_dump::parse_steps(steps_json(R"({"step":"search"})"));

	REQUIRE(result.error.empty());
	REQUIRE(result.steps.size() == 1);
	CHECK_FALSE(result.steps[0].text_value.has_value());
	CHECK_FALSE(result.steps[0].case_sensitive.has_value());
	CHECK_FALSE(result.steps[0].regex.has_value());
	CHECK_FALSE(result.steps[0].all_dicts.has_value());
	CHECK_FALSE(result.steps[0].columns.has_value());
}

TEST_CASE("translator_state_dump::parse_steps, an empty search text is kept", "[u]")
{
	const auto result = translator_state_dump::parse_steps(steps_json(R"({"step":"search","text":""})"));

	REQUIRE(result.error.empty());
	REQUIRE(result.steps[0].text_value.has_value());
	CHECK(result.steps[0].text_value->empty());
}

TEST_CASE("translator_state_dump::parse_steps, an unknown step name is an error", "[u]")
{
	const auto result = translator_state_dump::parse_steps(steps_json(R"({"step":"dump"},{"step":"explode"})"));

	CHECK(result.error == "step 1: unknown step explode");
	CHECK(result.steps.empty());
}

TEST_CASE("translator_state_dump::parse_steps, a missing required field is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"open"})")).error ==
	      "step 0: step open needs field path");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"select"})")).error ==
	      "step 0: step select needs field row");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"type_filter"})")).error ==
	      "step 0: step type_filter needs field label");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"set_status"})")).error ==
	      "step 0: step set_status needs field status");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"type"})")).error ==
	      "step 0: step type needs field text");
}

TEST_CASE("translator_state_dump::parse_steps, a field the step does not take is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"commit","text":"x"})")).error ==
	      "step 0: unknown field text for step commit");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"dump","nom":"x"})")).error ==
	      "step 0: unknown field nom for step dump");
}

TEST_CASE("translator_state_dump::parse_steps, a row without a colon is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"select","row":"CELLBalmora"})")).error ==
	      "step 0: row needs TYPE:KEY");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"select","row":"CELL:"})")).error ==
	      "step 0: row needs TYPE:KEY");
}

TEST_CASE("translator_state_dump::parse_steps, a row with an unknown type is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"select","row":"ZZZZ:key"})")).error ==
	      "step 0: row has an unknown type ZZZZ");
}

TEST_CASE("translator_state_dump::parse_steps, only in_progress and translated are accepted as status", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"set_status","status":"in_progress"})")).error.empty());
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"set_status","status":"missing"})")).error ==
	      "step 0: status must be in_progress or translated");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"set_status","status":"bogus"})")).error ==
	      "step 0: status must be in_progress or translated");
}

TEST_CASE("translator_state_dump::parse_steps, a column with an unknown name is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"search","columns":["key","status"]})")).error ==
	      "step 0: columns has an unknown name");
}

TEST_CASE("translator_state_dump::parse_steps, a wrong field type is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"open","path":5})")).error ==
	      "step 0: wrong type of field path");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"search","regex":"yes"})")).error ==
	      "step 0: wrong type of field regex");
	CHECK(translator_state_dump::parse_steps(steps_json(R"({"step":"search","columns":"key"})")).error ==
	      "step 0: wrong type of field columns");
}

TEST_CASE("translator_state_dump::parse_steps, a root that is not an object with steps is an error", "[u]")
{
	CHECK_FALSE(translator_state_dump::parse_steps("[]").error.empty());
	CHECK_FALSE(translator_state_dump::parse_steps("{\"steps\":5}").error.empty());
	CHECK_FALSE(translator_state_dump::parse_steps("{}").error.empty());
}

TEST_CASE("translator_state_dump::parse_steps, invalid JSON is an error", "[u]")
{
	const auto result = translator_state_dump::parse_steps("{\"steps\":[");

	CHECK(result.error.rfind("invalid JSON", 0) == 0);
}

TEST_CASE("translator_state_dump::parse_steps, a step that is not an object is an error", "[u]")
{
	CHECK(translator_state_dump::parse_steps(steps_json("5")).error == "step 0: a step must be an object");
	CHECK(translator_state_dump::parse_steps(steps_json("{}")).error == "step 0: a step needs a step name");
}

TEST_CASE("translator_state_dump::step_name, returns the name used in the steps file", "[u]")
{
	CHECK(translator_state_dump::step_name(step_kind_t::copy_original) == "copy_original");
	CHECK(translator_state_dump::step_name(step_kind_t::dump) == "dump");
}

TEST_CASE("translator_state_dump::highlight_kind_name, names every kind", "[u]")
{
	CHECK(translator_state_dump::highlight_kind_name(highlight_kind_t::hyperlink) == "hyperlink");
	CHECK(translator_state_dump::highlight_kind_name(highlight_kind_t::inflection) == "inflection");
	CHECK(translator_state_dump::highlight_kind_name(highlight_kind_t::glossary) == "glossary");
}
