#include <catch2/catch_all.hpp>
#include <scanner/leveled_list_merge.hpp>
#include <scanner/record_deletion.hpp>
#include <scanner/sub_record_merge.hpp>
#include <utility/app_logger.hpp>
#include <utility/record_behavior.hpp>
#include <cstring>
#include <string>
#include <unordered_map>

static std::string make_sub(const std::string & type, const std::string & data)
{
	std::string result;
	result += type;
	uint32_t size_val = static_cast<uint32_t>(data.size());
	result.append(reinterpret_cast<const char *>(&size_val), 4);
	result += data;
	return result;
}

static std::string make_record(const std::string & rec_type, const std::string & subs, uint32_t flags = 0)
{
	std::string header;
	header += rec_type;
	uint32_t body_size = static_cast<uint32_t>(subs.size());
	header.append(reinterpret_cast<const char *>(&body_size), 4);
	uint32_t header1 = 0;
	header.append(reinterpret_cast<const char *>(&header1), 4);
	header.append(reinterpret_cast<const char *>(&flags), 4);
	return header + subs;
}

static std::string make_string(const std::string & text)
{
	return text + std::string(1, '\0');
}

static std::string make_uint32(uint32_t value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

static std::string make_uint16(uint16_t value)
{
	std::string result(2, '\0');
	std::memcpy(result.data(), &value, 2);
	return result;
}

[[maybe_unused]] static std::string make_float(float value)
{
	std::string result(4, '\0');
	std::memcpy(result.data(), &value, 4);
	return result;
}

static std::string make_bytes(const std::vector<uint8_t> & bytes)
{
	return std::string(bytes.begin(), bytes.end());
}

static size_t npdt_size(const std::string & record)
{
	const auto pos = record.find("NPDT");
	REQUIRE(pos != std::string::npos);

	uint32_t size_val = 0;
	std::memcpy(&size_val, record.data() + pos + 4, 4);
	return size_val;
}

static std::string make_wpdt(float speed)
{
	std::string data(32, '\0');
	std::memcpy(data.data() + 12, &speed, 4);
	return data;
}

static float read_wpdt_speed(const std::string & record)
{
	const auto pos = record.find("WPDT");
	REQUIRE(pos != std::string::npos);

	float speed = 0.0f;
	std::memcpy(&speed, record.data() + pos + 8 + 12, 4);
	return speed;
}

TEST_CASE("sub_record_merge_t::merge, WPDT field change from intermediate survives", "[u]")
{
	auto subs_master = make_sub("NAME", make_string("mace")) + make_sub("WPDT", make_wpdt(1.5f));
	auto subs_patch = make_sub("NAME", make_string("mace")) + make_sub("WPDT", make_wpdt(1.3f));
	auto subs_unique = make_sub("NAME", make_string("mace")) + make_sub("WPDT", make_wpdt(1.5f));
	auto subs_winner = make_sub("NAME", make_string("mace")) + make_sub("WPDT", make_wpdt(1.5f));

	merge_input_t input;
	input.rec_type = "WEAP";
	input.record_id = "mace";
	input.version_contents = {
		make_record("WEAP", subs_master),
		make_record("WEAP", subs_patch),
		make_record("WEAP", subs_unique),
		make_record("WEAP", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_wpdt_speed(result.content) == 1.3f);
}

TEST_CASE("sub_record_merge_t::merge, 2 versions returns unchanged", "[u]")
{
	auto first = make_record("NPC_", make_sub("NAME", make_string("npc_id")) + make_sub("FNAM", make_string("Name")));
	auto winner =
	    make_record("NPC_", make_sub("NAME", make_string("npc_id")) + make_sub("FNAM", make_string("Changed")));

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "npc_id";
	input.version_contents = { first, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == winner);
}

TEST_CASE("sub_record_merge_t::merge, intermediate modifies winner unchanged", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Original")) +
	                  make_sub("RNAM", make_string("Imperial"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("NewName")) +
	                  make_sub("RNAM", make_string("Imperial"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Original")) +
	                   make_sub("RNAM", make_string("Breton"));

	auto first = make_record("NPC_", subs_first);
	auto inter = make_record("NPC_", subs_inter);
	auto winner = make_record("NPC_", subs_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto expected = make_record(
	    "NPC_",
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("NewName")) +
	        make_sub("RNAM", make_string("Breton")));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, both modify same sub-record winner wins", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Original"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("InterName"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("WinnerName"));

	auto first = make_record("NPC_", subs_first);
	auto inter = make_record("NPC_", subs_inter);
	auto winner = make_record("NPC_", subs_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == winner);
}

TEST_CASE("sub_record_merge_t::merge, output identical to winner not changed", "[u]")
{
	auto subs = make_sub("NAME", make_string("id")) + make_sub("DATA", make_bytes({ 1, 2, 3, 4 }));
	auto first = make_record("ARMO", subs);
	auto inter = make_record("ARMO", subs);
	auto winner = make_record("ARMO", subs);

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::merge, 4 versions later intermediate wins", "[u]")
{
	auto subs_first =
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A")) + make_sub("DATA", make_bytes({ 10 }));
	auto subs_inter1 =
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("B")) + make_sub("DATA", make_bytes({ 10 }));
	auto subs_inter2 =
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("C")) + make_sub("DATA", make_bytes({ 10 }));
	auto subs_winner =
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A")) + make_sub("DATA", make_bytes({ 20 }));

	merge_input_t input;
	input.rec_type = "WEAP";
	input.record_id = "id";
	input.version_contents = {
		make_record("WEAP", subs_first),
		make_record("WEAP", subs_inter1),
		make_record("WEAP", subs_inter2),
		make_record("WEAP", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto expected = make_record(
	    "WEAP",
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("C")) +
	        make_sub("DATA", make_bytes({ 20 })));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, preserves winner header flags", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("B"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A"));

	auto first = make_record("NPC_", subs_first, 0);
	auto inter = make_record("NPC_", subs_inter, 0);
	auto winner = make_record("NPC_", subs_winner, 0x0400);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	uint32_t output_flags = 0;
	std::memcpy(&output_flags, result.content.data() + 12, 4);
	REQUIRE(output_flags == 0x0400);
}

TEST_CASE("sub_record_merge_t::merge, intermediate clears header flag winner unchanged", "[u]")
{
	auto subs = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A"));

	auto first = make_record("CREA", subs, 0x0400);
	auto inter = make_record("CREA", subs, 0);
	auto winner = make_record("CREA", subs, 0x0400);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	uint32_t output_flags = 0;
	std::memcpy(&output_flags, result.content.data() + 12, 4);
	REQUIRE(output_flags == 0);
}

TEST_CASE("sub_record_merge_t::merge, header flag set by intermediate winner unchanged", "[u]")
{
	auto subs = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("A"));

	auto first = make_record("CREA", subs, 0);
	auto inter = make_record("CREA", subs, 0x0400);
	auto winner = make_record("CREA", subs, 0);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	uint32_t output_flags = 0;
	std::memcpy(&output_flags, result.content.data() + 12, 4);
	REQUIRE(output_flags == 0x0400);
}

TEST_CASE("sub_record_merge_t::merge, added sub-record preserved", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("model.nif"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("model.nif")) +
	                  make_sub("CNAM", make_string("female_part"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("model.nif"));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_first),
		make_record("ARMO", subs_inter),
		make_record("ARMO", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("CNAM") != std::string::npos);
	REQUIRE(result.content.find("female_part") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, added sub-record winner has it", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("CNAM", make_string("inter_value"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("CNAM", make_string("winner_value"));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_first),
		make_record("ARMO", subs_inter),
		make_record("ARMO", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content.find("winner_value") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, added sub-record with existing data", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Name")) +
	                  make_sub("MODL", make_string("m.nif"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Name")) +
	                  make_sub("MODL", make_string("m.nif")) + make_sub("BNAM", make_string("added_part"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Name")) +
	                   make_sub("MODL", make_string("m.nif"));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_first),
		make_record("ARMO", subs_inter),
		make_record("ARMO", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("BNAM") != std::string::npos);
	REQUIRE(result.content.find("added_part") != std::string::npos);
	REQUIRE(result.content.find("Name") != std::string::npos);
	REQUIRE(result.content.find("m.nif") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, two intermediates add different subs", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id"));
	auto subs_inter1 = make_sub("NAME", make_string("id")) + make_sub("BNAM", make_string("part_a"));
	auto subs_inter2 = make_sub("NAME", make_string("id")) + make_sub("CNAM", make_string("part_b"));
	auto subs_winner = make_sub("NAME", make_string("id"));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_first),
		make_record("ARMO", subs_inter1),
		make_record("ARMO", subs_inter2),
		make_record("ARMO", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("BNAM") != std::string::npos);
	REQUIRE(result.content.find("part_a") != std::string::npos);
	REQUIRE(result.content.find("CNAM") != std::string::npos);
	REQUIRE(result.content.find("part_b") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, steel_cuirass scenario tribunal adds CNAM", "[u]")
{
	auto subs_morrowind = make_sub("NAME", make_string("steel_cuirass")) +
	                      make_sub("MODL", make_string("a\\A_Steel_Cuirass_GND.nif")) +
	                      make_sub("FNAM", make_string("Steel Cuirass")) + make_sub("INDX", make_string("Cuirass")) +
	                      make_sub("BNAM", make_string("a_steel_cuirass"));

	auto subs_tribunal =
	    make_sub("NAME", make_string("steel_cuirass")) + make_sub("MODL", make_string("a\\A_Steel_Cuirass_GND.nif")) +
	    make_sub("FNAM", make_string("Steel Cuirass")) + make_sub("INDX", make_string("Cuirass")) +
	    make_sub("BNAM", make_string("a_steel_cuirass")) + make_sub("CNAM", make_string("A_Steel_Cuir_Female"));

	auto subs_bloodmoon = subs_morrowind;

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "steel_cuirass";
	input.version_contents = {
		make_record("ARMO", subs_morrowind),
		make_record("ARMO", subs_tribunal),
		make_record("ARMO", subs_bloodmoon),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("CNAM") != std::string::npos);
	REQUIRE(result.content.find("A_Steel_Cuir_Female") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPC NPDT element-wise byte merge", "[u]")
{
	std::string npdt_first(52, '\0');
	npdt_first[0] = 10;
	npdt_first[10] = 50;

	std::string npdt_inter(52, '\0');
	npdt_inter[0] = 10;
	npdt_inter[10] = 80;

	std::string npdt_winner(52, '\0');
	npdt_winner[0] = 20;
	npdt_winner[10] = 50;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	std::string expected_npdt(52, '\0');
	expected_npdt[0] = 20;
	expected_npdt[10] = 80;
	auto expected = make_record("NPC_", make_sub("NAME", make_string("id")) + make_sub("NPDT", expected_npdt));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, NPC NPDT winner byte wins over inter", "[u]")
{
	std::string npdt_first(52, '\0');
	npdt_first[5] = 100;

	std::string npdt_inter(52, '\0');
	npdt_inter[5] = 120;

	std::string npdt_winner(52, '\0');
	npdt_winner[5] = 130;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::merge, CREA NPDT element-wise merge", "[u]")
{
	std::string npdt_first(96, '\0');
	npdt_first[4] = 5;
	npdt_first[20] = 100;

	std::string npdt_inter(96, '\0');
	npdt_inter[4] = 5;
	npdt_inter[20] = 150;

	std::string npdt_winner(96, '\0');
	npdt_winner[4] = 10;
	npdt_winner[20] = 100;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = {
		make_record("CREA", subs_first),
		make_record("CREA", subs_inter),
		make_record("CREA", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	std::string expected_npdt(96, '\0');
	expected_npdt[4] = 10;
	expected_npdt[20] = 150;
	auto expected = make_record("CREA", make_sub("NAME", make_string("id")) + make_sub("NPDT", expected_npdt));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, RACE RADT bonus skill and attribute merge per field", "[u]")
{
	std::string radt_first(140, '\0');
	radt_first[4] = 5;
	radt_first[56] = 40;

	std::string radt_inter(140, '\0');
	radt_inter[4] = 15;
	radt_inter[56] = 40;

	std::string radt_winner(140, '\0');
	radt_winner[4] = 5;
	radt_winner[56] = 60;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("RADT", radt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("RADT", radt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("RADT", radt_winner);

	merge_input_t input;
	input.rec_type = "RACE";
	input.record_id = "id";
	input.version_contents = {
		make_record("RACE", subs_first),
		make_record("RACE", subs_inter),
		make_record("RACE", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	std::string expected_radt(140, '\0');
	expected_radt[4] = 15;
	expected_radt[56] = 60;
	auto expected = make_record("RACE", make_sub("NAME", make_string("id")) + make_sub("RADT", expected_radt));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, CREA AI_W comes whole from the winner that changed it", "[u]")
{
	std::string aiw_first(14, '\0');
	aiw_first[0] = 100;
	aiw_first[4] = 30;

	std::string aiw_inter(14, '\0');
	aiw_inter[0] = 100;
	aiw_inter[4] = 60;

	std::string aiw_winner(14, '\0');
	aiw_winner[0] = 200;
	aiw_winner[4] = 30;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("AI_W", aiw_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("AI_W", aiw_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("AI_W", aiw_winner);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = {
		make_record("CREA", subs_first),
		make_record("CREA", subs_inter),
		make_record("CREA", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	std::string expected_aiw(14, '\0');
	expected_aiw[0] = 200;
	expected_aiw[4] = 30;
	auto expected = make_record("CREA", make_sub("NAME", make_string("id")) + make_sub("AI_W", expected_aiw));
	REQUIRE(result.content == expected);
}

static std::string make_enam(
    uint16_t effect_id,
    uint8_t skill,
    uint8_t attrib,
    int32_t duration,
    int32_t min_mag,
    int32_t max_mag)
{
	std::string result(24, '\0');
	std::memcpy(result.data(), &effect_id, 2);
	result[2] = static_cast<char>(skill);
	result[3] = static_cast<char>(attrib);
	int32_t range = 0;
	int32_t area = 0;
	std::memcpy(result.data() + 4, &range, 4);
	std::memcpy(result.data() + 8, &area, 4);
	std::memcpy(result.data() + 12, &duration, 4);
	std::memcpy(result.data() + 16, &min_mag, 4);
	std::memcpy(result.data() + 20, &max_mag, 4);
	return result;
}

TEST_CASE("sub_record_merge_t::merge, ENAM intermediate modifies slot winner unchanged", "[u]")
{
	auto enam1 = make_enam(0, 0, 0, 10, 1, 5);
	auto enam2 = make_enam(1, 0, 0, 20, 5, 10);
	auto enam2_mod = make_enam(1, 0, 0, 60, 5, 10);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2_mod);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2);

	merge_input_t input;
	input.rec_type = "SPEL";
	input.record_id = "id";
	input.version_contents = {
		make_record("SPEL", subs_first),
		make_record("SPEL", subs_inter),
		make_record("SPEL", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto expected = make_record(
	    "SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2_mod));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, ENAM intermediate adds slot", "[u]")
{
	auto enam1 = make_enam(0, 0, 0, 10, 1, 5);
	auto enam_new = make_enam(5, 0, 0, 30, 10, 20);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam_new);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1);

	merge_input_t input;
	input.rec_type = "ENCH";
	input.record_id = "id";
	input.version_contents = {
		make_record("ENCH", subs_first),
		make_record("ENCH", subs_inter),
		make_record("ENCH", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto expected =
	    make_record("ENCH", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam_new));
	REQUIRE(result.content == expected);
}

TEST_CASE("sub_record_merge_t::merge, ENAM winner removes slot removal stands", "[u]")
{
	auto enam1 = make_enam(0, 0, 0, 10, 1, 5);
	auto enam2 = make_enam(1, 0, 0, 20, 5, 10);
	auto enam2_mod = make_enam(1, 0, 0, 60, 5, 10);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1) + make_sub("ENAM", enam2_mod);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1);

	merge_input_t input;
	input.rec_type = "ALCH";
	input.record_id = "id";
	input.version_contents = {
		make_record("ALCH", subs_first),
		make_record("ALCH", subs_inter),
		make_record("ALCH", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == make_record("ALCH", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam1)));
}

TEST_CASE("sub_record_merge_t::merge, duplicate addition not appended twice", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif"));
	auto subs_inter1 = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif")) +
	                   make_sub("CNAM", make_string("part"));
	auto subs_inter2 = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif")) +
	                   make_sub("CNAM", make_string("part"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif"));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_first),
		make_record("ARMO", subs_inter1),
		make_record("ARMO", subs_inter2),
		make_record("ARMO", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	size_t cnam_count = 0;
	size_t pos = 0;
	while ((pos = result.content.find("CNAM", pos)) != std::string::npos)
	{
		++cnam_count;
		pos += 4;
	}
	REQUIRE(cnam_count == 1);
}

TEST_CASE("sub_record_merge_t::merge, autocalc intermediate skipped", "[u]")
{
	std::string npdt_52(52, '\0');
	npdt_52[0] = 23;
	npdt_52[4] = 100;

	std::string npdt_12(12, '\0');
	npdt_12[0] = 23;
	npdt_12[4] = 50;

	std::string npdt_52_winner(52, '\0');
	npdt_52_winner[0] = 23;
	npdt_52_winner[4] = 100;
	npdt_52_winner[8] = 75;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == make_record("NPC_", subs_winner));
}

TEST_CASE("sub_record_merge_t::merge, only intermediate changed NPDT wins on size mismatch", "[u]")
{
	std::string npdt_52(52, '\0');
	npdt_52[4] = 100;

	std::string npdt_12(12, '\0');
	npdt_12[4] = 50;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 12);
}

TEST_CASE("sub_record_merge_t::merge, intermediate expanding NPDT 12 to 52 wins over unchanged 12", "[u]")
{
	std::string npdt_12(12, '\0');
	npdt_12[0] = 23;

	std::string npdt_52(52, '\0');
	npdt_52[0] = 40;
	npdt_52[4] = 100;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12 to 52 expansion wins despite other 12-byte edits", "[u]")
{
	std::string npdt_12(12, '\0');
	npdt_12[0] = 23;

	std::string npdt_12_edited(12, '\0');
	npdt_12_edited[0] = 23;
	npdt_12_edited[2] = 55;

	std::string npdt_52(52, '\0');
	npdt_52[0] = 40;
	npdt_52[4] = 100;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);
	auto subs_edit = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12_edited);
	auto subs_expand = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_52);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_12);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_edit),
		make_record("NPC_", subs_expand),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12 12 52 12 keeps 52 change from master", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[0] = 12;

	std::string npdt_unchanged(12, '\0');
	npdt_unchanged[0] = 12;

	std::string npdt_expand(52, '\0');
	npdt_expand[0] = 52;
	npdt_expand[4] = 100;

	std::string npdt_winner(12, '\0');
	npdt_winner[0] = 12;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_unchanged = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_unchanged);
	auto subs_expand = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_expand);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_unchanged),
		make_record("NPC_", subs_expand),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12 52a 52b 12 merges both 52 edits last-changer-wins", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[0] = 12;

	std::string npdt_expand_a(52, '\0');
	npdt_expand_a[0] = 52;
	npdt_expand_a[4] = 100;

	std::string npdt_expand_b(52, '\0');
	npdt_expand_b[0] = 52;
	npdt_expand_b[8] = 200;

	std::string npdt_winner(12, '\0');
	npdt_winner[0] = 12;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_expand_a = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_expand_a);
	auto subs_expand_b = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_expand_b);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_expand_a),
		make_record("NPC_", subs_expand_b),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);

	const auto pos = result.content.find("NPDT");
	REQUIRE(pos != std::string::npos);
	const size_t data_start = pos + 4 + 4;
	REQUIRE(static_cast<unsigned char>(result.content[data_start + 4]) == 100);
	REQUIRE(static_cast<unsigned char>(result.content[data_start + 8]) == 200);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12 52a 52b conflicting field last-changer-wins", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[0] = 12;

	std::string npdt_expand_a(52, '\0');
	npdt_expand_a[0] = 52;
	npdt_expand_a[4] = 100;

	std::string npdt_expand_b(52, '\0');
	npdt_expand_b[0] = 52;
	npdt_expand_b[4] = 250;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_expand_a = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_expand_a);
	auto subs_expand_b = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_expand_b);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_expand_a),
		make_record("NPC_", subs_expand_b),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == input.version_contents.back());
	REQUIRE(npdt_size(result.content) == 52);

	const auto pos = result.content.find("NPDT");
	REQUIRE(pos != std::string::npos);
	const size_t data_start = pos + 4 + 4;
	REQUIRE(static_cast<unsigned char>(result.content[data_start + 4]) == 250);
}

static constexpr uint32_t npc_flag_autocalc = 0x0010;
static constexpr size_t npdt_52_gold_offset = 48;
static constexpr size_t npdt_12_gold_offset = 8;

static uint32_t read_npdt_gold(const std::string & record, size_t gold_offset)
{
	const auto pos = record.find("NPDT");
	REQUIRE(pos != std::string::npos);

	const size_t data_start = pos + 4 + 4;
	uint32_t gold = 0;
	std::memcpy(&gold, record.data() + data_start + gold_offset, 4);
	return gold;
}

TEST_CASE("sub_record_merge_t::merge, 4 versions all 52-byte NPDT merges gold field", "[u]")
{
	std::string npdt_first(52, '\0');
	npdt_first[npdt_52_gold_offset] = 100;

	std::string npdt_inter1(52, '\0');
	npdt_inter1[npdt_52_gold_offset] = 250;

	std::string npdt_inter2(52, '\0');
	npdt_inter2[npdt_52_gold_offset] = 100;
	npdt_inter2[0] = 5;

	std::string npdt_winner(52, '\0');
	npdt_winner[npdt_52_gold_offset] = 100;
	npdt_winner[2] = 40;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter1 = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter1);
	auto subs_inter2 = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter2);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter1),
		make_record("NPC_", subs_inter2),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
	REQUIRE(read_npdt_gold(result.content, npdt_52_gold_offset) == 250);
}

TEST_CASE("sub_record_merge_t::merge, 4 versions mixed layout skips 12-byte intermediate", "[u]")
{
	std::string npdt_first(52, '\0');
	npdt_first[npdt_52_gold_offset] = 100;

	std::string npdt_inter_autocalc(12, '\0');
	npdt_inter_autocalc[npdt_12_gold_offset] = 200;

	std::string npdt_inter_explicit(52, '\0');
	npdt_inter_explicit[npdt_52_gold_offset] = 100;
	npdt_inter_explicit[2] = 60;

	std::string npdt_winner(52, '\0');
	npdt_winner[npdt_52_gold_offset] = 100;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter_autocalc = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter_autocalc);
	auto subs_inter_explicit = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter_explicit);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first, npc_flag_autocalc),
		make_record("NPC_", subs_inter_autocalc, npc_flag_autocalc),
		make_record("NPC_", subs_inter_explicit),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 52);
	REQUIRE(read_npdt_gold(result.content, npdt_52_gold_offset) == 100);
}

static std::string make_npc_flag_sub(uint32_t flag_value)
{
	return make_sub("FLAG", make_uint32(flag_value));
}

static uint32_t read_npc_flag_sub(const std::string & record)
{
	const auto pos = record.find("FLAG");
	REQUIRE(pos != std::string::npos);

	uint32_t value = 0;
	std::memcpy(&value, record.data() + pos + 4 + 4, 4);
	return value;
}

TEST_CASE("sub_record_merge_t::merge, NPC FLAG merges per bit", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0x0001);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0x0002);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_npc_flag_sub(result.content) == 0x0003);
}

TEST_CASE("sub_record_merge_t::merge, NPC FLAG bit cleared by plugin wins", "[u]")
{
	auto subs_first = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0x0003);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0x0001);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_npc_flag_sub(0x0003);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_npc_flag_sub(result.content) == 0x0001);
}

TEST_CASE("sub_record_merge_t::merge, NPDT last changer wins regardless of size", "[u]")
{
	std::string npdt_master(52, '\0');
	npdt_master[npdt_52_gold_offset] = 100;

	std::string npdt_p1(12, '\0');
	npdt_p1[npdt_12_gold_offset] = 30;

	std::string npdt_p2(52, '\0');
	npdt_p2[npdt_52_gold_offset] = 200;

	std::string npdt_p3(12, '\0');
	npdt_p3[npdt_12_gold_offset] = 90;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_p1 = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_p1);
	auto subs_p2 = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_p2);
	auto subs_p3 = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_p3);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_p1),
		make_record("NPC_", subs_p2),
		make_record("NPC_", subs_p3),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 12);
	REQUIRE(read_npdt_gold(result.content, npdt_12_gold_offset) == 90);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12-byte intermediate wins over unchanged winner", "[u]")
{
	std::string npdt_master(52, '\0');
	npdt_master[npdt_52_gold_offset] = 100;

	std::string npdt_inter(12, '\0');
	npdt_inter[npdt_12_gold_offset] = 90;

	std::string npdt_winner(52, '\0');
	npdt_winner[npdt_52_gold_offset] = 100;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 12);
	REQUIRE(read_npdt_gold(result.content, npdt_12_gold_offset) == 90);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 52-byte intermediate wins over unchanged autocalc winner", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[npdt_12_gold_offset] = 30;

	std::string npdt_inter(52, '\0');
	const uint32_t inter_gold = 500;
	std::memcpy(npdt_inter.data() + npdt_52_gold_offset, &inter_gold, 4);

	std::string npdt_winner(12, '\0');
	npdt_winner[npdt_12_gold_offset] = 30;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
	REQUIRE(read_npdt_gold(result.content, npdt_52_gold_offset) == 500);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 12 winner sets FLAG autocalc bit", "[u]")
{
	std::string npdt_master(52, '\0');
	npdt_master[npdt_52_gold_offset] = 100;

	std::string npdt_inter(12, '\0');
	npdt_inter[npdt_12_gold_offset] = 40;

	std::string npdt_winner(52, '\0');
	npdt_winner[npdt_52_gold_offset] = 100;

	auto subs_master =
	    make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master) + make_npc_flag_sub(npc_flag_autocalc);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter) + make_npc_flag_sub(0);
	auto subs_winner =
	    make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner) + make_npc_flag_sub(npc_flag_autocalc);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 12);
	REQUIRE(read_npc_flag_sub(result.content) == npc_flag_autocalc);
}

TEST_CASE("sub_record_merge_t::merge, NPDT 52 winner clears FLAG autocalc bit", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[npdt_12_gold_offset] = 30;

	std::string npdt_inter(52, '\0');
	npdt_inter[npdt_52_gold_offset] = 200;

	std::string npdt_winner(12, '\0');
	npdt_winner[npdt_12_gold_offset] = 30;

	auto subs_master = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_master) + make_npc_flag_sub(0);
	auto subs_inter =
	    make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter) + make_npc_flag_sub(npc_flag_autocalc);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner) + make_npc_flag_sub(0);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 52);
	REQUIRE(read_npc_flag_sub(result.content) == 0);
}

TEST_CASE("sub_record_merge_t::merge, NPC Autocalc follows merged 12-byte NPDT", "[u]")
{
	std::string npdt_master(12, '\0');
	npdt_master[npdt_12_gold_offset] = 30;

	std::string npdt_full(52, '\0');
	npdt_full[npdt_52_gold_offset] = 200;

	std::string npdt_edited(12, '\0');
	npdt_edited[npdt_12_gold_offset] = 45;

	auto subs_master = make_sub("NAME", make_string("j'dato")) + make_sub("NPDT", npdt_master) +
	                   make_npc_flag_sub(npc_flag_autocalc);
	auto subs_full = make_sub("NAME", make_string("j'dato")) + make_sub("NPDT", npdt_full) + make_npc_flag_sub(0);
	auto subs_edited = make_sub("NAME", make_string("j'dato")) + make_sub("NPDT", npdt_edited) +
	                   make_npc_flag_sub(npc_flag_autocalc);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "j'dato";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_full),
		make_record("NPC_", subs_edited),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 12);
	REQUIRE(read_npc_flag_sub(result.content) == npc_flag_autocalc);
}

TEST_CASE("sub_record_merge_t::merge, NPC Autocalc follows merged 52-byte NPDT", "[u]")
{
	std::string npdt_master(52, '\0');
	npdt_master[npdt_52_gold_offset] = 100;

	std::string npdt_autocalc(12, '\0');
	npdt_autocalc[npdt_12_gold_offset] = 30;

	std::string npdt_restored(52, '\0');
	npdt_restored[npdt_52_gold_offset] = 150;

	std::string npdt_winner(52, '\0');
	npdt_winner[npdt_52_gold_offset] = 180;

	auto subs_master = make_sub("NAME", make_string("sjoring hard-heart")) + make_sub("NPDT", npdt_master) +
	                   make_npc_flag_sub(0);
	auto subs_autocalc = make_sub("NAME", make_string("sjoring hard-heart")) + make_sub("NPDT", npdt_autocalc) +
	                     make_npc_flag_sub(npc_flag_autocalc);
	auto subs_restored = make_sub("NAME", make_string("sjoring hard-heart")) + make_sub("NPDT", npdt_restored) +
	                     make_npc_flag_sub(0);
	auto subs_winner = make_sub("NAME", make_string("sjoring hard-heart")) + make_sub("NPDT", npdt_winner) +
	                   make_npc_flag_sub(0);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "sjoring hard-heart";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_autocalc),
		make_record("NPC_", subs_restored),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(npdt_size(result.content) == 52);
	REQUIRE(read_npc_flag_sub(result.content) == 0);
}

TEST_CASE("sub_record_merge_t::merge, NPC NPDT 12 52 12 where only the intermediate changes it keeps 52 stats and autocalc off", "[u]")
{
	std::string npdt_autocalc(12, '\0');
	npdt_autocalc[npdt_12_gold_offset] = 30;
	std::string npdt_explicit(52, '\0');
	npdt_explicit[2] = 59;
	const uint32_t explicit_gold = 400;
	std::memcpy(npdt_explicit.data() + npdt_52_gold_offset, &explicit_gold, 4);
	auto subs_master = make_sub("NAME", make_string("molvirian palenix")) + make_sub("NPDT", npdt_autocalc) +
	                   make_npc_flag_sub(npc_flag_autocalc);
	auto subs_inter = make_sub("NAME", make_string("molvirian palenix")) + make_sub("NPDT", npdt_explicit) +
	                  make_npc_flag_sub(0);
	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "molvirian palenix";
	input.version_contents = {
		make_record("NPC_", subs_master),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_master),
	};
	auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	REQUIRE(npdt_size(result.content) == 52);
	const auto pos = result.content.find("NPDT");
	REQUIRE(pos != std::string::npos);
	REQUIRE(static_cast<uint8_t>(result.content[pos + 8 + 2]) == 59);
	REQUIRE(read_npdt_gold(result.content, npdt_52_gold_offset) == 400);
	REQUIRE(read_npc_flag_sub(result.content) == 0);
}
TEST_CASE("sub_record_merge_t::merge, NPC_ item an intermediate adds goes before the spells", "[u]")
{
	std::string npco(36, '\0');
	npco[0] = 1;
	std::memcpy(npco.data() + 4, "iron dagger", 11);
	std::string npcs(32, '\0');
	std::memcpy(npcs.data(), "fireball", 8);
	const std::string npdt(52, '\0');
	const std::string aidt(12, '\0');
	auto subs_base = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt) + make_npc_flag_sub(0) +
	                 make_sub("NPCS", npcs) + make_sub("AIDT", aidt);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt) + make_npc_flag_sub(0) +
	                  make_sub("NPCO", npco) + make_sub("NPCS", npcs) + make_sub("AIDT", aidt);
	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_base),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_base),
	};
	auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	std::vector<std::string> types;
	for (const auto & sub : sub_record_merge_t::parse_sub_records(result.content))
		types.push_back(sub.type);
	CHECK(types == std::vector<std::string> { "NAME", "NPDT", "FLAG", "NPCO", "NPCS", "AIDT" });
}
TEST_CASE("sub_record_merge_t::merge, NPC_ merged inventory stays where the winner has it", "[u]")
{
	std::string npco_first(36, '\0');
	npco_first[0] = 1;
	std::memcpy(npco_first.data() + 4, "iron dagger", 11);
	std::string npco_added(36, '\0');
	npco_added[0] = 2;
	std::memcpy(npco_added.data() + 4, "bread", 5);
	std::string npcs(32, '\0');
	std::memcpy(npcs.data(), "fireball", 8);
	const std::string npdt(52, '\0');
	const std::string aidt(12, '\0');
	auto subs_base = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt) + make_npc_flag_sub(0) +
	                 make_sub("NPCO", npco_first) + make_sub("NPCS", npcs) + make_sub("AIDT", aidt);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt) + make_npc_flag_sub(0) +
	                  make_sub("NPCO", npco_first) + make_sub("NPCO", npco_added) + make_sub("NPCS", npcs) +
	                  make_sub("AIDT", aidt);
	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_base),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_base),
	};
	auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	std::vector<std::string> types;
	for (const auto & sub : sub_record_merge_t::parse_sub_records(result.content))
		types.push_back(sub.type);
	CHECK(types == std::vector<std::string> { "NAME", "NPDT", "FLAG", "NPCO", "NPCO", "NPCS", "AIDT" });
}
TEST_CASE("sub_record_merge_t::merge, ARMO script an intermediate adds goes before the armor data", "[u]")
{
	const std::string aodt(24, '\0');
	auto subs_base = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif")) +
	                 make_sub("FNAM", make_string("Cuirass")) + make_sub("AODT", aodt) +
	                 make_sub("ITEX", make_string("i.dds"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("MODL", make_string("m.nif")) +
	                  make_sub("FNAM", make_string("Cuirass")) + make_sub("SCRI", make_string("script")) +
	                  make_sub("AODT", aodt) + make_sub("ITEX", make_string("i.dds"));
	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "id";
	input.version_contents = {
		make_record("ARMO", subs_base),
		make_record("ARMO", subs_inter),
		make_record("ARMO", subs_base),
	};
	auto result = sub_record_merge_t::merge(input);
	REQUIRE(result.changed);
	std::vector<std::string> types;
	for (const auto & sub : sub_record_merge_t::parse_sub_records(result.content))
		types.push_back(sub.type);
	CHECK(types == std::vector<std::string> { "NAME", "MODL", "FNAM", "SCRI", "AODT", "ITEX" });
}
TEST_CASE("sub_record_merge_t::merge, ENAM winner edit is not combined per byte with an intermediate edit", "[u]")
{
	auto enam_first = make_enam(79, 0, 0, 10, 2, 40);
	auto enam_inter = make_enam(79, 0, 0, 30, 2, 40);
	auto enam_winner = make_enam(79, 0, 0, 10, 1, 20);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_winner);

	merge_input_t input;
	input.rec_type = "SPEL";
	input.record_id = "id";
	input.version_contents = {
		make_record("SPEL", subs_first),
		make_record("SPEL", subs_inter),
		make_record("SPEL", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == make_record("SPEL", subs_winner));
}

static std::string make_reaction_pairs(const std::vector<std::pair<std::string, int32_t>> & reactions)
{
	std::string result;
	for (const auto & reaction : reactions)
	{
		std::string anam = reaction.first;
		anam.push_back('\0');
		result += make_sub("ANAM", anam);

		std::string intv(4, '\0');
		std::memcpy(intv.data(), &reaction.second, 4);
		result += make_sub("INTV", intv);
	}

	return result;
}

TEST_CASE("sub_record_merge_t::merge, FACT reactions merge by faction regardless of order", "[u]")
{
	auto subs_first =
	    make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_x", 10 }, { "faction_y", 20 } });
	auto subs_inter =
	    make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_y", 20 }, { "faction_x", 55 } });
	auto subs_winner =
	    make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_x", 10 }, { "faction_y", 20 } });

	merge_input_t input;
	input.rec_type = "FACT";
	input.record_id = "id";
	input.version_contents = {
		make_record("FACT", subs_first),
		make_record("FACT", subs_inter),
		make_record("FACT", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);

	const auto reactions = sub_record_merge_t::parse_sub_records(result.content);
	int32_t faction_x_value = 0;
	for (size_t i = 0; i + 1 < reactions.size(); ++i)
	{
		if (reactions[i].type == "ANAM" && reactions[i].data.substr(0, 9) == "faction_x")
			std::memcpy(&faction_x_value, reactions[i + 1].data.data(), 4);
	}

	REQUIRE(faction_x_value == 55);
}

TEST_CASE("sub_record_merge_t::merge, FACT reaction deletion respected", "[u]")
{
	auto subs_first =
	    make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_x", 10 }, { "faction_y", 20 } });
	auto subs_inter = make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_x", 10 } });
	auto subs_winner =
	    make_sub("NAME", make_string("id")) + make_reaction_pairs({ { "faction_x", 10 }, { "faction_y", 20 } });

	merge_input_t input;
	input.rec_type = "FACT";
	input.record_id = "id";
	input.version_contents = {
		make_record("FACT", subs_first),
		make_record("FACT", subs_inter),
		make_record("FACT", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("faction_y") == std::string::npos);
	REQUIRE(result.content.find("faction_x") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPCO unions additions and respects master deletion", "[u]")
{
	std::string npco_a(36, '\0');
	npco_a[0] = 1;
	std::memcpy(&npco_a[4], "item_a", 6);

	std::string npco_b(36, '\0');
	npco_b[0] = 1;
	std::memcpy(&npco_b[4], "item_b", 6);

	std::string npco_c(36, '\0');
	npco_c[0] = 1;
	std::memcpy(&npco_c[4], "item_c", 6);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_a);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_a) + make_sub("NPCO", npco_b) +
	                  make_sub("NPCO", npco_c);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_a);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("item_a") != std::string::npos);
	REQUIRE(result.content.find("item_b") != std::string::npos);
	REQUIRE(result.content.find("item_c") != std::string::npos);
}

static std::string make_npco_stack(const std::string & item_id, char count)
{
std::string data(36, '\0');
data[0] = count;
std::memcpy(&data[4], item_id.data(), item_id.size());
return data;
}

static std::string make_npc_with_stacks(const std::vector<std::string> & stacks)
{
auto subs = make_sub("NAME", make_string("id"));
for (const auto & stack : stacks)
subs += make_sub("NPCO", stack);
return make_record("NPC_", subs);
}

TEST_CASE("sub_record_merge_t::merge, NPCO duplicate stacks unchanged report no change", "[u]")
{
const auto stacks = std::vector<std::string>{ make_npco_stack("item_a", 1), make_npco_stack("item_a", 5) };
merge_input_t input;
input.rec_type = "NPC_";
input.record_id = "id";
input.version_contents = { make_npc_with_stacks(stacks), make_npc_with_stacks(stacks), make_npc_with_stacks(stacks) };

const auto result = sub_record_merge_t::merge(input);

REQUIRE_FALSE(result.changed);
REQUIRE(result.content == input.version_contents.back());
}

TEST_CASE("sub_record_merge_t::merge, NPCO duplicate stacks keep their own counts when the second changes", "[u]")
{
const auto base_stacks = std::vector<std::string>{ make_npco_stack("item_a", 1), make_npco_stack("item_a", 5) };
const auto changed_stacks = std::vector<std::string>{ make_npco_stack("item_a", 1), make_npco_stack("item_a", 9) };
merge_input_t input;
input.rec_type = "NPC_";
input.record_id = "id";
input.version_contents = { make_npc_with_stacks(base_stacks), make_npc_with_stacks(changed_stacks),
                       make_npc_with_stacks(base_stacks) };

const auto result = sub_record_merge_t::merge(input);

REQUIRE(result.changed);
REQUIRE(result.content == make_npc_with_stacks(changed_stacks));
}
TEST_CASE("sub_record_merge_t::merge, NPCS unions added spells and respects deletion", "[u]")
{
	auto make_npcs = [](const std::string & spell_id)
	{
		std::string data(32, '\0');
		std::memcpy(data.data(), spell_id.data(), spell_id.size());
		return data;
	};

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_a"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_a")) +
	                  make_sub("NPCS", make_npcs("spell_b"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_a"));

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("spell_a") != std::string::npos);
	REQUIRE(result.content.find("spell_b") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPCS deletes master spell when a plugin omits it", "[u]")
{
	auto make_npcs = [](const std::string & spell_id)
	{
		std::string data(32, '\0');
		std::memcpy(data.data(), spell_id.data(), spell_id.size());
		return data;
	};

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_a"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_b"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPCS", make_npcs("spell_a"));

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("spell_a") == std::string::npos);
	REQUIRE(result.content.find("spell_b") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPCO deletes master item when a plugin omits it", "[u]")
{
	std::string npco_a(36, '\0');
	npco_a[0] = 1;
	std::memcpy(&npco_a[4], "item_a", 6);

	std::string npco_b(36, '\0');
	npco_b[0] = 1;
	std::memcpy(&npco_b[4], "item_b", 6);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_a);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_b);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPCO", npco_a);

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("item_a") == std::string::npos);
	REQUIRE(result.content.find("item_b") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPCS added by plugin when master has none", "[u]")
{
	auto make_npcs = [](const std::string & spell_id)
	{
		std::string data(32, '\0');
		std::memcpy(data.data(), spell_id.data(), spell_id.size());
		return data;
	};

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name"));
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name")) +
	                  make_sub("NPCS", make_npcs("ghost_ability"));
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name"));

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("ghost_ability") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, NPCO added by plugin when master has none", "[u]")
{
	std::string npco_added(36, '\0');
	npco_added[0] = 1;
	std::memcpy(&npco_added[4], "added_item", 10);

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name"));
	auto subs_inter =
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name")) + make_sub("NPCO", npco_added);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("name"));

	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "id";
	input.version_contents = {
		make_record("NPC_", subs_first),
		make_record("NPC_", subs_inter),
		make_record("NPC_", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("added_item") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, CELL three-way merges DATA field from intermediate", "[u]")
{
	auto subs_first =
	    make_sub("NAME", make_string("cell")) + make_sub("DATA", make_bytes({ 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }));
	auto subs_inter =
	    make_sub("NAME", make_string("cell")) + make_sub("DATA", make_bytes({ 1, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0 }));
	auto subs_winner =
	    make_sub("NAME", make_string("cell")) + make_sub("DATA", make_bytes({ 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }));

	auto first = make_record("CELL", subs_first);
	auto inter = make_record("CELL", subs_inter);
	auto winner = make_record("CELL", subs_winner);

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "cell";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);

	auto result_subs = sub_record_merge_t::parse_sub_records(result.content);
	auto data_idx = sub_record_merge_t::find_by_type_and_occurrence(result_subs, "DATA", 0);
	REQUIRE(data_idx >= 0);
	REQUIRE(result_subs[data_idx].data.size() == 12);
	REQUIRE(static_cast<unsigned char>(result_subs[data_idx].data[4]) == 5);
}

static std::string bthuand_cell(const std::string & optional_subs)
{
	return make_record(
	    "CELL",
	    make_sub("NAME", make_string("Bthuand")) + make_sub("DATA", make_bytes({ 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 })) +
	        optional_subs);
}

static std::string bthuand_ambi()
{
	return make_sub("AMBI", make_bytes({ 1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0, 0, 0, 0x80, 0x3f }));
}

TEST_CASE("sub_record_merge_t::merge, CELL absent water height and AMBI are carried from earlier plugins", "[u]")
{
	const auto morrowind = bthuand_cell(make_sub("INTV", make_bytes({ 5, 0, 0, 0 })) + bthuand_ambi());
	const auto tribunal = bthuand_cell(
	    make_sub("WHGT", make_bytes({ 0, 0, 0xa0, 0x40 })) + bthuand_ambi() + make_sub("NAM0", make_uint32(0)));
	const auto purists = bthuand_cell(make_sub("NAM0", make_uint32(0)));

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Bthuand";
	input.version_contents = { morrowind, tribunal, purists };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
	REQUIRE(result.content == purists);
}

TEST_CASE("sub_record_merge_t::merge, CELL winner water height of the other kind is not duplicated", "[u]")
{
	const auto morrowind = bthuand_cell(make_sub("INTV", make_bytes({ 5, 0, 0, 0 })) + bthuand_ambi());
	const auto tribunal = bthuand_cell(make_sub("WHGT", make_bytes({ 0, 0, 0xa0, 0x40 })) + bthuand_ambi());
	const auto winner = bthuand_cell(make_sub("INTV", make_bytes({ 5, 0, 0, 0 })));

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Bthuand";
	input.version_contents = { morrowind, tribunal, winner };

	const auto result = sub_record_merge_t::merge(input);
	const auto merged_subs = sub_record_merge_t::parse_sub_records(result.content.substr(16));

	REQUIRE(sub_record_merge_t::find_by_type_and_occurrence(merged_subs, "WHGT", 0) < 0);
}

TEST_CASE("sub_record_merge_t::patch, single sub-record by index", "[u]")
{
	auto merge_content = make_record(
	    "WEAP",
	    make_sub("NAME", make_string("weapon_id")) + make_sub("FNAM", make_string("Old Name")) +
	        make_sub("ENAM", make_string("old_enchant")));

	auto source_content = make_record(
	    "WEAP",
	    make_sub("NAME", make_string("weapon_id")) + make_sub("FNAM", make_string("New Name")) +
	        make_sub("ENAM", make_string("new_enchant")));

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	const size_t binary_idx = 2;
	const auto & source_sub = source_subs[binary_idx];

	const auto merge_idx = sub_record_merge_t::find_by_type_and_occurrence(merge_subs, source_sub.type, 0);
	REQUIRE(merge_idx >= 0);

	merge_subs[merge_idx].data = source_sub.data;
	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);

	REQUIRE(patched.find("new_enchant") != std::string::npos);
	REQUIRE(patched.find("Old Name") != std::string::npos);
	REQUIRE(patched.find("old_enchant") == std::string::npos);
}

TEST_CASE("sub_record_merge_t::patch, appends if not in merge", "[u]")
{
	auto merge_content =
	    make_record("BSGN", make_sub("NAME", make_string("sign_id")) + make_sub("FNAM", make_string("Sign Name")));

	auto source_content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("sign_id")) + make_sub("FNAM", make_string("Sign Name")) +
	        make_sub("NPCS", make_string("new_ability")));

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	const size_t binary_idx = 2;
	const auto & source_sub = source_subs[binary_idx];

	const auto merge_idx = sub_record_merge_t::find_by_type_and_occurrence(merge_subs, source_sub.type, 0);
	REQUIRE(merge_idx < 0);

	merge_subs.push_back(source_sub);
	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);

	REQUIRE(patched.find("new_ability") != std::string::npos);
	REQUIRE(patched.find("Sign Name") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::patch, second occurrence by index", "[u]")
{
	auto merge_content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("id")) + make_sub("NPCS", make_string("ability_a")) +
	        make_sub("NPCS", make_string("ability_b")));

	auto source_content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("id")) + make_sub("NPCS", make_string("ability_a")) +
	        make_sub("NPCS", make_string("ability_c")));

	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);
	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);

	const size_t binary_idx = 2;
	const auto & source_sub = source_subs[binary_idx];

	int source_occurrence = 0;
	for (size_t s = 0; s < binary_idx; ++s)
	{
		if (source_subs[s].type == "NPCS")
			++source_occurrence;
	}
	REQUIRE(source_occurrence == 1);

	const auto merge_idx = sub_record_merge_t::find_by_type_and_occurrence(merge_subs, "NPCS", source_occurrence);
	REQUIRE(merge_idx == 2);

	merge_subs[merge_idx].data = source_sub.data;
	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);

	REQUIRE(patched.find("ability_a") != std::string::npos);
	REQUIRE(patched.find("ability_c") != std::string::npos);
	REQUIRE(patched.find("ability_b") == std::string::npos);
}

TEST_CASE("sub_record_merge_t::patch, binary index generic no reorder", "[u]")
{
	auto content = make_record(
	    "WEAP",
	    make_sub("NAME", make_string("id")) + make_sub("FNAM", make_string("Sword")) +
	        make_sub("ENAM", make_string("enchant")));

	const auto subs = sub_record_merge_t::parse_sub_records(content);

	std::unordered_map<std::string, std::vector<size_t>> type_indices;
	for (size_t i = 0; i < subs.size(); ++i)
		type_indices[subs[i].type].push_back(i);

	REQUIRE(type_indices["NAME"][0] == 0);
	REQUIRE(type_indices["FNAM"][0] == 1);
	REQUIRE(type_indices["ENAM"][0] == 2);
}

TEST_CASE("sub_record_merge_t::patch, binary index multiple same type", "[u]")
{
	auto content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("id")) + make_sub("NPCS", make_string("ability_a")) +
	        make_sub("NPCS", make_string("ability_b")) + make_sub("NPCS", make_string("ability_c")));

	const auto subs = sub_record_merge_t::parse_sub_records(content);

	std::unordered_map<std::string, std::vector<size_t>> type_indices;
	for (size_t i = 0; i < subs.size(); ++i)
		type_indices[subs[i].type].push_back(i);

	REQUIRE(type_indices["NPCS"].size() == 3);
	REQUIRE(type_indices["NPCS"][0] == 1);
	REQUIRE(type_indices["NPCS"][1] == 2);
	REQUIRE(type_indices["NPCS"][2] == 3);

	REQUIRE(subs[type_indices["NPCS"][0]].data.find("ability_a") != std::string::npos);
	REQUIRE(subs[type_indices["NPCS"][1]].data.find("ability_b") != std::string::npos);
	REQUIRE(subs[type_indices["NPCS"][2]].data.find("ability_c") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::patch, by binary index not occurrence", "[u]")
{
	auto source_content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("id")) + make_sub("NPCS", make_string("spell_x")) +
	        make_sub("NPCS", make_string("spell_y")) + make_sub("NPCS", make_string("spell_z")));

	auto merge_content = make_record(
	    "BSGN",
	    make_sub("NAME", make_string("id")) + make_sub("NPCS", make_string("spell_x")) +
	        make_sub("NPCS", make_string("spell_old")) + make_sub("NPCS", make_string("spell_z")));

	const auto source_subs = sub_record_merge_t::parse_sub_records(source_content);
	auto merge_subs = sub_record_merge_t::parse_sub_records(merge_content);

	const size_t binary_idx = 2;
	const auto & source_sub = source_subs[binary_idx];

	REQUIRE(source_sub.data.find("spell_y") != std::string::npos);

	int source_occurrence = 0;
	for (size_t s = 0; s < binary_idx; ++s)
	{
		if (source_subs[s].type == source_sub.type)
			++source_occurrence;
	}

	const auto merge_idx =
	    sub_record_merge_t::find_by_type_and_occurrence(merge_subs, source_sub.type, source_occurrence);
	REQUIRE(merge_idx == 2);

	merge_subs[merge_idx].data = source_sub.data;
	const auto patched = sub_record_merge_t::reconstruct_record(merge_content, merge_subs);

	REQUIRE(patched.find("spell_x") != std::string::npos);
	REQUIRE(patched.find("spell_y") != std::string::npos);
	REQUIRE(patched.find("spell_z") != std::string::npos);
	REQUIRE(patched.find("spell_old") == std::string::npos);
}

TEST_CASE("sub_record_merge_t::patch, reordered list binary index", "[u]")
{
	auto content = make_record(
	    "LEVC",
	    make_sub("CNAM", make_string("skeleton")) + make_sub("INTV", make_uint16(3)) +
	        make_sub("CNAM", make_string("ancestor_ghost")) + make_sub("INTV", make_uint16(1)) +
	        make_sub("CNAM", make_string("rat")) + make_sub("INTV", make_uint16(1)));

	const auto subs = sub_record_merge_t::parse_sub_records(content);

	std::unordered_map<std::string, std::vector<size_t>> type_indices;
	for (size_t i = 0; i < subs.size(); ++i)
		type_indices[subs[i].type].push_back(i);

	REQUIRE(type_indices["CNAM"][0] == 0);
	REQUIRE(type_indices["CNAM"][1] == 2);
	REQUIRE(type_indices["CNAM"][2] == 4);

	REQUIRE(subs[type_indices["CNAM"][0]].data.find("skeleton") != std::string::npos);
	REQUIRE(subs[type_indices["CNAM"][1]].data.find("ancestor_ghost") != std::string::npos);
	REQUIRE(subs[type_indices["CNAM"][2]].data.find("rat") != std::string::npos);

	size_t aligned_view_occurrence = 1;
	size_t binary_idx_from_view = type_indices["CNAM"][aligned_view_occurrence];
	REQUIRE(binary_idx_from_view == 2);
	REQUIRE(subs[binary_idx_from_view].data.find("ancestor_ghost") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::merge, AIDT element-wise fight byte", "[u]")
{
	std::string aidt_first(12, '\0');
	aidt_first[1] = 90;

	std::string aidt_inter(12, '\0');
	aidt_inter[1] = 85;

	std::string aidt_winner(12, '\0');
	aidt_winner[1] = 90;
	aidt_winner[5] = 1;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("AIDT", aidt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("AIDT", aidt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("AIDT", aidt_winner);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = {
		make_record("CREA", subs_first),
		make_record("CREA", subs_inter),
		make_record("CREA", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto result_subs = sub_record_merge_t::parse_sub_records(result.content);
	auto aidt_idx = sub_record_merge_t::find_by_type_and_occurrence(result_subs, "AIDT", 0);
	REQUIRE(aidt_idx >= 0);
	REQUIRE(static_cast<uint8_t>(result_subs[aidt_idx].data[1]) == 85);
	REQUIRE(static_cast<uint8_t>(result_subs[aidt_idx].data[5]) == 1);
}

TEST_CASE("sub_record_merge_t::merge, ENAM mag min/max from same source", "[u]")
{
	auto enam_first = make_enam(79, 0, 0, 10, 40, 60);
	auto enam_inter = make_enam(79, 0, 0, 10, 40, 40);
	auto enam_winner = make_enam(79, 0, 0, 10, 60, 60);

	merge_input_t input;
	input.rec_type = "SPEL";
	input.record_id = "id";
	input.version_contents = {
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_first)),
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_inter)),
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_winner)),
	};

	auto result = sub_record_merge_t::merge(input);

	auto result_subs = sub_record_merge_t::parse_sub_records(result.content);
	auto enam_idx = sub_record_merge_t::find_by_type_and_occurrence(result_subs, "ENAM", 0);
	REQUIRE(enam_idx >= 0);

	int32_t min_mag = 0;
	int32_t max_mag = 0;
	std::memcpy(&min_mag, result_subs[enam_idx].data.data() + 16, 4);
	std::memcpy(&max_mag, result_subs[enam_idx].data.data() + 20, 4);

	REQUIRE(min_mag == max_mag);
	REQUIRE((min_mag == 60 || min_mag == 40));
}

TEST_CASE("sub_record_merge_t::merge, ENAM winner duration edit replaces an intermediate magnitude edit", "[u]")
{
	auto enam_first = make_enam(79, 0, 0, 10, 40, 60);
	auto enam_inter = make_enam(79, 0, 0, 10, 55, 60);
	auto enam_winner = make_enam(79, 0, 0, 99, 40, 60);

	merge_input_t input;
	input.rec_type = "SPEL";
	input.record_id = "id";
	input.version_contents = {
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_first)),
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_inter)),
		make_record("SPEL", make_sub("NAME", make_string("id")) + make_sub("ENAM", enam_winner)),
	};

	auto result = sub_record_merge_t::merge(input);

	auto result_subs = sub_record_merge_t::parse_sub_records(result.content);
	auto enam_idx = sub_record_merge_t::find_by_type_and_occurrence(result_subs, "ENAM", 0);
	REQUIRE(enam_idx >= 0);

	int32_t duration = 0;
	int32_t min_mag = 0;
	int32_t max_mag = 0;
	std::memcpy(&duration, result_subs[enam_idx].data.data() + 12, 4);
	std::memcpy(&min_mag, result_subs[enam_idx].data.data() + 16, 4);
	std::memcpy(&max_mag, result_subs[enam_idx].data.data() + 20, 4);

	REQUIRE_FALSE(result.changed);
	REQUIRE(duration == 99);
	REQUIRE(min_mag == 40);
	REQUIRE(max_mag == 60);
}

TEST_CASE("sub_record_merge_t::merge, CREA attack min/max paired", "[u]")
{
	std::string npdt_first(96, '\0');
	npdt_first[68] = 2;
	npdt_first[70] = 6;

	std::string npdt_inter(96, '\0');
	npdt_inter[68] = 5;
	npdt_inter[70] = 10;

	std::string npdt_winner(96, '\0');
	npdt_winner[68] = 2;
	npdt_winner[70] = 6;
	npdt_winner[4] = 10;

	auto subs_first = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_first);
	auto subs_inter = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_inter);
	auto subs_winner = make_sub("NAME", make_string("id")) + make_sub("NPDT", npdt_winner);

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "id";
	input.version_contents = {
		make_record("CREA", subs_first),
		make_record("CREA", subs_inter),
		make_record("CREA", subs_winner),
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	auto result_subs = sub_record_merge_t::parse_sub_records(result.content);
	auto npdt_idx = sub_record_merge_t::find_by_type_and_occurrence(result_subs, "NPDT", 0);
	REQUIRE(npdt_idx >= 0);

	uint8_t atk1_min = static_cast<uint8_t>(result_subs[npdt_idx].data[68]);
	uint8_t atk1_max = static_cast<uint8_t>(result_subs[npdt_idx].data[70]);

	REQUIRE(atk1_min == 5);
	REQUIRE(atk1_max == 10);
}

TEST_CASE("leveled_list_merge_t::merge, LEVC creature list", "[u]")
{
	auto make_levc_entry = [](const std::string & creature, uint16_t level)
	{
		std::string cnam_data = creature;
		cnam_data.push_back('\0');
		std::string intv_data(2, '\0');
		std::memcpy(intv_data.data(), &level, 2);
		return make_sub("CNAM", cnam_data) + make_sub("INTV", intv_data);
	};

	auto make_header = [](const std::string & name, uint32_t count)
	{
		(void)count;
		std::string name_data = name + '\0';
		uint32_t flags = 1;
		uint8_t chance = 0;
		return make_sub("NAME", name_data) + make_sub("DATA", make_uint32(flags)) +
		       make_sub("NNAM", std::string(1, static_cast<char>(chance)));
	};

	auto first_subs = make_header("list", 2) + make_levc_entry("rat", 1) + make_levc_entry("skeleton", 3);
	auto mod_subs = make_header("list", 3) + make_levc_entry("rat", 1) + make_levc_entry("skeleton", 3) +
	                make_levc_entry("wolf", 5);

	leveled_list_input_t input;
	input.rec_type = "LEVC";
	input.record_id = "list";
	input.version_contents = {
		make_record("LEVC", first_subs),
		make_record("LEVC", mod_subs),
	};

	auto result = leveled_list_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(result.content.find("rat") != std::string::npos);
	REQUIRE(result.content.find("skeleton") != std::string::npos);
	REQUIRE(result.content.find("wolf") != std::string::npos);
}

TEST_CASE("sub_record_merge_t::filter_sub_records_by_rules, empty rules returns content unchanged", "[u]")
{
	const auto content = make_record(
	    "LTEX",
	    make_sub("NAME", make_string("AI_Grass_Dirt")) + make_sub("INTV", make_uint32(36)) +
	        make_sub("DATA", make_string("Tx_AI_grass_dirt_01.tga")));

	const auto filtered = sub_record_merge_t::filter_sub_records_by_rules("LTEX", content, {});

	REQUIRE(filtered == content);
}

TEST_CASE("sub_record_merge_t::filter_sub_records_by_rules, drops specific ignored sub-record", "[u]")
{
	const auto content = make_record(
	    "LTEX",
	    make_sub("NAME", make_string("AI_Grass_Dirt")) + make_sub("INTV", make_uint32(36)) +
	        make_sub("DATA", make_string("Tx_AI_grass_dirt_01.tga")));

	const auto filtered = sub_record_merge_t::filter_sub_records_by_rules("LTEX", content, { "LTEX:INTV" });

	const auto subs = sub_record_merge_t::parse_sub_records(filtered);
	REQUIRE(subs.size() == 2);
	REQUIRE(subs[0].type == "NAME");
	REQUIRE(subs[1].type == "DATA");
}

TEST_CASE("sub_record_merge_t::filter_sub_records_by_rules, rule for other record type is ignored", "[u]")
{
	const auto content =
	    make_record("LTEX", make_sub("NAME", make_string("AI_Grass_Dirt")) + make_sub("INTV", make_uint32(36)));

	const auto filtered = sub_record_merge_t::filter_sub_records_by_rules("LTEX", content, { "CELL:INTV" });

	REQUIRE(filtered == content);
}

TEST_CASE("sub_record_merge_t::filter_sub_records_by_rules, excluded winner filters to merge equivalent", "[u]")
{
	const auto winner = make_record(
	    "LTEX",
	    make_sub("NAME", make_string("AI_Grass_Dirt")) + make_sub("INTV", make_uint32(36)) +
	        make_sub("DATA", make_string("Tx_AI_grass_dirt_01.tga")));

	const auto merge_after_filter = sub_record_merge_t::reconstruct_record(
	    winner, { { "NAME", make_string("AI_Grass_Dirt") }, { "DATA", make_string("Tx_AI_grass_dirt_01.tga") } });

	const auto filtered_winner = sub_record_merge_t::filter_sub_records_by_rules("LTEX", winner, { "LTEX:INTV" });

	REQUIRE(filtered_winner == merge_after_filter);
}

TEST_CASE("sub_record_merge_t::filter_sub_records_by_rules, reference-group sub-records are preserved", "[u]")
{
	const auto content = make_record(
	    "CELL",
	    make_sub("NAME", make_string("Balmora")) + make_sub("FRMR", make_uint32(1)) + make_sub("INTV", make_uint32(5)));

	const auto filtered = sub_record_merge_t::filter_sub_records_by_rules("CELL", content, { "CELL:INTV" });

	REQUIRE(filtered == content);
}

static std::string make_aodt(uint32_t value, uint32_t health, uint32_t enchant_points, uint32_t armor_rating)
{
	std::string data(24, '\0');
	const uint32_t type = 0;
	const float weight = 4.0f;
	std::memcpy(data.data() + 0, &type, 4);
	std::memcpy(data.data() + 4, &weight, 4);
	std::memcpy(data.data() + 8, &value, 4);
	std::memcpy(data.data() + 12, &health, 4);
	std::memcpy(data.data() + 16, &enchant_points, 4);
	std::memcpy(data.data() + 20, &armor_rating, 4);
	return data;
}

static std::string make_armo(uint32_t value, uint32_t health, uint32_t enchant_points, uint32_t armor_rating)
{
	return make_record(
	    "ARMO",
	    make_sub("NAME", make_string("adamantium_helm")) + make_sub("FNAM", make_string("Adamantium Helmet")) +
	        make_sub("AODT", make_aodt(value, health, enchant_points, armor_rating)));
}

static uint32_t read_aodt_field(const std::string & record_content, size_t field_offset)
{
	const auto subs = sub_record_merge_t::parse_sub_records(record_content);
	for (const auto & entry : subs)
	{
		if (entry.type != "AODT")
			continue;

		uint32_t value = 0;
		std::memcpy(&value, entry.data.data() + field_offset, 4);
		return value;
	}

	return 0;
}

TEST_CASE("sub_record_merge_t::merge, highest-priority intermediate field change wins when winner reverted", "[u]")
{
	std::vector<std::string> versions = {
		make_armo(5000, 900, 500, 70), make_armo(5000, 900, 500, 40), make_armo(9500, 575, 400, 50),
		make_armo(9500, 575, 400, 50), make_armo(5000, 900, 500, 70), make_armo(5000, 900, 500, 70),
	};

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "adamantium_helm";
	input.version_contents = versions;

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_aodt_field(result.content, 8) == 9500);
	REQUIRE(read_aodt_field(result.content, 12) == 575);
	REQUIRE(read_aodt_field(result.content, 16) == 400);
	REQUIRE(read_aodt_field(result.content, 20) == 50);
}

static std::string make_indx(uint8_t armor_index)
{
	return make_sub("INDX", std::string(1, static_cast<char>(armor_index)));
}

static bool has_contiguous_part(
    const std::string & content,
    uint32_t armor_index,
    const std::string & member_type,
    const std::string & member_value)
{
	const auto subs = sub_record_merge_t::parse_sub_records(content);
	for (size_t i = 0; i < subs.size(); ++i)
	{
		if (subs[i].type != "INDX" || subs[i].data.size() != 1)
			continue;

		const auto index_value = static_cast<uint8_t>(subs[i].data[0]);
		if (index_value != armor_index)
			continue;

		for (size_t j = i + 1; j < subs.size(); ++j)
		{
			if (subs[j].type != "BNAM" && subs[j].type != "CNAM")
				break;

			if (subs[j].type == member_type && subs[j].data == make_string(member_value))
				return true;
		}
	}

	return false;
}

TEST_CASE("sub_record_merge_t::merge, ARMO intermediate-only CNAM lands in its body part", "[u]")
{
	const auto header = make_sub("NAME", make_string("dreugh_cuirass")) + make_sub("AODT", std::string(24, '\0'));

	auto first = make_record("ARMO", header + make_indx(1) + make_sub("BNAM", make_string("a_dreugh_cuirass")));
	auto inter = make_record(
	    "ARMO",
	    header + make_indx(1) + make_sub("BNAM", make_string("uni_cuirass_dreugh")) +
	        make_sub("CNAM", make_string("uni_cuirass_dreugh_f")));
	auto winner = make_record("ARMO", header + make_indx(1) + make_sub("BNAM", make_string("a_dreugh_cuirass")));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "dreugh_cuirass";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_contiguous_part(result.content, 1, "BNAM", "uni_cuirass_dreugh"));
	REQUIRE(has_contiguous_part(result.content, 1, "CNAM", "uni_cuirass_dreugh_f"));
}

TEST_CASE("sub_record_merge_t::merge, ARMO per-part CNAM has no cross-group collision", "[u]")
{
	const auto header = make_sub("NAME", make_string("full_suit")) + make_sub("AODT", std::string(24, '\0'));

	const auto part_a_first = make_indx(1) + make_sub("BNAM", make_string("a_helm"));
	const auto part_b_first =
	    make_indx(2) + make_sub("BNAM", make_string("a_boots")) + make_sub("CNAM", make_string("a_boots_f"));

	auto first = make_record("ARMO", header + part_a_first + part_b_first);

	const auto part_a_inter =
	    make_indx(1) + make_sub("BNAM", make_string("a_helm")) + make_sub("CNAM", make_string("a_helm_f"));
	auto inter = make_record("ARMO", header + part_a_inter + part_b_first);

	auto winner = make_record("ARMO", header + part_a_first + part_b_first);

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "full_suit";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_contiguous_part(result.content, 1, "CNAM", "a_helm_f"));
	REQUIRE(has_contiguous_part(result.content, 2, "CNAM", "a_boots_f"));
	REQUIRE_FALSE(has_contiguous_part(result.content, 2, "CNAM", "a_helm_f"));
}

TEST_CASE("sub_record_merge_t::merge, CLOT CNAM stays in its part with INDX-only parts present", "[u]")
{
	constexpr uint32_t cuirass = 1;
	constexpr uint32_t left_wrist = 6;
	constexpr uint32_t right_ankle = 9;

	const auto header = make_sub("NAME", make_string("common_robe_02_h")) + make_sub("CTDT", std::string(12, '\0'));

	auto first = make_record(
	    "CLOT",
	    header + make_indx(cuirass) + make_sub("BNAM", make_string("c_m_robe_common_02h")) + make_indx(right_ankle) +
	        make_sub("BNAM", make_string("c_m_robe_common_02h")));

	auto inter = make_record(
	    "CLOT",
	    header + make_indx(cuirass) + make_sub("BNAM", make_string("c_m_robe_common_02h")) +
	        make_sub("CNAM", make_string("c_f_robe_common_02h")) + make_indx(right_ankle) +
	        make_sub("BNAM", make_string("c_m_robe_common_02h")) + make_indx(left_wrist));

	auto winner = make_record(
	    "CLOT",
	    header + make_indx(cuirass) + make_sub("BNAM", make_string("c_m_robe_common_02h")) + make_indx(right_ankle) +
	        make_sub("BNAM", make_string("c_m_robe_common_02h")));

	merge_input_t input;
	input.rec_type = "CLOT";
	input.record_id = "common_robe_02_h";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_contiguous_part(result.content, cuirass, "CNAM", "c_f_robe_common_02h"));
	REQUIRE_FALSE(has_contiguous_part(result.content, right_ankle, "CNAM", "c_f_robe_common_02h"));
}

static bool is_openmw_valid_armor(const std::string & content)
{
	const auto subs = sub_record_merge_t::parse_sub_records(content);
	for (size_t i = 0; i < subs.size(); ++i)
	{
		if (subs[i].type == "INDX")
		{
			if (subs[i].data.size() != 1)
				return false;

			if (i + 1 < subs.size() && subs[i + 1].type == "BNAM")
				++i;

			if (i + 1 < subs.size() && subs[i + 1].type == "CNAM")
				++i;

			continue;
		}

		if (subs[i].type == "BNAM" || subs[i].type == "CNAM")
			return false;
	}

	return true;
}

static std::vector<std::string> sub_record_types(const std::string & content)
{
	std::vector<std::string> types;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
		types.push_back(entry.type);

	return types;
}

TEST_CASE("sub_record_merge_t::merge, ARMO BNAM added to an INDX-only part stays valid with trailing ENAM", "[u]")
{
	const auto header = make_sub("NAME", make_string("cuirass")) + make_sub("AODT", std::string(24, '\0'));
	const auto first = make_record("ARMO", header + make_indx(1) + make_indx(2));
	const auto inter =
	    make_record("ARMO", header + make_indx(1) + make_sub("BNAM", make_string("a_cuirass")) + make_indx(2));
	const auto winner =
	    make_record("ARMO", header + make_indx(1) + make_indx(2) + make_sub("ENAM", make_string("spell")));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "cuirass";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(is_openmw_valid_armor(result.content));
	REQUIRE(has_contiguous_part(result.content, 1, "BNAM", "a_cuirass"));
	REQUIRE_FALSE(has_contiguous_part(result.content, 2, "BNAM", "a_cuirass"));
}

TEST_CASE("sub_record_merge_t::merge, ARMO CNAM added to part 1 of a two-part armor stays valid", "[u]")
{
	const auto header = make_sub("NAME", make_string("pauldron")) + make_sub("AODT", std::string(24, '\0'));
	const auto part_one = make_indx(1) + make_sub("BNAM", make_string("a_left"));
	const auto part_two = make_indx(2) + make_sub("BNAM", make_string("a_right"));
	const auto first = make_record("ARMO", header + part_one + part_two);
	const auto inter =
	    make_record("ARMO", header + part_one + make_sub("CNAM", make_string("a_left_f")) + part_two);
	const auto winner = make_record("ARMO", header + part_one + part_two + make_sub("ENAM", make_string("spell")));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "pauldron";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(is_openmw_valid_armor(result.content));
	REQUIRE(has_contiguous_part(result.content, 1, "CNAM", "a_left_f"));
	REQUIRE_FALSE(has_contiguous_part(result.content, 2, "CNAM", "a_left_f"));
}

TEST_CASE("sub_record_merge_t::merge, ARMO part with CNAM gets an intermediate BNAM before the CNAM", "[u]")
{
	const auto header = make_sub("NAME", make_string("greaves")) + make_sub("AODT", std::string(24, '\0'));
	const auto first = make_record("ARMO", header + make_indx(1) + make_sub("CNAM", make_string("a_greaves_f")));
	const auto inter = make_record(
	    "ARMO",
	    header + make_indx(1) + make_sub("BNAM", make_string("a_greaves")) +
	        make_sub("CNAM", make_string("a_greaves_f")));
	const auto winner = make_record("ARMO", header + make_indx(1) + make_sub("CNAM", make_string("a_greaves_f")));

	merge_input_t input;
	input.rec_type = "ARMO";
	input.record_id = "greaves";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(is_openmw_valid_armor(result.content));
	const std::vector<std::string> expected_types = { "NAME", "AODT", "INDX", "BNAM", "CNAM" };
	REQUIRE(sub_record_types(result.content) == expected_types);
}

TEST_CASE("sub_record_merge_t::merge, CLOT BNAM added to an INDX-only part stays valid with trailing ENAM", "[u]")
{
	const auto header = make_sub("NAME", make_string("robe")) + make_sub("CTDT", std::string(12, '\0'));
	const auto first = make_record("CLOT", header + make_indx(1) + make_indx(2));
	const auto inter =
	    make_record("CLOT", header + make_indx(1) + make_sub("BNAM", make_string("c_robe")) + make_indx(2));
	const auto winner =
	    make_record("CLOT", header + make_indx(1) + make_indx(2) + make_sub("ENAM", make_string("spell")));

	merge_input_t input;
	input.rec_type = "CLOT";
	input.record_id = "robe";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(is_openmw_valid_armor(result.content));
	REQUIRE(has_contiguous_part(result.content, 1, "BNAM", "c_robe"));
}

static std::string make_crea_npdt(uint32_t level, uint32_t attack1_min, uint32_t attack1_max)
{
	std::string data(96, '\0');
	const uint32_t creature_type = 2;
	std::memcpy(data.data() + 0, &creature_type, 4);
	std::memcpy(data.data() + 4, &level, 4);
	std::memcpy(data.data() + 68, &attack1_min, 4);
	std::memcpy(data.data() + 72, &attack1_max, 4);
	return data;
}

static uint32_t read_npdt_u32(const std::string & record_content, size_t field_offset)
{
	const auto subs = sub_record_merge_t::parse_sub_records(record_content);
	for (const auto & entry : subs)
	{
		if (entry.type != "NPDT" || entry.data.size() < field_offset + 4)
			continue;

		uint32_t value = 0;
		std::memcpy(&value, entry.data.data() + field_offset, 4);
		return value;
	}

	return 0;
}

TEST_CASE("sub_record_merge_t::merge, CREA attack pair merges as 4-byte fields", "[u]")
{
	auto first =
	    make_record("CREA", make_sub("NAME", make_string("beast")) + make_sub("NPDT", make_crea_npdt(10, 1, 10)));
	auto inter =
	    make_record("CREA", make_sub("NAME", make_string("beast")) + make_sub("NPDT", make_crea_npdt(45, 15, 45)));
	auto winner =
	    make_record("CREA", make_sub("NAME", make_string("beast")) + make_sub("NPDT", make_crea_npdt(10, 1, 10)));

	merge_input_t input;
	input.rec_type = "CREA";
	input.record_id = "beast";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_npdt_u32(result.content, 4) == 45);
	REQUIRE(read_npdt_u32(result.content, 68) == 15);
	REQUIRE(read_npdt_u32(result.content, 72) == 45);
}

TEST_CASE("sub_record_merge_t::group_members_in_range, captures exactly the selected members", "[u]")
{
	const auto content = make_record(
	    "ARMO",
	    make_sub("NAME", make_string("armor_id")) + make_sub("INDX", make_uint32(0)) +
	        make_sub("BNAM", make_string("male")) + make_sub("CNAM", make_string("female")) +
	        make_sub("ITEX", make_string("icon.tga")));

	const auto members = sub_record_merge_t::group_members_in_range(content, 1, 4);

	REQUIRE(members.size() == 3);
	REQUIRE(members[0] == std::make_pair(std::string("INDX"), 1));
	REQUIRE(members[1] == std::make_pair(std::string("BNAM"), 2));
	REQUIRE(members[2] == std::make_pair(std::string("CNAM"), 3));
}

TEST_CASE("sub_record_merge_t::group_members_in_range, later appended member does not join the frozen set", "[u]")
{
	const auto content_at_lock = make_record(
	    "ARMO",
	    make_sub("NAME", make_string("armor_id")) + make_sub("INDX", make_uint32(0)) +
	        make_sub("BNAM", make_string("male")));

	const auto frozen = sub_record_merge_t::group_members_in_range(content_at_lock, 1, 3);

	REQUIRE(frozen.size() == 2);
	REQUIRE(frozen[0] == std::make_pair(std::string("INDX"), 1));
	REQUIRE(frozen[1] == std::make_pair(std::string("BNAM"), 2));

	const auto content_after_merge = make_record(
	    "ARMO",
	    make_sub("NAME", make_string("armor_id")) + make_sub("INDX", make_uint32(0)) +
	        make_sub("BNAM", make_string("male")) + make_sub("CNAM", make_string("female")));

	const auto reapplied = sub_record_merge_t::group_members_in_range(content_after_merge, 1, 3);

	REQUIRE(reapplied == frozen);
}

TEST_CASE("sub_record_merge_t::group_members_in_range, out of range end yields empty", "[u]")
{
	const auto content =
	    make_record("ARMO", make_sub("NAME", make_string("armor_id")) + make_sub("INDX", make_uint32(0)));

	REQUIRE(sub_record_merge_t::group_members_in_range(content, 0, 5).empty());
}

static sub_record_merge_t::keyed_item_t keyed(const std::string & key, const std::string & data)
{
	return { key, data };
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, addition from later plugin is unioned in", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0") },
		{ keyed("a", "0"), keyed("b", "1") },
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.size() == 2);
	REQUIRE(merged[0] == keyed("a", "0"));
	REQUIRE(merged[1] == keyed("b", "1"));
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, deletion of master item is respected", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0"), keyed("b", "1") },
		{ keyed("a", "0") },
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.size() == 1);
	REQUIRE(merged[0] == keyed("a", "0"));
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, delete wins over unchanged higher plugin", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0"), keyed("b", "1") },
		{ keyed("a", "0") },
		{ keyed("a", "0"), keyed("b", "1") },
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.size() == 1);
	REQUIRE(merged[0] == keyed("a", "0"));
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, modify beats delete when modify is higher priority", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0") },
		{},
		{ keyed("a", "9") },
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.size() == 1);
	REQUIRE(merged[0] == keyed("a", "9"));
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, delete beats modify when delete is higher priority", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0") },
		{ keyed("a", "9") },
		{},
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.empty());
}

TEST_CASE("sub_record_merge_t::keyed_list_merge, highest priority modification wins", "[u]")
{
	std::vector<std::vector<sub_record_merge_t::keyed_item_t>> versions = {
		{ keyed("a", "0") },
		{ keyed("a", "5") },
		{ keyed("a", "8") },
	};

	const auto merged = sub_record_merge_t::keyed_list_merge(versions);

	REQUIRE(merged.size() == 1);
	REQUIRE(merged[0] == keyed("a", "8"));
}

static std::string make_cell_data()
{
	return std::string(12, '\0');
}

static std::string cell_header(const std::string & cell_name)
{
	return make_sub("NAME", make_string(cell_name)) + make_sub("DATA", make_cell_data());
}

static std::string frmr_group(uint32_t frmr_index, const std::string & object_id, const std::string & owner)
{
	std::string group = make_sub("FRMR", make_uint32(frmr_index)) + make_sub("NAME", make_string(object_id));
	if (!owner.empty())
		group += make_sub("ANAM", make_string(owner));

	return group;
}

static std::string frmr_group_no_anam(uint32_t frmr_index, const std::string & object_id)
{
	return make_sub("FRMR", make_uint32(frmr_index)) + make_sub("NAME", make_string(object_id));
}

static std::string find_anam_after_frmr(const std::string & record, uint32_t frmr_index)
{
	const auto subs = sub_record_merge_t::parse_sub_records(record.substr(16));
	bool in_target = false;

	for (const auto & entry : subs)
	{
		if (entry.type == "FRMR")
		{
			uint32_t index = 0;
			std::memcpy(&index, entry.data.data(), 4);
			in_target = index == frmr_index;

			continue;
		}

		if (in_target && entry.type == "ANAM")
			return entry.data;
	}

	return std::string();
}

static std::string find_name_after_frmr(const std::string & record, uint32_t frmr_index)
{
	const auto subs = sub_record_merge_t::parse_sub_records(record.substr(16));
	bool in_target = false;

	for (const auto & entry : subs)
	{
		if (entry.type == "FRMR")
		{
			uint32_t index = 0;
			std::memcpy(&index, entry.data.data(), 4);
			in_target = index == frmr_index;

			continue;
		}

		if (in_target && entry.type == "NAME")
			return entry.data;
	}

	return std::string();
}

static bool has_frmr_group(const std::string & record, uint32_t frmr_index)
{
	const auto subs = sub_record_merge_t::parse_sub_records(record.substr(16));

	for (const auto & entry : subs)
	{
		if (entry.type != "FRMR")
			continue;

		uint32_t index = 0;
		std::memcpy(&index, entry.data.data(), 4);
		if (index == frmr_index)
			return true;
	}

	return false;
}

static std::vector<std::vector<uint64_t>> identities_from_raw_frmr(const std::vector<std::string> & records)
{
	std::vector<std::vector<uint64_t>> result(records.size());

	for (size_t version_idx = 0; version_idx < records.size(); ++version_idx)
	{
		const auto subs = sub_record_merge_t::parse_sub_records(records[version_idx].substr(16));

		for (const auto & entry : subs)
		{
			if (entry.type != "FRMR")
				continue;

			uint32_t raw = 0;
			std::memcpy(&raw, entry.data.data(), 4);
			result[version_idx].push_back(static_cast<uint64_t>(raw));
		}
	}

	return result;
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR ANAM value change from intermediate applied to winner group", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_frmr_group(result.content, 0x01000001));
	REQUIRE(find_anam_after_frmr(result.content, 0x01000001) == make_string("caius"));
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR group without ANAM conflict not emitted", "[u]")
{
	auto ref_conflict = frmr_group(0x01000001, "misc_item", "fargoth");
	auto ref_conflict_changed = frmr_group(0x01000001, "misc_item", "caius");
	auto ref_stable = frmr_group(0x01000002, "other_item", "hlaalu");

	auto subs_first = cell_header("Balmora") + ref_conflict + ref_stable;
	auto subs_inter = cell_header("Balmora") + ref_conflict_changed + ref_stable;
	auto subs_winner = cell_header("Balmora") + ref_conflict + ref_stable;

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_frmr_group(result.content, 0x01000001));
	REQUIRE_FALSE(has_frmr_group(result.content, 0x01000002));
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR ANAM removed by intermediate removes owner from winner group", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group_no_anam(0x01000001, "misc_item");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_frmr_group(result.content, 0x01000001));
	REQUIRE(find_anam_after_frmr(result.content, 0x01000001).empty());
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR ANAM added by intermediate adds owner to winner group", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group_no_anam(0x01000001, "misc_item");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group_no_anam(0x01000001, "misc_item");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_frmr_group(result.content, 0x01000001));
	REQUIRE(find_anam_after_frmr(result.content, 0x01000001) == make_string("caius"));
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR intermediate ANAM combined with winner other change", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group_no_anam(0x01000001, "misc_item");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group_no_anam(0x01000001, "misc_item_edited");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(has_frmr_group(result.content, 0x01000001));
	REQUIRE(find_name_after_frmr(result.content, 0x01000001) == make_string("misc_item_edited"));
	REQUIRE(find_anam_after_frmr(result.content, 0x01000001) == make_string("caius"));
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR winner changed ANAM wins over intermediate", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "dagoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR last ANAM changer wins", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter_low = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "caius");
	auto subs_inter_high = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "dagoth");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter_low),
		make_record("CELL", subs_inter_high),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(find_anam_after_frmr(result.content, 0x01000001) == make_string("dagoth"));
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR no ANAM conflict is no-op", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = identities_from_raw_frmr(input.version_contents);

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR different item RefNum not matched", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x02000001, "misc_item", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x01000001, "misc_item", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = { { 0x11 }, { 0x22 }, { 0x11 } };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

static std::string make_indx_sub(uint32_t count)
{
	return make_sub("INDX", make_uint32(count));
}

static std::string make_levi_with_indx(const std::string & list_id, uint32_t stored_count, const std::string & entries)
{
	const auto subs = make_sub("NAME", make_string(list_id)) + make_sub("DATA", make_uint32(1)) +
	                  make_sub("NNAM", std::string(1, '\0')) + make_indx_sub(stored_count) + entries;
	return make_record("LEVI", subs);
}

static std::string levi_inam_intv(const std::string & item_id, uint16_t level)
{
	return make_sub("INAM", make_string(item_id)) + make_sub("INTV", make_uint16(level));
}

static std::string levc_cnam_intv(const std::string & creature_id, uint16_t level)
{
	return make_sub("CNAM", make_string(creature_id)) + make_sub("INTV", make_uint16(level));
}

static uint32_t read_indx_count(const std::string & content)
{
	const auto subs = sub_record_merge_t::parse_sub_records(content);
	for (const auto & entry : subs)
	{
		if (entry.type != "INDX" || entry.data.size() < 4)
			continue;

		uint32_t value = 0;
		std::memcpy(&value, entry.data.data(), 4);
		return value;
	}

	return 0;
}

static size_t count_sub_records_of_type(const std::string & content, const std::string & sub_type)
{
	size_t count = 0;
	for (const auto & entry : sub_record_merge_t::parse_sub_records(content))
	{
		if (entry.type == sub_type)
			++count;
	}

	return count;
}

TEST_CASE("sub_record_merge_t::recompute_leveled_indx, stale count after added item is corrected", "[u]")
{
	auto content = make_levi_with_indx("list_id", 1, levi_inam_intv("iron_sword", 1));
	auto subs = sub_record_merge_t::parse_sub_records(content);
	const auto added = levi_inam_intv("steel_sword", 1);
	for (const auto & entry : sub_record_merge_t::parse_sub_records(make_record("LEVI", added)))
		subs.push_back(entry);
	content = sub_record_merge_t::reconstruct_record(content, subs);

	REQUIRE(read_indx_count(content) == 1);
	REQUIRE(count_sub_records_of_type(content, "INAM") == 2);

	const auto fixed = sub_record_merge_t::recompute_leveled_indx("LEVI", content);

	REQUIRE(read_indx_count(fixed) == 2);
	REQUIRE(read_indx_count(fixed) == count_sub_records_of_type(fixed, "INAM"));
}

TEST_CASE("sub_record_merge_t::recompute_leveled_indx, stale count after removed item is corrected", "[u]")
{
	auto content =
	    make_levi_with_indx("list_id", 2, levi_inam_intv("iron_sword", 1) + levi_inam_intv("steel_sword", 1));

	auto subs = sub_record_merge_t::parse_sub_records(content);
	subs.erase(subs.end() - 2, subs.end());
	content = sub_record_merge_t::reconstruct_record(content, subs);

	REQUIRE(read_indx_count(content) == 2);
	REQUIRE(count_sub_records_of_type(content, "INAM") == 1);

	const auto fixed = sub_record_merge_t::recompute_leveled_indx("LEVI", content);

	REQUIRE(read_indx_count(fixed) == 1);
	REQUIRE(read_indx_count(fixed) == count_sub_records_of_type(fixed, "INAM"));
}

TEST_CASE("sub_record_merge_t::recompute_leveled_indx, LEVC counts CNAM entries", "[u]")
{
	const auto subs = make_sub("NAME", make_string("crea_list")) + make_sub("DATA", make_uint32(1)) +
	                  make_sub("NNAM", std::string(1, '\0')) + make_indx_sub(1) + levc_cnam_intv("rat", 1) +
	                  levc_cnam_intv("mudcrab", 3) + levc_cnam_intv("scamp", 5);
	const auto content = make_record("LEVC", subs);

	REQUIRE(read_indx_count(content) == 1);

	const auto fixed = sub_record_merge_t::recompute_leveled_indx("LEVC", content);

	REQUIRE(read_indx_count(fixed) == 3);
	REQUIRE(read_indx_count(fixed) == count_sub_records_of_type(fixed, "CNAM"));
}

TEST_CASE("sub_record_merge_t::recompute_leveled_indx, duplicate items counted individually", "[u]")
{
	const auto content = make_levi_with_indx(
	    "l_b_amulets",
	    99,
	    levi_inam_intv("l_n_amulet", 1) + levi_inam_intv("l_n_amulet", 1) + levi_inam_intv("l_m_amulet", 1));

	const auto fixed = sub_record_merge_t::recompute_leveled_indx("LEVI", content);

	REQUIRE(read_indx_count(fixed) == 3);
}

TEST_CASE("sub_record_merge_t::recompute_leveled_indx, container content returned unchanged", "[u]")
{
	const auto npco = std::string(32, 'a') + make_string("misc_item");
	const auto content = make_record(
	    "CONT",
	    make_sub("NAME", make_string("barrel")) + make_sub("FNAM", make_string("Barrel")) + make_sub("NPCO", npco) +
	        make_sub("NPCO", npco));

	const auto fixed = sub_record_merge_t::recompute_leveled_indx("CONT", content);

	REQUIRE(fixed == content);
	REQUIRE(count_sub_records_of_type(fixed, "INDX") == 0);
}

TEST_CASE("sub_record_merge_t::reconstruct_record, container NPCO edits keep list count consistent", "[u]")
{
	const auto npco_a = std::string(32, 'a') + make_string("item_a");
	const auto npco_b = std::string(32, 'b') + make_string("item_b");
	const auto content = make_record(
	    "CONT",
	    make_sub("NAME", make_string("barrel")) + make_sub("FNAM", make_string("Barrel")) + make_sub("NPCO", npco_a) +
	        make_sub("NPCO", npco_b));

	REQUIRE(count_sub_records_of_type(content, "NPCO") == 2);

	auto subs = sub_record_merge_t::parse_sub_records(content);
	subs.pop_back();
	const auto edited = sub_record_merge_t::reconstruct_record(content, subs);

	REQUIRE(count_sub_records_of_type(edited, "NPCO") == 1);
}

TEST_CASE("sub_record_merge_t::merge, CELL FRMR same low index different resolved identity not merged", "[u]")
{
	auto subs_first = cell_header("Balmora") + frmr_group(0x00000005, "green_1000_01", "fargoth");
	auto subs_inter = cell_header("Balmora") + frmr_group(0x00000005, "ingred_fire_petal_01", "caius");
	auto subs_winner = cell_header("Balmora") + frmr_group(0x00000005, "light_com_candle_07", "fargoth");

	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Balmora";
	input.version_contents = {
		make_record("CELL", subs_first),
		make_record("CELL", subs_inter),
		make_record("CELL", subs_winner),
	};
	input.ref_identities = {
		{ (static_cast<uint64_t>(0) << 32) | 5u },
		{ (static_cast<uint64_t>(1) << 32) | 5u },
		{ (static_cast<uint64_t>(2) << 32) | 5u },
	};

	auto result = sub_record_merge_t::merge(input);

	REQUIRE_FALSE(result.changed);
}

static std::string read_sub_string(const std::string & record, const std::string & sub_type)
{
	const auto pos = record.find(sub_type);
	REQUIRE(pos != std::string::npos);

	uint32_t size_val = 0;
	std::memcpy(&size_val, record.data() + pos + 4, 4);
	const auto data = record.substr(pos + 8, size_val);
	const auto terminator = data.find('\0');
	if (terminator == std::string::npos)
		return data;

	return data.substr(0, terminator);
}

static std::string make_info_version(
    const std::string & inam,
    const std::string & pnam,
    const std::string & nnam,
    const std::string & response)
{
	return make_record(
	    "INFO",
	    make_sub("INAM", make_string(inam)) + make_sub("PNAM", make_string(pnam)) +
	        make_sub("NNAM", make_string(nnam)) + make_sub("NAME", make_string(response)));
}

TEST_CASE("sub_record_merge_t::merge, INFO PNAM/NNAM take winner value not intermediate", "[u]")
{
	auto first = make_info_version("info_id", "A", "C", "Hello");
	auto inter = make_info_version("info_id", "X", "Y", "Hello");
	auto winner = make_info_version("info_id", "A", "C", "Hello");

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(read_sub_string(result.content, "PNAM") == "A");
	REQUIRE(read_sub_string(result.content, "NNAM") == "C");
}

TEST_CASE("sub_record_merge_t::merge, INFO winner PNAM/NNAM change is kept over intermediate", "[u]")
{
	auto first = make_info_version("info_id", "A", "C", "Hello");
	auto inter = make_info_version("info_id", "X", "Y", "Hello");
	auto winner = make_info_version("info_id", "P", "Q", "Hello");

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(read_sub_string(result.content, "PNAM") == "P");
	REQUIRE(read_sub_string(result.content, "NNAM") == "Q");
}

TEST_CASE("sub_record_merge_t::merge, INFO PNAM/NNAM remain present after merge", "[u]")
{
	auto first = make_info_version("info_id", "A", "C", "Hello");
	auto inter = make_info_version("info_id", "A", "C", "Changed");
	auto winner = make_info_version("info_id", "A", "C", "Hello");

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(count_sub_records_of_type(result.content, "PNAM") == 1);
	REQUIRE(count_sub_records_of_type(result.content, "NNAM") == 1);
	REQUIRE(read_sub_string(result.content, "PNAM") == "A");
	REQUIRE(read_sub_string(result.content, "NNAM") == "C");
}

TEST_CASE("sub_record_merge_t::merge, INFO non-link sub-record still merges normally", "[u]")
{
	auto first = make_info_version("info_id", "A", "C", "Hello");
	auto inter = make_info_version("info_id", "A", "C", "InterResponse");
	auto winner = make_info_version("info_id", "A", "C", "Hello");

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	REQUIRE(read_sub_string(result.content, "NAME") == "InterResponse");
}

TEST_CASE("sub_record_merge_t::merge, INFO PNAM/NNAM winner value survives 4-version merge", "[u]")
{
	auto first = make_info_version("info_id", "A", "C", "Hello");
	auto inter1 = make_info_version("info_id", "X", "Y", "Hello");
	auto inter2 = make_info_version("info_id", "M", "N", "Hello");
	auto winner = make_info_version("info_id", "A", "C", "Hello");

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter1, inter2, winner };

	auto result = sub_record_merge_t::merge(input);

	REQUIRE(read_sub_string(result.content, "PNAM") == "A");
	REQUIRE(read_sub_string(result.content, "NNAM") == "C");
}

static std::string make_ltex_version(uint32_t index, const std::string & texture)
{
	return make_record(
	    "LTEX",
	    make_sub("NAME", make_string("T_Cyr_TerrDirtCH_01")) + make_sub("INTV", make_uint32(index)) +
	        make_sub("DATA", make_string(texture)));
}

TEST_CASE("sub_record_merge_t::merge, CELL object count is dropped from the merged cell", "[u]")
{
	const auto base = bthuand_cell(bthuand_ambi() + make_sub("NAM0", make_uint32(3)));
	const auto changed = bthuand_cell(
	    make_sub("AMBI", make_bytes({ 9, 9, 9, 0, 4, 5, 6, 0, 7, 8, 9, 0, 0, 0, 0x80, 0x3f })) +
	    make_sub("NAM0", make_uint32(7)));
	const auto winner = bthuand_cell(bthuand_ambi() + make_sub("NAM0", make_uint32(11)));
	merge_input_t input;
	input.rec_type = "CELL";
	input.record_id = "Bthuand";
	input.version_contents = { base, changed, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	const auto merged_subs = sub_record_merge_t::parse_sub_records(result.content.substr(16));
	CHECK(sub_record_merge_t::find_by_type_and_occurrence(merged_subs, "NAM0", 0) < 0);
	CHECK(sub_record_merge_t::find_by_type_and_occurrence(merged_subs, "AMBI", 0) >= 0);
}

TEST_CASE("record_behavior::find_sub_record_rule, CELL NAM0 is skipped on emit and LTEX INTV is skipped on merge", "[u]")
{
	const auto * nam0_rule = find_sub_record_rule(find_record_behavior("CELL"), "NAM0", 0);
	const auto * intv_rule = find_sub_record_rule(find_record_behavior("LTEX"), "INTV", 0);

	REQUIRE(nam0_rule != nullptr);
	REQUIRE(intv_rule != nullptr);
	CHECK(nam0_rule->flags == sub_rule_flag_t::skip_emit);
	CHECK(intv_rule->flags == sub_rule_flag_t::skip_merge);
}

TEST_CASE("sub_record_merge_t::merge, LTEX texture index change alone produces no merge", "[u]")
{
	merge_input_t input;
	input.rec_type = "LTEX";
	input.record_id = "T_Cyr_TerrDirtCH_01";
	input.version_contents = { make_ltex_version(142, "pc_tx_ch_dirt_01.dds"),
		                       make_ltex_version(232, "pc_tx_ch_dirt_01.dds"),
		                       make_ltex_version(142, "pc_tx_ch_dirt_01.dds") };

	const auto result = sub_record_merge_t::merge(input);

	CHECK_FALSE(result.changed);
}

TEST_CASE("sub_record_merge_t::merge, LTEX keeps winner texture index when the texture file merges", "[u]")
{
	merge_input_t input;
	input.rec_type = "LTEX";
	input.record_id = "T_Cyr_TerrDirtCH_01";
	input.version_contents = { make_ltex_version(142, "base.dds"),
		                       make_ltex_version(232, "changed.dds"),
		                       make_ltex_version(142, "base.dds") };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	CHECK(read_sub_string(result.content, "DATA") == "changed.dds");
	CHECK(result.content == make_ltex_version(142, "changed.dds"));
}

static std::string make_info_with_conditions(
    const std::string & response,
    const std::vector<std::pair<std::string, uint32_t>> & conditions)
{
	std::string subs = make_sub("INAM", make_string("info_id")) + make_sub("PNAM", make_string("A")) +
	                   make_sub("NNAM", make_string("C")) + make_sub("NAME", make_string(response));
	for (const auto & [scvr, value] : conditions)
		subs += make_sub("SCVR", scvr) + make_sub("INTV", make_uint32(value));

	return make_record("INFO", subs);
}

TEST_CASE("sub_record_merge_t::merge, INFO conditions changed by an intermediate come as one unit", "[u]")
{
	const auto first = make_info_with_conditions("Hello", { { "04JX4BM_Rumors", 50 }, { "1Cs0XNoLore", 0 } });
	const auto inter =
	    make_info_with_conditions("Hello", { { "04JX4Other", 10 }, { "14JX4BM_Rumors", 50 }, { "2Cs0XNoLore", 0 } });
	const auto winner = make_info_with_conditions("Hello", { { "04JX4BM_Rumors", 50 }, { "1Cs0XNoLore", 0 } });

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	CHECK(result.content == inter);
}

TEST_CASE("sub_record_merge_t::merge, INFO winner conditions kept when other fields merge", "[u]")
{
	const auto first = make_info_with_conditions("Hello", { { "04JX4BM_Rumors", 50 } });
	const auto inter = make_info_with_conditions("Changed", { { "04JX4BM_Rumors", 10 }, { "14JX4Other", 1 } });
	const auto winner = make_info_with_conditions("Hello", { { "04JX4BM_Rumors", 30 } });

	merge_input_t input;
	input.rec_type = "INFO";
	input.record_id = "info_id";
	input.version_contents = { first, inter, winner };

	const auto result = sub_record_merge_t::merge(input);

	REQUIRE(result.changed);
	CHECK(result.content == make_info_with_conditions("Changed", { { "04JX4BM_Rumors", 30 } }));
}
static std::string make_misc_with_icon(const std::string & icon_text)
{
	const auto base = make_sub("NAME", make_string("misc_id")) + make_sub("MODL", make_string("model.nif"));
	if (icon_text.empty())
		return make_record("MISC", base);

	return make_record("MISC", base + make_sub("ITEX", make_string(icon_text)));
}

static merge_result_t merge_misc_versions(const std::vector<std::string> & versions)
{
	merge_input_t input;
	input.rec_type = "MISC";
	input.record_id = "misc_id";
	input.version_contents = versions;
	return sub_record_merge_t::merge(input);
}

TEST_CASE("sub_record_merge_t::merge, intermediate removes generic sub-record winner unchanged", "[u]")
{
	const auto result = merge_misc_versions(
	    { make_misc_with_icon("icon_a.dds"), make_misc_with_icon(""), make_misc_with_icon("icon_a.dds") });
	REQUIRE(result.changed);
	CHECK(result.content == make_misc_with_icon(""));
}

TEST_CASE("sub_record_merge_t::merge, first intermediate removes generic sub-record others unchanged", "[u]")
{
	const auto icon = make_misc_with_icon("icon_a.dds");
	const auto result = merge_misc_versions({ icon, make_misc_with_icon(""), icon, icon });
	REQUIRE(result.changed);
	CHECK(result.content == make_misc_with_icon(""));
}

TEST_CASE("sub_record_merge_t::merge, second intermediate removes generic sub-record winner unchanged", "[u]")
{
	const auto icon = make_misc_with_icon("icon_a.dds");
	const auto result = merge_misc_versions({ icon, icon, make_misc_with_icon(""), icon });
	REQUIRE(result.changed);
	CHECK(result.content == make_misc_with_icon(""));
}

TEST_CASE("sub_record_merge_t::merge, intermediate removes generic sub-record winner changes value", "[u]")
{
	const auto result = merge_misc_versions(
	    { make_misc_with_icon("icon_a.dds"), make_misc_with_icon(""), make_misc_with_icon("icon_b.dds") });
	CHECK_FALSE(result.changed);
	CHECK(result.content == make_misc_with_icon("icon_b.dds"));
}

TEST_CASE("sub_record_merge_t::merge, removal then later intermediate changes value keeps the change", "[u]")
{
	const auto result = merge_misc_versions(
	    { make_misc_with_icon("icon_a.dds"),
	      make_misc_with_icon(""),
	      make_misc_with_icon("icon_b.dds"),
	      make_misc_with_icon("icon_a.dds") });
	REQUIRE(result.changed);
	CHECK(result.content == make_misc_with_icon("icon_b.dds"));
}
static std::string make_npc_with_declared_empty_npdt()
{
	const std::string declared_empty_npdt = std::string("NPDT") + std::string(4, '\0');
	return make_record("NPC_", make_sub("NAME", make_string("npc_id")) + declared_empty_npdt);
}
TEST_CASE("sub_record_merge_t::parse_sub_records, declared size zero is read as an empty value", "[u]")
{
	const auto subs = sub_record_merge_t::parse_sub_records(make_npc_with_declared_empty_npdt());
	REQUIRE(subs.size() == 2);
	CHECK(subs[1].type == "NPDT");
	CHECK(subs[1].data.empty());
}
TEST_CASE("sub_record_merge_t::merge, NPC NPDT declared size zero in intermediate is an empty value that the field merge ignores", "[u]")
{
	const auto name_sub = make_sub("NAME", make_string("npc_id"));
const auto stats = make_record("NPC_", name_sub + make_sub("NPDT", std::string(52, '\x07')));
	const auto shrunk = make_npc_with_declared_empty_npdt();
	merge_input_t input;
	input.rec_type = "NPC_";
	input.record_id = "npc_id";
	input.version_contents = { stats, shrunk, stats };
	const auto result = sub_record_merge_t::merge(input);
	CHECK_FALSE(result.changed);
}
TEST_CASE("sub_record_merge_t::merge, INFO response added by an intermediate goes before the condition block", "[u]")
{
const auto head = make_sub("INAM", make_string("info_id"));
const auto conditions = make_sub("SCVR", make_string("1JFunction")) + make_sub("INTV", make_uint32(1));
const auto base = make_record("INFO", head + conditions + make_sub("BNAM", make_string("base_script")));
const auto intermediate = make_record(
    "INFO", head + make_sub("NAME", make_string("hello")) + conditions + make_sub("BNAM", make_string("base_script")));
const auto winner = make_record("INFO", head + conditions + make_sub("BNAM", make_string("winner_script")));
merge_input_t input;
input.rec_type = "INFO";
input.record_id = "info_id";
input.version_contents = { base, intermediate, winner };
const auto result = sub_record_merge_t::merge(input);
REQUIRE(result.changed);
std::vector<std::string> types;
for (const auto & entry : sub_record_merge_t::parse_sub_records(result.content))
types.push_back(entry.type);
CHECK(types == std::vector<std::string> { "INAM", "NAME", "SCVR", "INTV", "BNAM" });
}TEST_CASE("sub_record_merge_t::merge, a winner change after an intermediate deletion keeps the record undeleted", "[u]")
{
const auto name_sub = make_sub("NAME", make_string("activator_id"));
const auto base = make_record("ACTI", name_sub + make_sub("MODL", make_string("base.nif")));
const auto deleted = make_record("ACTI", name_sub + make_sub("DELE", make_uint32(0)));
const auto winner = make_record("ACTI", name_sub + make_sub("MODL", make_string("winner.nif")));
merge_input_t input;
input.rec_type = "ACTI";
input.record_id = "activator_id";
input.version_contents = { base, deleted, winner };
const auto result = sub_record_merge_t::merge(input);
CHECK_FALSE(result.changed);
CHECK(result.content == winner);
}
TEST_CASE("sub_record_merge_t::merge, an intermediate deletion under an unchanged winner gives the deleted record", "[u]")
{
const auto name_sub = make_sub("NAME", make_string("activator_id"));
const auto base = make_record("ACTI", name_sub + make_sub("MODL", make_string("base.nif")));
const auto deleted = make_record("ACTI", name_sub + make_sub("DELE", make_uint32(0)));
merge_input_t input;
input.rec_type = "ACTI";
input.record_id = "activator_id";
input.version_contents = { base, deleted, base };
const auto result = sub_record_merge_t::merge(input);
CHECK(result.changed);
CHECK(result.content == deleted);
}TEST_CASE("record_deletion::is_deleted, DELE of a CELL reference does not delete the cell", "[u]")
{
const auto header = make_sub("NAME", make_string("cell_id")) + make_sub("DATA", make_uint32(0));
const auto deleted_reference = make_sub("FRMR", make_uint32(1)) + make_sub("NAME", make_string("door")) +
                               make_sub("DELE", make_uint32(0));
CHECK_FALSE(record_deletion::is_deleted(make_record("CELL", header + deleted_reference)));
CHECK(record_deletion::is_deleted(make_record("CELL", header + make_sub("DELE", make_uint32(0)))));
}TEST_CASE("sub_record_merge_t::merge, a field change made before an intermediate deletion is kept when the winner changes the record again", "[u]")
{
const auto name_sub = make_sub("NAME", make_string("activator_id"));
const auto base = make_record("ACTI", name_sub + make_sub("MODL", make_string("base.nif")) + make_sub("FNAM", make_string("Base")));
const auto renamed = make_record("ACTI", name_sub + make_sub("MODL", make_string("base.nif")) + make_sub("FNAM", make_string("Renamed")));
const auto deleted = make_record("ACTI", name_sub + make_sub("DELE", make_uint32(0)));
const auto winner = make_record("ACTI", name_sub + make_sub("MODL", make_string("winner.nif")) + make_sub("FNAM", make_string("Base")));
merge_input_t input;
input.rec_type = "ACTI";
input.record_id = "activator_id";
input.version_contents = { base, renamed, deleted, winner };
const auto result = sub_record_merge_t::merge(input);
REQUIRE(result.changed);
CHECK(result.content == make_record("ACTI", name_sub + make_sub("MODL", make_string("winner.nif")) + make_sub("FNAM", make_string("Renamed"))));
}