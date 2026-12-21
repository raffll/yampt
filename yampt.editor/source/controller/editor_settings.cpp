#include "editor_settings.hpp"
#include <settings_store.hpp>

namespace editor_settings {

editor_settings_t read(const settings_store_t & store)
{
editor_settings_t values;
values.display_codepage = store.display_codepage();
values.merge_excludes = store.merge_excludes();
values.merge_fog_fix_enabled = store.merge_fog_fix_enabled();
values.merge_summon_fix_enabled = store.merge_summon_fix_enabled();
values.merge_cell_name_fix_enabled = store.merge_cell_name_fix_enabled();
values.output_dir_folder = store.output_dir_folder();
values.output_dir_mo2 = store.output_dir_mo2();
values.output_dir_openmw = store.output_dir_openmw();
values.clean_evil_gmst_enabled = store.clean_evil_gmst_enabled();
values.clean_junk_cell_enabled = store.clean_junk_cell_enabled();
values.clean_update_master_sizes = store.clean_update_master_sizes();
values.clean_update_version = store.clean_update_version();
return values;
}

} // namespace editor_settings
