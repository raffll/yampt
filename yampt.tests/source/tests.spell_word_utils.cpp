#include <catch2/catch_all.hpp>
#include <editor/spell_word_utils.hpp>

TEST_CASE("spell_word_utils::find_word_span, position inside a word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("one tpyo two", 6);
	CHECK(span.start == 4);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, position at word start", "[u]")
{
	const auto span = spell_word_utils::find_word_span("one tpyo two", 4);
	CHECK(span.start == 4);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, position right after a word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("one tpyo two", 8);
	CHECK(span.start == 4);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, position at text end", "[u]")
{
	const auto span = spell_word_utils::find_word_span("one tpyo", 8);
	CHECK(span.start == 4);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, position between spaces", "[u]")
{
	const auto span = spell_word_utils::find_word_span("one  two", 4);
	CHECK(span.start == span.end);
}

TEST_CASE("spell_word_utils::find_word_span, empty text", "[u]")
{
	const auto span = spell_word_utils::find_word_span("", 0);
	CHECK(span.start == span.end);
}

TEST_CASE("spell_word_utils::find_word_span, position out of range", "[u]")
{
	CHECK(spell_word_utils::find_word_span("one", -1).start == 0);
	CHECK(spell_word_utils::find_word_span("one", -1).end == 0);
	CHECK(spell_word_utils::find_word_span("one", 9).end == 0);
}

TEST_CASE("spell_word_utils::find_word_span, non ascii letters belong to the word", "[u]")
{
	const QString text = QString(u"a za\u017C\u00F3\u0142\u0107 b");
	const auto span = spell_word_utils::find_word_span(text, 4);
	CHECK(span.start == 2);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, punctuation ends the word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("say, hello.", 6);
	CHECK(span.start == 5);
	CHECK(span.end == 10);
}

TEST_CASE("spell_word_utils::limit_suggestions, keeps the first ten", "[u]")
{
	std::vector<std::string> suggestions;
	for (int index = 0; index < 15; ++index)
		suggestions.push_back("word" + std::to_string(index));
	const auto limited = spell_word_utils::limit_suggestions(suggestions);
	REQUIRE(limited.size() == 10);
	CHECK(limited.front() == "word0");
	CHECK(limited.back() == "word9");
}

TEST_CASE("spell_word_utils::limit_suggestions, short list unchanged", "[u]")
{
	const auto limited = spell_word_utils::limit_suggestions({ "one", "two" });
	CHECK(limited.size() == 2);
}

TEST_CASE("spell_word_utils::find_word_span, contraction stays one word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("say don't go", 6);
	CHECK(span.start == 4);
	CHECK(span.end == 9);
}

TEST_CASE("spell_word_utils::find_word_span, trailing apostrophe is trimmed", "[u]")
{
	const auto span = spell_word_utils::find_word_span("say dogs' go", 6);
	CHECK(span.start == 4);
	CHECK(span.end == 8);
}

TEST_CASE("spell_word_utils::find_word_span, lone apostrophe is not a word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("a ' b", 2);
	CHECK(span.start == span.end);
}

TEST_CASE("spell_word_utils::find_word_span, digits belong to the word", "[u]")
{
	const auto span = spell_word_utils::find_word_span("see abc123 now", 6);
	CHECK(span.start == 4);
	CHECK(span.end == 10);
}
