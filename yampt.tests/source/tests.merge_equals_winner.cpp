#include "test_temp.hpp"
#include <catch2/catch_all.hpp>
#include <scanner/auto_merge.hpp>
#include <scanner/plugin_scan.hpp>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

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

std::string with_null(const std::string & text)
{
	return text + std::string(1, '\0');
}

std::string with_two_nulls(const std::string & text)
{
	return text + std::string(2, '\0');
}

template <typename number_t>
std::string make_number(number_t value)
{
	std::string result(sizeof(number_t), '\0');
	std::memcpy(result.data(), &value, sizeof(number_t));
	return result;
}

std::string make_plugin_header(const std::vector<std::string> & masters)
{
	constexpr size_t header_size = 300;
	auto body = make_sub("HEDR", std::string(header_size, '\0'));
	for (const auto & master : masters)
		body += make_sub("MAST", with_null(master)) + make_sub("DATA", std::string(8, '\0'));

	return make_record("TES3", body);
}

size_t merged_record_count(const std::vector<std::string> & version_bodies)
{
	const auto temp_dir = test_temp::dir();
	std::vector<std::string> filenames;
	plugin_scan_t scan;

	for (size_t version = 0; version < version_bodies.size(); ++version)
	{
		const auto filename = "yampt_equals_winner_" + std::to_string(version) + ".esm";
		const auto content = make_plugin_header(filenames) + version_bodies[version];
		std::ofstream file(temp_dir / filename, std::ios::binary);
		file.write(content.data(), static_cast<std::streamsize>(content.size()));
		file.close();
		scan.load_plugin((temp_dir / filename).string());
		filenames.push_back(filename);
	}

	scan.set_active_plugin("Merged Patch.esp");
	scan.rebuild_conflicts();

	auto_merge_t merge(scan);
	merge.execute();
	const auto count = scan.active_record_count();

	for (const auto & filename : filenames)
		std::filesystem::remove(temp_dir / filename);

	return count;
}

struct reaction_t
{
	std::string faction_bytes;
	int32_t value = 0;
};

std::string make_faction(const std::vector<reaction_t> & reactions)
{
	auto body = make_sub("NAME", with_null("redoran")) + make_sub("FNAM", with_null("Redoran")) +
	            make_sub("RNAM", with_null("Rank"));

	for (const auto & reaction : reactions)
		body += make_sub("ANAM", reaction.faction_bytes) + make_sub("INTV", make_number<int32_t>(reaction.value));

	return make_record("FACT", body);
}

struct info_version_t
{
	int32_t disposition = 0;
	std::string class_name;
	std::vector<std::string> conditions;
	std::string result_script;
};

std::string make_info(const info_version_t & version)
{
	std::string data = make_number<int32_t>(0) + make_number<int32_t>(version.disposition);
	data += std::string(4, '\0');
	auto body = make_sub("INAM", with_null("100")) + make_sub("PNAM", with_null("")) +
	            make_sub("NNAM", with_null("")) + make_sub("DATA", data);

	if (!version.class_name.empty())
		body += make_sub("CNAM", with_null(version.class_name));

	body += make_sub("NAME", "That is the frozen island");

	for (const auto & condition : version.conditions)
		body += make_sub("SCVR", condition) + make_sub("INTV", make_number<int32_t>(0));

	body += make_sub("BNAM", version.result_script);
	return make_record("INFO", body);
}

std::string make_dialogue_topic()
{
	return make_record("DIAL", make_sub("NAME", with_null("BM_Rumors")) + make_sub("DATA", std::string(1, '\0')));
}

std::string make_leveled_list(const std::string & rec_type, const std::vector<std::string> & item_id_bytes)
{
	const bool is_item_list = rec_type == "LEVI";
	const std::string id_sub_type = is_item_list ? "INAM" : "CNAM";
	auto body = make_sub("NAME", with_null("list")) + make_sub("DATA", make_number<uint32_t>(0)) +
	            make_sub("NNAM", std::string(1, '\0')) +
	            make_sub("INDX", make_number<uint32_t>(static_cast<uint32_t>(item_id_bytes.size())));

	for (const auto & id_bytes : item_id_bytes)
		body += make_sub(id_sub_type, id_bytes) + make_sub("INTV", make_number<uint16_t>(1));

	return make_record(rec_type, body);
}

std::string make_effect(uint32_t effect_index)
{
	std::string effect(24, '\0');
	std::memcpy(effect.data(), &effect_index, sizeof(effect_index));
	return effect;
}

std::string make_spell(const std::string & name_bytes, const std::vector<uint32_t> & effects)
{
	auto body = make_sub("NAME", with_null("spell")) + make_sub("FNAM", name_bytes) +
	            make_sub("SPDT", std::string(12, '\0'));

	for (const auto effect_index : effects)
		body += make_sub("ENAM", make_effect(effect_index));

	return make_record("SPEL", body);
}

struct armor_part_t
{
	uint8_t slot = 0;
	std::string male_bytes;
};

std::string make_armor(const std::string & rec_type, const std::vector<armor_part_t> & parts)
{
	const bool is_armor = rec_type == "ARMO";
	auto body = make_sub("NAME", with_null("item")) + make_sub("MODL", with_null("item.nif")) +
	            make_sub(is_armor ? "AODT" : "CTDT", std::string(is_armor ? 24 : 12, '\0'));

	for (const auto & part : parts)
		body += make_sub("INDX", std::string(1, static_cast<char>(part.slot))) + make_sub("BNAM", part.male_bytes);

	return make_record(rec_type, body);
}

std::string make_item_entry(const std::string & item_id, int32_t count)
{
	std::string data = make_number<int32_t>(count);
	data += item_id;
	data.resize(sizeof(int32_t) + 32, '\0');
	return make_sub("NPCO", data);
}

std::string make_container(const std::vector<std::string> & item_ids)
{
	auto body = make_sub("NAME", with_null("chest")) + make_sub("CNDT", make_number<float>(1.0f));

	for (const auto & item_id : item_ids)
		body += make_item_entry(item_id, 1);

	return make_record("CONT", body);
}

std::string make_actor_spell(const std::string & spell_id)
{
	std::string data = spell_id;
	data.resize(32, '\0');
	return make_sub("NPCS", data);
}

std::string make_actor(const std::vector<std::string> & spell_ids)
{
	auto body = make_sub("NAME", with_null("actor")) + make_sub("FNAM", with_null("Actor"));

	for (const auto & spell_id : spell_ids)
		body += make_actor_spell(spell_id);

	return make_record("NPC_", body);
}

} // namespace

TEST_CASE("auto_merge_t::execute, FACT reactions equal to the winner except trailing nulls are not written", "[i]")
{
	const auto base = make_faction({});
	const auto added_by_plugin = make_faction({ { with_null("T_Mw_HouseDres"), 1 } });
	const auto winner = make_faction({ { "T_Mw_HouseDres", 1 } });

	CHECK(merged_record_count({ base, added_by_plugin, winner }) == 0);
}

TEST_CASE("auto_merge_t::execute, FACT reactions equal to the winner are not written", "[i]")
{
	const auto base = make_faction({});
	const auto added_by_plugin = make_faction({ { with_null("T_Mw_HouseDres"), 1 } });

	CHECK(merged_record_count({ base, added_by_plugin, added_by_plugin }) == 0);
}

TEST_CASE("auto_merge_t::execute, INFO equal to the winner except a trailing null is not written", "[i]")
{
	const std::string result_script = "Journal BM_Rumors 50";
	const auto base = make_info({ 40, "", { "04JX4BM_Rumors" }, result_script });
	const auto purists = make_info({ 40, "", { "04JX4BM_Rumors", "1CsX0NoLore" }, with_null(result_script) });
	const auto expansion_delay =
	    make_info({ 0, "Scout", { "04JX4BM_Rumors", "1CsX0NoLore", "21063" }, result_script });
	const auto topic = make_dialogue_topic();

	CHECK(merged_record_count({ topic + base, topic + purists, topic + purists, topic + expansion_delay }) == 0);
}

TEST_CASE("auto_merge_t::execute, LEVI and LEVC equal to the winner except trailing nulls are not written", "[i]")
{
	for (const std::string rec_type : { "LEVI", "LEVC" })
	{
		INFO(rec_type);
		const auto base = make_leveled_list(rec_type, { with_null("item_a") });
		const auto added_by_plugin = make_leveled_list(rec_type, { with_null("item_a"), with_two_nulls("item_b") });
		const auto winner = make_leveled_list(rec_type, { "item_a", "item_b" });

		CHECK(merged_record_count({ base, added_by_plugin, winner }) == 0);
	}
}

TEST_CASE("auto_merge_t::execute, LEVI and LEVC equal to the winner are not written", "[i]")
{
	for (const std::string rec_type : { "LEVI", "LEVC" })
	{
		INFO(rec_type);
		const auto base = make_leveled_list(rec_type, { with_null("item_a") });
		const auto changed = make_leveled_list(rec_type, { with_null("item_a"), with_null("item_b") });

		CHECK(merged_record_count({ base, changed, changed }) == 0);
	}
}

TEST_CASE("auto_merge_t::execute, ENAM effects equal to the winner except a name trailing null are not written", "[i]")
{
	const auto base = make_spell("Spell", { 1 });
	const auto added_by_plugin = make_spell(with_null("Spell"), { 1, 2 });
	const auto winner = make_spell("Spell", { 1, 2 });

	CHECK(merged_record_count({ base, added_by_plugin, winner }) == 0);
}

TEST_CASE("auto_merge_t::execute, ENAM effects equal to the winner are not written", "[i]")
{
	const auto base = make_spell(with_null("Spell"), { 1 });
	const auto changed = make_spell(with_null("Spell"), { 1, 2 });

	CHECK(merged_record_count({ base, changed, changed }) == 0);
}

TEST_CASE("auto_merge_t::execute, ARMO and CLOT parts equal to the winner except trailing nulls are not written", "[i]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const auto base = make_armor(rec_type, { { 4, with_null("groin") } });
		const auto added_by_plugin =
		    make_armor(rec_type, { { 4, with_null("groin") }, { 22, with_two_nulls("upper_leg") } });
		const auto winner = make_armor(rec_type, { { 4, with_null("groin") }, { 22, "upper_leg" } });

		CHECK(merged_record_count({ base, added_by_plugin, winner }) == 0);
	}
}

TEST_CASE("auto_merge_t::execute, ARMO and CLOT parts equal to the winner are not written", "[i]")
{
	for (const std::string rec_type : { "ARMO", "CLOT" })
	{
		INFO(rec_type);
		const auto base = make_armor(rec_type, { { 4, with_null("groin") } });
		const auto changed =
		    make_armor(rec_type, { { 4, with_null("groin") }, { 22, with_null("upper_leg") } });

		CHECK(merged_record_count({ base, changed, changed }) == 0);
	}
}

TEST_CASE("auto_merge_t::execute, NPCO inventory equal to the winner is not written", "[i]")
{
	const auto base = make_container({ "item_a" });
	const auto changed = make_container({ "item_a", "item_b" });

	CHECK(merged_record_count({ base, changed, changed }) == 0);
}

TEST_CASE("auto_merge_t::execute, NPCS spells equal to the winner are not written", "[i]")
{
	const auto base = make_actor({ "spell_a" });
	const auto changed = make_actor({ "spell_a", "spell_b" });

	CHECK(merged_record_count({ base, changed, changed }) == 0);
}
