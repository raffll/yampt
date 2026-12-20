#include "spell_word_utils.hpp"

namespace {
constexpr char16_t first_non_ascii_character = 0x80;
constexpr QChar apostrophe = QChar(u'\'');

bool is_word_character(const QString & text, int index)
{
	const auto character = text.at(index);
	return character.isLetterOrNumber() || character == apostrophe || character.unicode() >= first_non_ascii_character;
}
} // namespace

word_span_t spell_word_utils::find_word_span(const QString & text, int position)
{
	const int length = text.length();
	if (position < 0 || position > length)
		return {};

	if (position >= length || !is_word_character(text, position))
		position--;
	if (position < 0 || !is_word_character(text, position))
		return {};

	word_span_t span { position, position };
	while (span.start > 0 && is_word_character(text, span.start - 1))
		span.start--;
	while (span.end < length && is_word_character(text, span.end))
		span.end++;
	while (span.end > span.start && text.at(span.end - 1) == apostrophe)
		span.end--;
	if (span.end == span.start)
		return {};

	return span;
}

std::vector<std::string> spell_word_utils::limit_suggestions(std::vector<std::string> suggestions)
{
	if (suggestions.size() > max_suggestion_count)
		suggestions.resize(max_suggestion_count);
	return suggestions;
}