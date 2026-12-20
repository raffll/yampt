#include <catch2/catch_all.hpp>
#include <decoder/conflict_slots.hpp>
#include <decoder/sub_record_iter.hpp>
#include <scanner/sub_record_merge.hpp>
#include <cstring>
#include <string>
#include <vector>

// ARMO and CLOT body parts are INDX (1 byte, the biped slot) followed by an optional BNAM (male part) and an optional
// CNAM (female part). These tests merge synthetic records whose parts differ between plugins and check the result
// against the rules OpenMW's reader enforces (components/esm3/loadarmo.cpp and loadclot.cpp, PartReferenceList::add).

static std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	uint32_t size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

static std::string make_record(const std::string & rec_type, const std::string & subs)
{
	std::string header;
	header += rec_type;
	uint32_t body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	header.append(std::string(8, '\0'));
	return header + subs;
}

static std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

struct part_t
{
	uint8_t slot = 0;
	std::string male;
	std::string female;
};

static std::string make_part(const part_t & part)
{
	auto result = make_sub("INDX", std::string(1, static_cast<char>(part.slot)));
	if (!part.male.empty())
		result += make_sub("BNAM", make_string(part.male));
	if (!part.female.empty())
		result += make_sub("CNAM", make_string(part.female));
	return result;
}

static std::string make_item(const std::string & rec_type, const std::vector<part_t> & parts)
{
	const std::string data_type = rec_type == "ARMO" ? "AODT" : "CTDT";
	auto body = make_sub("NAME", make_string("test_item")) + make_sub("MODL", make_string("item.nif")) +
	            make_sub(data_type, std::string(rec_type == "ARMO" ? 24 : 12, '\0'));
	for (const auto & part : parts)
		body += make_part(part);
	body += make_sub("ENAM", make_string("test_enchantment"));
	return make_record(rec_type, body);
}

// Reads the body parts the way OpenMW does and returns an empty string when the record loads, or the reason it
// would fail: INDX must be 1 byte, BNAM may only follow INDX, and CNAM may only follow INDX or that part's BNAM.
static std::string openmw_part_error(const std::string & content, std::vector<part_t> & parts)
{
	parts.clear();
	sub_record_iter_t iter(content);
	sub_record_view_t view;
	std::string previous;
	while (iter.next(view))
	{
		const std::string data(view.data, view.size);
		if (view.type == "INDX")
		{
			if (view.size != 1)
				return "INDX of " + std::to_string(view.size) + " bytes";
			parts.push_back({ static_cast<uint8_t>(data[0]), {}, {} });
		}
		else if (view.type == "BNAM")
		{
			if (previous != "INDX")
				return "BNAM after " + previous;
			parts.back().male = data.substr(0, data.find('\0'));
		}
		else if (view.type == "CNAM")
		{
			if (previous != "INDX" && previous != "BNAM")
				return "CNAM after " + previous;
			parts.back().female = data.substr(0, data.find('\0'));
		}
		previous = view.type;
	}
	return {};
}

static bool same_parts(const std::vector<part_t> & lhs, const std::vector<part_t> & rhs)
{
	if (lhs.size() != rhs.size())
		return false;
	for (size_t i = 0; i < lhs.size(); ++i)
	{
		if (lhs[i].slot != rhs[i].slot || lhs[i].male != rhs[i].male || lhs[i].female != rhs[i].female)
			return false;
	}
	return true;
}

static std::vector<part_t> merge_parts(
    const std::string & rec_type,
    const std::vector<std::vector<part_t>> & versions,
    std::string & error)
{
	merge_input_t input;
	input.rec_type = rec_type;
	input.record_id = "test_item";
	for (const auto & parts : versions)
		input.version_contents.push_back(make_item(rec_type, parts));

	const auto result = sub_record_merge_t::merge(input);
	std::vector<part_t> merged;
	error = openmw_part_error(result.content, merged);
	return merged;
}

static const part_t helm { 1, "a_helm", "" };
static const part_t cuirass { 3, "a_cuirass", "a_cuirass_f" };
static const part_t boots { 7, "a_boots", "" };

TEST_CASE("sub_record_merge_t::merge, armor part added by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		std::string error;
		const auto merged = merge_parts(rec_type, { { helm }, { helm, boots }, { helm } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, boots }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor part removed by an earlier plugin is removed", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		std::string error;
		const auto merged = merge_parts(rec_type, { { helm, boots }, { helm }, { helm, boots } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor BNAM changed by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_male { cuirass.slot, "b_cuirass", cuirass.female };
		std::string error;
		const auto merged = merge_parts(rec_type, { { cuirass }, { new_male }, { cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { new_male }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor CNAM changed by an earlier plugin is kept", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_female { cuirass.slot, cuirass.male, "b_cuirass_f" };
		std::string error;
		const auto merged = merge_parts(rec_type, { { cuirass }, { new_female }, { cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { new_female }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor BNAM and CNAM changed by two plugins land in the same part", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_male { cuirass.slot, "b_cuirass", cuirass.female };
		const part_t new_female { cuirass.slot, cuirass.male, "c_cuirass_f" };
		std::string error;
		const auto merged = merge_parts(
		    rec_type, { { helm, cuirass }, { helm, new_male }, { helm, new_female }, { helm, cuirass } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, { cuirass.slot, "b_cuirass", "c_cuirass_f" } }));
	}
}

TEST_CASE("sub_record_merge_t::merge, armor parts in a different order are written as valid parts", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t new_boots { boots.slot, "b_boots", "" };
		std::string error;
		const auto merged = merge_parts(
		    rec_type, { { helm, cuirass, boots }, { boots, cuirass, helm }, { helm, cuirass, new_boots } }, error);

		CHECK(error.empty());
		CHECK(same_parts(merged, { helm, cuirass, new_boots }));
	}
}

static std::string make_item_with_value(const std::string & rec_type, const std::vector<part_t> & parts, char value)
{
	const std::string data_type = rec_type == "ARMO" ? "AODT" : "CTDT";
	const std::string zero_data(rec_type == "ARMO" ? 24 : 12, '\0');
	auto value_data = zero_data;
	value_data.front() = value;
	const auto zero_sub = make_sub(data_type, zero_data);
	auto content = make_item(rec_type, parts);
	content.replace(content.find(zero_sub), zero_sub.size(), make_sub(data_type, value_data));
	return content;
}

TEST_CASE(
    "sub_record_merge_t::merge, armor parts in the winner's order are not rewritten when only data changed",
    "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const part_t groin { 4, "a_groin", "" };
		const part_t left_upper_leg { 22, "a_ul", "" };
		const part_t right_upper_leg { 21, "a_ul", "" };
		const std::vector<part_t> parts { groin, left_upper_leg, right_upper_leg };
		merge_input_t input;
		input.rec_type = rec_type;
		input.record_id = "test_item";
		input.version_contents = { make_item_with_value(rec_type, parts, 70),
			                       make_item_with_value(rec_type, parts, 70),
			                       make_item_with_value(rec_type, parts, 20) };

		const auto result = sub_record_merge_t::merge(input);

		CHECK_FALSE(result.changed);
		CHECK(result.content == input.version_contents.back());
	}
}

TEST_CASE("conflict_slots::build, ARMO and CLOT parts with 1-byte INDX align by body part slot", "[u]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const auto first = make_item(rec_type, { helm, boots });
		const auto second = make_item(rec_type, { boots });

		const auto result = conflict_slots::build(rec_type, { first, second }, { false, false });

		std::vector<const aligned_slot_t *> indx_slots;
		for (const auto & slot : result.aligned)
		{
			if (slot.key.type == "INDX")
				indx_slots.push_back(&slot);
		}

		REQUIRE(indx_slots.size() == 2);
		CHECK(indx_slots[0]->indices[0] != SIZE_MAX);
		CHECK(indx_slots[0]->indices[1] == SIZE_MAX);
		CHECK(indx_slots[1]->indices[0] != SIZE_MAX);
		CHECK(indx_slots[1]->indices[1] != SIZE_MAX);
		CHECK(result.parsed[0][indx_slots[1]->indices[0]].data[0] == static_cast<char>(boots.slot));
		CHECK(result.parsed[1][indx_slots[1]->indices[1]].data[0] == static_cast<char>(boots.slot));
	}
}
