# Workflow

Project additions to the global workflow rules.

## Reference Sources

Source code of other Morrowind modding tools is available at `c:\OMEN\Morrowind\sources\`:

- `sources/TES3Merge/` — NullCascade's TES3Merge (C#). Object merge utility for Morrowind.
- `sources/TES3Edit/` — TES3Edit (Delphi/Pascal). Plugin conflict viewer and editor.
- `sources/tes3cmd/` — tes3cmd (Perl). Command-line plugin manipulation tool.

Use these as reference when implementing similar functionality (merge algorithms, conflict detection, record parsing). Read them to understand how existing tools solve the same problems.

## Scripts

This repository keeps its helper scripts in `scripts/` (not `tools/`): many scripts and docs
already live there, and yampt has no OpenMW Lua folder to clash with.
