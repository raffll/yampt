#pragma once

#include <string>
#include <string_view>
#include <vector>

enum class diff_op_t
{
	unchanged,
	inserted,
	deleted
};

struct diff_segment_t
{
	diff_op_t operation;
	std::string text;
};

std::vector<diff_segment_t> compute_char_diff(std::string_view old_text, std::string_view new_text);

struct diff_range_t
{
	int start = 0;
	int length = 0;
};

// Ranges of the pane_operation segments within the text a pane shows (unchanged + pane_operation
// segments, in order), as positions of a text document holding that text: UTF-16 units, with a
// "\r\n" line break counted as one position.
std::vector<diff_range_t> compute_document_ranges(
    const std::vector<diff_segment_t> & segments,
    diff_op_t pane_operation);
