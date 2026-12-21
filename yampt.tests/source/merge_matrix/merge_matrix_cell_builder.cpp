#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include "merge_matrix/merge_matrix_list_support.hpp"
namespace merge_matrix_cell_builder {
using merge_matrix_list_support::little_endian;
using merge_matrix_list_support::make_sub;
using merge_matrix_list_support::make_text;
using merge_matrix_unit_list::merge_unit_t;
namespace {
const std::string cell_record_type = "CELL";
const std::string cell_name = "matrix_record";
const std::string object_name = "object_reference";
constexpr size_t position_size = 24;
constexpr size_t word_size = 4;
constexpr uint32_t scale_base = 1000;
constexpr uint32_t moved_reference_base = 100;
constexpr uint32_t grid_x_base = 200;
constexpr uint32_t grid_y_base = 300;
struct header_unit_row_t
{
	const char * sub_type;
	size_t payload_size;
};
constexpr header_unit_row_t header_rows[] = {
	{ "DATA", 12 }, { "INTV", 4 }, { "WHGT", 4 }, { "AMBI", 16 }, { "RGNN", 0 }, { "NAM5", 4 }, { "NAM0", 4 },
};
std::string header_body(const cell_version_t & version)
{
	std::string body = make_sub("NAME", make_text(cell_name));
	for (const auto & unit : header_units())
	{
		const auto override_found = version.header.find(unit.sub_type);
		if (override_found == version.header.end())
			body += make_sub(unit.sub_type, merge_matrix_record_builder::unit_payload(unit, 0));
		else if (override_found->second.has_value())
			body += make_sub(unit.sub_type, *override_found->second);
	}
	return body;
}
std::string marker_body(int symbol)
{
	const auto offset = static_cast<uint32_t>(symbol);
	return make_sub("MVRF", little_endian(moved_reference_base + offset, word_size)) +
	       make_sub("CNDT", little_endian(grid_x_base + offset, word_size) + little_endian(grid_y_base + offset, word_size));
}
std::string group_body(const group_spec_t & group)
{
	std::string body;
	if (group.marker_symbol)
		body += marker_body(*group.marker_symbol);

	body += make_sub("FRMR", little_endian(group.raw_reference, word_size)) + make_sub("NAME", make_text(object_name));
	if (group.deleted)
		body += make_sub("DELE", little_endian(0, word_size));

	if (group.owner_symbol)
		body += make_sub("ANAM", owner_payload(*group.owner_symbol));

	const auto scale = scale_base + static_cast<uint32_t>(group.scale_symbol);
	return body + make_sub("XSCL", little_endian(scale, word_size)) + make_sub("DATA", std::string(position_size, '\x07'));
}
} // namespace
std::vector<merge_unit_t> header_units()
{
	std::vector<merge_unit_t> units;
	for (const auto & row : header_rows)
		units.push_back(merge_matrix_list_support::list_unit(cell_record_type, row.sub_type, row.payload_size));

	return units;
}
merge_unit_t header_unit(const std::string & sub_type)
{
	for (const auto & unit : header_units())
	{
		if (unit.sub_type == sub_type)
			return unit;
	}
	return {};
}
built_version_t build_version(const cell_version_t & version)
{
	auto body = header_body(version);
	built_version_t built;
	for (const auto & group : version.groups)
	{
		body += group_body(group);
		built.identities.push_back(group.identity);
	}
	built.content = merge_matrix_list_support::make_record(cell_record_type, body);
	return built;
}
uint32_t override_reference(uint32_t object_index, uint32_t master_byte)
{
	return object_index | (master_byte << override_high_byte_shift);
}
std::string owner_payload(int symbol)
{
	return make_text("owner_" + std::to_string(symbol));
}
} // namespace merge_matrix_cell_builder
