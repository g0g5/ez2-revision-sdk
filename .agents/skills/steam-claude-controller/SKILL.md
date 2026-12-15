---
name: steam-claude-controller
description: Use steam-conroller-mcp (scc) on Windows only when the user explicitly requests an in-game test of Revision, Entropy Zero 2 or another local single-player Source game. Launch a map or save, capture screenshots, inspect console output and player state, and reproduce issues with timed input.
---

# Steam Claude Controller

Use PowerShell 7. Start with `scc games`. AppID `1583720` identifies the EZ2
executable, **not** the loaded mod. For this project's deployed DLLs, use the
Revision instructions below. Use the stock CLI examples only for the base game.

Only drive an authorized local single-player session. Input and Source captures
take keyboard focus. Stop if the user switches away or the controller refuses
the target. Do not interrupt an existing play session.

## Revision

The stock CLI and MCP Source tools resolve files under the Steam app's install
directory. Revision lives in `steamapps\sourcemods\ez2_revision`. Use the same
installed package with separate paths for the executable and the Source bridge.

With Steam running, launch the requested map from the deployed mod. The bridge
writes `cfg/claude_bridge.cfg` and `cfg/claude_cmd.cfg`, binds Insert and changes
mouse settings. Capture reuses `screenshots/claude_capture.jpg`. Check for user
files or bindings that would be overwritten before starting.

```powershell
$py = Join-Path (uv tool dir) 'steam-claude-controller\Scripts\python.exe'
$gamePid = @'
import subprocess
from steam_claude_controller import steam
from steam_claude_controller.source_engine import SourceGame

game = steam.find_game(1583720)
src = SourceGame(steam.steam_root() / "steamapps/sourcemods", "ez2_revision")
src.write_bridge()
args = src.launch_args(1280, 720, map_name="ez2_revision_intro")
proc = subprocess.Popen([game.install_dir / "hl2.exe", "-game", src.mod_dir, *args],
                        cwd=game.install_dir, stdin=subprocess.DEVNULL,
                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
print(proc.pid)
'@ | & $py -
if ($LASTEXITCODE -ne 0) { throw 'Revision launch failed' }
$gamePid
```

Wait for the map to load and check the new output in the mod's `console.log`.
In a new shell, restore `$py` and set `$gamePid` to the printed PID. Check the
window **before** sending input.

```powershell
@'
import os, sys
from pathlib import Path
from steam_claude_controller import steam
from steam_claude_controller.controller import Controller, Step
from steam_claude_controller.source_engine import SourceGame

src = SourceGame(steam.steam_root() / "steamapps/sourcemods", "ez2_revision")
ctrl = Controller()
if ctrl.attach(1583720).pid != int(sys.argv[1]):
    raise SystemExit("Selected window does not belong to the launched Revision process")
print(src.state(ctrl))
src.capture(ctrl).save(Path(os.environ["TEMP"]) / "revision-check.jpg")
'@ | & $py - $gamePid
```

Inspect the saved image. For subsequent checks insert one short action before
the observation, e.g. `ctrl.run_steps([Step(key="w", hold=0.25)])`, or query
the console with `print(src.run(ctrl, "status"))`. Use distinct output names
for before/after comparisons. If a command times out, check focus, the current
map and the bridge log before retrying; the command may already have run.

## Stock Source games

Choose the AppID from `scc games`. Run commands one at a time, checking
`$LASTEXITCODE`. For a known map or save, add `--map NAME` or `--save NAME`
to `source-launch`. Wait for gameplay before querying position.

```powershell
$app = 1583720
scc --appid $app source-launch
scc --appid $app state
scc --appid $app console 'getpos'
scc --appid $app shot "$env:TEMP\before.jpg"
scc --appid $app act '[{"key":"w","hold":0.25}]' --shot "$env:TEMP\after.jpg"
scc --appid $app look 90 0
scc --appid $app pano "$env:TEMP\panorama.jpg"
```

Use `pause on` while inspecting a scene and `pause off` before movement.
If the stdio server `steam-claude-controller` is already connected, use
`source_launch`, `source_status`, `source_console`, `game_screenshot` and
`game_act` for the same stock-game workflow.

Report the actual mod, map, reproduction steps and observed result. A visible
window alone does not establish that the map or the intended build loaded.
