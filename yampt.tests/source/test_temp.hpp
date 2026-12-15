#pragma once
#include <filesystem>
#include <string>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

// One temp folder per test process, so concurrent test runs never share files.
// Every test that writes temp files must build its paths from test_temp::dir().
// The folder is created on first use and removed when the process ends normally.
namespace test_temp {

inline std::filesystem::path dir()
{
	struct holder_t
	{
		std::filesystem::path path;

		holder_t()
		{
#ifdef _WIN32
			const auto pid = _getpid();
#else
			const auto pid = getpid();
#endif
			path = std::filesystem::temp_directory_path() / ("yampt-tests-" + std::to_string(pid));
			std::filesystem::create_directories(path);
		}

		~holder_t()
		{
			std::error_code error_code;
			std::filesystem::remove_all(path, error_code);
		}
	};

	static const holder_t holder;
	return holder.path;
}


} // namespace test_temp