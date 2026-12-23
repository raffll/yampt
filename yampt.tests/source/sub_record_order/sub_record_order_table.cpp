#include "sub_record_order/sub_record_order_table.hpp"

namespace sub_record_order {
namespace {
const std::vector<record_order_t> record_orders = {
	{ "ACTI",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "ALCH",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "TEXT" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ALDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ENAM" }, occurrence_t::optional_repeats, bound_group_t::effect_list, false },
	  } },
	{ "APPA",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "AADT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "ARMO",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "AODT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "INDX" }, occurrence_t::optional_repeats, bound_group_t::armor_part, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::armor_part, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::armor_part, false },
	    { { "ENAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "BODY",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "BYDT" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "BOOK",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "BKDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "TEXT" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ENAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "BSGN",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "TNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DESC" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NPCS" }, occurrence_t::optional_repeats, bound_group_t::spell_list, false },
	  } },
	{ "CELL",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INTV" }, occurrence_t::optional, bound_group_t::water_level, true },
	    { { "WHGT" }, occurrence_t::optional, bound_group_t::water_level, true },
	    { { "AMBI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RGNN" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NAM5" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NAM0" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "CELL@ref",
	  {
	    { { "MVRF" }, occurrence_t::optional, bound_group_t::moved_reference, false },
	    { { "CNDT" }, occurrence_t::optional, bound_group_t::moved_reference, false },
	    { { "FRMR" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "UNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "XSCL" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ANAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::owner_faction, false },
	    { { "INDX" }, occurrence_t::optional, bound_group_t::owner_faction, false },
	    { { "XSOL" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "XCHG" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "INTV" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NAM9" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DODT" }, occurrence_t::optional, bound_group_t::teleport, false },
	    { { "DNAM" }, occurrence_t::optional, bound_group_t::teleport, false },
	    { { "FLTV" }, occurrence_t::optional, bound_group_t::lock, false },
	    { { "KNAM" }, occurrence_t::optional, bound_group_t::lock, false },
	    { { "TNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DELE" }, occurrence_t::optional, bound_group_t::deletion, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NAM0" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "CLAS",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CLDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DESC" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "CLOT",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CTDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INDX" }, occurrence_t::optional_repeats, bound_group_t::clothing_part, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::clothing_part, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::clothing_part, false },
	    { { "ENAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "CONT",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CNDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FLAG" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NPCO" }, occurrence_t::optional_repeats, bound_group_t::inventory, false },
	  } },
	{ "CREA",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NPDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FLAG" }, occurrence_t::required, bound_group_t::none, false },
	    { { "XSCL" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NPCO" }, occurrence_t::optional_repeats, bound_group_t::inventory, false },
	    { { "NPCS" }, occurrence_t::optional_repeats, bound_group_t::spell_list, false },
	    { { "AIDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DODT" }, occurrence_t::optional_repeats, bound_group_t::travel_service, false },
	    { { "DNAM" }, occurrence_t::optional, bound_group_t::travel_service, false },
	    { { "AI_W", "AI_T", "AI_F", "AI_E", "AI_A" }, occurrence_t::optional_repeats, bound_group_t::ai_package_list, false },
	    { { "CNDT" }, occurrence_t::optional, bound_group_t::ai_package_list, false },
	  } },
	{ "DIAL",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "DOOR",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ANAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "ENCH",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ENDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ENAM" }, occurrence_t::optional_repeats, bound_group_t::effect_list, false },
	  } },
	{ "FACT",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RNAM" }, occurrence_t::optional_repeats, bound_group_t::rank_list, false },
	    { { "FADT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ANAM" }, occurrence_t::optional_repeats, bound_group_t::reaction, false },
	    { { "INTV" }, occurrence_t::optional_repeats, bound_group_t::reaction, false },
	  } },
	{ "GLOB",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FLTV" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "GMST",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "STRV" }, occurrence_t::optional, bound_group_t::value, true },
	    { { "INTV" }, occurrence_t::optional, bound_group_t::value, true },
	    { { "FLTV" }, occurrence_t::optional, bound_group_t::value, true },
	  } },
	{ "INFO",
	  {
	    { { "INAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "PNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ONAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ANAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NAME" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCVR" }, occurrence_t::optional_repeats, bound_group_t::condition, false },
	    { { "INTV" }, occurrence_t::optional, bound_group_t::condition, false },
	    { { "FLTV" }, occurrence_t::optional, bound_group_t::condition, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "QSTN", "QSTF", "QSTR" }, occurrence_t::optional, bound_group_t::journal_flag, true },
	  } },
	{ "INGR",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "IRDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "LAND",
	  {
	    { { "INTV" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "VNML" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "VHGT" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "WNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "VCLR" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "VTEX" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "LEVC",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INDX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::optional_repeats, bound_group_t::list_entry, false },
	    { { "INTV" }, occurrence_t::optional_repeats, bound_group_t::list_entry, false },
	  } },
	{ "LEVI",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INDX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INAM" }, occurrence_t::optional_repeats, bound_group_t::list_entry, false },
	    { { "INTV" }, occurrence_t::optional_repeats, bound_group_t::list_entry, false },
	  } },
	{ "LIGH",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "LHDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SNAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "LOCK",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "LKDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "LTEX",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "INTV" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "MGEF",
	  {
	    { { "INDX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MEDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "PTEX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "BSND" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CSND" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "HSND" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ASND" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CVFX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "BVFX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "HVFX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "AVFX" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DESC" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "MISC",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "MCDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "NPC_",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ANAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "BNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "KNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "NPDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FLAG" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NPCO" }, occurrence_t::optional_repeats, bound_group_t::inventory, false },
	    { { "NPCS" }, occurrence_t::optional_repeats, bound_group_t::spell_list, false },
	    { { "AIDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DODT" }, occurrence_t::optional_repeats, bound_group_t::travel_service, false },
	    { { "DNAM" }, occurrence_t::optional, bound_group_t::travel_service, false },
	    { { "AI_W", "AI_T", "AI_F", "AI_E", "AI_A" }, occurrence_t::optional_repeats, bound_group_t::ai_package_list, false },
	    { { "CNDT" }, occurrence_t::optional, bound_group_t::ai_package_list, false },
	  } },
	{ "PGRD",
	  {
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "PGRP" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "PGRC" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "PROB",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "PBDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "RACE",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RADT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NPCS" }, occurrence_t::optional_repeats, bound_group_t::spell_list, false },
	    { { "DESC" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "REGN",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "WEAT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "BNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SNAM" }, occurrence_t::optional_repeats, bound_group_t::sound_list, false },
	  } },
	{ "REPA",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "RIDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "SCPT",
	  {
	    { { "SCHD" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCVR" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SCDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCTX" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "SKIL",
	  {
	    { { "INDX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SKDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DESC" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "SNDG",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "CNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SNAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
	{ "SOUN",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "SPEL",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "SPDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ENAM" }, occurrence_t::optional_repeats, bound_group_t::effect_list, false },
	  } },
	{ "SSCR",
	  {
	    { { "DATA" }, occurrence_t::required, bound_group_t::none, false },
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "STAT",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	  } },
	{ "TES3",
	  {
	    { { "HEDR" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MAST" }, occurrence_t::optional_repeats, bound_group_t::master, false },
	    { { "DATA" }, occurrence_t::optional_repeats, bound_group_t::master, false },
	  } },
	{ "WEAP",
	  {
	    { { "NAME" }, occurrence_t::required, bound_group_t::none, false },
	    { { "MODL" }, occurrence_t::required, bound_group_t::none, false },
	    { { "FNAM" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "WPDT" }, occurrence_t::required, bound_group_t::none, false },
	    { { "SCRI" }, occurrence_t::optional, bound_group_t::none, false },
	    { { "ITEX" }, occurrence_t::required, bound_group_t::none, false },
	    { { "ENAM" }, occurrence_t::optional, bound_group_t::none, false },
	  } },
};
} // namespace

const std::vector<record_order_t> & all_record_orders()
{
	return record_orders;
}

const record_order_t * find_record_order(std::string_view record_type)
{
	for (const auto & order : record_orders)
	{
		if (order.record_type == record_type)
			return &order;
	}
	return nullptr;
}

int find_row_position(const record_order_t & order, std::string_view sub_type)
{
	for (size_t position = 0; position < order.rows.size(); ++position)
	{
		for (const auto & row_sub_type : order.rows[position].sub_types)
		{
			if (row_sub_type == sub_type)
				return static_cast<int>(position);
		}
	}
	return -1;
}

bool is_repeating(occurrence_t occurrence)
{
	return occurrence == occurrence_t::repeats || occurrence == occurrence_t::optional_repeats;
}

bool is_unit_repeating(const record_order_t & order, size_t row_position)
{
	const auto & row = order.rows[row_position];
	if (is_repeating(row.occurrence))
		return true;

	if (row.group == bound_group_t::none || row.one_of)
		return false;

	for (const auto & other_row : order.rows)
	{
		if (other_row.group == row.group && is_repeating(other_row.occurrence))
			return true;
	}
	return false;
}

} // namespace sub_record_order
