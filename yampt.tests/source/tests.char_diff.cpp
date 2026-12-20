#include <catch2/catch_all.hpp>
#include <rapidcheck/catch.h>
#include <utility/char_diff.hpp>
#include <utility/string_utils.hpp>
#include <rapidcheck.h>
#include <string>

TEST_CASE("char_diff::compute_char_diff, reconstruction property", "[u]")
{
	rc::prop(
	    "concatenating unchanged+inserted reproduces new_text and unchanged+deleted reproduces old_text",
	    []()
	{
		const auto old_text = *rc::gen::arbitrary<std::string>();
		const auto new_text = *rc::gen::arbitrary<std::string>();

		const auto segments = compute_char_diff(old_text, new_text);

		std::string reconstructed_new;
		std::string reconstructed_old;

		for (const auto & segment : segments)
		{
			if (segment.operation == diff_op_t::unchanged || segment.operation == diff_op_t::inserted)
				reconstructed_new += segment.text;

			if (segment.operation == diff_op_t::unchanged || segment.operation == diff_op_t::deleted)
				reconstructed_old += segment.text;
		}

		RC_ASSERT(reconstructed_new == new_text);
		RC_ASSERT(reconstructed_old == old_text);
	});
}

TEST_CASE("char_diff::compute_char_diff, empty strings", "[u]")
{
	SECTION("both empty")
	{
		const auto segments = compute_char_diff("", "");
		REQUIRE(segments.size() == 1);
		REQUIRE(segments[0].operation == diff_op_t::unchanged);
		REQUIRE(segments[0].text.empty());
	}

	SECTION("old empty")
	{
		const auto segments = compute_char_diff("", "hello");
		REQUIRE(segments.size() == 1);
		REQUIRE(segments[0].operation == diff_op_t::inserted);
		REQUIRE(segments[0].text == "hello");
	}

	SECTION("new empty")
	{
		const auto segments = compute_char_diff("hello", "");
		REQUIRE(segments.size() == 1);
		REQUIRE(segments[0].operation == diff_op_t::deleted);
		REQUIRE(segments[0].text == "hello");
	}
}

TEST_CASE("char_diff::compute_char_diff, identical strings", "[u]")
{
	const auto segments = compute_char_diff("Balmora", "Balmora");
	REQUIRE(segments.size() == 1);
	REQUIRE(segments[0].operation == diff_op_t::unchanged);
	REQUIRE(segments[0].text == "Balmora");
}

TEST_CASE("char_diff::compute_char_diff, completely different strings", "[u]")
{
	const auto segments = compute_char_diff("abc", "xyz");

	std::string reconstructed_new;
	std::string reconstructed_old;

	for (const auto & segment : segments)
	{
		if (segment.operation == diff_op_t::unchanged || segment.operation == diff_op_t::inserted)
			reconstructed_new += segment.text;

		if (segment.operation == diff_op_t::unchanged || segment.operation == diff_op_t::deleted)
			reconstructed_old += segment.text;
	}

	REQUIRE(reconstructed_new == "xyz");
	REQUIRE(reconstructed_old == "abc");
}

namespace {

bool is_valid_utf8(const std::string & text)
{
	const auto * bytes = reinterpret_cast<const unsigned char *>(text.data());
	const auto total = text.size();
	std::size_t index = 0;

	while (index < total)
	{
		const unsigned char lead = bytes[index];
		std::size_t width = 0;
		if (lead < 0x80)
			width = 1;
		else if ((lead & 0xE0) == 0xC0)
			width = 2;
		else if ((lead & 0xF0) == 0xE0)
			width = 3;
		else if ((lead & 0xF8) == 0xF0)
			width = 4;
		else
			return false;

		if (index + width > total)
			return false;

		for (std::size_t continuation = 1; continuation < width; ++continuation)
		{
			if ((bytes[index + continuation] & 0xC0) != 0x80)
				return false;
		}

		index += width;
	}

	return true;
}

int unchanged_prefix_character_count(const std::vector<diff_segment_t> & segments)
{
	if (segments.empty() || segments.front().operation != diff_op_t::unchanged)
		return 0;

	return static_cast<int>(string_utils::split_utf8_characters(segments.front().text).size());
}

} // namespace

TEST_CASE("char_diff::compute_char_diff, polish accented change keeps whole characters", "[u]")
{
	const std::string old_text = "Zakl\xC4\x99ta";
	const std::string new_text = "Zak\xC5\x82\xC4\x99ta";

	const auto segments = compute_char_diff(old_text, new_text);

	for (const auto & segment : segments)
		REQUIRE(is_valid_utf8(segment.text));

	REQUIRE(unchanged_prefix_character_count(segments) == 3);

	int changed_characters = 0;
	for (const auto & segment : segments)
	{
		if (segment.operation == diff_op_t::inserted || segment.operation == diff_op_t::deleted)
			changed_characters += static_cast<int>(string_utils::split_utf8_characters(segment.text).size());
	}

	REQUIRE(changed_characters == 2);
}

TEST_CASE("char_diff::compute_char_diff, cyrillic single letter change", "[u]")
{
	const std::string old_text = "\xD0\x91\xD0\xB0\xD0\xBB\xD0\xBC\xD0\xBE\xD1\x80\xD0\xB0";
	const std::string new_text = "\xD0\x91\xD0\xB0\xD0\xBB\xD0\xBC\xD0\xB0\xD1\x80\xD0\xB0";

	const auto segments = compute_char_diff(old_text, new_text);

	for (const auto & segment : segments)
		REQUIRE(is_valid_utf8(segment.text));

	int inserted_characters = 0;
	int deleted_characters = 0;
	for (const auto & segment : segments)
	{
		if (segment.operation == diff_op_t::inserted)
			inserted_characters += static_cast<int>(string_utils::split_utf8_characters(segment.text).size());

		if (segment.operation == diff_op_t::deleted)
			deleted_characters += static_cast<int>(string_utils::split_utf8_characters(segment.text).size());
	}

	REQUIRE(inserted_characters == 1);
	REQUIRE(deleted_characters == 1);
}

TEST_CASE("char_diff::compute_char_diff, three byte en-dash segments as one unit", "[u]")
{
	const std::string old_text = "ab\xE2\x80\x93"
	                             "cd";
	const std::string new_text = "ab\xE2\x80\x93"
	                             "ce";

	const auto segments = compute_char_diff(old_text, new_text);

	for (const auto & segment : segments)
		REQUIRE(is_valid_utf8(segment.text));

	bool en_dash_survives_whole = false;
	for (const auto & segment : segments)
	{
		if (segment.operation == diff_op_t::unchanged && segment.text.find("\xE2\x80\x93") != std::string::npos)
			en_dash_survives_whole = true;
	}

	REQUIRE(en_dash_survives_whole);
}

namespace {

std::vector<diff_range_t> ranges_between(const std::string & old_text, const std::string & new_text, diff_op_t pane_operation)
{
return compute_document_ranges(compute_char_diff(old_text, new_text), pane_operation);
}

} // namespace

TEST_CASE("char_diff::compute_document_ranges, identical texts produce no ranges", "[u]")
{
REQUIRE(ranges_between("Balmora", "Balmora", diff_op_t::inserted).empty());
REQUIRE(ranges_between("Balmora", "Balmora", diff_op_t::deleted).empty());
}

TEST_CASE("char_diff::compute_document_ranges, single character change", "[u]")
{
const auto added = ranges_between("cat", "car", diff_op_t::inserted);
const auto removed = ranges_between("cat", "car", diff_op_t::deleted);

REQUIRE(added.size() == 1);
CHECK(added[0].start == 2);
CHECK(added[0].length == 1);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 2);
CHECK(removed[0].length == 1);
}

TEST_CASE("char_diff::compute_document_ranges, new text is shorter", "[u]")
{
REQUIRE(ranges_between("hello", "heo", diff_op_t::inserted).empty());

const auto removed = ranges_between("hello", "heo", diff_op_t::deleted);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 2);
CHECK(removed[0].length == 2);
}

TEST_CASE("char_diff::compute_document_ranges, new text is longer", "[u]")
{
REQUIRE(ranges_between("heo", "hello", diff_op_t::deleted).empty());

const auto added = ranges_between("heo", "hello", diff_op_t::inserted);
REQUIRE(added.size() == 1);
CHECK(added[0].start == 2);
CHECK(added[0].length == 2);
}

TEST_CASE("char_diff::compute_document_ranges, deletion at end", "[u]")
{
REQUIRE(ranges_between("abcde", "abc", diff_op_t::inserted).empty());

const auto removed = ranges_between("abcde", "abc", diff_op_t::deleted);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 3);
CHECK(removed[0].length == 2);
}

TEST_CASE("char_diff::compute_document_ranges, deletion at start", "[u]")
{
REQUIRE(ranges_between("XXabc", "abc", diff_op_t::inserted).empty());

const auto removed = ranges_between("XXabc", "abc", diff_op_t::deleted);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 0);
CHECK(removed[0].length == 2);
}

TEST_CASE("char_diff::compute_document_ranges, completely different texts", "[u]")
{
const auto added = ranges_between("abc", "xyz", diff_op_t::inserted);
const auto removed = ranges_between("abc", "xyz", diff_op_t::deleted);

REQUIRE(added.size() == 1);
CHECK(added[0].start == 0);
CHECK(added[0].length == 3);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 0);
CHECK(removed[0].length == 3);
}

TEST_CASE("char_diff::compute_document_ranges, prefix differs", "[u]")
{
const auto added = ranges_between("Hello world", "Goodbye world", diff_op_t::inserted);
const auto removed = ranges_between("Hello world", "Goodbye world", diff_op_t::deleted);

REQUIRE(!added.empty());
CHECK(added.front().start == 0);
CHECK(added.back().start + added.back().length <= 7);
REQUIRE(!removed.empty());
CHECK(removed.front().start == 0);
CHECK(removed.back().start + removed.back().length <= 5);
}

TEST_CASE("char_diff::compute_document_ranges, suffix differs", "[u]")
{
const auto added = ranges_between("Hello world", "Hello earth", diff_op_t::inserted);
const auto removed = ranges_between("Hello world", "Hello earth", diff_op_t::deleted);

REQUIRE(added.size() == 2);
CHECK(added[0].start == 6);
CHECK(added[0].length == 2);
CHECK(added[1].start == 9);
CHECK(added[1].length == 2);
REQUIRE(removed.size() == 2);
CHECK(removed[0].start == 6);
CHECK(removed[0].length == 2);
CHECK(removed[1].start == 9);
CHECK(removed[1].length == 2);
}

TEST_CASE("char_diff::compute_document_ranges, middle insertion", "[u]")
{
REQUIRE(ranges_between("ac", "abc", diff_op_t::deleted).empty());

const auto added = ranges_between("ac", "abc", diff_op_t::inserted);
REQUIRE(added.size() == 1);
CHECK(added[0].start == 1);
CHECK(added[0].length == 1);
}

TEST_CASE("char_diff::compute_document_ranges, middle deletion", "[u]")
{
REQUIRE(ranges_between("abc", "ac", diff_op_t::inserted).empty());

const auto removed = ranges_between("abc", "ac", diff_op_t::deleted);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 1);
CHECK(removed[0].length == 1);
}

TEST_CASE("char_diff::compute_document_ranges, empty old text", "[u]")
{
REQUIRE(ranges_between("", "hello", diff_op_t::deleted).empty());

const auto added = ranges_between("", "hello", diff_op_t::inserted);
REQUIRE(added.size() == 1);
CHECK(added[0].start == 0);
CHECK(added[0].length == 5);
}

TEST_CASE("char_diff::compute_document_ranges, empty new text", "[u]")
{
REQUIRE(ranges_between("hello", "", diff_op_t::inserted).empty());

const auto removed = ranges_between("hello", "", diff_op_t::deleted);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 0);
CHECK(removed[0].length == 5);
}

TEST_CASE("char_diff::compute_document_ranges, ranges within bounds", "[u]")
{
const std::string old_text = "The quick brown fox";
const std::string new_text = "A slow red dog";

for (const auto & range : ranges_between(old_text, new_text, diff_op_t::inserted))
{
CHECK(range.start >= 0);
CHECK(range.length > 0);
CHECK(range.start + range.length <= static_cast<int>(new_text.size()));
}

for (const auto & range : ranges_between(old_text, new_text, diff_op_t::deleted))
{
CHECK(range.start >= 0);
CHECK(range.length > 0);
CHECK(range.start + range.length <= static_cast<int>(old_text.size()));
}
}

TEST_CASE("char_diff::compute_document_ranges, single char new text with deletion", "[u]")
{
const auto added = ranges_between("abcdef", "x", diff_op_t::inserted);
const auto removed = ranges_between("abcdef", "x", diff_op_t::deleted);

REQUIRE(added.size() == 1);
CHECK(added[0].start == 0);
CHECK(added[0].length == 1);
REQUIRE(removed.size() == 1);
CHECK(removed[0].start == 0);
CHECK(removed[0].length == 6);
}

TEST_CASE("char_diff::compute_document_ranges, ranges never exceed pane length", "[u]")
{
rc::prop(
    "all ranges are within [0, pane text size] and do not overlap",
    []()
{
const auto old_text = *rc::gen::container<std::string>(rc::gen::inRange<char>(' ', '~'));
const auto new_text = *rc::gen::container<std::string>(rc::gen::inRange<char>(' ', '~'));

const auto segments = compute_char_diff(old_text, new_text);

for (const auto operation : { diff_op_t::inserted, diff_op_t::deleted })
{
const auto pane_length = static_cast<int>((operation == diff_op_t::inserted ? new_text : old_text).size());
int previous_end = 0;

for (const auto & range : compute_document_ranges(segments, operation))
{
RC_ASSERT(range.start >= previous_end);
RC_ASSERT(range.length > 0);
RC_ASSERT(range.start + range.length <= pane_length);
previous_end = range.start + range.length;
}
}
});
}

TEST_CASE("char_diff::compute_document_ranges, no ranges when texts identical", "[u]")
{
rc::prop(
    "identical texts never produce ranges",
    []()
{
const auto text = *rc::gen::arbitrary<std::string>();
const auto segments = compute_char_diff(text, text);

RC_ASSERT(compute_document_ranges(segments, diff_op_t::inserted).empty());
RC_ASSERT(compute_document_ranges(segments, diff_op_t::deleted).empty());
});
}
namespace {

// Pane text as a text document holds it: a "\r\n" line break is one position.
std::string document_text(std::string text)
{
	std::string result;
	for (size_t i = 0; i < text.size(); ++i)
	{
		if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n')
			continue;

		result += text[i];
	}

	return result;
}

std::string pane_text(const std::vector<diff_segment_t> & segments, diff_op_t pane_operation)
{
	std::string text;
	for (const auto & segment : segments)
	{
		if (segment.operation == diff_op_t::unchanged || segment.operation == pane_operation)
			text += segment.text;
	}

	return text;
}

} // namespace

TEST_CASE("char_diff::compute_document_ranges, single line change", "[u]")
{
	const auto segments = compute_char_diff("The quick brown fox.", "The quick brown cat.");
	const auto added = compute_document_ranges(segments, diff_op_t::inserted);

	REQUIRE(added.size() == 1);
	CHECK(added[0].start == 16);
	CHECK(added[0].length == 3);
}

TEST_CASE("char_diff::compute_document_ranges, line breaks count as one position", "[u]")
{
	const std::string left = "First line.\r\nSecond line.\r\nThe quick brown fox.";
	const std::string right = "First line.\r\nSecond line.\r\nThe quick brown cat.";
	const auto segments = compute_char_diff(left, right);
	const auto added = compute_document_ranges(segments, diff_op_t::inserted);

	REQUIRE(added.size() == 1);
	CHECK(added[0].start == 41);
	CHECK(added[0].length == 3);
}

TEST_CASE("char_diff::compute_document_ranges, long english text ranges cover the changed words", "[u]")
{
	const std::string left = "I have heard of the Nerevarine prophecies, outlander.\r\n"
	                         "The Ashlanders say the Incarnate will unite the Great Houses.\r\n"
	                         "\r\n"
	                         "Seek out the Urshilaku camp in the north of Vvardenfell.\r\n"
	                         "Speak with Sul-Matuul, their ashkhan, and with the wise woman Nibani Maesa.";
	const std::string right = "I have heard of the Nerevarine prophecies, stranger.\r\n"
	                          "The Ashlanders say the Incarnate will unite the four Great Houses.\r\n"
	                          "\r\n"
	                          "Seek out the Urshilaku camp in the far north of Vvardenfell.\r\n"
	                          "Speak with Sul-Matuul, their ashkhan, and with the wise woman Nibani Maesa.";
	const auto segments = compute_char_diff(left, right);

	for (const auto operation : { diff_op_t::inserted, diff_op_t::deleted })
	{
		const auto shown = document_text(pane_text(segments, operation));
		const auto ranges = compute_document_ranges(segments, operation);

		std::vector<std::string> expected;
		for (const auto & segment : segments)
		{
			if (segment.operation == operation)
				expected.push_back(document_text(segment.text));
		}

		REQUIRE(ranges.size() == expected.size());
		for (size_t i = 0; i < ranges.size(); ++i)
		{
			REQUIRE(ranges[i].start + ranges[i].length <= static_cast<int>(shown.size()));
			CHECK(shown.substr(ranges[i].start, ranges[i].length) == expected[i]);
		}
	}
}

namespace {
std::string inserted_text(const std::vector<diff_segment_t> & segments)
{
std::string joined;
for (const auto & segment : segments)
{
if (segment.operation == diff_op_t::inserted)
joined += segment.text;
}
return joined;
}
} // namespace

TEST_CASE("char_diff::compute_char_diff, polish accented substitution marks whole character", "[u]")
{
const std::string new_text = "mu\xC5\x82"
                             "a";
const std::string adapted_from = "mu\xC5\x9B"
                                 "a";
const auto segments = compute_char_diff(new_text, adapted_from);
REQUIRE(inserted_text(segments) == "\xC5\x9B");
const auto ranges = compute_document_ranges(segments, diff_op_t::inserted);
REQUIRE(ranges.size() == 1);
REQUIRE(ranges[0].start == 2);
REQUIRE(ranges[0].length == 1);
for (const auto & segment : segments)
REQUIRE(segment.text.find("\xEF\xBF\xBD") == std::string::npos);
}

TEST_CASE("char_diff::compute_char_diff, cyrillic substitution marks whole character", "[u]")
{
const std::string new_text = "\xD0\x91\xD0\xB0\xD0\xBB\xD0\xBC\xD0\xB0\xD1\x80\xD0\xB0";
const std::string adapted_from = "\xD0\x91\xD0\xB0\xD0\xBB\xD0\xBC\xD0\xBE\xD1\x80\xD0\xB0";
const auto segments = compute_char_diff(new_text, adapted_from);
REQUIRE(inserted_text(segments) == "\xD0\xBE");
const auto ranges = compute_document_ranges(segments, diff_op_t::inserted);
REQUIRE(ranges.size() == 1);
REQUIRE(ranges[0].start == 4);
REQUIRE(ranges[0].length == 1);
for (const auto & segment : segments)
REQUIRE(segment.text.find("\xEF\xBF\xBD") == std::string::npos);
}