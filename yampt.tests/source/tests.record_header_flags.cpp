#include <catch2/catch_all.hpp>
#include <decoder/record_header_flags.hpp>
#include <cstring>

static std::string content_with_flags(uint32_t flags)
{
std::string content(record_header_flags::flags_offset + record_header_flags::flags_length, '\0');
std::memcpy(content.data() + record_header_flags::flags_offset, &flags, record_header_flags::flags_length);
return content;
}

TEST_CASE("record_header_flags::merge_flags, empty versions give zero", "[u]")
{
REQUIRE(record_header_flags::merge_flags({}) == 0);
}

TEST_CASE("record_header_flags::merge_flags, two versions give the winner flags", "[u]")
{
const auto merged = record_header_flags::merge_flags({ content_with_flags(0), content_with_flags(record_header_flags::blocked) });
REQUIRE(merged == record_header_flags::blocked);
}

TEST_CASE("record_header_flags::merge_flags, each intermediate claims its own changed bit", "[u]")
{
const auto merged = record_header_flags::merge_flags({ content_with_flags(0),
                                                       content_with_flags(record_header_flags::persistent),
                                                       content_with_flags(record_header_flags::blocked),
                                                       content_with_flags(0) });
REQUIRE(merged == (record_header_flags::persistent | record_header_flags::blocked));
}

TEST_CASE("record_header_flags::merge_flags, intermediate does not override a bit the winner changed", "[u]")
{
const auto merged = record_header_flags::merge_flags({ content_with_flags(record_header_flags::persistent),
                                                       content_with_flags(0),
                                                       content_with_flags(0) });
REQUIRE(merged == 0);
}