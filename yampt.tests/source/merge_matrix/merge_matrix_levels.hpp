#pragma once
#include <string_view>
namespace merge_matrix_levels {
constexpr std::string_view sub_record = "sub_record";
constexpr std::string_view field = "field";
constexpr std::string_view byte_splice = "byte_splice";
constexpr std::string_view bit = "bit";
constexpr std::string_view header_bit = "header_bit";
constexpr std::string_view independent_sub_record = "independent_sub_record";
constexpr std::string_view independent_field = "independent_field";
constexpr std::string_view independent_bit = "independent_bit";
constexpr std::string_view independent_header_bit = "independent_header_bit";
constexpr std::string_view trailing_null = "trailing_null";
constexpr std::string_view empty_value = "empty_value";
constexpr std::string_view size_change = "size_change";
constexpr std::string_view leveled_item = "leveled_item";
constexpr std::string_view leveled_occurrence = "leveled_occurrence";
constexpr std::string_view leveled_independent_items = "leveled_independent_items";
constexpr std::string_view leveled_header_value = "leveled_header_value";
constexpr std::string_view leveled_header_bit = "leveled_header_bit";
constexpr std::string_view leveled_header_flags = "leveled_header_flags";
constexpr std::string_view leveled_fixture_remove_wins = "leveled_fixture_remove_wins";
constexpr std::string_view keyed_key = "keyed_key";
constexpr std::string_view keyed_independent = "keyed_independent";
constexpr std::string_view keyed_duplicate = "keyed_duplicate";
constexpr std::string_view faction_reaction = "faction_reaction";
constexpr std::string_view faction_independent = "faction_independent";
constexpr std::string_view enam_slot_first = "enam_slot_first";
constexpr std::string_view enam_slot_last = "enam_slot_last";
constexpr std::string_view enam_independent_slots = "enam_independent_slots";
constexpr std::string_view enam_slot_field = "enam_slot_field";
constexpr std::string_view armor_part_group = "armor_part_group";
constexpr std::string_view armor_part_male = "armor_part_male";
constexpr std::string_view armor_part_female = "armor_part_female";
constexpr std::string_view armor_independent_parts = "armor_independent_parts";
constexpr std::string_view armor_independent_names = "armor_independent_names";
constexpr std::string_view armor_header_value = "armor_header_value";
constexpr std::string_view armor_header_flags = "armor_header_flags";
} // namespace merge_matrix_levels
