#include <catch2/catch_all.hpp>
#include <editor/other_dictionary_rows.hpp>

namespace {

dict_t make_dict(std::initializer_list<std::tuple<rec_type_t, std::string, std::string, std::string, status_t>> entries)
{
	dict_t result;
	for (const auto & [type, key_text, old_text, new_text, status] : entries)
	{
		record_entry_t entry;
		entry.key_text = key_text;
		entry.old_text = old_text;
		entry.new_text = new_text;
		entry.status = status;
		result[type].records.push_back(entry);
	}
	return result;
}

struct build_inputs_t
{
	std::set<rec_type_t> type_filter;
	std::set<std::string> sub_type_filter;
	std::set<status_t> status_filter;
	row_filter_t search;
	bool type_filter_solo = false;

	table_filter_params_t params() const
	{
		return { type_filter, sub_type_filter, status_filter, search, type_filter_solo };
	}
};

} // namespace

TEST_CASE("other_dictionary_rows::build, no search text adds no rows", "[u]")
{
	const auto other =
	    make_dict({ { rec_type_t::fnam, "ring_id", "Silver Ring", "Srebrny pierscien", status_t::translated } });
	build_inputs_t inputs;

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.empty());
}

TEST_CASE("other_dictionary_rows::build, matching rows are read-only and name their source", "[u]")
{
	const auto other = make_dict(
	    { { rec_type_t::fnam, "ring_id", "Silver Ring", "Srebrny pierscien", status_t::translated },
	      { rec_type_t::fnam, "cap_id", "Plain Cap", "Czapka", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].key_text == "ring_id");
	REQUIRE(rows[0].source_path == "other.json");
	REQUIRE(rows[0].is_read_only() == true);
}

TEST_CASE("other_dictionary_rows::build, dictionaries keep their given order", "[u]")
{
	const auto first = make_dict({ { rec_type_t::fnam, "a_id", "Silver A", "A", status_t::translated } });
	const auto second = make_dict({ { rec_type_t::fnam, "b_id", "Silver B", "B", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });

	const auto rows =
	    other_dictionary_rows::build({ { "first.json", &first }, { "second.json", &second } }, inputs.params());

	REQUIRE(rows.size() == 2);
	REQUIRE(rows[0].source_path == "first.json");
	REQUIRE(rows[1].source_path == "second.json");
}

TEST_CASE("other_dictionary_rows::build, same key in two dictionaries is shown twice", "[u]")
{
	const auto first = make_dict({ { rec_type_t::fnam, "ring_id", "Silver Ring", "A", status_t::translated } });
	const auto second = make_dict({ { rec_type_t::fnam, "ring_id", "Silver Ring", "B", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });

	const auto rows =
	    other_dictionary_rows::build({ { "first.json", &first }, { "second.json", &second } }, inputs.params());

	REQUIRE(rows.size() == 2);
	REQUIRE(rows[0].new_text == "A");
	REQUIRE(rows[1].new_text == "B");
}

TEST_CASE("other_dictionary_rows::build, type filter applies to other dictionaries", "[u]")
{
	const auto other = make_dict(
	    { { rec_type_t::fnam, "ring_id", "Silver Ring", "A", status_t::translated },
	      { rec_type_t::gmst, "sSilver", "Silver", "B", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });
	inputs.type_filter = { rec_type_t::gmst };

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].type == rec_type_t::gmst);
}

TEST_CASE("other_dictionary_rows::build, status filter applies to other dictionaries", "[u]")
{
	const auto other = make_dict(
	    { { rec_type_t::fnam, "a_id", "Silver A", "A", status_t::translated },
	      { rec_type_t::fnam, "b_id", "Silver B", "", status_t::untranslated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });
	inputs.status_filter = { status_t::untranslated };

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].key_text == "b_id");
}

TEST_CASE("other_dictionary_rows::build, search column toggles apply to other dictionaries", "[u]")
{
	const auto other = make_dict(
	    { { rec_type_t::fnam, "silver_key", "Plain", "Plain", status_t::translated },
	      { rec_type_t::fnam, "plain_key", "Silver", "Plain", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver", .columns = { search_column_t::key } });

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].key_text == "silver_key");
}

TEST_CASE("other_dictionary_rows::build, case sensitive search applies to other dictionaries", "[u]")
{
	const auto other = make_dict({ { rec_type_t::fnam, "ring_id", "Silver Ring", "A", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver", .case_sensitive = true });

	REQUIRE(other_dictionary_rows::build({ { "other.json", &other } }, inputs.params()).empty());
}

TEST_CASE("other_dictionary_rows::build, regex search applies to other dictionaries", "[u]")
{
	const auto other = make_dict(
	    { { rec_type_t::fnam, "ring_id", "Silver Ring", "A", status_t::translated },
	      { rec_type_t::fnam, "cap_id", "Plain Cap", "B", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "^Silver", .regex_mode = true });

	const auto rows = other_dictionary_rows::build({ { "other.json", &other } }, inputs.params());

	REQUIRE(rows.size() == 1);
	REQUIRE(rows[0].key_text == "ring_id");
}

TEST_CASE("other_dictionary_rows::build, no other dictionaries adds no rows", "[u]")
{
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });

	REQUIRE(other_dictionary_rows::build({}, inputs.params()).empty());
}

TEST_CASE("other_dictionary_rows::build, switching the active dictionary swaps the read-only part", "[u]")
{
	const auto first = make_dict({ { rec_type_t::fnam, "a_id", "Silver A", "A", status_t::translated } });
	const auto second = make_dict({ { rec_type_t::fnam, "b_id", "Silver B", "B", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });

	const auto with_first_active = other_dictionary_rows::build({ { "second.json", &second } }, inputs.params());
	const auto with_second_active = other_dictionary_rows::build({ { "first.json", &first } }, inputs.params());

	REQUIRE(with_first_active.size() == 1);
	REQUIRE(with_first_active[0].key_text == "b_id");
	REQUIRE(with_second_active.size() == 1);
	REQUIRE(with_second_active[0].key_text == "a_id");
}

TEST_CASE("other_dictionary_rows::build, filters of the new active dictionary give an empty result", "[u]")
{
	const auto other = make_dict({ { rec_type_t::fnam, "a_id", "Silver A", "A", status_t::translated } });
	build_inputs_t inputs;
	inputs.search.set_config({ .query = "silver" });
	inputs.type_filter = { rec_type_t::text };

	REQUIRE(other_dictionary_rows::build({ { "other.json", &other } }, inputs.params()).empty());
}