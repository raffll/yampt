#pragma once
#include <string>

class settings_store_t;

struct editor_settings_t
{
int display_codepage = 0;
std::string merge_excludes;
bool merge_fog_fix_enabled = false;
bool merge_summon_fix_enabled = false;
bool merge_cell_name_fix_enabled = false;
std::string output_dir_folder;
std::string output_dir_mo2;
std::string output_dir_openmw;
bool clean_evil_gmst_enabled = false;
bool clean_junk_cell_enabled = false;
bool clean_update_master_sizes = false;
bool clean_update_version = false;
};

namespace editor_settings {

editor_settings_t read(const settings_store_t & store);

} // namespace editor_settings
