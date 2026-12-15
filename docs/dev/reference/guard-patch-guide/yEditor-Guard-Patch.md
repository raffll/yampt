# yEditor: Using a Guard Patch

A guard patch protects a fix plugin from older plugins during the auto-merge. This guide shows when you need one and how to set it up, using a real case from Patch for Purists.

## The problem

![Com_Chest_11_k01 in Morrowind, Bloodmoon, Patch for Purists and the merged patch](images/guard-patch-com-chest-11-k01.png)

The container `Com_Chest_11_k01` (Worn Chest) in four plugins:

| Plugin                | Items in the chest |
|-----------------------|--------------------|
| Morrowind.esm         | 5                  |
| Bloodmoon.esm         | 1 (drops 4 items)  |
| Patch for Purists.esm | 5 (puts them back) |
| Merged Patch.esp      | 1                  |

Bloodmoon's edit removed four items from the chest, and Patch for Purists restores them. The merged patch then undoes that fix again, because it loads last.

A 3-way merge compares each plugin with the master (Morrowind.esm). Patch for Purists' list is the same as Morrowind's, so the merge sees no change from it. The only change it sees is Bloodmoon's removal, and it keeps that one. This is the correct result for a normal merge. It is the wrong result for a fix plugin that restores the original on purpose.

## What a guard patch does

For every record the guard plugin defines:

- Plugins loaded **before** the guard are ignored by the merge.
- The guard's version becomes the base, and only plugins loaded **after** it are merged with it.
- If the last plugin's version matches the master (it reverts a change), the guard's version is used instead of the revert.

Records the guard plugin does not define are merged as usual.

For `Com_Chest_11_k01` this means Morrowind's and Bloodmoon's versions no longer count. There is nothing to merge, the merged patch writes no record for the chest, and Patch for Purists' five items stay in the game.

## When to use one

Mark a plugin as a guard patch when it is built on top of the plugins before it and already resolves their conflicts, so its version should be the starting point. Typical examples are fix collections such as Patch for Purists.

Do not use it for an ordinary content mod. It would hide every earlier change to the records it touches.

## Setting it up

1. If the plugin is excluded from the merge, remove the exclusion first: open **Settings**, go to **Excludes**, and delete the **File** row for the plugin. An excluded plugin is left out of the merge completely, so it cannot be the base for later plugins.
2. In the navigation tree, right-click the plugin and choose **Mark as Guard Patch**. The plugin row shows the 🛡 icon.
3. Click **Create Merged Patch**.
4. Check a record you know, for example `Container > Com_Chest_11_k01` under the merged patch. It should no longer be in the merged patch, which means the guard plugin's version wins in the game.

## Guard patch or exclusion

| Setting      | What the merge does with the plugin                                                            |
|--------------|------------------------------------------------------------------------------------------------|
| Guard patch  | Uses its version as the base and ignores older plugins for its records                        |
| Exclusion    | Ignores the plugin completely; the merged patch can then override its changes, because it loads last |

For a fix plugin you want the guard patch, not the exclusion.
