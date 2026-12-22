#include "merge_matrix/merge_matrix_cell_builder.hpp"
#include <catch2/catch_all.hpp>
#include <optional>
#include <scanner/sub_record_merge.hpp>
#include <string>
#include <vector>

namespace {

using merge_matrix_cell_builder::cell_version_t;
using optional_payload_t = std::optional<std::string>;

struct water_version_t
{
optional_payload_t interior_value;
optional_payload_t water_height;
};

optional_payload_t water_payload(const std::string & sub_type, int symbol)
{
return merge_matrix_record_builder::unit_payload(merge_matrix_cell_builder::header_unit(sub_type), symbol);
}

merge_result_t merge_cells(const std::vector<water_version_t> & versions)
{
merge_input_t input;
input.rec_type = "CELL";
input.record_id = "water_cell_fixture";
for (const auto & version : versions)
{
cell_version_t cell_version;
cell_version.header["INTV"] = version.interior_value;
cell_version.header["WHGT"] = version.water_height;
const auto built = merge_matrix_cell_builder::build_version(cell_version);
input.version_contents.push_back(built.content);
input.ref_identities.push_back(built.identities);
}
return sub_record_merge_t::merge(input);
}

optional_payload_t sub_data(const std::string & content, const std::string & sub_type)
{
for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
{
if (entry.type == sub_type)
return entry.data;
}
return std::nullopt;
}

} // namespace

TEST_CASE("sub_record_merge_t::merge, water group empty in every version stays empty", "[u]")
{
const auto result = merge_cells({ {}, {}, {} });
CHECK_FALSE(result.changed);
CHECK_FALSE(sub_data(result.content, "INTV").has_value());
CHECK_FALSE(sub_data(result.content, "WHGT").has_value());
}

TEST_CASE("sub_record_merge_t::merge, water group changed by an early intermediate carries through later empty versions", "[u]")
{
const auto master_value = water_payload("INTV", 0);
const auto changed_value = water_payload("INTV", 1);
const auto result = merge_cells({ { master_value, {} }, { master_value, {} }, { changed_value, {} }, {}, {}, { master_value, {} } });
REQUIRE(result.changed);
CHECK(sub_data(result.content, "INTV") == changed_value);
CHECK_FALSE(sub_data(result.content, "WHGT").has_value());
}