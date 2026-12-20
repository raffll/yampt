#pragma once
#include <string>
#include <vector>
#include <QString>

struct word_span_t
{
	int start = 0;
	int end = 0;
};

namespace spell_word_utils {
constexpr size_t max_suggestion_count = 10;
word_span_t find_word_span(const QString & text, int position);
std::vector<std::string> limit_suggestions(std::vector<std::string> suggestions);
} // namespace spell_word_utils