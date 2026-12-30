#include "sub_record_schema.hpp"
#include <cstring>
#include <map>

#define ARRAY_COUNT(x) (sizeof(x) / sizeof(x[0]))

static const char * const cell_flags[] = {
	"Interior", "Has Water", "Illegal to Sleep", "_", "_", "_", "_", "Behave like Exterior",
};

static const field_def_t cell_data_exterior_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, cell_flags, ARRAY_COUNT(cell_flags), nullptr },
	{ "Grid X", field_type_t::i32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Grid Y", field_type_t::i32, 8, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_data_interior_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, cell_flags, ARRAY_COUNT(cell_flags), nullptr },
};

static const char * const npc_flags[] = { "Female", "Essential", "Respawn", "Base", "Autocalc" };

static const field_def_t npc_flag_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, npc_flags, ARRAY_COUNT(npc_flags), nullptr },
};

static const field_def_t npc_npdt_12_fields[] = {
	{ "Level", field_type_t::u16, 0, 2, nullptr, nullptr, 0, nullptr },
	{ "Disposition", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr },
	{ "Reputation", field_type_t::u8, 3, 1, nullptr, nullptr, 0, nullptr },
	{ "Rank", field_type_t::u8, 4, 1, nullptr, nullptr, 0, nullptr },
	{ "Gold", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t npc_npdt_52_fields[] = {
	{ "Level", field_type_t::u16, 0, 2, nullptr, nullptr, 0, nullptr },
	{ "Strength", field_type_t::u8, 2, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Intelligence", field_type_t::u8, 3, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Willpower", field_type_t::u8, 4, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Agility", field_type_t::u8, 5, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Speed", field_type_t::u8, 6, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Endurance", field_type_t::u8, 7, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Personality", field_type_t::u8, 8, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Luck", field_type_t::u8, 9, 1, nullptr, nullptr, 0, "Attributes" },
	{ "Block", field_type_t::u8, 10, 1, nullptr, nullptr, 0, "Skills" },
	{ "Armorer", field_type_t::u8, 11, 1, nullptr, nullptr, 0, "Skills" },
	{ "Medium Armor", field_type_t::u8, 12, 1, nullptr, nullptr, 0, "Skills" },
	{ "Heavy Armor", field_type_t::u8, 13, 1, nullptr, nullptr, 0, "Skills" },
	{ "Blunt Weapon", field_type_t::u8, 14, 1, nullptr, nullptr, 0, "Skills" },
	{ "Long Blade", field_type_t::u8, 15, 1, nullptr, nullptr, 0, "Skills" },
	{ "Axe", field_type_t::u8, 16, 1, nullptr, nullptr, 0, "Skills" },
	{ "Spear", field_type_t::u8, 17, 1, nullptr, nullptr, 0, "Skills" },
	{ "Athletics", field_type_t::u8, 18, 1, nullptr, nullptr, 0, "Skills" },
	{ "Enchant", field_type_t::u8, 19, 1, nullptr, nullptr, 0, "Skills" },
	{ "Destruction", field_type_t::u8, 20, 1, nullptr, nullptr, 0, "Skills" },
	{ "Alteration", field_type_t::u8, 21, 1, nullptr, nullptr, 0, "Skills" },
	{ "Illusion", field_type_t::u8, 22, 1, nullptr, nullptr, 0, "Skills" },
	{ "Conjuration", field_type_t::u8, 23, 1, nullptr, nullptr, 0, "Skills" },
	{ "Mysticism", field_type_t::u8, 24, 1, nullptr, nullptr, 0, "Skills" },
	{ "Restoration", field_type_t::u8, 25, 1, nullptr, nullptr, 0, "Skills" },
	{ "Alchemy", field_type_t::u8, 26, 1, nullptr, nullptr, 0, "Skills" },
	{ "Unarmored", field_type_t::u8, 27, 1, nullptr, nullptr, 0, "Skills" },
	{ "Security", field_type_t::u8, 28, 1, nullptr, nullptr, 0, "Skills" },
	{ "Sneak", field_type_t::u8, 29, 1, nullptr, nullptr, 0, "Skills" },
	{ "Acrobatics", field_type_t::u8, 30, 1, nullptr, nullptr, 0, "Skills" },
	{ "Light Armor", field_type_t::u8, 31, 1, nullptr, nullptr, 0, "Skills" },
	{ "Short Blade", field_type_t::u8, 32, 1, nullptr, nullptr, 0, "Skills" },
	{ "Marksman", field_type_t::u8, 33, 1, nullptr, nullptr, 0, "Skills" },
	{ "Mercantile", field_type_t::u8, 34, 1, nullptr, nullptr, 0, "Skills" },
	{ "Speechcraft", field_type_t::u8, 35, 1, nullptr, nullptr, 0, "Skills" },
	{ "Hand-to-hand", field_type_t::u8, 36, 1, nullptr, nullptr, 0, "Skills" },
	{ "Health", field_type_t::u16, 38, 2, nullptr, nullptr, 0, "Stats" },
	{ "Magicka", field_type_t::u16, 40, 2, nullptr, nullptr, 0, "Stats" },
	{ "Fatigue", field_type_t::u16, 42, 2, nullptr, nullptr, 0, "Stats" },
	{ "Disposition", field_type_t::u8, 44, 1, nullptr, nullptr, 0, nullptr },
	{ "Reputation", field_type_t::u8, 45, 1, nullptr, nullptr, 0, nullptr },
	{ "Rank", field_type_t::u8, 46, 1, nullptr, nullptr, 0, nullptr },
	{ "Gold", field_type_t::u32, 48, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const aidt_flags[] = { "Weapon",        "Armor",     "Clothing",    "Books",     "Ingredients",
	                                       "Picks",         "Probes",    "Lights",      "Apparatus", "Repair Items",
	                                       "Miscellaneous", "Spells",    "Magic Items", "Potions",   "Training",
	                                       "Spellmaking",   "Enchanting" };

static const field_def_t npc_aidt_fields[] = {
	{ "Hello", field_type_t::u16, 0, 2, nullptr, nullptr, 0, "Disposition" },
	{ "Fight", field_type_t::u8, 2, 1, nullptr, nullptr, 0, "Disposition" },
	{ "Flee", field_type_t::u8, 3, 1, nullptr, nullptr, 0, "Disposition" },
	{ "Alarm", field_type_t::u8, 4, 1, nullptr, nullptr, 0, "Disposition" },
	{ "Services", field_type_t::flags_u32, 8, 4, nullptr, aidt_flags, ARRAY_COUNT(aidt_flags), nullptr },
};

static const char * const weapon_types[] = {
	"Short Blade 1H",    "Long Blade 1H",   "Long Blade 2H", "Blunt 1H", "Blunt 2H Close",
	"Blunt 2H Wide",     "Spear 2H",        "Axe 1H",        "Axe 2H",   "Marksman Bow",
	"Marksman Crossbow", "Marksman Thrown", "Arrow",         "Bolt",     nullptr
};

static const char * const weapon_flags[] = { "Magical", "Silver" };

static const field_def_t weap_wpdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Type", field_type_t::enum_u16, 8, 2, weapon_types, nullptr, 0, nullptr },
	{ "Health", field_type_t::u16, 10, 2, nullptr, nullptr, 0, nullptr },
	{ "Speed", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Reach", field_type_t::f32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Enchant Points", field_type_t::u16, 20, 2, nullptr, nullptr, 0, nullptr },
	{ "Chop Min", field_type_t::u8, 22, 1, nullptr, nullptr, 0, nullptr },
	{ "Chop Max", field_type_t::u8, 23, 1, nullptr, nullptr, 0, nullptr },
	{ "Slash Min", field_type_t::u8, 24, 1, nullptr, nullptr, 0, nullptr },
	{ "Slash Max", field_type_t::u8, 25, 1, nullptr, nullptr, 0, nullptr },
	{ "Thrust Min", field_type_t::u8, 26, 1, nullptr, nullptr, 0, nullptr },
	{ "Thrust Max", field_type_t::u8, 27, 1, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u32, 28, 4, nullptr, weapon_flags, ARRAY_COUNT(weapon_flags), nullptr },
};

static const char * const armor_types[] = { "Helmet",  "Cuirass",     "Left Pauldron", "Right Pauldron",
	                                        "Greaves", "Boots",       "Left Gauntlet", "Right Gauntlet",
	                                        "Shield",  "Left Bracer", "Right Bracer",  nullptr };

static const field_def_t armo_aodt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, armor_types, nullptr, 0, nullptr },
	{ "Weight", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Health", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Enchant Points", field_type_t::u32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Armor Rating", field_type_t::u32, 20, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const alch_flags[] = { "Autocalc" };

static const field_def_t alch_aldt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u32, 8, 4, nullptr, alch_flags, ARRAY_COUNT(alch_flags), nullptr },
};

static const char * const ench_types[] = { "Cast Once",
	                                       "Cast on Strike",
	                                       "Cast when Used",
	                                       "Constant Effect",
	                                       nullptr };

static const char * const ench_flags[] = { "Autocalc" };

static const field_def_t ench_endt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, ench_types, nullptr, 0, nullptr },
	{ "Cost", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Charge", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u32, 12, 4, nullptr, ench_flags, ARRAY_COUNT(ench_flags), nullptr },
};

static const char * const spell_effect_range[] = { "Self", "Touch", "Target", nullptr };

static const char * const attribute_names[] = { "Strength",  "Intelligence", "Willpower", "Agility", "Speed",
	                                            "Endurance", "Personality",  "Luck",      nullptr };

static const char * const skill_names[] = {
	"Block",       "Armorer",     "Medium Armor", "Heavy Armor", "Blunt Weapon", "Long Blade",   "Axe",
	"Spear",       "Athletics",   "Enchant",      "Destruction", "Alteration",   "Illusion",     "Conjuration",
	"Mysticism",   "Restoration", "Alchemy",      "Unarmored",   "Security",     "Sneak",        "Acrobatics",
	"Light Armor", "Short Blade", "Marksman",     "Mercantile",  "Speechcraft",  "Hand-to-hand", nullptr
};

static const char * const effect_names[] = { "Water Breathing",
	                                         "Swift Swim",
	                                         "Water Walking",
	                                         "Shield",
	                                         "Fire Shield",
	                                         "Lightning Shield",
	                                         "Frost Shield",
	                                         "Burden",
	                                         "Feather",
	                                         "Jump",
	                                         "Levitate",
	                                         "Slow Fall",
	                                         "Lock",
	                                         "Open",
	                                         "Fire Damage",
	                                         "Shock Damage",
	                                         "Frost Damage",
	                                         "Drain Attribute",
	                                         "Drain Health",
	                                         "Drain Magicka",
	                                         "Drain Fatigue",
	                                         "Drain Skill",
	                                         "Damage Attribute",
	                                         "Damage Health",
	                                         "Damage Magicka",
	                                         "Damage Fatigue",
	                                         "Damage Skill",
	                                         "Poison",
	                                         "Weakness to Fire",
	                                         "Weakness to Frost",
	                                         "Weakness to Shock",
	                                         "Weakness to Magicka",
	                                         "Weakness to Common Disease",
	                                         "Weakness to Blight Disease",
	                                         "Weakness to Corprus Disease",
	                                         "Weakness to Poison",
	                                         "Weakness to Normal Weapons",
	                                         "Disintegrate Weapon",
	                                         "Disintegrate Armor",
	                                         "Invisibility",
	                                         "Chameleon",
	                                         "Light",
	                                         "Sanctuary",
	                                         "Night Eye",
	                                         "Charm",
	                                         "Paralyze",
	                                         "Silence",
	                                         "Blind",
	                                         "Sound",
	                                         "Calm Humanoid",
	                                         "Calm Creature",
	                                         "Frenzy Humanoid",
	                                         "Frenzy Creature",
	                                         "Demoralize Humanoid",
	                                         "Demoralize Creature",
	                                         "Rally Humanoid",
	                                         "Rally Creature",
	                                         "Dispel",
	                                         "Soultrap",
	                                         "Telekinesis",
	                                         "Mark",
	                                         "Recall",
	                                         "Divine Intervention",
	                                         "Almsivi Intervention",
	                                         "Detect Animal",
	                                         "Detect Enchantment",
	                                         "Detect Key",
	                                         "Spell Absorption",
	                                         "Reflect",
	                                         "Cure Common Disease",
	                                         "Cure Blight Disease",
	                                         "Cure Corprus Disease",
	                                         "Cure Poison",
	                                         "Cure Paralyzation",
	                                         "Restore Attribute",
	                                         "Restore Health",
	                                         "Restore Magicka",
	                                         "Restore Fatigue",
	                                         "Restore Skill",
	                                         "Fortify Attribute",
	                                         "Fortify Health",
	                                         "Fortify Magicka",
	                                         "Fortify Fatigue",
	                                         "Fortify Skill",
	                                         "Fortify Maximum Magicka",
	                                         "Absorb Attribute",
	                                         "Absorb Health",
	                                         "Absorb Magicka",
	                                         "Absorb Fatigue",
	                                         "Absorb Skill",
	                                         "Resist Fire",
	                                         "Resist Frost",
	                                         "Resist Shock",
	                                         "Resist Magicka",
	                                         "Resist Common Disease",
	                                         "Resist Blight Disease",
	                                         "Resist Corprus Disease",
	                                         "Resist Poison",
	                                         "Resist Normal Weapons",
	                                         "Resist Paralysis",
	                                         "Remove Curse",
	                                         "Turn Undead",
	                                         "Summon Scamp",
	                                         "Summon Clannfear",
	                                         "Summon Daedroth",
	                                         "Summon Dremora",
	                                         "Summon Ancestral Ghost",
	                                         "Summon Skeletal Minion",
	                                         "Summon Bonewalker",
	                                         "Summon Greater Bonewalker",
	                                         "Summon Bonelord",
	                                         "Summon Winged Twilight",
	                                         "Summon Hunger",
	                                         "Summon Golden Saint",
	                                         "Summon Flame Atronach",
	                                         "Summon Frost Atronach",
	                                         "Summon Storm Atronach",
	                                         "Fortify Attack",
	                                         "Command Creature",
	                                         "Command Humanoid",
	                                         "Bound Dagger",
	                                         "Bound Longsword",
	                                         "Bound Mace",
	                                         "Bound Battle Axe",
	                                         "Bound Spear",
	                                         "Bound Longbow",
	                                         "Extra Spell",
	                                         "Bound Cuirass",
	                                         "Bound Helm",
	                                         "Bound Boots",
	                                         "Bound Shield",
	                                         "Bound Gloves",
	                                         "Corprus",
	                                         "Vampirism",
	                                         "Summon Centurion Sphere",
	                                         "Sun Damage",
	                                         "Stunted Magicka",
	                                         "Summon Fabricant",
	                                         "Summon Wolf",
	                                         "Summon Bear",
	                                         "Summon Bonewolf",
	                                         "Summon Creature 04",
	                                         "Summon Creature 05",
	                                         nullptr };

static const field_def_t enam_fields[] = {
	{ "Effect", field_type_t::enum_u16, 0, 2, effect_names, nullptr, 0, nullptr },
	{ "Skill", field_type_t::i8, 2, 1, skill_names, nullptr, 0, nullptr },
	{ "Attribute", field_type_t::i8, 3, 1, attribute_names, nullptr, 0, nullptr },
	{ "Range", field_type_t::enum_u32, 4, 4, spell_effect_range, nullptr, 0, nullptr },
	{ "Area", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Duration", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Mag Min", field_type_t::u32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Mag Max", field_type_t::u32, 20, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const book_scroll[] = { "No", "Yes", nullptr };

static const field_def_t book_bkdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Scroll", field_type_t::enum_u32, 8, 4, book_scroll, nullptr, 0, nullptr },
	{ "Skill", field_type_t::i32, 12, 4, skill_names, nullptr, 0, nullptr },
	{ "Enchant Points", field_type_t::u32, 16, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const creature_types[] = { "Creature", "Daedra", "Undead", "Humanoid", nullptr };

static const field_def_t crea_npdt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, creature_types, nullptr, 0, nullptr },
	{ "Level", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Strength", field_type_t::u32, 8, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Intelligence", field_type_t::u32, 12, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Willpower", field_type_t::u32, 16, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Agility", field_type_t::u32, 20, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Speed", field_type_t::u32, 24, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Endurance", field_type_t::u32, 28, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Personality", field_type_t::u32, 32, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Luck", field_type_t::u32, 36, 4, nullptr, nullptr, 0, "Attributes" },
	{ "Health", field_type_t::u32, 40, 4, nullptr, nullptr, 0, "Stats" },
	{ "Magicka", field_type_t::u32, 44, 4, nullptr, nullptr, 0, "Stats" },
	{ "Fatigue", field_type_t::u32, 48, 4, nullptr, nullptr, 0, "Stats" },
	{ "Soul", field_type_t::u32, 52, 4, nullptr, nullptr, 0, "Stats" },
	{ "Combat", field_type_t::u32, 56, 4, nullptr, nullptr, 0, "Skills" },
	{ "Magic", field_type_t::u32, 60, 4, nullptr, nullptr, 0, "Skills" },
	{ "Stealth", field_type_t::u32, 64, 4, nullptr, nullptr, 0, "Skills" },
	{ "Attack 1 Min", field_type_t::u32, 68, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Attack 1 Max", field_type_t::u32, 72, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Attack 2 Min", field_type_t::u32, 76, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Attack 2 Max", field_type_t::u32, 80, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Attack 3 Min", field_type_t::u32, 84, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Attack 3 Max", field_type_t::u32, 88, 4, nullptr, nullptr, 0, "Attacks" },
	{ "Gold", field_type_t::u32, 92, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cont_cndt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t fact_fadt_fields[] = {
	{ "Attribute 1", field_type_t::enum_u32, 0, 4, attribute_names, nullptr, 0, nullptr },
	{ "Attribute 2", field_type_t::enum_u32, 4, 4, attribute_names, nullptr, 0, nullptr },
	{ "Attribute 1 Req", field_type_t::u32, 8, 4, nullptr, nullptr, 0, "Rank 1 Req", 1 },
	{ "Attribute 2 Req", field_type_t::u32, 12, 4, nullptr, nullptr, 0, "Rank 1 Req", 1 },
	{ "Primary", field_type_t::u32, 16, 4, nullptr, nullptr, 0, "Rank 1 Req", 1 },
	{ "Favoured", field_type_t::u32, 20, 4, nullptr, nullptr, 0, "Rank 1 Req", 1 },
	{ "Reputation", field_type_t::u32, 24, 4, nullptr, nullptr, 0, "Rank 1 Req", 1 },
	{ "Attribute 1 Req", field_type_t::u32, 28, 4, nullptr, nullptr, 0, "Rank 2 Req", 2 },
	{ "Attribute 2 Req", field_type_t::u32, 32, 4, nullptr, nullptr, 0, "Rank 2 Req", 2 },
	{ "Primary", field_type_t::u32, 36, 4, nullptr, nullptr, 0, "Rank 2 Req", 2 },
	{ "Favoured", field_type_t::u32, 40, 4, nullptr, nullptr, 0, "Rank 2 Req", 2 },
	{ "Reputation", field_type_t::u32, 44, 4, nullptr, nullptr, 0, "Rank 2 Req", 2 },
	{ "Attribute 1 Req", field_type_t::u32, 48, 4, nullptr, nullptr, 0, "Rank 3 Req", 3 },
	{ "Attribute 2 Req", field_type_t::u32, 52, 4, nullptr, nullptr, 0, "Rank 3 Req", 3 },
	{ "Primary", field_type_t::u32, 56, 4, nullptr, nullptr, 0, "Rank 3 Req", 3 },
	{ "Favoured", field_type_t::u32, 60, 4, nullptr, nullptr, 0, "Rank 3 Req", 3 },
	{ "Reputation", field_type_t::u32, 64, 4, nullptr, nullptr, 0, "Rank 3 Req", 3 },
	{ "Attribute 1 Req", field_type_t::u32, 68, 4, nullptr, nullptr, 0, "Rank 4 Req", 4 },
	{ "Attribute 2 Req", field_type_t::u32, 72, 4, nullptr, nullptr, 0, "Rank 4 Req", 4 },
	{ "Primary", field_type_t::u32, 76, 4, nullptr, nullptr, 0, "Rank 4 Req", 4 },
	{ "Favoured", field_type_t::u32, 80, 4, nullptr, nullptr, 0, "Rank 4 Req", 4 },
	{ "Reputation", field_type_t::u32, 84, 4, nullptr, nullptr, 0, "Rank 4 Req", 4 },
	{ "Attribute 1 Req", field_type_t::u32, 88, 4, nullptr, nullptr, 0, "Rank 5 Req", 5 },
	{ "Attribute 2 Req", field_type_t::u32, 92, 4, nullptr, nullptr, 0, "Rank 5 Req", 5 },
	{ "Primary", field_type_t::u32, 96, 4, nullptr, nullptr, 0, "Rank 5 Req", 5 },
	{ "Favoured", field_type_t::u32, 100, 4, nullptr, nullptr, 0, "Rank 5 Req", 5 },
	{ "Reputation", field_type_t::u32, 104, 4, nullptr, nullptr, 0, "Rank 5 Req", 5 },
	{ "Attribute 1 Req", field_type_t::u32, 108, 4, nullptr, nullptr, 0, "Rank 6 Req", 6 },
	{ "Attribute 2 Req", field_type_t::u32, 112, 4, nullptr, nullptr, 0, "Rank 6 Req", 6 },
	{ "Primary", field_type_t::u32, 116, 4, nullptr, nullptr, 0, "Rank 6 Req", 6 },
	{ "Favoured", field_type_t::u32, 120, 4, nullptr, nullptr, 0, "Rank 6 Req", 6 },
	{ "Reputation", field_type_t::u32, 124, 4, nullptr, nullptr, 0, "Rank 6 Req", 6 },
	{ "Attribute 1 Req", field_type_t::u32, 128, 4, nullptr, nullptr, 0, "Rank 7 Req", 7 },
	{ "Attribute 2 Req", field_type_t::u32, 132, 4, nullptr, nullptr, 0, "Rank 7 Req", 7 },
	{ "Primary", field_type_t::u32, 136, 4, nullptr, nullptr, 0, "Rank 7 Req", 7 },
	{ "Favoured", field_type_t::u32, 140, 4, nullptr, nullptr, 0, "Rank 7 Req", 7 },
	{ "Reputation", field_type_t::u32, 144, 4, nullptr, nullptr, 0, "Rank 7 Req", 7 },
	{ "Attribute 1 Req", field_type_t::u32, 148, 4, nullptr, nullptr, 0, "Rank 8 Req", 8 },
	{ "Attribute 2 Req", field_type_t::u32, 152, 4, nullptr, nullptr, 0, "Rank 8 Req", 8 },
	{ "Primary", field_type_t::u32, 156, 4, nullptr, nullptr, 0, "Rank 8 Req", 8 },
	{ "Favoured", field_type_t::u32, 160, 4, nullptr, nullptr, 0, "Rank 8 Req", 8 },
	{ "Reputation", field_type_t::u32, 164, 4, nullptr, nullptr, 0, "Rank 8 Req", 8 },
	{ "Attribute 1 Req", field_type_t::u32, 168, 4, nullptr, nullptr, 0, "Rank 9 Req", 9 },
	{ "Attribute 2 Req", field_type_t::u32, 172, 4, nullptr, nullptr, 0, "Rank 9 Req", 9 },
	{ "Primary", field_type_t::u32, 176, 4, nullptr, nullptr, 0, "Rank 9 Req", 9 },
	{ "Favoured", field_type_t::u32, 180, 4, nullptr, nullptr, 0, "Rank 9 Req", 9 },
	{ "Reputation", field_type_t::u32, 184, 4, nullptr, nullptr, 0, "Rank 9 Req", 9 },
	{ "Attribute 1 Req", field_type_t::u32, 188, 4, nullptr, nullptr, 0, "Rank 10 Req", 10 },
	{ "Attribute 2 Req", field_type_t::u32, 192, 4, nullptr, nullptr, 0, "Rank 10 Req", 10 },
	{ "Primary", field_type_t::u32, 196, 4, nullptr, nullptr, 0, "Rank 10 Req", 10 },
	{ "Favoured", field_type_t::u32, 200, 4, nullptr, nullptr, 0, "Rank 10 Req", 10 },
	{ "Reputation", field_type_t::u32, 204, 4, nullptr, nullptr, 0, "Rank 10 Req", 10 },
	{ "Skill 1", field_type_t::i32, 208, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 2", field_type_t::i32, 212, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 3", field_type_t::i32, 216, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 4", field_type_t::i32, 220, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 5", field_type_t::i32, 224, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 6", field_type_t::i32, 228, 4, skill_names, nullptr, 0, "Skills" },
	{ "Skill 7", field_type_t::i32, 232, 4, skill_names, nullptr, 0, "Skills" },
	{ "Hidden", field_type_t::bool_bit, 236, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t fact_rnam_fields[] = {
	{ "Rank Name", field_type_t::string_fixed, 0, 32, nullptr, nullptr, 0, nullptr },
};

static const char * const class_specializations[] = { "Combat", "Magic", "Stealth", nullptr };

static const field_def_t clas_cldt_fields[] = {
	{ "Attribute 1", field_type_t::enum_u32, 0, 4, attribute_names, nullptr, 0, nullptr },
	{ "Attribute 2", field_type_t::enum_u32, 4, 4, attribute_names, nullptr, 0, nullptr },
	{ "Specialization", field_type_t::enum_u32, 8, 4, class_specializations, nullptr, 0, nullptr },
	{ "Major 1", field_type_t::enum_u32, 16, 4, skill_names, nullptr, 0, "Major Skills", 1 },
	{ "Major 2", field_type_t::enum_u32, 24, 4, skill_names, nullptr, 0, "Major Skills", 1 },
	{ "Major 3", field_type_t::enum_u32, 32, 4, skill_names, nullptr, 0, "Major Skills", 1 },
	{ "Major 4", field_type_t::enum_u32, 40, 4, skill_names, nullptr, 0, "Major Skills", 1 },
	{ "Major 5", field_type_t::enum_u32, 48, 4, skill_names, nullptr, 0, "Major Skills", 1 },
	{ "Minor 1", field_type_t::enum_u32, 12, 4, skill_names, nullptr, 0, "Minor Skills", 2 },
	{ "Minor 2", field_type_t::enum_u32, 20, 4, skill_names, nullptr, 0, "Minor Skills", 2 },
	{ "Minor 3", field_type_t::enum_u32, 28, 4, skill_names, nullptr, 0, "Minor Skills", 2 },
	{ "Minor 4", field_type_t::enum_u32, 36, 4, skill_names, nullptr, 0, "Minor Skills", 2 },
	{ "Minor 5", field_type_t::enum_u32, 44, 4, skill_names, nullptr, 0, "Minor Skills", 2 },
	{ "Playable", field_type_t::bool_bit, 52, 0, nullptr, nullptr, 0, nullptr },
	{ "Services", field_type_t::flags_u32, 56, 4, nullptr, aidt_flags, ARRAY_COUNT(aidt_flags), nullptr },
};

static const char * const race_flags[] = { "Playable", "Beast" };

static const field_def_t race_radt_fields[] = {
	{ "Bonus Skill 1", field_type_t::enum_u32, 0, 4, skill_names, nullptr, 0, nullptr, 1 },
	{ "Bonus 1", field_type_t::i32, 4, 4, nullptr, nullptr, 0, nullptr, 1 },
	{ "Bonus Skill 2", field_type_t::enum_u32, 8, 4, skill_names, nullptr, 0, nullptr, 2 },
	{ "Bonus 2", field_type_t::i32, 12, 4, nullptr, nullptr, 0, nullptr, 2 },
	{ "Bonus Skill 3", field_type_t::enum_u32, 16, 4, skill_names, nullptr, 0, nullptr, 3 },
	{ "Bonus 3", field_type_t::i32, 20, 4, nullptr, nullptr, 0, nullptr, 3 },
	{ "Bonus Skill 4", field_type_t::enum_u32, 24, 4, skill_names, nullptr, 0, nullptr, 4 },
	{ "Bonus 4", field_type_t::i32, 28, 4, nullptr, nullptr, 0, nullptr, 4 },
	{ "Bonus Skill 5", field_type_t::enum_u32, 32, 4, skill_names, nullptr, 0, nullptr, 5 },
	{ "Bonus 5", field_type_t::i32, 36, 4, nullptr, nullptr, 0, nullptr, 5 },
	{ "Bonus Skill 6", field_type_t::enum_u32, 40, 4, skill_names, nullptr, 0, nullptr, 6 },
	{ "Bonus 6", field_type_t::i32, 44, 4, nullptr, nullptr, 0, nullptr, 6 },
	{ "Bonus Skill 7", field_type_t::enum_u32, 48, 4, skill_names, nullptr, 0, nullptr, 7 },
	{ "Bonus 7", field_type_t::i32, 52, 4, nullptr, nullptr, 0, nullptr, 7 },
	{ "Strength", field_type_t::u32, 56, 4, nullptr, nullptr, 0, "Male" },
	{ "Intelligence", field_type_t::u32, 64, 4, nullptr, nullptr, 0, "Male" },
	{ "Willpower", field_type_t::u32, 72, 4, nullptr, nullptr, 0, "Male" },
	{ "Agility", field_type_t::u32, 80, 4, nullptr, nullptr, 0, "Male" },
	{ "Speed", field_type_t::u32, 88, 4, nullptr, nullptr, 0, "Male" },
	{ "Endurance", field_type_t::u32, 96, 4, nullptr, nullptr, 0, "Male" },
	{ "Personality", field_type_t::u32, 104, 4, nullptr, nullptr, 0, "Male" },
	{ "Luck", field_type_t::u32, 112, 4, nullptr, nullptr, 0, "Male" },
	{ "Height", field_type_t::f32, 120, 4, nullptr, nullptr, 0, "Male" },
	{ "Weight", field_type_t::f32, 128, 4, nullptr, nullptr, 0, "Male" },
	{ "Strength", field_type_t::u32, 60, 4, nullptr, nullptr, 0, "Female" },
	{ "Intelligence", field_type_t::u32, 68, 4, nullptr, nullptr, 0, "Female" },
	{ "Willpower", field_type_t::u32, 76, 4, nullptr, nullptr, 0, "Female" },
	{ "Agility", field_type_t::u32, 84, 4, nullptr, nullptr, 0, "Female" },
	{ "Speed", field_type_t::u32, 92, 4, nullptr, nullptr, 0, "Female" },
	{ "Endurance", field_type_t::u32, 100, 4, nullptr, nullptr, 0, "Female" },
	{ "Personality", field_type_t::u32, 108, 4, nullptr, nullptr, 0, "Female" },
	{ "Luck", field_type_t::u32, 116, 4, nullptr, nullptr, 0, "Female" },
	{ "Height", field_type_t::f32, 124, 4, nullptr, nullptr, 0, "Female" },
	{ "Weight", field_type_t::f32, 132, 4, nullptr, nullptr, 0, "Female" },
	{ "Flags", field_type_t::flags_u32, 136, 4, nullptr, race_flags, ARRAY_COUNT(race_flags), nullptr },
};

static const char * const levi_flags[] = { "Calc for Each Item", "Calc from All Levels" };
static const char * const levc_flags[] = { "Calc from All Levels" };

static const field_def_t levi_data_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, levi_flags, ARRAY_COUNT(levi_flags), nullptr },
};

static const field_def_t levc_data_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, levc_flags, ARRAY_COUNT(levc_flags), nullptr },
};

static const field_def_t gmst_strv_fields[] = {
	{ "Value", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t tes3_hedr_fields[] = {
	{ "Version", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Author", field_type_t::string_fixed, 8, 32, nullptr, nullptr, 0, nullptr },
	{ "Description", field_type_t::string_fixed, 40, 256, nullptr, nullptr, 0, nullptr },
	{ "Record Count", field_type_t::u32, 296, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t tes3_data_fields[] = {
	{ "File Size", field_type_t::u32, 0, 8, nullptr, nullptr, 0, nullptr },
};

static const field_def_t gmst_intv_fields[] = {
	{ "Value", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t gmst_fltv_fields[] = {
	{ "Value", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t glob_fnam_fields[] = {
	{ "Type", field_type_t::global_type, 0, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t glob_fltv_fields[] = {
	{ "Value", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const sndg_types[] = { "Left Foot", "Right Foot", "Swim Left", "Swim Right", "Moan",
	                                       "Roar",      "Scream",     "Land",      nullptr };

static const field_def_t sndg_data_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, sndg_types, nullptr, 0, nullptr },
};

static const char * const land_flags[] = { "Heights & Normals", "Vertex Colors", "Textures" };

static const field_def_t land_data_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, land_flags, ARRAY_COUNT(land_flags), nullptr },
};

static const field_def_t land_intv_fields[] = {
	{ "Grid X", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Grid Y", field_type_t::i32, 4, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t land_binary_fields[] = {
	{ "Data", field_type_t::binary, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const char * const info_gender[] = { "Male", "Female", nullptr };

static const char * const info_rank_names[] = { "Rank 0", "Rank 1", "Rank 2", "Rank 3", "Rank 4", "Rank 5",
	                                            "Rank 6", "Rank 7", "Rank 8", "Rank 9", nullptr };

static const char * const info_types[] = { "Topic", "Voice", "Greeting", "Persuasion", "Journal", nullptr };

static const field_def_t info_data_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, info_types, nullptr, 0, nullptr },
	{ "Disposition", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Rank", field_type_t::i8, 8, 1, info_rank_names, nullptr, 0, nullptr },
	{ "Gender", field_type_t::i8, 9, 1, info_gender, nullptr, 0, nullptr },
	{ "PC Rank", field_type_t::i8, 10, 1, info_rank_names, nullptr, 0, nullptr },
};

static const field_def_t info_scvr_fields[] = {
	{ "Condition", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t regn_weat_fields[] = {
	{ "Clear", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Cloudy", field_type_t::u8, 1, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Foggy", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Overcast", field_type_t::u8, 3, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Rain", field_type_t::u8, 4, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Thunder", field_type_t::u8, 5, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Ash", field_type_t::u8, 6, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blight", field_type_t::u8, 7, 1, nullptr, nullptr, 0, nullptr, 1 },
};

static const field_def_t regn_weat_10_fields[] = {
	{ "Clear", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Cloudy", field_type_t::u8, 1, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Foggy", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Overcast", field_type_t::u8, 3, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Rain", field_type_t::u8, 4, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Thunder", field_type_t::u8, 5, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Ash", field_type_t::u8, 6, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blight", field_type_t::u8, 7, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Snow", field_type_t::u8, 8, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blizzard", field_type_t::u8, 9, 1, nullptr, nullptr, 0, nullptr, 1 },
};

static const char * const spell_types[] = { "Spell", "Ability", "Blight", "Disease", "Curse", "Power", nullptr };

static const char * const spell_flags[] = { "Auto Calc Cost", "PC Start Spell", "Always Succeeds" };

static const field_def_t spel_spdt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, spell_types, nullptr, 0, nullptr },
	{ "Cost", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u32, 8, 4, nullptr, spell_flags, ARRAY_COUNT(spell_flags), nullptr },
};

static const field_def_t npco_fields[] = {
	{ "Count", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Item ID", field_type_t::string_fixed, 4, 32, nullptr, nullptr, 0, nullptr },
};

static const char * const mgef_schools[] = { "Alteration", "Conjuration", "Destruction", "Illusion",
	                                         "Mysticism",  "Restoration", nullptr };

static const char * const mgef_flags[] = {
	"Target Skill", "Target Attribute", "No Duration",    "No Magnitude",   "Harmful",       "Continuous VFX",
	"Cast Self",    "Cast Touch",       "Cast Target",    "Spellmaking",    "Enchanting",    "Negative Light",
	"Applied Once", "Stealth",          "Non-Recastable", "Illegal Daedra", "Unreflectable", "Caster Linked",
};

static const field_def_t mgef_medt_fields[] = {
	{ "School", field_type_t::enum_u32, 0, 4, mgef_schools, nullptr, 0, nullptr },
	{ "Base Cost", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u32, 8, 4, nullptr, mgef_flags, ARRAY_COUNT(mgef_flags), nullptr },
	{ "Red", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr, 1 },
	{ "Green", field_type_t::u32, 16, 4, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blue", field_type_t::u32, 20, 4, nullptr, nullptr, 0, nullptr, 1 },
	{ "Size X", field_type_t::f32, 24, 4, nullptr, nullptr, 0, nullptr },
	{ "Speed", field_type_t::f32, 28, 4, nullptr, nullptr, 0, nullptr },
	{ "Size Cap", field_type_t::f32, 32, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const skill_specializations[] = { "Combat", "Magic", "Stealth", nullptr };

static const field_def_t skil_skdt_fields[] = {
	{ "Attribute", field_type_t::enum_u32, 0, 4, attribute_names, nullptr, 0, nullptr },
	{ "Specialization", field_type_t::enum_u32, 4, 4, skill_specializations, nullptr, 0, nullptr },
	{ "Use Value 1", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Use Value 2", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Use Value 3", field_type_t::f32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Use Value 4", field_type_t::f32, 20, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_ambi_fields[] = {
	{ "Ambient Color", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Sunlight Color", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Fog Color", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Fog Density", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_nam5_fields[] = {
	{ "Red", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Green", field_type_t::u8, 1, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blue", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Alpha", field_type_t::u8, 3, 1, nullptr, nullptr, 0, nullptr, 1 },
};

static const field_def_t cell_fltv_fields[] = {
	{ "Lock Level", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_nam9_fields[] = {
	{ "Stack Count", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_unam_fields[] = {
	{ "Blocked", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_xsol_fields[] = {
	{ "Soul", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_xchg_fields[] = {
	{ "Enchant Charge", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_dodt_fields[] = {
	{ "X Position", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Position", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Position", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "X Rotation", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Rotation", field_type_t::f32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Rotation", field_type_t::f32, 20, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const cont_flags[] = { "Organic", "Respawns", "_", "Unknown" };

static const field_def_t cont_flag_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, cont_flags, ARRAY_COUNT(cont_flags), nullptr },
};

static const char * const crea_flags[] = {
	"Biped", "Respawn", "Weapon and Shield", "Base",        "Swims", "Flies", "Walks", "Essential",
	"_",     "_",       "Skeleton Blood",    "Metal Blood",
};

static const field_def_t crea_flag_fields[] = {
	{ "Flags", field_type_t::flags_u32, 0, 4, nullptr, crea_flags, ARRAY_COUNT(crea_flags), nullptr },
};

static const field_def_t levi_intv_fields[] = {
	{ "PC Level", field_type_t::u16, 0, 2, nullptr, nullptr, 0, nullptr },
};

static const char * const clothing_types[] = { "Pants",      "Shoes", "Shirt", "Belt",   "Robe", "Right Glove",
	                                           "Left Glove", "Skirt", "Ring",  "Amulet", nullptr };

static const field_def_t clot_ctdt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, clothing_types, nullptr, 0, nullptr },
	{ "Weight", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u16, 8, 2, nullptr, nullptr, 0, nullptr },
	{ "Enchant Points", field_type_t::u16, 10, 2, nullptr, nullptr, 0, nullptr },
};

static const char * const light_flags[] = { "Dynamic",     "Can Carry",    "Negative", "Flicker",   "Fire",
	                                        "Off Default", "Flicker Slow", "Pulse",    "Pulse Slow" };

static const field_def_t ligh_lhdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Time", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Radius", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Red", field_type_t::u8, 16, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Green", field_type_t::u8, 17, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blue", field_type_t::u8, 18, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Alpha", field_type_t::u8, 19, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Flags", field_type_t::flags_u32, 20, 4, nullptr, light_flags, ARRAY_COUNT(light_flags), nullptr },
};

static const field_def_t ingr_irdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Effect", field_type_t::i32, 8, 4, effect_names, nullptr, 0, "Effect #0", 1 },
	{ "Skill", field_type_t::i32, 24, 4, skill_names, nullptr, 0, "Effect #0", 1 },
	{ "Attribute", field_type_t::i32, 40, 4, attribute_names, nullptr, 0, "Effect #0", 1 },
	{ "Effect", field_type_t::i32, 12, 4, effect_names, nullptr, 0, "Effect #1", 2 },
	{ "Skill", field_type_t::i32, 28, 4, skill_names, nullptr, 0, "Effect #1", 2 },
	{ "Attribute", field_type_t::i32, 44, 4, attribute_names, nullptr, 0, "Effect #1", 2 },
	{ "Effect", field_type_t::i32, 16, 4, effect_names, nullptr, 0, "Effect #2", 3 },
	{ "Skill", field_type_t::i32, 32, 4, skill_names, nullptr, 0, "Effect #2", 3 },
	{ "Attribute", field_type_t::i32, 48, 4, attribute_names, nullptr, 0, "Effect #2", 3 },
	{ "Effect", field_type_t::i32, 20, 4, effect_names, nullptr, 0, "Effect #3", 4 },
	{ "Skill", field_type_t::i32, 36, 4, skill_names, nullptr, 0, "Effect #3", 4 },
	{ "Attribute", field_type_t::i32, 52, 4, attribute_names, nullptr, 0, "Effect #3", 4 },
};

static const field_def_t scpt_schd_fields[] = {
	{ "Name", field_type_t::string_fixed, 0, 32, nullptr, nullptr, 0, nullptr },
	{ "Num Shorts", field_type_t::u32, 32, 4, nullptr, nullptr, 0, nullptr },
	{ "Num Longs", field_type_t::u32, 36, 4, nullptr, nullptr, 0, nullptr },
	{ "Num Floats", field_type_t::u32, 40, 4, nullptr, nullptr, 0, nullptr },
	{ "Script Data Size", field_type_t::u32, 44, 4, nullptr, nullptr, 0, nullptr },
	{ "Local Var Size", field_type_t::u32, 48, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t misc_mcdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Key", field_type_t::bool_bit, 8, 0, nullptr, nullptr, 0, nullptr },
};

static const char * const appa_types[] = { "Mortar and Pestle", "Alembic", "Calcinator", "Retort", nullptr };

static const field_def_t appa_aadt_fields[] = {
	{ "Type", field_type_t::enum_u32, 0, 4, appa_types, nullptr, 0, nullptr },
	{ "Quality", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Weight", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t repa_ridt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Uses", field_type_t::u32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Quality", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t lock_lkdt_fields[] = {
	{ "Weight", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Value", field_type_t::u32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Quality", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Uses", field_type_t::u32, 12, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_ref_data_fields[] = {
	{ "X Position", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Position", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Position", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "X Rotation", field_type_t::f32, 12, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Rotation", field_type_t::f32, 16, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Rotation", field_type_t::f32, 20, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const body_parts[] = { "Head",     "Hair",     "Neck",     "Chest", "Groin", "Hand",
	                                       "Wrist",    "Forearm",  "Upperarm", "Foot",  "Ankle", "Knee",
	                                       "Upperleg", "Clavicle", "Tail",     nullptr };

static const char * const body_vampire[] = { "No", "Yes", nullptr };

static const char * const body_part_types[] = { "Skin", "Clothing", "Armor", nullptr };

static const char * const body_flags[] = { "Female", "Not Playable" };

static const field_def_t body_bydt_fields[] = {
	{ "Part", field_type_t::enum_u8, 0, 1, body_parts, nullptr, 0, nullptr },
	{ "Vampire", field_type_t::enum_u8, 1, 1, body_vampire, nullptr, 0, nullptr },
	{ "Flags", field_type_t::flags_u8, 2, 1, nullptr, body_flags, ARRAY_COUNT(body_flags), nullptr },
	{ "Part Type", field_type_t::enum_u8, 3, 1, body_part_types, nullptr, 0, nullptr },
};

static const field_def_t ai_w_fields[] = {
	{ "Distance", field_type_t::u16, 0, 2, nullptr, nullptr, 0, nullptr },
	{ "Duration", field_type_t::u16, 2, 2, nullptr, nullptr, 0, nullptr },
	{ "Time of Day", field_type_t::u8, 4, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 1", field_type_t::u8, 5, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 2", field_type_t::u8, 6, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 3", field_type_t::u8, 7, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 4", field_type_t::u8, 8, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 5", field_type_t::u8, 9, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 6", field_type_t::u8, 10, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 7", field_type_t::u8, 11, 1, nullptr, nullptr, 0, nullptr },
	{ "Idle 8", field_type_t::u8, 12, 1, nullptr, nullptr, 0, nullptr },
	{ "Should Repeat", field_type_t::u8, 13, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ai_t_fields[] = {
	{ "X Position", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Position", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Position", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Should Repeat", field_type_t::u8, 12, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ai_f_fields[] = {
	{ "X Position", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Y Position", field_type_t::f32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Z Position", field_type_t::f32, 8, 4, nullptr, nullptr, 0, nullptr },
	{ "Duration", field_type_t::u16, 12, 2, nullptr, nullptr, 0, nullptr },
	{ "Target ID", field_type_t::string_fixed, 14, 32, nullptr, nullptr, 0, nullptr },
	{ "Should Repeat", field_type_t::u8, 46, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ai_a_fields[] = {
	{ "Target ID", field_type_t::string_fixed, 0, 32, nullptr, nullptr, 0, nullptr },
	{ "Should Repeat", field_type_t::u8, 32, 1, nullptr, nullptr, 0, nullptr },
};

static const char * const dial_types[] = { "Topic", "Voice", "Greeting", "Persuasion", "Journal", nullptr };

static const field_def_t dial_data_fields[] = {
	{ "Type", field_type_t::enum_u8, 0, 1, dial_types, nullptr, 0, nullptr },
};

static const field_def_t xscl_fields[] = {
	{ "Scale", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t frmr_fields[] = {
	{ "Object Index", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t mvrf_fields[] = {
	{ "Moved Reference", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_cndt_fields[] = {
	{ "Destination Cell", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cell_cndt_grid_fields[] = {
	{ "Grid X", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Grid Y", field_type_t::i32, 4, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t whgt_fields[] = {
	{ "Water Height", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t nam0_fields[] = {
	{ "Object Count", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t intv_4_fields[] = {
	{ "Value", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t fltv_4_fields[] = {
	{ "Value", field_type_t::f32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t soun_data_fields[] = {
	{ "Volume", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr },
	{ "Min Range", field_type_t::u8, 1, 1, nullptr, nullptr, 0, nullptr },
	{ "Max Range", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t sscr_data_fields[] = {
	{ "Data", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ltex_intv_fields[] = {
	{ "Index", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ltex_data_fields[] = {
	{ "Texture", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t pgrd_data_fields[] = {
	{ "Grid X", field_type_t::i32, 0, 4, nullptr, nullptr, 0, nullptr },
	{ "Grid Y", field_type_t::i32, 4, 4, nullptr, nullptr, 0, nullptr },
	{ "Granularity", field_type_t::u16, 8, 2, nullptr, nullptr, 0, nullptr },
	{ "Points", field_type_t::u16, 10, 2, nullptr, nullptr, 0, nullptr },
};

static const field_def_t regn_snam_fields[] = {
	{ "Sound", field_type_t::string_fixed, 0, 32, nullptr, nullptr, 0, nullptr },
	{ "Chance", field_type_t::u8, 32, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t regn_cnam_fields[] = {
	{ "Red", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Green", field_type_t::u8, 1, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Blue", field_type_t::u8, 2, 1, nullptr, nullptr, 0, nullptr, 1 },
	{ "Alpha", field_type_t::u8, 3, 1, nullptr, nullptr, 0, nullptr, 1 },
};

static const field_def_t indx_fields[] = {
	{ "Index", field_type_t::u32, 0, 4, nullptr, nullptr, 0, nullptr },
};

static const char * const armo_part_names[] = { "Head",           "Hair",
	                                            "Neck",           "Cuirass",
	                                            "Groin",          "Skirt",
	                                            "Right Hand",     "Left Hand",
	                                            "Right Wrist",    "Left Wrist",
	                                            "Shield",         "Right Forearm",
	                                            "Left Forearm",   "Right Upper Arm",
	                                            "Left Upper Arm", "Right Foot",
	                                            "Left Foot",      "Right Ankle",
	                                            "Left Ankle",     "Right Knee",
	                                            "Left Knee",      "Right Upper Leg",
	                                            "Left Upper Leg", "Right Pauldron",
	                                            "Left Pauldron",  "Weapon",
	                                            "Tail",           nullptr };

static const field_def_t armo_indx_fields[] = {
	{ "Part", field_type_t::enum_u8, 0, 1, armo_part_names, nullptr, 0, nullptr },
};

static const field_def_t text_fields[] = {
	{ "Text", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t name_string_fields[] = {
	{ "ID", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t fnam_string_fields[] = {
	{ "Name", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t modl_string_fields[] = {
	{ "Model", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t itex_string_fields[] = {
	{ "Icon", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t desc_string_fields[] = {
	{ "Description", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t scri_string_fields[] = {
	{ "Script", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ai_cndt_fields[] = {
	{ "Cell", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};
static const field_def_t dnam_string_fields[] = {
	{ "Destination", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t anam_string_fields[] = {
	{ "Owner", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t bnam_string_fields[] = {
	{ "Script Text", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t onam_string_fields[] = {
	{ "Actor", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cnam_string_fields[] = {
	{ "Class", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t knam_string_fields[] = {
	{ "Key", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t tnam_string_fields[] = {
	{ "Trap", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t inam_string_fields[] = {
	{ "Info ID", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t pnam_string_fields[] = {
	{ "Previous", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t sctx_string_fields[] = {
	{ "Source", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t rnam_string_fields[] = {
	{ "Race", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t snam_string_fields[] = {
	{ "Sound", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t npcs_string_fields[] = {
	{ "Spell", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const char * const quest_marker_names[] = { "No", "Yes", nullptr };

static const field_def_t quest_marker_fields[] = {
	{ "Value", field_type_t::enum_u8, 0, 1, quest_marker_names, nullptr, 0, nullptr },
};

static const field_def_t nnam_chance_fields[] = {
	{ "Value", field_type_t::u8, 0, 1, nullptr, nullptr, 0, nullptr },
};

static const field_def_t info_nnam_fields[] = {
	{ "Next Info", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t enam_name_string_fields[] = {
	{ "Enchantment", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t rgnn_string_fields[] = {
	{ "Region", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t ptex_string_fields[] = {
	{ "Particle Texture", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t cvfx_string_fields[] = {
	{ "Casting Visual", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t bvfx_string_fields[] = {
	{ "Bolt Visual", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t hvfx_string_fields[] = {
	{ "Hit Visual", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t avfx_string_fields[] = {
	{ "Area Visual", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t csnd_string_fields[] = {
	{ "Casting Sound", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t bsnd_string_fields[] = {
	{ "Bolt Sound", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t hsnd_string_fields[] = {
	{ "Hit Sound", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const field_def_t asnd_string_fields[] = {
	{ "Area Sound", field_type_t::string_var, 0, 0, nullptr, nullptr, 0, nullptr },
};

static const std::vector<sub_record_schema_t> & build_schemas()
{
	static const std::vector<sub_record_schema_t> schemas = {
		{ "TES3", "HEDR", 300, tes3_hedr_fields, ARRAY_COUNT(tes3_hedr_fields) },
		{ "TES3", "DATA", 8, tes3_data_fields, ARRAY_COUNT(tes3_data_fields) },
		{ "CELL", "DATA", 12, cell_data_exterior_fields, ARRAY_COUNT(cell_data_exterior_fields) },
		{ "CELL", "AMBI", 16, cell_ambi_fields, ARRAY_COUNT(cell_ambi_fields) },
		{ "*", "DODT", 24, cell_dodt_fields, ARRAY_COUNT(cell_dodt_fields) },
		{ "CELL", "DATA", 24, cell_ref_data_fields, ARRAY_COUNT(cell_ref_data_fields) },
		{ "NPC_", "FLAG", 4, npc_flag_fields, ARRAY_COUNT(npc_flag_fields) },
		{ "NPC_", "NPDT", 12, npc_npdt_12_fields, ARRAY_COUNT(npc_npdt_12_fields) },
		{ "NPC_", "NPDT", 52, npc_npdt_52_fields, ARRAY_COUNT(npc_npdt_52_fields) },
		{ "*", "AIDT", 12, npc_aidt_fields, ARRAY_COUNT(npc_aidt_fields) },
		{ "WEAP", "WPDT", 32, weap_wpdt_fields, ARRAY_COUNT(weap_wpdt_fields) },
		{ "ARMO", "AODT", 24, armo_aodt_fields, ARRAY_COUNT(armo_aodt_fields) },
		{ "ALCH", "ALDT", 12, alch_aldt_fields, ARRAY_COUNT(alch_aldt_fields) },
		{ "ENCH", "ENDT", 16, ench_endt_fields, ARRAY_COUNT(ench_endt_fields) },
		{ "SPEL", "ENAM", 24, enam_fields, ARRAY_COUNT(enam_fields) },
		{ "ENCH", "ENAM", 24, enam_fields, ARRAY_COUNT(enam_fields) },
		{ "ALCH", "ENAM", 24, enam_fields, ARRAY_COUNT(enam_fields) },
		{ "INGR", "ENAM", 24, enam_fields, ARRAY_COUNT(enam_fields) },
		{ "*", "NPCO", 36, npco_fields, ARRAY_COUNT(npco_fields) },
		{ "BOOK", "BKDT", 20, book_bkdt_fields, ARRAY_COUNT(book_bkdt_fields) },
		{ "CREA", "NPDT", 96, crea_npdt_fields, ARRAY_COUNT(crea_npdt_fields) },
		{ "CREA", "FLAG", 4, crea_flag_fields, ARRAY_COUNT(crea_flag_fields) },
		{ "CONT", "CNDT", 4, cont_cndt_fields, ARRAY_COUNT(cont_cndt_fields) },
		{ "CONT", "FLAG", 4, cont_flag_fields, ARRAY_COUNT(cont_flag_fields) },
		{ "FACT", "FADT", 240, fact_fadt_fields, ARRAY_COUNT(fact_fadt_fields) },
		{ "FACT", "RNAM", 32, fact_rnam_fields, ARRAY_COUNT(fact_rnam_fields) },
		{ "CLAS", "CLDT", 60, clas_cldt_fields, ARRAY_COUNT(clas_cldt_fields) },
		{ "RACE", "RADT", 140, race_radt_fields, ARRAY_COUNT(race_radt_fields) },
		{ "LEVI", "DATA", 4, levi_data_fields, ARRAY_COUNT(levi_data_fields) },
		{ "LEVC", "DATA", 4, levc_data_fields, ARRAY_COUNT(levc_data_fields) },
		{ "LEVI", "INTV", 2, levi_intv_fields, ARRAY_COUNT(levi_intv_fields) },
		{ "LEVC", "INTV", 2, levi_intv_fields, ARRAY_COUNT(levi_intv_fields) },
		{ "GMST", "STRV", 0, gmst_strv_fields, ARRAY_COUNT(gmst_strv_fields) },
		{ "GMST", "INTV", 4, gmst_intv_fields, ARRAY_COUNT(gmst_intv_fields) },
		{ "GMST", "FLTV", 4, gmst_fltv_fields, ARRAY_COUNT(gmst_fltv_fields) },
		{ "INFO", "DATA", 12, info_data_fields, ARRAY_COUNT(info_data_fields) },
		{ "INFO", "SCVR", 0, info_scvr_fields, ARRAY_COUNT(info_scvr_fields) },
		{ "REGN", "WEAT", 8, regn_weat_fields, ARRAY_COUNT(regn_weat_fields) },
		{ "REGN", "WEAT", 10, regn_weat_10_fields, ARRAY_COUNT(regn_weat_10_fields) },
		{ "SPEL", "SPDT", 12, spel_spdt_fields, ARRAY_COUNT(spel_spdt_fields) },
		{ "MGEF", "MEDT", 36, mgef_medt_fields, ARRAY_COUNT(mgef_medt_fields) },
		{ "SKIL", "SKDT", 24, skil_skdt_fields, ARRAY_COUNT(skil_skdt_fields) },
		{ "CLOT", "CTDT", 12, clot_ctdt_fields, ARRAY_COUNT(clot_ctdt_fields) },
		{ "LIGH", "LHDT", 24, ligh_lhdt_fields, ARRAY_COUNT(ligh_lhdt_fields) },
		{ "INGR", "IRDT", 56, ingr_irdt_fields, ARRAY_COUNT(ingr_irdt_fields) },
		{ "SCPT", "SCHD", 52, scpt_schd_fields, ARRAY_COUNT(scpt_schd_fields) },
		{ "MISC", "MCDT", 12, misc_mcdt_fields, ARRAY_COUNT(misc_mcdt_fields) },
		{ "APPA", "AADT", 16, appa_aadt_fields, ARRAY_COUNT(appa_aadt_fields) },
		{ "REPA", "RIDT", 16, repa_ridt_fields, ARRAY_COUNT(repa_ridt_fields) },
		{ "LOCK", "LKDT", 16, lock_lkdt_fields, ARRAY_COUNT(lock_lkdt_fields) },
		{ "PROB", "PBDT", 16, lock_lkdt_fields, ARRAY_COUNT(lock_lkdt_fields) },
		{ "BODY", "BYDT", 4, body_bydt_fields, ARRAY_COUNT(body_bydt_fields) },
		{ "*", "AI_W", 14, ai_w_fields, ARRAY_COUNT(ai_w_fields) },
		{ "*", "AI_T", 16, ai_t_fields, ARRAY_COUNT(ai_t_fields) },
		{ "*", "AI_F", 48, ai_f_fields, ARRAY_COUNT(ai_f_fields) },
		{ "*", "AI_E", 48, ai_f_fields, ARRAY_COUNT(ai_f_fields) },
		{ "*", "AI_A", 33, ai_a_fields, ARRAY_COUNT(ai_a_fields) },
		{ "DIAL", "DATA", 1, dial_data_fields, ARRAY_COUNT(dial_data_fields) },
		{ "*", "XSCL", 4, xscl_fields, ARRAY_COUNT(xscl_fields) },
		{ "*", "FRMR", 4, frmr_fields, ARRAY_COUNT(frmr_fields) },
		{ "CELL", "MVRF", 4, mvrf_fields, ARRAY_COUNT(mvrf_fields) },
		{ "CELL", "CNDT", 8, cell_cndt_grid_fields, ARRAY_COUNT(cell_cndt_grid_fields) },
		{ "CELL", "CNDT", 0, cell_cndt_fields, ARRAY_COUNT(cell_cndt_fields) },
		{ "NPC_", "CNDT", 0, ai_cndt_fields, ARRAY_COUNT(ai_cndt_fields) },
		{ "CREA", "CNDT", 0, ai_cndt_fields, ARRAY_COUNT(ai_cndt_fields) },
		{ "CELL", "WHGT", 4, whgt_fields, ARRAY_COUNT(whgt_fields) },
		{ "CELL", "NAM0", 4, nam0_fields, ARRAY_COUNT(nam0_fields) },
		{ "*", "INTV", 4, intv_4_fields, ARRAY_COUNT(intv_4_fields) },
		{ "SOUN", "DATA", 3, soun_data_fields, ARRAY_COUNT(soun_data_fields) },
		{ "PGRD", "DATA", 12, pgrd_data_fields, ARRAY_COUNT(pgrd_data_fields) },
		{ "PGRD", "PGRP", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "PGRD", "PGRC", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "SCPT", "SCVR", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "SCPT", "SCDT", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "REGN", "SNAM", 33, regn_snam_fields, ARRAY_COUNT(regn_snam_fields) },
		{ "REGN", "CNAM", 4, regn_cnam_fields, ARRAY_COUNT(regn_cnam_fields) },
		{ "*", "INDX", 4, indx_fields, ARRAY_COUNT(indx_fields) },
		{ "*", "INDX", 1, armo_indx_fields, ARRAY_COUNT(armo_indx_fields) },
		{ "ARMO", "INDX", 1, armo_indx_fields, ARRAY_COUNT(armo_indx_fields) },
		{ "CLOT", "INDX", 1, armo_indx_fields, ARRAY_COUNT(armo_indx_fields) },
		{ "BOOK", "TEXT", 0, text_fields, ARRAY_COUNT(text_fields) },
		{ "ALCH", "TEXT", 0, text_fields, ARRAY_COUNT(text_fields) },
		{ "ARMO", "ENAM", 0, enam_name_string_fields, ARRAY_COUNT(enam_name_string_fields) },
		{ "BOOK", "ENAM", 0, enam_name_string_fields, ARRAY_COUNT(enam_name_string_fields) },
		{ "CLOT", "ENAM", 0, enam_name_string_fields, ARRAY_COUNT(enam_name_string_fields) },
		{ "MISC", "ENAM", 0, enam_name_string_fields, ARRAY_COUNT(enam_name_string_fields) },
		{ "WEAP", "ENAM", 0, enam_name_string_fields, ARRAY_COUNT(enam_name_string_fields) },
		{ "CELL", "RGNN", 0, rgnn_string_fields, ARRAY_COUNT(rgnn_string_fields) },
		{ "MGEF", "PTEX", 0, ptex_string_fields, ARRAY_COUNT(ptex_string_fields) },
		{ "MGEF", "CVFX", 0, cvfx_string_fields, ARRAY_COUNT(cvfx_string_fields) },
		{ "MGEF", "BVFX", 0, bvfx_string_fields, ARRAY_COUNT(bvfx_string_fields) },
		{ "MGEF", "HVFX", 0, hvfx_string_fields, ARRAY_COUNT(hvfx_string_fields) },
		{ "MGEF", "AVFX", 0, avfx_string_fields, ARRAY_COUNT(avfx_string_fields) },
		{ "MGEF", "CSND", 0, csnd_string_fields, ARRAY_COUNT(csnd_string_fields) },
		{ "MGEF", "BSND", 0, bsnd_string_fields, ARRAY_COUNT(bsnd_string_fields) },
		{ "MGEF", "HSND", 0, hsnd_string_fields, ARRAY_COUNT(hsnd_string_fields) },
		{ "MGEF", "ASND", 0, asnd_string_fields, ARRAY_COUNT(asnd_string_fields) },
		{ "*", "NAME", 0, name_string_fields, ARRAY_COUNT(name_string_fields) },
		{ "*", "FNAM", 0, fnam_string_fields, ARRAY_COUNT(fnam_string_fields) },
		{ "*", "MODL", 0, modl_string_fields, ARRAY_COUNT(modl_string_fields) },
		{ "*", "ITEX", 0, itex_string_fields, ARRAY_COUNT(itex_string_fields) },
		{ "*", "DESC", 0, desc_string_fields, ARRAY_COUNT(desc_string_fields) },
		{ "*", "SCRI", 0, scri_string_fields, ARRAY_COUNT(scri_string_fields) },
		{ "*", "DNAM", 0, dnam_string_fields, ARRAY_COUNT(dnam_string_fields) },
		{ "*", "ANAM", 0, anam_string_fields, ARRAY_COUNT(anam_string_fields) },
		{ "*", "BNAM", 0, bnam_string_fields, ARRAY_COUNT(bnam_string_fields) },
		{ "*", "ONAM", 0, onam_string_fields, ARRAY_COUNT(onam_string_fields) },
		{ "*", "CNAM", 0, cnam_string_fields, ARRAY_COUNT(cnam_string_fields) },
		{ "*", "KNAM", 0, knam_string_fields, ARRAY_COUNT(knam_string_fields) },
		{ "*", "TNAM", 0, tnam_string_fields, ARRAY_COUNT(tnam_string_fields) },
		{ "*", "INAM", 0, inam_string_fields, ARRAY_COUNT(inam_string_fields) },
		{ "*", "PNAM", 0, pnam_string_fields, ARRAY_COUNT(pnam_string_fields) },
		{ "*", "SCTX", 0, sctx_string_fields, ARRAY_COUNT(sctx_string_fields) },
		{ "*", "RNAM", 0, rnam_string_fields, ARRAY_COUNT(rnam_string_fields) },
		{ "*", "SNAM", 0, snam_string_fields, ARRAY_COUNT(snam_string_fields) },
		{ "*", "NPCS", 0, npcs_string_fields, ARRAY_COUNT(npcs_string_fields) },
		{ "*", "QSTN", 1, quest_marker_fields, ARRAY_COUNT(quest_marker_fields) },
		{ "*", "QSTF", 1, quest_marker_fields, ARRAY_COUNT(quest_marker_fields) },
		{ "*", "QSTR", 1, quest_marker_fields, ARRAY_COUNT(quest_marker_fields) },
		{ "LEVC", "NNAM", 1, nnam_chance_fields, ARRAY_COUNT(nnam_chance_fields) },
		{ "LEVI", "NNAM", 1, nnam_chance_fields, ARRAY_COUNT(nnam_chance_fields) },
		{ "INFO", "NNAM", 0, info_nnam_fields, ARRAY_COUNT(info_nnam_fields) },
		{ "CELL", "NAM5", 4, cell_nam5_fields, ARRAY_COUNT(cell_nam5_fields) },
		{ "CELL", "FLTV", 4, cell_fltv_fields, ARRAY_COUNT(cell_fltv_fields) },
		{ "CELL", "NAM9", 4, cell_nam9_fields, ARRAY_COUNT(cell_nam9_fields) },
		{ "CELL", "UNAM", 1, cell_unam_fields, ARRAY_COUNT(cell_unam_fields) },
		{ "CELL", "XSOL", 0, cell_xsol_fields, ARRAY_COUNT(cell_xsol_fields) },
		{ "CELL", "XCHG", 4, cell_xchg_fields, ARRAY_COUNT(cell_xchg_fields) },
		{ "GLOB", "FNAM", 0, glob_fnam_fields, ARRAY_COUNT(glob_fnam_fields) },
		{ "GLOB", "FLTV", 4, glob_fltv_fields, ARRAY_COUNT(glob_fltv_fields) },
		{ "SNDG", "DATA", 4, sndg_data_fields, ARRAY_COUNT(sndg_data_fields) },
		{ "SSCR", "DATA", 0, sscr_data_fields, ARRAY_COUNT(sscr_data_fields) },
		{ "LTEX", "INTV", 4, ltex_intv_fields, ARRAY_COUNT(ltex_intv_fields) },
		{ "LTEX", "DATA", 0, ltex_data_fields, ARRAY_COUNT(ltex_data_fields) },
		{ "LAND", "DATA", 4, land_data_fields, ARRAY_COUNT(land_data_fields) },
		{ "LAND", "INTV", 8, land_intv_fields, ARRAY_COUNT(land_intv_fields) },
		{ "LAND", "VNML", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "LAND", "VHGT", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "LAND", "WNAM", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "LAND", "VCLR", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "LAND", "VTEX", 0, land_binary_fields, ARRAY_COUNT(land_binary_fields) },
		{ "*", "FLTV", 4, fltv_4_fields, ARRAY_COUNT(fltv_4_fields) },
	};
	return schemas;
}

static const sub_record_schema_t * match_schema(
    const std::string & record_type,
    const std::string & sub_type,
    size_t data_size,
    bool require_specific_parent)
{
	const auto & schemas = build_schemas();
	for (const auto & s : schemas)
	{
		if (s.sub_type != sub_type)
			continue;

		const bool is_wildcard = std::strcmp(s.parent_type, "*") == 0;

		if (require_specific_parent && is_wildcard)
			continue;

		if (!is_wildcard && s.parent_type != record_type)
			continue;

		if (s.expected_size != 0 && s.expected_size != data_size)
			continue;

		return &s;
	}
	return nullptr;
}

const sub_record_schema_t * find_schema(const std::string & record_type, const std::string & sub_type, size_t data_size)
{
	if (const auto * specific = match_schema(record_type, sub_type, data_size, true))
		return specific;

	return match_schema(record_type, sub_type, data_size, false);
}

const sub_record_schema_t * find_largest_schema(const std::string & record_type, const std::string & sub_type)
{
	const auto & schemas = build_schemas();
	const sub_record_schema_t * largest = nullptr;

	for (const auto & candidate : schemas)
	{
		if (candidate.sub_type != sub_type)
			continue;

		if (std::strcmp(candidate.parent_type, "*") != 0 && candidate.parent_type != record_type)
			continue;

		if (largest == nullptr)
		{
			largest = &candidate;
			continue;
		}

		const bool candidate_specific = std::strcmp(candidate.parent_type, "*") != 0;
		const bool largest_specific = std::strcmp(largest->parent_type, "*") != 0;

		if (candidate_specific != largest_specific)
		{
			if (candidate_specific)
				largest = &candidate;

			continue;
		}

		if (candidate.expected_size > largest->expected_size)
			largest = &candidate;
	}

	return largest;
}

const sub_record_schema_t * find_cell_data_schema(const char * data, size_t data_size)
{
	constexpr size_t cell_data_size = 12;
	constexpr size_t cell_flags_size = 4;
	constexpr uint32_t cell_flag_interior = 0x01;

	if (data == nullptr || data_size != cell_data_size)
		return nullptr;

	static const sub_record_schema_t exterior_schema {
		"CELL", "DATA", cell_data_size, cell_data_exterior_fields, ARRAY_COUNT(cell_data_exterior_fields)
	};
	static const sub_record_schema_t interior_schema {
		"CELL", "DATA", cell_data_size, cell_data_interior_fields, ARRAY_COUNT(cell_data_interior_fields)
	};

	uint32_t flags = 0;
	std::memcpy(&flags, data, cell_flags_size);

	return (flags & cell_flag_interior) ? &interior_schema : &exterior_schema;
}

bool has_content_dependent_schema(const std::string & record_type, const std::string & sub_type)
{
	return record_type == "CELL" && sub_type == "DATA";
}

const sub_record_schema_t * content_dependent_schema(
    const std::string & record_type,
    const std::string & sub_type,
    const char * data,
    size_t data_size)
{
	if (!has_content_dependent_schema(record_type, sub_type))
		return nullptr;

	return find_cell_data_schema(data, data_size);
}

const field_def_t * find_field_by_name(const sub_record_schema_t & schema, const char * field_name)
{
	for (size_t field_index = 0; field_index < schema.field_count; ++field_index)
	{
		if (std::strcmp(schema.fields[field_index].name, field_name) == 0)
			return &schema.fields[field_index];
	}

	return nullptr;
}

const std::vector<sub_record_schema_t> & all_schemas()
{
	return build_schemas();
}

static const std::map<std::string, std::vector<record_sub_record_t>> & build_compositions()
{
	constexpr auto single = sub_record_kind_t::single_value;
	constexpr auto multi = sub_record_kind_t::multi_value;
	constexpr auto list = sub_record_kind_t::repeatable;

	static const std::map<std::string, std::vector<record_sub_record_t>> compositions = {
		{ "DOOR",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "SCRI", "Script", single },
		    { "SNAM", "Open Sound", single },
		    { "ANAM", "Close Sound", single } } },
		{ "ACTI",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "SCRI", "Script", single } } },
		{ "ALCH",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "TEXT", "Icon", single },
		    { "SCRI", "Script", single },
		    { "FNAM", "Name", single },
		    { "ALDT", "Data", multi },
		    { "ENAM", "Effect", list } } },
		{ "APPA",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "AADT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "ARMO",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "SCRI", "Script", single },
		    { "AODT", "Data", multi },
		    { "ITEX", "Icon", single },
		    { "INDX", "Armor Index", list },
		    { "BNAM", "Male Part", list },
		    { "CNAM", "Female Part", list },
		    { "ENAM", "Enchantment", single } } },
		{ "BODY",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Race", single },
		    { "BYDT", "Data", multi } } },
		{ "BOOK",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "BKDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single },
		    { "TEXT", "Text", single },
		    { "ENAM", "Enchantment", single } } },
		{ "BSGN",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "TNAM", "Texture", single },
		    { "DESC", "Description", single },
		    { "NPCS", "Power", list } } },
		{ "CLAS",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "CLDT", "Data", multi },
		    { "DESC", "Description", single } } },
		{ "CLOT",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "CTDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single },
		    { "INDX", "Clothing Index", list },
		    { "BNAM", "Male Part", list },
		    { "CNAM", "Female Part", list },
		    { "ENAM", "Enchantment", single } } },
		{ "CONT",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "CNDT", "Weight", single },
		    { "FLAG", "Flags", multi },
		    { "SCRI", "Script", single },
		    { "NPCO", "Item", list } } },
		{ "CREA",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "CNAM", "Original", single },
		    { "FNAM", "Name", single },
		    { "SCRI", "Script", single },
		    { "NPDT", "Data", multi },
		    { "FLAG", "Flags", multi },
		    { "XSCL", "Scale", single },
		    { "NPCO", "Item", list },
		    { "NPCS", "Spell", list },
		    { "AIDT", "AI Data", multi },
		    { "DODT", "Travel Destination", list },
		    { "DNAM", "Destination Cell", list, "DODT" },
		    { "AI_W", "AI Wander", list },
		    { "AI_T", "AI Travel", list, "AI_W" },
		    { "AI_F", "AI Follow", list, "AI_W" },
		    { "AI_E", "AI Escort", list, "AI_W" },
		    { "AI_A", "AI Activate", list, "AI_W" },
		    { "CNDT", "AI Package Cell", list, "AI_W" } } },
		{ "ENCH", { { "NAME", "ID", single }, { "ENDT", "Data", multi }, { "ENAM", "Effect", list } } },
		{ "GLOB", { { "NAME", "ID", single }, { "FNAM", "Type", single }, { "FLTV", "Value", single } } },
		{ "GMST",
		  { { "NAME", "ID", single },
		    { "STRV", "Value", single },
		    { "INTV", "Value", single },
		    { "FLTV", "Value", single } } },
		{ "INGR",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "IRDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "LIGH",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "ITEX", "Icon", single },
		    { "LHDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "SNAM", "Sound", single } } },
		{ "LOCK",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "LKDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "MISC",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "MCDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "MGEF",
		  { { "INDX", "Effect Index", single },
		    { "MEDT", "Data", multi },
		    { "ITEX", "Icon", single },
		    { "PTEX", "Particle Texture", single },
		    { "BSND", "Bolt Sound", single },
		    { "CSND", "Cast Sound", single },
		    { "HSND", "Hit Sound", single },
		    { "ASND", "Area Sound", single },
		    { "CVFX", "Cast VFX", single },
		    { "BVFX", "Bolt VFX", single },
		    { "HVFX", "Hit VFX", single },
		    { "AVFX", "Area VFX", single },
		    { "DESC", "Description", single } } },
		{ "NPC_",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "RNAM", "Race", single },
		    { "CNAM", "Class", single },
		    { "ANAM", "Faction", single },
		    { "BNAM", "Head", single },
		    { "KNAM", "Hair", single },
		    { "SCRI", "Script", single },
		    { "NPDT", "Data", multi },
		    { "FLAG", "Flags", multi },
		    { "NPCO", "Item", list },
		    { "NPCS", "Spell", list },
		    { "AIDT", "AI Data", multi },
		    { "DODT", "Travel Destination", list },
		    { "DNAM", "Destination Cell", list, "DODT" },
		    { "AI_W", "AI Wander", list },
		    { "AI_T", "AI Travel", list, "AI_W" },
		    { "AI_F", "AI Follow", list, "AI_W" },
		    { "AI_E", "AI Escort", list, "AI_W" },
		    { "AI_A", "AI Activate", list, "AI_W" },
		    { "CNDT", "AI Package Cell", list, "AI_W" } } },
		{ "PROB",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "PBDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "RACE",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "RADT", "Data", multi },
		    { "NPCS", "Power", list },
		    { "DESC", "Description", single } } },
		{ "REPA",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "RIDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single } } },
		{ "SKIL", { { "INDX", "Skill Index", single }, { "SKDT", "Data", multi }, { "DESC", "Description", single } } },
		{ "SPEL",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "SPDT", "Data", multi },
		    { "ENAM", "Effect", list } } },
		{ "SSCR", { { "NAME", "ID", single }, { "DATA", "Data", single } } },
		{ "STAT", { { "NAME", "ID", single }, { "MODL", "Model", single } } },
		{ "WEAP",
		  { { "NAME", "ID", single },
		    { "MODL", "Model", single },
		    { "FNAM", "Name", single },
		    { "WPDT", "Data", multi },
		    { "SCRI", "Script", single },
		    { "ITEX", "Icon", single },
		    { "ENAM", "Enchantment", single } } },
		{ "SNDG",
		  { { "NAME", "ID", single },
		    { "DATA", "Sound Type", single },
		    { "CNAM", "Creature", single },
		    { "SNAM", "Sound", single } } },
		{ "SOUN", { { "NAME", "ID", single }, { "FNAM", "Sound File", single }, { "DATA", "Data", multi } } },
		{ "DIAL", { { "NAME", "ID", single }, { "DATA", "Type", single } } },
		{ "INFO",
		  { { "INAM", "Info ID", single },
		    { "PNAM", "Previous", single },
		    { "NNAM", "Next", single },
		    { "DATA", "Data", multi },
		    { "ONAM", "Actor", single },
		    { "RNAM", "Race", single },
		    { "CNAM", "Class", single },
		    { "FNAM", "Faction", single },
		    { "ANAM", "Cell", single },
		    { "DNAM", "PC Faction", single },
		    { "SNAM", "Sound", single },
		    { "NAME", "Response", single },
		    { "SCVR", "Condition", list },
		    { "INTV", "Comparison Value", single },
		    { "FLTV", "Comparison Value", single },
		    { "BNAM", "Result Script", single },
		    { "QSTN", "Quest Name", single },
		    { "QSTF", "Quest Finished", single },
		    { "QSTR", "Quest Restart", single } } },
		{ "FACT",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "RNAM", "Rank Name", list },
		    { "FADT", "Data", multi },
		    { "ANAM", "Reaction Faction", list },
		    { "INTV", "Reaction Value", list } } },
		{ "LEVI",
		  { { "NAME", "ID", single },
		    { "DATA", "Flags", multi },
		    { "NNAM", "Chance None", single },
		    { "INDX", "Count", single },
		    { "INAM", "Item", list },
		    { "INTV", "PC Level", list } } },
		{ "LEVC",
		  { { "NAME", "ID", single },
		    { "DATA", "Flags", multi },
		    { "NNAM", "Chance None", single },
		    { "INDX", "Count", single },
		    { "CNAM", "Creature", list },
		    { "INTV", "PC Level", list } } },
		{ "REGN",
		  { { "NAME", "ID", single },
		    { "FNAM", "Name", single },
		    { "WEAT", "Weather", multi },
		    { "BNAM", "Sleep Creature", single },
		    { "CNAM", "Map Color", single },
		    { "SNAM", "Sound", list } } },
		{ "SCPT",
		  { { "SCHD", "Header", multi },
		    { "SCVR", "Variables", single },
		    { "SCDT", "Bytecode", single },
		    { "SCTX", "Script Source", single } } },
		{ "PGRD",
		  { { "NAME", "Cell", single },
		    { "DATA", "Data", multi },
		    { "PGRP", "Points", single },
		    { "PGRC", "Connections", single } } },
		{ "LAND",
		  { { "INTV", "Grid", multi },
		    { "DATA", "Flags", multi },
		    { "VNML", "Normals", single },
		    { "VHGT", "Heights", single },
		    { "WNAM", "Map LOD", single },
		    { "VCLR", "Colors", single },
		    { "VTEX", "Textures", single } } },
		{ "CELL",
		  { { "NAME", "ID", single },
		    { "DATA", "Data", multi },
		    { "INTV", "Water Level", single },
		    { "WHGT", "Water Height", single },
		    { "AMBI", "Ambient", multi },
		    { "RGNN", "Region", single },
		    { "NAM5", "Map Color", multi },
		    { "NAM0", "Ref Count", single } } },
		{ "CELL@ref",
		  { { "FRMR", "Object Reference", list },
		    { "NAME", "Object ID", single },
		    { "UNAM", "Blocked", single },
		    { "XSCL", "Scale", single },
		    { "ANAM", "Owner", single },
		    { "BNAM", "Global Variable", single },
		    { "XSOL", "Soul", single },
		    { "CNAM", "Faction", single },
		    { "INDX", "Faction Rank", single },
		    { "XCHG", "Enchant Charge", single },
		    { "INTV", "Uses", single },
		    { "NAM9", "Count", single },
		    { "DODT", "Door Destination", single },
		    { "DNAM", "Destination Cell", single },
		    { "FLTV", "Lock Level", single },
		    { "KNAM", "Key", single },
		    { "TNAM", "Trap", single },
		    { "DATA", "Position", multi },
		    { "MVRF", "Moved Reference", single },
		    { "CNDT", "Moved Destination", single } } },
		{ "LTEX", { { "NAME", "ID", single }, { "INTV", "Index", single }, { "DATA", "Texture", single } } },
	};

	return compositions;
}

const std::vector<record_sub_record_t> & record_composition(const std::string & record_type)
{
	static const std::vector<record_sub_record_t> empty;

	const auto & compositions = build_compositions();
	const auto it_record = compositions.find(record_type);
	if (it_record == compositions.end())
		return empty;

	return it_record->second;
}

const char * effect_name_by_index(int index)
{
	if (index < 0)
		return nullptr;

	int count = 0;
	while (effect_names[count])
		++count;

	if (index >= count)
		return nullptr;

	return effect_names[index];
}

const char * skill_name_by_index(int index)
{
	if (index < 0)
		return nullptr;

	int count = 0;
	while (skill_names[count])
		++count;

	if (index >= count)
		return nullptr;

	return skill_names[index];
}
