#pragma once

#include <string>

struct filter_row_snapshot_t
{
	std::string label;
	std::string counter;
	bool selected = false;
	bool hidden = false;
};
