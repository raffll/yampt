#include <catch2/catch_all.hpp>
#include <editor/row_filter.hpp>

namespace {

table_row_t make_row(const std::string & key, const std::string & old_text, const std::string & new_text)
{
	table_row_t row;
	row.key_text = key;
	row.old_text = old_text;
	row.new_text = new_text;
	row.type = rec_type_t::info;
	row.status = status_t::translated;
	return row;
}

} // namespace

TEST_CASE("row_filter_t::matches, empty query matches everything", "[u]")
{
	row_filter_t filter;
	filter.set_config({});
	REQUIRE(filter.matches(make_row("key", "old", "new")) == true);
}

TEST_CASE("row_filter_t::matches, case insensitive substring", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "balmora", .case_sensitive = false });

	REQUIRE(filter.matches(make_row("cell_Balmora", "Balmora", "Balmora")) == true);
	REQUIRE(filter.matches(make_row("cell_Vivec", "Vivec", "Vivec")) == false);
}

TEST_CASE("row_filter_t::matches, case sensitive substring", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "Balmora", .case_sensitive = true });

	REQUIRE(filter.matches(make_row("cell_Balmora", "Balmora", "Balmora")) == true);
	REQUIRE(filter.matches(make_row("cell_balmora", "balmora", "balmora")) == false);
}

TEST_CASE("row_filter_t::matches, ascii case-insensitive unchanged after unicode fold", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "VIVEC", .case_sensitive = false });

	REQUIRE(filter.matches(make_row("cell_Vivec", "Vivec", "Vivec")) == true);
	REQUIRE(filter.matches(make_row("cell_Balmora", "Balmora", "Balmora")) == false);
}

TEST_CASE("row_filter_t::matches, accented query matches differing case", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "b\xc4\x84lmora", .case_sensitive = false });

	REQUIRE(filter.matches(make_row("key", "B\xc4\x85lmora", "B\xc4\x85lmora")) == true);
}

TEST_CASE("row_filter_t::matches, column restriction to original", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "needle", .columns = { search_column_t::original } });

	REQUIRE(filter.matches(make_row("needle_key", "haystack", "needle_trans")) == false);
	REQUIRE(filter.matches(make_row("some_key", "has needle here", "other")) == true);
}

TEST_CASE("row_filter_t::matches, column restriction to translation", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "translated", .columns = { search_column_t::translation } });

	REQUIRE(filter.matches(make_row("key", "translated text", "nope")) == false);
	REQUIRE(filter.matches(make_row("key", "original", "fully translated")) == true);
}

TEST_CASE("row_filter_t::matches, regex mode basic pattern", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "^cell_", .regex_mode = true });

	REQUIRE(filter.matches(make_row("cell_Balmora", "Balmora", "Balmora")) == true);
	REQUIRE(filter.matches(make_row("fnam_Balmora", "Balmora", "Balmora")) == false);
}

TEST_CASE("row_filter_t::matches, regex mode case insensitive", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "BALMORA", .case_sensitive = false, .regex_mode = true });

	REQUIRE(filter.matches(make_row("key", "balmora city", "trans")) == true);
}

TEST_CASE("row_filter_t::matches, invalid regex returns false", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "[invalid(", .regex_mode = true });

	REQUIRE(filter.matches(make_row("key", "[invalid(", "trans")) == false);
}

TEST_CASE("row_filter_t::has_query, empty and non-empty", "[u]")
{
	row_filter_t filter;

	filter.set_config({});
	REQUIRE(filter.has_query() == false);

	filter.set_config({ .query = "test" });
	REQUIRE(filter.has_query() == true);
}

TEST_CASE("row_filter_t::match_ranges, case insensitive ascii", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "SILVER" });

	const auto ranges = filter.match_ranges("Silver Dagger, silver ring");

	REQUIRE(ranges.size() == 2);
	REQUIRE(ranges[0].byte_offset == 0);
	REQUIRE(ranges[0].byte_length == 6);
	REQUIRE(ranges[1].byte_offset == 15);
	REQUIRE(ranges[1].byte_length == 6);
}

TEST_CASE("row_filter_t::match_ranges, case sensitive ascii skips other case", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "Silver", .case_sensitive = true });

	const auto ranges = filter.match_ranges("Silver Dagger, silver ring");

	REQUIRE(ranges.size() == 1);
	REQUIRE(ranges[0].byte_offset == 0);
}

TEST_CASE("row_filter_t::match_ranges, multibyte text reports byte offsets", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "G\xC4\x98\xC5\x9ALA" });

	const auto ranges =
	    filter.match_ranges("Za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87 g\xC4\x99\xC5\x9Bla ja\xC5\xBA\xC5\x84");

	REQUIRE(ranges.size() == 1);
	REQUIRE(ranges[0].byte_offset == 11);
	REQUIRE(ranges[0].byte_length == 7);
}

TEST_CASE("row_filter_t::match_ranges, empty query has no ranges", "[u]")
{
	row_filter_t filter;
	filter.set_config({});

	REQUIRE(filter.match_ranges("anything").empty());
}

TEST_CASE("row_filter_t::match_ranges, no match", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "gold" });

	REQUIRE(filter.match_ranges("Silver Dagger").empty());
}

TEST_CASE("row_filter_t::match_ranges, adjacent matches do not overlap", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "aa" });

	const auto ranges = filter.match_ranges("aaaa");

	REQUIRE(ranges.size() == 2);
	REQUIRE(ranges[1].byte_offset == 2);
}

TEST_CASE("row_filter_t::match_ranges, regex reports each match", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "s[a-z]+r", .regex_mode = true });

	const auto ranges = filter.match_ranges("Silver and sugar");

	REQUIRE(ranges.size() == 2);
	REQUIRE(ranges[0].byte_offset == 0);
	REQUIRE(ranges[0].byte_length == 6);
	REQUIRE(ranges[1].byte_offset == 11);
	REQUIRE(ranges[1].byte_length == 5);
}

TEST_CASE("row_filter_t::match_ranges, regex honors case sensitivity", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "s[a-z]+r", .case_sensitive = true, .regex_mode = true });

	const auto ranges = filter.match_ranges("Silver and sugar");

	REQUIRE(ranges.size() == 1);
	REQUIRE(ranges[0].byte_offset == 11);
}

TEST_CASE("row_filter_t::match_ranges, invalid regex has no ranges", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "(unclosed", .regex_mode = true });

	REQUIRE(filter.match_ranges("(unclosed").empty());
}

TEST_CASE("row_filter_t::match_ranges, empty regex matches are skipped", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "x*", .regex_mode = true });

	REQUIRE(filter.match_ranges("abc").empty());
}

TEST_CASE("row_filter_t::searches_column, follows the configured columns", "[u]")
{
	row_filter_t filter;
	filter.set_config({ .query = "a", .columns = { search_column_t::original } });

	REQUIRE(filter.searches_column(search_column_t::original) == true);
	REQUIRE(filter.searches_column(search_column_t::key) == false);
	REQUIRE(filter.searches_column(search_column_t::translation) == false);
}