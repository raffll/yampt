#include <catch2/catch_all.hpp>
#include <scanner/merged_patch_exclusion.hpp>
#include <view/merged_patch_exclusion_text.hpp>
#include <view/plugin_icon.hpp>

namespace {

merge_exclusions_t make_with(const std::vector<exclude_rule_t> & rules)
{
	merge_exclusions_t exclusions;
	exclusions.set_rules(rules);
	return exclusions;
}

} // namespace

TEST_CASE("merged_patch_exclusion::plugin_mark, file rule marks plugin case-insensitively", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::file, "FGM_MA.esp" } });
	const auto mark = merged_patch_exclusion::plugin_mark(exclusions, "fgm_ma.ESP");
	REQUIRE(mark.hits.size() == 1);
	REQUIRE(mark.hits[0].reason == exclusion_reason_t::rule_file);
	REQUIRE(mark.hits[0].rule_target == "FGM_MA.esp");
}

TEST_CASE("merged_patch_exclusion::plugin_mark, other plugin and other rule kinds are not marked", "[u]")
{
	const auto exclusions =
	    make_with({ { exclude_kind_t::file, "FGM_MA.esp" }, { exclude_kind_t::record_type, "Other.esp" } });
	REQUIRE_FALSE(merged_patch_exclusion::plugin_mark(exclusions, "Other.esp").is_marked());
}

TEST_CASE("merged_patch_exclusion::record_mark, file rule does not mark records", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::file, "FGM_MA.esp" } });
	REQUIRE_FALSE(merged_patch_exclusion::record_mark(exclusions, "CELL", "FGM_MA.esp").is_marked());
}

TEST_CASE("merged_patch_exclusion::record_mark, type rule marks every record of the type", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::record_type, "REGN" } });
	const auto mark = merged_patch_exclusion::record_mark(exclusions, "REGN", "Ashlands");
	REQUIRE(mark.hits.size() == 1);
	REQUIRE(mark.hits[0].reason == exclusion_reason_t::rule_record_type);
	REQUIRE(mark.hits[0].rule_target == "REGN");
	REQUIRE_FALSE(merged_patch_exclusion::record_mark(exclusions, "CELL", "Ashlands").is_marked());
}

TEST_CASE("merged_patch_exclusion::record_type_mark, marks only an excluded type", "[u]")
{
	const auto exclusions =
	    make_with({ { exclude_kind_t::record_type, "REGN" }, { exclude_kind_t::record_id, "^x$" } });
	REQUIRE(merged_patch_exclusion::record_type_mark(exclusions, "REGN").is_marked());
	REQUIRE_FALSE(merged_patch_exclusion::record_type_mark(exclusions, "CELL").is_marked());
}

TEST_CASE("merged_patch_exclusion::record_mark, lists every matching rule", "[u]")
{
	const auto exclusions = make_with(
	    { { exclude_kind_t::record_id, "^first$" },
	      { exclude_kind_t::record_id, merge_exclusions::anchored_id_token("wraith") },
	      { exclude_kind_t::record_id, "wra" },
	      { exclude_kind_t::record_type, "CREA" } });
	const auto mark = merged_patch_exclusion::record_mark(exclusions, "CREA", "Wraith");
	REQUIRE(mark.hits.size() == 3);
	REQUIRE(mark.hits[0].reason == exclusion_reason_t::rule_record_type);
	REQUIRE(mark.hits[1].rule_target == "^wraith$");
	REQUIRE(mark.hits[2].rule_target == "wra");
	REQUIRE_FALSE(merged_patch_exclusion::record_mark(exclusions, "NPC_", "other").is_marked());
}

TEST_CASE("merged_patch_exclusion::sub_record_mark, sub rule marks only its record type and sub-type", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::sub_record, "CELL:DATA" } });
	const auto mark = merged_patch_exclusion::sub_record_mark(exclusions, "CELL", "DATA");
	REQUIRE(mark.hits.size() == 1);
	REQUIRE(mark.hits[0].reason == exclusion_reason_t::rule_sub_record);
	REQUIRE(mark.hits[0].rule_target == "CELL:DATA");
	REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, "CELL", "NAME").is_marked());
	REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, "REGN", "DATA").is_marked());
}

TEST_CASE("merged_patch_exclusion, built-in merge exclusions are not marked", "[u]")
{
	const auto exclusions = make_with({});
	for (const std::string rec_type : { "SCPT", "LAND", "PGRD" })
	{
		REQUIRE_FALSE(merged_patch_exclusion::record_mark(exclusions, rec_type, "any").is_marked());
		REQUIRE_FALSE(merged_patch_exclusion::record_type_mark(exclusions, rec_type).is_marked());
		REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, rec_type, "DATA").is_marked());
	}
	REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, "CELL", "NAM0").is_marked());
	REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, "LTEX", "INTV").is_marked());
	REQUIRE_FALSE(merged_patch_exclusion::sub_record_mark(exclusions, "NPC_", "NPDT").is_marked());
}

TEST_CASE("merged_patch_exclusion::sub_record_mark, user rule on a built-in skip lists only the rule", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::sub_record, "CELL:NAM0" } });
	const auto mark = merged_patch_exclusion::sub_record_mark(exclusions, "CELL", "NAM0");
	REQUIRE(mark.hits.size() == 1);
	REQUIRE(mark.hits[0].reason == exclusion_reason_t::rule_sub_record);
}

TEST_CASE("merge_exclusions_t::matching_id_patterns, empty without a match", "[u]")
{
	const auto exclusions = make_with({ { exclude_kind_t::record_id, "^abc$" } });
	REQUIRE(exclusions.matching_id_patterns("abc").size() == 1);
	REQUIRE(exclusions.matching_id_patterns("abd").empty());
	REQUIRE(make_with({}).matching_id_patterns("abc").empty());
}

TEST_CASE("merged_patch_exclusion_text::reasons, one line per matching rule", "[u]")
{
	using merged_patch_exclusion_text::reasons;
	REQUIRE(reasons({ { { exclusion_reason_t::rule_file, "FGM_MA.esp" } } }) == "Excluded by rule file:FGM_MA.esp");
	REQUIRE(
	    reasons(
	        { { { exclusion_reason_t::rule_record_type, "REGN" }, { exclusion_reason_t::rule_record_id, "^x$" } } }) ==
	    "Excluded by rule type:REGN\nExcluded by rule id:^x$");
	REQUIRE(reasons({ { { exclusion_reason_t::rule_sub_record, "CELL:DATA" } } }) == "Excluded by rule sub:CELL:DATA");
	REQUIRE(reasons({}).isEmpty());
}

TEST_CASE("merged_patch_exclusion_text::excluded_prefix, tag only when marked", "[u]")
{
	REQUIRE(merged_patch_exclusion_text::excluded_prefix({}).isEmpty());
	REQUIRE(
	    merged_patch_exclusion_text::excluded_prefix({ { { exclusion_reason_t::rule_file, "A.esp" } } }) ==
	    "[Excluded] ");
}

TEST_CASE("plugin_icon::prefix, excluded plugin shows the excluded label after active", "[u]")
{
	plugin_icon::tier_flags_t flags;
	flags.filename = "MyMod.esp";
	flags.is_active = true;
	flags.is_excluded = true;
	const auto result = plugin_icon::prefix(flags);
	const auto active_pos = result.indexOf("[Active]");
	const auto excluded_pos = result.indexOf(merged_patch_exclusion_text::excluded_label());
	REQUIRE(active_pos >= 0);
	REQUIRE(excluded_pos > active_pos);
}

TEST_CASE("plugin_icon::prefix, plugin that is not excluded has no excluded label", "[u]")
{
	plugin_icon::tier_flags_t flags;
	flags.filename = "MyMod.esp";
	REQUIRE_FALSE(plugin_icon::prefix(flags).contains(merged_patch_exclusion_text::excluded_label()));
}

TEST_CASE(
    "plugin_icon::prefix, plugin from the MO2 overwrite folder keeps its icon and shows the overwrite label",
    "[u]")
{
	plugin_icon::tier_flags_t flags;
	flags.filename = "MyMod.esp";
	flags.is_overridden = true;
	flags.is_active = true;

	const auto result = plugin_icon::prefix(flags);

	REQUIRE(result.startsWith(QString::fromUtf8(plugin_icon::glyph::bolt)));
	const auto overwrite_pos = result.indexOf("[Overwrite]");
	REQUIRE(overwrite_pos >= 0);
	REQUIRE(result.indexOf("[Active]") > overwrite_pos);
}

TEST_CASE("plugin_icon::prefix, merged patch from the MO2 overwrite folder shows the overwrite label", "[u]")
{
	plugin_icon::tier_flags_t flags;
	flags.filename = "Merged Patch.esp";
	flags.is_overridden = true;

	const auto result = plugin_icon::prefix(flags);

	REQUIRE(result.startsWith(QString::fromUtf8(plugin_icon::glyph::gear)));
	REQUIRE(result.contains("[Overwrite]"));
}

TEST_CASE("plugin_icon::prefix, plugin outside the MO2 overwrite folder has no overwrite label", "[u]")
{
	plugin_icon::tier_flags_t flags;
	flags.filename = "MyMod.esp";

	REQUIRE_FALSE(plugin_icon::prefix(flags).contains("[Overwrite]"));
}
