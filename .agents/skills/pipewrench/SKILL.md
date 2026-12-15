---
name: pipewrench
description: Use the Pipewrench CLI on Windows x64 to manage Source and GoldSrc game profiles, configure or launch tools such as Hammer and StudioMDL, unpack VPK, FPX, GMA or Fairy Tale Busters APK archives, and decompile MDL models to QC, SMD and related files.
---

# Pipewrench

Use PowerShell. Substitute actual IDs and paths in the examples. For unattended calls, supply
IDs explicitly and use `--json` for structured stdout. Read stderr separately and check
`$LASTEXITCODE` after each command. For archives or models, go directly to `upack` or
`decompile`; neither needs a profile.

## Manage game profiles

Start with `pipewrench profile list --json`. Use the profile `id`, not the display name.
For a Steam game, preview discovery and apply only the requested IDs:

```powershell
pipewrench profile scan --dry-run --json
pipewrench profile scan tf2 --json
pipewrench profile show tf2 --json
```

- Apply `NEW` and `CHANGED` entries. Skip `EXISTING`. For `CONFLICT` or `NOT_FOUND`,
  inspect `reason`. Successful changes in the same scan persist.
- To apply all eligible games, use `profile scan --all --json` instead of an ID list.
- To update one saved profile, run `pipewrench profile refresh tf2 --dry-run --json`,
  inspect `changes`, then omit `--dry-run`. Refresh retains overrides and custom tools.

For a manual installation or mod, supply an absolute `installDir` and engine `source` or
`goldsrc`. Pipe one JSON object to `--from-json`. If both inputs specify an ID, they must match.

```powershell
'{"id":"my-mod","name":"My Mod","engine":"source","installDir":"D:\\Games\\MyMod"}' |
    pipewrench profile create --from-json --json
'{"name":"Mapping"}' | pipewrench profile edit my-mod --from-json --json
```

Use `edit` for individual fields. To export and restore a whole profile, including its
snapshot, overrides and custom tools, use these commands separately:

```powershell
pipewrench profile show tf2 --json > .\tf2.json
Get-Content .\tf2.json -Raw | pipewrench profile create --from-json --replace --json
```

Use `--replace` only for a full replacement. `pipewrench profile delete my-mod --json`
immediately deletes that profile's configuration.

## Configure and run tools

Select a `Ready` tool in the target profile. For `Missing`, check the resolved `path`
with `tool show`. Preview the actual launch, including arguments, before running it:

```powershell
pipewrench tool list -p tf2 --json
pipewrench tool show studiomdl -p tf2 --json
pipewrench run studiomdl -p tf2 --wait --dry-run --json -- 'D:\Models\chair.qc'
pipewrench run studiomdl -p tf2 --wait -- 'D:\Models\chair.qc'
pipewrench run hammer -p tf2 --detach -- 'D:\Maps\example.vmf'
```

- For `run`, remove **both** `--dry-run` and `--json` to launch. Check `path`,
  `workingDir`, `args`, `env` and `mode` in the preview.
- Put all tool arguments after `--`. They follow configured defaults. Insert
  `--no-default-args` before `--` to skip the defaults for this invocation.
- Use `--wait` to return the tool's exit code or `--detach` to return after launch.
  Omit both to use the configured mode.

Add a custom tool or edit an existing tool in one profile:

```powershell
pipewrench tool add crowbar -p tf2 --path 'D:\Tools\Crowbar\Crowbar.exe' --json
'{"mode":"detach","workingDir":"${toolDir}"}' | pipewrench tool edit crowbar -p tf2 --from-json --json
```

For a full custom definition, pipe JSON with `id` and `path` to
`pipewrench tool add -p tf2 --from-json --json`. Relative paths start at the game installation. Use `${installDir}`
and `${profileId}` in paths, arguments and environment values; use `${toolDir}` in
`workingDir`, `args` or `env`. Edits replace the `args` array and merge `env` by key.
Use `pipewrench tool reset hammer -p tf2` to clear all overrides on a built-in tool or
`pipewrench tool remove crowbar -p tf2` to remove a custom tool's configuration.

## Unpack assets

```powershell
pipewrench upack -i '.\packages\pak01_dir.vpk' -o '.\assets' --dry-run --json
pipewrench upack -i '.\packages\pak01_dir.vpk' -o '.\assets' --json
```

- Pass one VPK, FPX, GMA or Fairy Tale Busters APK, or a directory for recursive discovery.
  Keep split volumes together. Either `pak01_dir.vpk` or `pak01_000.vpk` selects the
  whole package. Restore missing volumes and retry affected packages.
- Entries keep their internal paths. Packages merge in relative input path order; the
  last successful write wins. Use separate output roots to retain duplicates, including
  each GMA's `addon.json`. Process nested archives in a separate call.

## Decompile models

```powershell
pipewrench decompile -i '.\assets\models' -o '.\source' --dry-run --json
pipewrench decompile -i '.\assets\models' -o '.\source' --json
pipewrench decompile -i '.\assets\models\props\chair.mdl' -o '.\chair-src' --json
```

- Supply the main MDL or a directory. Keep Source `.vvd`, `.vtx` variants, `.phy` and
  `.ani` beside the model. For GoldSrc, keep external textures (`scientistT.mdl`)
  and sequence groups (`scientist01.mdl`, etc.) beside `scientist.mdl`.
- The directory example writes `props\chair.qc` under `.\source`; the single-file
  example writes `.\chair-src\chair.qc`. Look for SMD meshes, `chair_anims\`, VTA,
  VRD and BMP as applicable. Extract external VMT/VTF materials with `upack`.
- On `model_output_conflict`, the first model keeps its files. Rerun the skipped model
  alone with a different `-o`. For `unsupported_mdl_version`, report the item's `version`.

## Check unpack and decompile results

Use a separate `-o` directory, distinct from the input directory or a single input's
parent. A nested output directory is excluded from discovery. Existing matching files
are overwritten without a prompt; unrelated files remain.

1. Preview with `--dry-run --json`. Check each item's `dependencies`, `plannedOutputs`,
   `plannedOverwrites` and `diagnostics`. If `outputsUndetermined` is true, some names
   are resolved only during execution.
2. Omit `--dry-run` to write. Read `summary` and `items[].status`. Preview uses `planned`
   in place of `succeeded`. For `partial` or `failed`, report the input and diagnostic
   `code` and `path`. Also check top-level `diagnostics` for scan errors.
3. Exit `0` means success. On `1`, check for missing inputs or incomplete tasks and keep
   successful outputs. On `2`, correct the arguments or paths using `error`. On `130`,
   report cancellation and any completed work.
