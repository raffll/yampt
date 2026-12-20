#include <catch2/catch_all.hpp>
#include <editor/workspace_search.hpp>

namespace {
table_row_t make_row(
    rec_type_t type,
    size_t record_index,
    const std::string & key,
    const std::string & old_text,
    const std::string & new_text)
{
	table_row_t row;
	row.type = type;
	row.record_index = record_index;
	row.key_text = key;
	row.old_text = old_text;
	row.new_text = new_text;
	row.status = status_t::translated;
	return row;
}

class fake_row_source_t : public row_source_t
{
public:
	explicit fake_row_source_t(std::vector<table_row_t> rows)
	    : m_rows(std::move(rows))
	{}

	int row_count() const override
	{
		return static_cast<int>(m_rows.size());
	}

	const table_row_t * row_at(int row) const override
	{
		return &m_rows[static_cast<size_t>(row)];
	}

private:
	std::vector<table_row_t> m_rows;
};
} // namespace

TEST_CASE("workspace_search::find_match_ranges, case insensitive ascii", "[u]")
{
	const auto ranges = workspace_search::find_match_ranges("Silver Dagger, silver ring", "SILVER");
	REQUIRE(ranges.size() == 2);
	REQUIRE(ranges[0].byte_offset == 0);
	REQUIRE(ranges[0].byte_length == 6);
	REQUIRE(ranges[1].byte_offset == 15);
	REQUIRE(ranges[1].byte_length == 6);
}

TEST_CASE("workspace_search::find_match_ranges, multibyte text reports byte offsets", "[u]")
{
	const std::string text = "Za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87 g\xC4\x99\xC5\x9Bla ja\xC5\xBA\xC5\x84";
	const std::string phrase = "G\xC4\x98\xC5\x9ALA";
	const auto ranges = workspace_search::find_match_ranges(text, phrase);
	REQUIRE(ranges.size() == 1);
	REQUIRE(ranges[0].byte_offset == 11);
	REQUIRE(ranges[0].byte_length == 7);
}

TEST_CASE("workspace_search::find_match_ranges, empty phrase has no ranges", "[u]")
{
	REQUIRE(workspace_search::find_match_ranges("anything", "").empty());
}

TEST_CASE("workspace_search::find_match_ranges, no match", "[u]")
{
	REQUIRE(workspace_search::find_match_ranges("Silver Dagger", "gold").empty());
}

TEST_CASE("workspace_search::find_match_ranges, adjacent matches do not overlap", "[u]")
{
	const auto ranges = workspace_search::find_match_ranges("aaaa", "aa");
	REQUIRE(ranges.size() == 2);
	REQUIRE(ranges[1].byte_offset == 2);
}

TEST_CASE("workspace_search::search_documents, finds rows across documents", "[u]")
{
	const std::vector<workspace_search::searchable_document_t> documents = {
		{ "first.json",
		  { make_row(rec_type_t::fnam, 0, "dagger_id", "Silver Dagger", "Srebrny sztylet"),
		    make_row(rec_type_t::fnam, 1, "ring_id", "Gold Ring", "Zloty pierscien") } },
		{ "second.json", { make_row(rec_type_t::gmst, 4, "sSilver", "Silver", "Srebro") } },
	};
	const auto result = workspace_search::search_documents(documents, { .phrase = "silver", .max_hit_count = 10 });
	REQUIRE(result.truncated == false);
	REQUIRE(result.hits.size() == 2);
	REQUIRE(result.hits[0].document_path == "first.json");
	REQUIRE(result.hits[0].row.record_index == 0);
	REQUIRE(result.hits[1].document_path == "second.json");
	REQUIRE(result.hits[1].row.type == rec_type_t::gmst);
}

TEST_CASE("workspace_search::search_documents, matches key and translation columns", "[u]")
{
	const std::vector<workspace_search::searchable_document_t> documents = {
		{ "first.json",
		  { make_row(rec_type_t::fnam, 0, "needle_key", "A", "B"),
		    make_row(rec_type_t::fnam, 1, "k", "A", "has needle"),
		    make_row(rec_type_t::fnam, 2, "k", "A", "B") } },
	};
	const auto result = workspace_search::search_documents(documents, { .phrase = "needle", .max_hit_count = 10 });
	REQUIRE(result.hits.size() == 2);
	REQUIRE(result.hits[0].row.record_index == 0);
	REQUIRE(result.hits[1].row.record_index == 1);
}

TEST_CASE("workspace_search::search_documents, empty phrase finds nothing", "[u]")
{
	const std::vector<workspace_search::searchable_document_t> documents = {
		{ "first.json", { make_row(rec_type_t::fnam, 0, "k", "A", "B") } },
	};
	const auto result = workspace_search::search_documents(documents, { .phrase = "", .max_hit_count = 10 });
	REQUIRE(result.hits.empty());
	REQUIRE(result.truncated == false);
}

TEST_CASE("workspace_search::search_documents, stops at the hit limit and reports truncation", "[u]")
{
	std::vector<table_row_t> rows;
	for (size_t index = 0; index < 5; ++index)
		rows.push_back(make_row(rec_type_t::fnam, index, "k", "match", "x"));
	const std::vector<workspace_search::searchable_document_t> documents = { { "first.json", rows } };
	const auto result = workspace_search::search_documents(documents, { .phrase = "match", .max_hit_count = 3 });
	REQUIRE(result.hits.size() == 3);
	REQUIRE(result.truncated == true);
}

TEST_CASE("workspace_search::search_documents, exact limit is not truncated", "[u]")
{
	std::vector<table_row_t> rows;
	for (size_t index = 0; index < 3; ++index)
		rows.push_back(make_row(rec_type_t::fnam, index, "k", "match", "x"));
	const std::vector<workspace_search::searchable_document_t> documents = { { "first.json", rows } };
	const auto result = workspace_search::search_documents(documents, { .phrase = "match", .max_hit_count = 3 });
	REQUIRE(result.hits.size() == 3);
	REQUIRE(result.truncated == false);
}

TEST_CASE("workspace_search::find_row_index, finds row by type and record index", "[u]")
{
	const fake_row_source_t rows(
	    { make_row(rec_type_t::fnam, 7, "a", "", ""),
	      make_row(rec_type_t::gmst, 7, "b", "", ""),
	      make_row(rec_type_t::gmst, 9, "c", "", "") });
	REQUIRE(workspace_search::find_row_index(rows, make_row(rec_type_t::gmst, 7, "b", "", "")) == 1);
	REQUIRE(workspace_search::find_row_index(rows, make_row(rec_type_t::gmst, 9, "c", "", "")) == 2);
}

TEST_CASE("workspace_search::find_row_index, row hidden by filters is not found", "[u]")
{
	const fake_row_source_t rows({ make_row(rec_type_t::fnam, 7, "a", "", "") });
	REQUIRE(workspace_search::find_row_index(rows, make_row(rec_type_t::fnam, 8, "z", "", "")) == -1);
}