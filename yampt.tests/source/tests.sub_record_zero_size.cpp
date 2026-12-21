#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <decoder/sub_record_iter.hpp>
#include <io/binary_file_io.hpp>
#include <io/esm_reader.hpp>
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

TEST_CASE("sub_record_iter_t::next, size 0 followed by uncounted null byte reads one null byte", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
sub_record_iter_t iter(content);
sub_record_view_t view;

REQUIRE(iter.next(view));
REQUIRE(view.type == "NAME");
REQUIRE(iter.next(view));
REQUIRE(view.type == "DESC");
REQUIRE(view.size == 1);
REQUIRE(std::string(view.data, view.size) == uncounted_null_byte);
REQUIRE(iter.next(view));
REQUIRE(view.type == "XXXX");
REQUIRE(std::string(view.data, view.size) == "ok");
REQUIRE_FALSE(iter.next(view));
}

TEST_CASE("sub_record_iter_t::next, size 0 without extra byte swallows next header byte", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(""));
sub_record_iter_t iter(content);
sub_record_view_t view;

REQUIRE(iter.next(view));
REQUIRE(iter.next(view));
REQUIRE(view.type == "DESC");
REQUIRE(view.size == 1);
REQUIRE(std::string(view.data, view.size) == "X");

const auto types = collect_types(content);
REQUIRE(std::find(types.begin(), types.end(), "XXXX") == types.end());
}

TEST_CASE("sub_record_merge_t::parse_sub_records, size 0 without extra byte loses the next sub-record", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(""));
const auto sequence = sub_record_merge_t::parse_sub_records(content);

REQUIRE(sequence.size() == 2);
REQUIRE(sequence.at(1).type == "DESC");
REQUIRE(sequence.at(1).data == "X");
}

TEST_CASE("sub_record_merge_t::reconstruct_record, size 0 with uncounted null byte is written with size 1", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto sequence = sub_record_merge_t::parse_sub_records(content);
const auto rebuilt = sub_record_merge_t::reconstruct_record(content, sequence);

const auto expected_body = make_sub_record("NAME", "abcd") + make_sub_record("DESC", uncounted_null_byte) +
                           make_sub_record("XXXX", "ok");
REQUIRE(rebuilt == make_record("TEST", expected_body));
REQUIRE(rebuilt != content);
}

TEST_CASE("sub_record_merge_t::reconstruct_record, size 0 without extra byte drops the next sub-record", "[u]")
{
const auto content = make_record("TEST", body_with_empty_sub_record(""));
const auto sequence = sub_record_merge_t::parse_sub_records(content);
const auto rebuilt = sub_record_merge_t::reconstruct_record(content, sequence);

const auto expected_body = make_sub_record("NAME", "abcd") + make_sub_record("DESC", "X");
REQUIRE(rebuilt == make_record("TEST", expected_body));
}

TEST_CASE("esm_reader_t::set_value, sub-record after a size 0 sub-record is not found", "[i]")
{
const auto record = make_record("TEST", body_with_empty_sub_record(""));
auto reader = load_records({ header_record, record }, "yampt_test_zero_size_find.esm");
REQUIRE(reader.is_loaded());
REQUIRE(reader.get_records().size() == 2);

reader.select_record(1);
reader.set_value("NAME");
REQUIRE(reader.get_value().exist);
reader.set_value("XXXX");
REQUIRE_FALSE(reader.get_value().exist);
}

TEST_CASE("esm_reader_t::split_file, record with size 0 and uncounted null byte stops loading", "[i]")
{
const auto with_extra_byte = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto following = make_record("NEXT", make_sub_record("NAME", "abcd"));
const auto reader = load_records({ header_record, with_extra_byte, following }, "yampt_test_zero_size_tiling.esm");

REQUIRE(reader.is_loaded());
REQUIRE(reader.get_records().size() == 1);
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

TEST_CASE("binary_file_io::write_file, load and save drops a record with size 0 and uncounted null byte", "[i]")
{
const auto with_extra_byte = make_record("TEST", body_with_empty_sub_record(uncounted_null_byte));
const auto reader = load_records({ header_record, with_extra_byte }, "yampt_test_zero_size_drop.esm");
REQUIRE(reader.is_loaded());

const auto saved_path = (test_temp::dir() / "yampt_test_zero_size_dropped.esm").string();
REQUIRE(binary_file_io::write_file(reader.get_records(), saved_path));
const auto saved = binary_file_io::read_file(saved_path);
std::filesystem::remove(saved_path);

REQUIRE(saved == header_record);
}