#include "fog_fixer.hpp"
#include "../decoder/sub_record_iter.hpp"
#include "../utility/app_logger.hpp"
#include <cstring>

static constexpr uint32_t interior_flag = 0x01;
static constexpr uint32_t behave_exterior_flag = 0x80;
static constexpr size_t data_sub_record_size = 12;
static constexpr size_t ambi_sub_record_size = 16;
static constexpr size_t fog_density_offset = 12;
static constexpr size_t sub_record_header_size = 8;

// The MVRF and CNDT that directly precede a FRMR belong to its reference, so the first reference starts there.
static size_t find_first_reference_offset(const std::string & content)
{
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	size_t marker_offset = 0;

	while (iter.next(view))
	{
		if (view.type == "FRMR")
			return marker_offset > 0 ? marker_offset : view.offset;

		if (view.type == "MVRF")
			marker_offset = view.offset;
		else if (view.type != "CNDT")
			marker_offset = 0;
	}

	return 0;
}

bool fog_fixer_t::is_interior_cell(const std::string & content)
{
	sub_record_iter_t iter(content);
	sub_record_view_t view;

	while (iter.next(view))
	{
		if (view.type != "DATA" || view.size != data_sub_record_size)
			continue;

		uint32_t flags = 0;
		std::memcpy(&flags, view.data, sizeof(uint32_t));
		return (flags & interior_flag) != 0;
	}

	return false;
}

bool fog_fixer_t::has_behave_exterior_flag(const std::string & content)
{
	sub_record_iter_t iter(content);
	sub_record_view_t view;

	while (iter.next(view))
	{
		if (view.type != "DATA" || view.size != data_sub_record_size)
			continue;

		uint32_t flags = 0;
		std::memcpy(&flags, view.data, sizeof(uint32_t));
		return (flags & behave_exterior_flag) != 0;
	}

	return false;
}

std::string fog_fixer_t::fix_fog_density(const std::string & content)
{
	if (!is_interior_cell(content))
		return {};

	if (has_behave_exterior_flag(content))
		return {};

	sub_record_iter_t iter(content);
	sub_record_view_t view;
	size_t ambi_write_offset = 0;

	while (iter.next(view))
	{
		if (view.type != "AMBI" || view.size != ambi_sub_record_size)
			continue;

		const auto * fog_bytes = view.data + fog_density_offset;
		if (fog_bytes[0] != 0 || fog_bytes[1] != 0 || fog_bytes[2] != 0 || fog_bytes[3] != 0)
			return {};

		ambi_write_offset = view.offset + sub_record_header_size + fog_density_offset;
	}

	if (ambi_write_offset == 0)
		return {};

	auto fixed = content;
	const float default_fog_density = 0.01f;
	std::memcpy(&fixed[ambi_write_offset], &default_fog_density, sizeof(float));
	return fixed;
}

std::string fog_fixer_t::apply(const std::string & content)
{
	auto fixed = fix_fog_density(content);
	if (fixed.empty())
		return {};

	const auto reference_offset = find_first_reference_offset(fixed);
	if (reference_offset == 0)
		return fixed;

	fixed.resize(reference_offset);
	auto body_size = domain_types::convert_uint_to_string_byte_array(fixed.size() - 16);
	fixed.replace(4, 4, body_size);
	return fixed;
}

std::string fog_fixer_t::apply_keeping_references(const std::string & content)
{
	return fix_fog_density(content);
}
