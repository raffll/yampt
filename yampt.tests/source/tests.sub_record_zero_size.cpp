#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_iter.hpp>
#include <io/binary_file_io.hpp>
#include <io/esm_reader.hpp>
#include <scanner/header_repair.hpp>
#include <scanner/sub_record_merge.hpp>
#include <filesystem>

namespace {

std::string make_sub_record(const std::string & sub_id, const std::string & payload)
{
return sub_id + domain_types::convert_uint_to_string_byte_array(payload.size()) + payload;
}

std::string make_zero_size_sub_record(const std::string & sub_id)
{
return sub_id + domain_types::convert_uint_to_string_byte_array(0);
}

std::string make_record(const std::string & record_type, const std::string & body)
{
return record_type + domain_types::convert_uint_to_string_byte_array(body.size()) +
       domain_types::convert_uint_to_string_byte_array(0) + domain_types::convert_uint_to_string_byte_array(0) +
       body;
}

const std::string uncounted_null_byte(1, '\0');

std::string body_with_empty_sub_record(const std::string & after_empty)
{
return make_sub_record("NAME", "abcd") + make_zero_size_sub_record("DESC") + after_empty +
       make_sub_record("XXXX", "ok");
}

std::vector<std::string> collect_types(const std::string & record_content)
{
std::vector<std::string> types;
sub_record_iter_t iter(record_content);
sub_record_view_t view;
while (iter.next(view))
types.push_back(view.type);
return types;
}

esm_reader_t load_records(const std::vector<std::string> & records, const std::string & filename)
{
std::string file_content;
for (const auto & record : records)
file_content += record;
const auto temp_path = (test_temp::dir() / filename).string();
binary_file_io::write_text(file_content, temp_path);
esm_reader_t reader(temp_path);
std::filesystem::remove(temp_path);
return reader;
}

const std::string header_record = make_record("TES3", make_sub_record("HEDR", std::string(300, '\0')));

} // namespace

TEST_CASE("sub_record_iter_t::next, size 0 followed by uncounted null byte reads an empty value", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
sub_record_iter_t iter(content);
sub_record_view_t view;
REQUIRE(iter.next(view));
REQUIRE(view.type == "NAME");
REQUIRE(iter.next(view));
REQUIRE(view.type == "DESC");
REQUIRE(view.size == 0);
REQUIRE(iter.next(view));
REQUIRE(view.type == "XXXX");
REQUIRE(std::string(view.data, view.size) == "ok");
REQUIRE_FALSE(iter.next(view));
}
TEST_CASE("sub_record_iter_t::next, size 0 without extra byte reads an empty value and keeps the next header", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(""));
const auto types = collect_types(content);
REQUIRE(types == std::vector<std::string> { "NAME", "DESC", "XXXX" });
sub_record_iter_t iter(content);
sub_record_view_t view;
REQUIRE(iter.next(view));
REQUIRE(iter.next(view));
REQUIRE(view.size == 0);
}
TEST_CASE("sub_record_iter_t::next, size 0 as the last sub-record with and without extra byte", "[u]")
{
const auto without_byte = make_record("TEST", make_sub_record("NAME", "abcd") + make_zero_size_sub_record("DESC"));
const auto with_byte = without_byte + uncounted_null_byte;
REQUIRE(collect_types(without_byte) == std::vector<std::string> { "NAME", "DESC" });
REQUIRE(collect_types(with_byte) == std::vector<std::string> { "NAME", "DESC" });
}
TEST_CASE("sub_record_merge_t::parse_sub_records, size 0 keeps every sub-record in both forms", "[u]")
{
for (const auto & after_empty : { std::string(), uncounted_null_byte })
{
const auto content = make_record("TEST", body_with_empty_sub_record(after_empty));
const auto sequence = sub_record_merge_t::parse_sub_records(content);
REQUIRE(sequence.size() == 3);
REQUIRE(sequence.at(1).type == "DESC");
REQUIRE(sequence.at(1).data.empty());
REQUIRE(sequence.at(2).data == "ok");
}
}
TEST_CASE("sub_record_merge_t::reconstruct_record, size 0 with uncounted null byte is written with size 0", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto sequence = sub_record_merge_t::parse_sub_records(content);
const auto rebuilt = sub_record_merge_t::reconstruct_record(content, sequence);
REQUIRE(rebuilt == make_record("TEST", body_with_empty_sub_record("")));
}
TEST_CASE("sub_record_merge_t::reconstruct_record, size 0 without extra byte round-trips", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(""));
const auto sequence = sub_record_merge_t::parse_sub_records(content);
REQUIRE(sub_record_merge_t::reconstruct_record(content, sequence) == content);
}
TEST_CASE("sub_record_merge_t::serialize_sub_record, empty data is written as size 0", "[u]")
{
REQUIRE(sub_record_merge_t::serialize_sub_record({ "DESC", "" }) == make_zero_size_sub_record("DESC"));
}
TEST_CASE("esm_reader_t::set_value, sub-record after a size 0 sub-record is found in both forms", "[i]")
{
const auto without_byte = make_record("TEST", body_with_empty_sub_record(""));
const auto with_byte = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
auto reader = load_records({ header_record, without_byte, with_byte }, "yampt_test_zero_size_find.esm");
REQUIRE(reader.is_loaded());
REQUIRE(reader.get_records().size() == 3);
for (size_t index = 1; index < 3; ++index)
{
reader.select_record(index);
reader.set_value("XXXX");
REQUIRE(reader.get_value().exist);
REQUIRE(reader.get_value().content == "ok");
}
}
TEST_CASE("esm_reader_t::set_next_value, steps over a size 0 sub-record with uncounted null byte", "[i]")
{
const auto record = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
auto reader = load_records({ header_record, record }, "yampt_test_zero_size_next.esm");
REQUIRE(reader.is_loaded());
reader.select_record(1);
reader.set_value("DESC");
REQUIRE(reader.get_value().exist);
reader.set_next_value("XXXX");
REQUIRE(reader.get_value().exist);
REQUIRE(reader.get_value().content == "ok");
}
TEST_CASE("esm_reader_t::split_file, record with size 0 and uncounted null byte keeps every record", "[i]")
{
const auto with_extra_byte = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto following = make_record("NEXT", make_sub_record("NAME", "abcd"));
const auto reader = load_records({ header_record, with_extra_byte, following }, "yampt_test_zero_size_tiling.esm");
REQUIRE(reader.is_loaded());
REQUIRE(reader.get_records().size() == 3);
}
TEST_CASE("binary_file_io::write_file, load and save keeps size 0 sub-record bytes without extra byte", "[i]")
{
const auto without_extra_byte = make_record("TEST", body_with_empty_sub_record(""));
const auto reader = load_records({ header_record, without_extra_byte }, "yampt_test_zero_size_save.esm");
REQUIRE(reader.is_loaded());
const auto saved_path = (test_temp::dir() / "yampt_test_zero_size_saved.esm").string();
REQUIRE(binary_file_io::write_file(reader.get_records(), saved_path));
const auto saved = binary_file_io::read_file(saved_path);
std::filesystem::remove(saved_path);
REQUIRE(saved == header_record + without_extra_byte);
}
TEST_CASE("binary_file_io::write_file, load and save keeps a record with size 0 and uncounted null byte and the records after it", "[i]")
{
const auto with_extra_byte = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto following = make_record("NEXT", make_sub_record("NAME", "abcd"));
const auto reader = load_records({ header_record, with_extra_byte, following }, "yampt_test_zero_size_drop.esm");
REQUIRE(reader.is_loaded());
const auto saved_path = (test_temp::dir() / "yampt_test_zero_size_dropped.esm").string();
REQUIRE(binary_file_io::write_file(reader.get_records(), saved_path));
const auto saved = binary_file_io::read_file(saved_path);
std::filesystem::remove(saved_path);
REQUIRE(saved == header_record + with_extra_byte + following);
}
TEST_CASE("header_repair_t::update_record_count, finds HEDR after a size 0 sub-record in both forms", "[u]")
{
const auto hedr = make_sub_record("HEDR", std::string(300, '\0'));
for (const auto & after_empty : { std::string(), uncounted_null_byte })
{
const auto header = make_record("TES3", make_zero_size_sub_record("DESC") + after_empty + hedr);
const auto updated = header_repair_t::update_record_count(header, 7);
REQUIRE(updated.has_value());
const auto count_offset = header.size() - 300 + 296;
REQUIRE(domain_types::convert_string_byte_array_to_uint(updated->substr(count_offset, 4)) == 7);
}
}