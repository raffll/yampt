#include <catch2/catch_all.hpp>
#include <scanner/record_key.hpp>
#include <map>
#include <set>
#include <string>

TEST_CASE("record_key::make_record_key, type and id of different lengths do not collide", "[u]")
{
const auto short_type = record_key::make_record_key("ABC", "DEFG");
const auto long_type = record_key::make_record_key("ABCD", "EFG");

CHECK(short_type != long_type);
}

TEST_CASE("record_key::make_record_key, same type and id give equal keys", "[u]")
{
CHECK(record_key::make_record_key("CELL", "Balmora") == record_key::make_record_key("CELL", "Balmora"));
}

TEST_CASE("record_key::make_record_key, keys with empty id and embedded nul stay distinct in a set", "[u]")
{
std::set<record_key_t> keys;
keys.insert(record_key::make_record_key("CELL", ""));
keys.insert(record_key::make_record_key("CELL", std::string("\0", 1)));
keys.insert(record_key::make_record_key("CELL", "x"));

CHECK(keys.size() == 3);
}
