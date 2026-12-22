"""Merge test matrix cases of run_dump_state_tests.py, one per record group (phase 6 of the merge test matrix).

Every case starts yEditor once on four plugins (the base master and three plugins that load after it, so a record
present in all four has the versions [B, I1, I2, W] and one missing from the last plugin has [B, I1, W]). Each case
asserts the merged value of the shapes of docs/dev/reference/merge-truth-table.md that the group exercises (3.3, 4.6,
4.9, additions and removals) in the "Merged Patch.esp" column, and that a record whose result equals the winner is
not written to the merged patch. Imported by run_dump_state_tests.py through install(); not run on its own.
"""

import dump_state_matrix_records as build

host = None

BASE_MASTER = "yit_base.esm"
LATER_PLUGINS = ["yit_a.esp", "yit_b.esp", "yit_c.esp"]
ALL_PLUGINS = [BASE_MASTER] + LATER_PLUGINS


def matrix_scenario(ctx, name, bodies):
    """One scenario with the base master and up to three later plugins; `bodies` is one bytes value per plugin."""
    scenario = ctx.scenario(name)
    scenario.write_settings()
    for plugin, body in zip(ALL_PLUGINS, bodies):
        masters = [] if plugin == BASE_MASTER else [BASE_MASTER]
        scenario.add_plugin(plugin, host.header(masters) + body)
    return scenario


def merged_run(ctx, name, bodies, records):
    run = matrix_scenario(ctx, name, bodies).run_folder(records, merge=True)
    host.equal(run.code, 0, name + ": exit code")
    host.equal(run.data["context"]["merge"]["created"], True, name + ": merged patch created")
    return run


def versions_of(builder, rows):
    """The four plugin bodies for the records of `rows`: each row is a list with one value per plugin (None: absent)."""
    bodies = []
    for plugin_index in range(len(ALL_PLUGINS)):
        body = b""
        for row in rows:
            if row[plugin_index] is not None:
                body += builder(row[plugin_index])
        bodies.append(body)
    return bodies


def merged_pairs(rec, row_prefix, first_label, second_label):
    """(first, second) child texts of the merged patch column for every group row that starts with row_prefix."""
    pairs = []
    for row in host.rows_of(rec):
        if not row["label"].startswith(row_prefix):
            continue

        first = merged_cell(rec, host.child_row(row, first_label))
        second = merged_cell(rec, host.child_row(row, second_label))
        if first:
            pairs.append((first, second))
    return sorted(pairs)


def merged_cell(rec, row):
    return host.cell(rec, row, host.MERGED)


def not_written(run, rec_type, record_id):
    return not host.has_column(run.record(rec_type, record_id), host.MERGED)


def item_case_bodies():
    sword_values = {"sword33": [10, 20, 10, None], "sword46": [10, 20, 30, 10], "sword49": [10, 20, 30, 40]}
    sword_names = {
        "sword33": ["Sword", "Sword", "Sword", None],
        "sword46": ["Sword", "Sword A", "Sword B", "Sword"],
        "sword49": ["Sword", "Sword A", "Sword B", "Sword C"],
    }
    speeds = {"sword33": [1.0, 1.0, 1.0, None], "sword46": [1.0, 1.0, 1.0, 2.0], "sword49": [1.0, 1.0, 1.0, 1.0]}
    weapon_rows = []
    for weapon_id in sword_values:
        row = []
        for index in range(len(ALL_PLUGINS)):
            if sword_values[weapon_id][index] is None:
                row.append(None)
                continue

            data = build.weapon_data(value=sword_values[weapon_id][index], speed=speeds[weapon_id][index])
            row.append((weapon_id, sword_names[weapon_id][index], data))
        weapon_rows.append(row)

    coin_names = {"coin33": ["Coin", "Coin A", "Coin", None], "coin_winner": ["Coin", "Coin", "Coin", None]}
    coin_values = {"coin33": [5, 5, 5, None], "coin_winner": [5, 5, 8, None]}
    misc_rows = []
    for item_id in coin_names:
        row = []
        for index in range(len(ALL_PLUGINS)):
            if coin_names[item_id][index] is None:
                row.append(None)
                continue

            row.append((item_id, coin_names[item_id][index], coin_values[item_id][index]))
        misc_rows.append(row)

    weapon_bodies = versions_of(lambda args: build.weapon(*args), weapon_rows)
    misc_bodies = versions_of(lambda args: build.misc_item(*args), misc_rows)
    return [weapon_bodies[index] + misc_bodies[index] for index in range(len(ALL_PLUGINS))]


def matrix_items(ctx):
    records = [("WEAP", "sword33"), ("WEAP", "sword46"), ("WEAP", "sword49"), ("MISC", "coin33"), ("MISC", "coin_winner")]
    run = merged_run(ctx, "matrix_items", item_case_bodies(), records)

    sword33 = run.record("WEAP", "sword33")
    host.equal(host.merged_value(sword33, "Value"), ctx.exp("20"), "3.3 WPDT Value: the intermediate's value stands")
    host.equal(host.merged_value(sword33, "FNAM - Name"), "Sword", "3.3 FNAM: nobody changed it")

    sword46 = run.record("WEAP", "sword46")
    host.equal(host.merged_value(sword46, "Value"), ctx.exp("30"), "4.6 WPDT Value: the higher intermediate wins")
    host.equal(host.merged_value(sword46, "FNAM - Name"), "Sword B", "4.6 FNAM: the higher intermediate wins")
    host.equal(host.merged_value(sword46, "Speed"), "2.0000", "4.2 WPDT Speed: only the winner changed it")

    host.equal(not_written(run, "WEAP", "sword49"), ctx.exp(True), "4.9 all four differ: the winner is the result")
    host.equal(not_written(run, "MISC", "coin_winner"), True, "3.2 only the winner changed: not written")
    host.equal(host.merged_value(run.record("MISC", "coin33"), "FNAM - Name"), "Coin A", "3.3 MISC FNAM")


def creature_bodies():
    base = [("gold", 5), ("dagger", 1)]
    rat = [base, base + [("bow", 2)], [("gold", 5)], base]
    wolf = [[("gold", 5)], [("gold", 9)], [("gold", 5)], None]
    bodies = []
    for index in range(len(ALL_PLUGINS)):
        body = build.creature("rat", "Rat", rat[index])
        if wolf[index] is not None:
            body += build.creature("wolf", "Wolf", wolf[index])
        bodies.append(body)
    return bodies


def matrix_actors(ctx):
    run = merged_run(ctx, "matrix_actors", creature_bodies(), [("CREA", "rat"), ("CREA", "wolf")])

    rat = run.record("CREA", "rat")
    merged_stacks = merged_pairs(rat, "NPCO - Item #", "Item ID", "Count")
    host.equal(merged_stacks, ctx.exp([("bow", "2"), ("gold", "5")]), "added by one plugin, removed by another")

    wolf = run.record("CREA", "wolf")
    host.equal(merged_pairs(wolf, "NPCO - Item #", "Item ID", "Count"), [("gold", "9")], "3.3 NPCO count")


def dialogue_bodies():
    texts = ["Hi", "Hi there", "Hi", None]
    conditions = [b"0100", b"0200", b"0100", None]
    bodies = []
    for index in range(len(ALL_PLUGINS)):
        if texts[index] is None:
            bodies.append(b"")
            continue

        bodies.append(build.topic("hello") + build.response("100", texts[index], conditions[index]))
    return bodies


def matrix_dialogue(ctx):
    run = merged_run(ctx, "matrix_dialogue", dialogue_bodies(), [("INFO", "hello|100")])
    info = run.record("INFO", "hello|100")
    host.equal(info["found"], True, "found")
    host.equal(host.merged_value(info, "NAME - Response"), ctx.exp("Hi there"), "3.3 INFO text from the intermediate")
    condition = host.only_row(info, "SCVR - Script Variable")
    host.equal(host.cell(info, condition, "yit_a.esp"), "0200", "the intermediate changed the condition")
    host.equal(merged_cell(info, condition), ctx.exp("0200"), "the intermediate's conditions stand under an unchanged winner")

def world_bodies():
    flags = [1, 5, 1, None]
    ambient = [build.ambient_light(1), build.ambient_light(2), None, None]
    weather = [[10, 20, 30, 40, 0, 0, 0, 0], [11, 20, 30, 40, 0, 0, 0, 0], [10, 20, 30, 40, 0, 0, 0, 0], None]
    bodies = []
    for index in range(len(ALL_PLUGINS)):
        body = b""
        if flags[index] is not None:
            body += build.cell_with_flags("Room", flags[index])
            body += build.cell_with_flags("Hall", flags[index], ambient[index])
            body += build.region("reg", weather[index])
        bodies.append(body)
    return bodies


def matrix_world(ctx):
    records = [("CELL", "Room"), ("CELL", "Hall"), ("REGN", "reg")]
    run = merged_run(ctx, "matrix_world", world_bodies(), records)

    room = run.record("CELL", "Room")
    host.equal(host.merged_value(room, "Illegal to Sleep"), ctx.exp("Yes"), "3.3 DATA flag bit from the intermediate")
    host.equal(host.merged_value(room, "Interior"), "Yes", "DATA flag bit nobody changed")

    hall = run.record("CELL", "Hall")
    host.equal(host.merged_value(hall, "Fog Color"), "2", "carry-over AMBI absent in the winner keeps the intermediate's")

    weather = run.record("REGN", "reg")
    host.equal(host.merged_value(weather, "Clear"), "11", "3.3 WEAT field from the intermediate")
    host.equal(host.merged_value(weather, "Cloudy"), "20", "WEAT field nobody changed")


def list_bodies():
    leveled = [[("sword", 1), ("sword", 5)], [("sword", 1), ("sword", 7)], [("sword", 1), ("sword", 5)], None]
    reactions = [[("x", 1), ("y", 2)], [("x", 5), ("y", 2)], [("x", 1), ("y", 2)], None]
    magnitudes = [(5, 6), (5, 8), (5, 9), (5, 6)]
    bodies = []
    for index in range(len(ALL_PLUGINS)):
        body = b""
        if leveled[index] is not None:
            body += build.leveled_item("loot", leveled[index]) + build.faction("guild", reactions[index])
        slots = [build.effect_slot(1, magnitudes[index][0]), build.effect_slot(2, magnitudes[index][1])]
        body += build.potion("brew", "Brew", slots)
        bodies.append(body)
    return bodies


def matrix_lists(ctx):
    records = [("LEVI", "loot"), ("FACT", "guild"), ("ALCH", "brew")]
    run = merged_run(ctx, "matrix_lists", list_bodies(), records)

    loot = merged_pairs(run.record("LEVI", "loot"), "Item #", "INAM - Item", "INTV - PC Level")
    host.equal(loot, ctx.exp([("sword", "1"), ("sword", "7")]), "3.3 leveled item level per occurrence")

    guild = merged_pairs(run.record("FACT", "guild"), "Faction Reaction #", "ANAM - Reaction Faction", "INTV - Reaction Value")
    host.equal(guild, [("x", "5"), ("y", "2")], "3.3 FACT reaction value from the intermediate")

    brew = run.record("ALCH", "brew")
    second_slot = host.child_row(host.only_row(brew, "ENAM - Effect #1"), "> Mag Max")
    host.equal(merged_cell(brew, second_slot), "9", "4.6 ALCH ENAM slot: the higher intermediate wins")
    first_slot = host.child_row(host.only_row(brew, "ENAM - Effect #0"), "> Mag Max")
    host.equal(merged_cell(brew, first_slot), "5", "ALCH ENAM slot nobody changed")


def install(module):
    global host
    host = module
    for function in (matrix_items, matrix_actors, matrix_dialogue, matrix_world, matrix_lists):
        module.case(function)
