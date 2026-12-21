#pragma once

#include "test_temp.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace editor_plugin_folder {

inline std::string make_sub(const std::string & type, const std::string & content)
{
	std::string result = type;
	const auto size_value = static_cast<uint32_t>(content.size());
	result.append(reinterpret_cast<const char *>(&size_value), 4);
	return result + content;
}

inline std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string result = rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	result.append(reinterpret_cast<const char *>(&body_size), 4);
	result.append(8, '\0');
	return result + subs;
}

inline std::string make_activator(const std::string & record_id)
{
	return make_record("ACTI", make_sub("NAME", record_id + '\0') + make_sub("FNAM", std::string("Signpost\0", 9)));
}

inline std::string read_file_bytes(const std::filesystem::path & file_path)
{
	std::ifstream stream(file_path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

class scoped_folder_t
{
public:
	explicit scoped_folder_t(const std::string & folder_name)
	    : m_path(test_temp::dir() / folder_name)
	{
		std::filesystem::remove_all(m_path);
		std::filesystem::create_directories(m_path);
	}

	~scoped_folder_t()
	{
		std::error_code error_code;
		std::filesystem::remove_all(m_path, error_code);
	}

	scoped_folder_t(const scoped_folder_t &) = delete;
	scoped_folder_t & operator=(const scoped_folder_t &) = delete;

	const std::filesystem::path & folder_path() const
	{
		return m_path;
	}

	std::string file_path(const std::string & filename) const
	{
		return (m_path / filename).string();
	}

	std::string write_plugin(const std::string & filename, const std::string & record_id) const
	{
		const auto plugin_path = file_path(filename);
		const auto content = make_record("TES3", make_sub("HEDR", std::string(300, '\0'))) + make_activator(record_id);
		std::ofstream stream(plugin_path, std::ios::binary);
		stream.write(content.data(), static_cast<std::streamsize>(content.size()));
		return plugin_path;
	}

private:
	std::filesystem::path m_path;
};

inline bool contains_line_starting_with(const std::vector<std::string> & lines, const std::string & prefix)
{
	for (const auto & log_line : lines)
	{
		if (log_line.rfind(prefix, 0) == 0)
			return true;
	}

	return false;
}

} // namespace editor_plugin_folder
