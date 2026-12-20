#include <catch2/catch_all.hpp>
#include <scanner/record_text_equality.hpp>
#include <string>

namespace {

std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result = type;
	const auto size_value = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_value), sizeof(size_value));
	return result + data;
}

std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string result = rec_type;
	const auto body_size = static_cast<uint32_t>(subs.size());
	result.append(reinterpret_cast<const char *>(&body_size), sizeof(body_size));
	result.append(8, '\0');
	return result + subs;
}

} // namespace

TEST_CASE("record_text_equality::is_text_sub_record, string sub-record is text", "[u]")
{
	CHECK(record_text_equality::is_text_sub_record("FACT", "ANAM"));
	CHECK(record_text_equality::is_text_sub_record("INFO", "BNAM"));
}

TEST_CASE("record_text_equality::is_text_sub_record, binary sub-record is not text", "[u]")
{
	CHECK_FALSE(record_text_equality::is_text_sub_record("FACT", "INTV"));
	CHECK_FALSE(record_text_equality::is_text_sub_record("SPEL", "ENAM"));
}

TEST_CASE("record_text_equality::entries_equal_by_text, trailing nulls ignored in text", "[u]")
{
	const sub_record_entry_t without_null { "ANAM", "Redoran" };
	const sub_record_entry_t with_null { "ANAM", std::string("Redoran\0", 8) };
	const sub_record_entry_t with_two_nulls { "ANAM", std::string("Redoran\0\0", 9) };

	CHECK(record_text_equality::entries_equal_by_text("FACT", { without_null, with_null }));
	CHECK(record_text_equality::entries_equal_by_text("FACT", { with_null, with_two_nulls }));
}

TEST_CASE("record_text_equality::entries_equal_by_text, different text is different", "[u]")
{
	const sub_record_entry_t left { "ANAM", std::string("Redoran\0", 8) };
	const sub_record_entry_t right { "ANAM", std::string("Hlaalu\0", 7) };

	CHECK_FALSE(record_text_equality::entries_equal_by_text("FACT", { left, right }));
}

TEST_CASE("record_text_equality::entries_equal_by_text, binary data compared by bytes", "[u]")
{
	const sub_record_entry_t four_bytes { "INTV", std::string(4, '\0') };
	const sub_record_entry_t eight_bytes { "INTV", std::string(8, '\0') };

	CHECK_FALSE(record_text_equality::entries_equal_by_text("FACT", { four_bytes, eight_bytes }));
}

TEST_CASE("record_text_equality::entries_equal_by_text, different sub-record type is different", "[u]")
{
	const sub_record_entry_t left { "ANAM", "text" };
	const sub_record_entry_t right { "BNAM", "text" };

	CHECK_FALSE(record_text_equality::entries_equal_by_text("FACT", { left, right }));
}

TEST_CASE("record_text_equality::sequences_equal_by_text, different length is different", "[u]")
{
	const sub_record_sequence_t shorter { { "ANAM", "text" } };
	const sub_record_sequence_t longer { { "ANAM", "text" }, { "ANAM", "more" } };

	CHECK_FALSE(record_text_equality::sequences_equal_by_text("FACT", { shorter, longer }));
}

TEST_CASE("record_text_equality::records_equal_by_text, size field ignored when only nulls differ", "[u]")
{
	const auto left = make_record("FACT", make_sub("ANAM", "Redoran") + make_sub("INTV", std::string(4, '\x01')));
	const auto right =
	    make_record("FACT", make_sub("ANAM", std::string("Redoran\0", 8)) + make_sub("INTV", std::string(4, '\x01')));

	CHECK(record_text_equality::records_equal_by_text("FACT", { left, right }));
}

TEST_CASE("record_text_equality::records_equal_by_text, changed value is different", "[u]")
{
	const auto left = make_record("FACT", make_sub("ANAM", "Redoran") + make_sub("INTV", std::string(4, '\x01')));
	const auto right =
	    make_record("FACT", make_sub("ANAM", std::string("Redoran\0", 8)) + make_sub("INTV", std::string(4, '\x02')));

	CHECK_FALSE(record_text_equality::records_equal_by_text("FACT", { left, right }));
}

TEST_CASE("record_text_equality::records_equal_by_text, changed header flags is different", "[u]")
{
	auto left = make_record("FACT", make_sub("ANAM", "Redoran"));
	auto right = left;
	right[12] = '\x01';

	CHECK_FALSE(record_text_equality::records_equal_by_text("FACT", { left, right }));
}
