#pragma once

#include <string>

class fog_fixer_t
{
public:
	static std::string apply(const std::string & content);
	static std::string apply_keeping_references(const std::string & content);

private:
	static std::string fix_fog_density(const std::string & content);
	static bool is_interior_cell(const std::string & content);
	static bool has_behave_exterior_flag(const std::string & content);
};
