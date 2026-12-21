"""Shared synthetic plugin set of the common-path yEditor end-to-end scripts (library, no real game file).
Three plugins, load order by file time: Base.esm (NPCs guard, merchant and trader), Mod_A.esp (guard Level 6, trader
Level 7, new NPC scout) and Mod_B.esp (guard Strength 60 and name "Guard Captain", trader Strength 55, merchant
unchanged). guard and trader conflict, merchant is identical in two plugins, scout exists in one plugin only. Also reads an NPC back from a saved plugin.
"""
import os
from yeditor_actions import step_error_t
import qa_plugin_reader
from synthetic_plugins import npc_stats, plugin_bytes, write_plugins
base_name = "Base.esm"
mod_a_name = "Mod_A.esp"
mod_b_name = "Mod_B.esp"
patch_name = "Merged Patch.esp"
npc_row = r"^(\[Excluded\] )?(\[Locked\] )?%s$"
npc_group = r"^NPC \[\d+\]$"
base_age_seconds = 3600
step_seconds = 300
npdt_level_offset = 0
npdt_strength_offset = 2
guard_base = ("guard", "Guard", 5, 50)
merchant_base = ("merchant", "Merchant", 3, 40)
trader_base = ("trader", "Trader", 4, 45)
scout_mod_a = ("scout", "Scout", 2, 30)
def base_records():
    return [npc_stats(*guard_base), npc_stats(*merchant_base), npc_stats(*trader_base)]
def mod_a_records():
    return [npc_stats("guard", "Guard", 6, 50), npc_stats(*scout_mod_a), npc_stats("trader", "Trader", 7, 45)]
def mod_b_records():
    return [npc_stats("guard", "Guard Captain", 5, 60), npc_stats(*merchant_base), npc_stats("trader", "Trader", 4, 55)]
def write_common_plugins(folder, extra_plugins=()):
    """Base.esm, Mod_A.esp and Mod_B.esp (in that load order) plus extra (file name, bytes) pairs after them."""
    plugins = [(base_name, plugin_bytes([], base_records())),
               (mod_a_name, plugin_bytes([base_name], mod_a_records())),
               (mod_b_name, plugin_bytes([base_name], mod_b_records()))]
    plugins += list(extra_plugins)
    write_plugins(folder, [(file_name, content, base_age_seconds - index * step_seconds)
                           for index, (file_name, content) in enumerate(plugins)])
def read_npc(plugin_path, npc_id):
    """{"name", "level", "strength", "subs": [sub types]} of the NPC `npc_id`, or None when the plugin lacks it."""
    for record in qa_plugin_reader.find_records(qa_plugin_reader.read_plugin(plugin_path), "NPC_"):
        if qa_plugin_reader.record_name(record) != npc_id:
            continue

        stats = qa_plugin_reader.first_sub(record, "NPDT")
        name = qa_plugin_reader.first_sub(record, "FNAM")
        return {"name": None if name is None else qa_plugin_reader.text_of(name),
                "level": int.from_bytes(stats[npdt_level_offset:npdt_level_offset + 2], "little") if stats else None,
                "strength": stats[npdt_strength_offset] if stats else None,
                "subs": [kind for kind, _ in record["subs"]]}
    return None
def npc_ids(plugin_path):
    records = qa_plugin_reader.find_records(qa_plugin_reader.read_plugin(plugin_path), "NPC_")
    return [qa_plugin_reader.record_name(record) for record in records]
def wait_file(path):
    if not os.path.exists(path):
        raise step_error_t(f"file not written: {path}")
    return path
