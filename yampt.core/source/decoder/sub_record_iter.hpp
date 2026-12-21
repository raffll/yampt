#pragma once

#include "../utility/domain_types.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

static constexpr uint32_t frmr_ref_index_mask = 0x00FFFFFF;

inline uint32_t read_frmr_raw_index(const char * data, size_t size)
{
	uint32_t raw_value = 0;
	if (size >= 4)
		std::memcpy(&raw_value, data, 4);

	return raw_value;
}

inline uint32_t read_frmr_ref_index(const char * data, size_t size)
{
	return read_frmr_raw_index(data, size) & frmr_ref_index_mask;
}

struct ref_key_t
{
	uint64_t refnum = 0;
	std::string object_id;

	bool operator==(const ref_key_t & other) const
	{
		return refnum == other.refnum && object_id == other.object_id;
	}

	bool operator<(const ref_key_t & other) const
	{
		if (refnum != other.refnum)
			return refnum < other.refnum;

		return object_id < other.object_id;
	}
};

struct sub_record_view_t
{
	std::string type;
	const char * data;
	size_t size;
	size_t offset;
};

inline size_t uncounted_null_length(const std::string & content, size_t header_position)
{
	constexpr size_t id_size = 4;
	constexpr size_t header_size = 8;
	const auto data_begin = header_position + header_size;
	if (data_begin >= content.size())
		return 0;

	const auto declared_size =
	    domain_types::convert_string_byte_array_to_uint(content.substr(header_position + id_size, id_size));
	if (declared_size != 0)
		return 0;

	return content[data_begin] == '\0' ? 1 : 0;
}

class sub_record_iter_t
{
public:
	explicit sub_record_iter_t(const std::string & record_content)
	    : m_content(record_content)
	{}

	bool next(sub_record_view_t & out)
	{
		if (m_pos + 8 > m_content.size())
			return false;

		out.type = m_content.substr(m_pos, 4);
		out.offset = m_pos;

		size_t declared_size = domain_types::convert_string_byte_array_to_uint(m_content.substr(m_pos + 4, 4));
		out.size = declared_size;

		if (m_pos + 8 + out.size > m_content.size())
			return false;

		out.data = m_content.data() + m_pos + 8;
		m_pos += 8 + out.size + uncounted_null_length(m_content, m_pos);
		return true;
	}

	void reset()
	{
		m_pos = 16;
	}

private:
	const std::string & m_content;
	size_t m_pos = 16;
};
