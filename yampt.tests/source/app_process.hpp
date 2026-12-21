#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace app_process {

struct run_result_t
{
	bool finished = false;
	int exit_code = -1;
	std::string output;
};

std::filesystem::path app_path(const std::string & app_name);

run_result_t run(const std::string & app_name, const std::vector<std::string> & arguments);

} // namespace app_process
