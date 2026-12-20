# Building the Source SDK

## WINDOWS BUILD (CMake + Ninja)

Requirements:
- Windows and PowerShell 7 (pwsh).
- Visual Studio 2022 or 2026, with Desktop development with C++, the MSVC x86/x64
  tools, a Windows SDK, and C++ CMake tools for Windows (bundled CMake and Ninja).
- The engine and its prebuilt SDK libraries use the Windows x86 (32-bit) ABI.
  Keep this ABI even on 64-bit Windows; x64 game binaries are not compatible.

Run from the repository root in PowerShell 7:

```powershell
./build.ps1
```

This configures and builds EZ2 Release, group game. The script uses vswhere to
locate Visual Studio (including preview installations), initializes its developer
shell for an x64 host and x86 target, and uses that installation's bundled CMake
and Ninja. A pre-initialized developer terminal is not required. Environment
changes are limited to the current process and restored when the script exits.

### Build options

- -Game EZ2,EZ1,HL2,EPISODIC selects one or more games. The default is EZ2;
  -Game All selects all four games.
- -Group game|maptools|tools|shaders|everything selects the default build group.
  game builds the selected client/server DLLs; maptools builds VBSP, VVIS,
  VRAD, BSPZip and BSPPack; tools includes maptools plus the other supported
  utilities and example server plugin. everything includes game, tools and shaders. The default is game.
- -Target selects individual configured Ninja targets instead of the default
  group, for example client_ez2, server_ez2, vbsp or captioncompiler. A game's
  targets are available only when that game is selected by -Game. Shader targets
  require -Group shaders or everything.
- `-Configuration Release|Debug|Publish` selects the configuration (default Release).
  Publish uses Release optimizations and produces no PDBs. The optional
  `local_ez2_build.ps1` defaults to Publish for its build and deployment.
- -Jobs N sets parallel build jobs (default: logical processor count).
- -Clean cleans before building; it does not delete the CMake cache.
- -ConfigureOnly configures without building or cleaning.
- -BuildDirectory PATH overrides build/<games-joined-by-hyphens>/<Configuration>.
  Relative paths are resolved against the repository root.
- -CMakeArguments accepts an array of additional CMake configure arguments.
  Quote arguments containing spaces or semicolons.

After moving the checkout or a build directory, rerun the same command.
`build.ps1`, `check.ps1`, and the local EZ2 deployment helper reconfigure build
trees that still refer to the old paths. The old cache is saved as
`CMakeCache.pre-relocation-*.txt`; pass any custom settings you still need again
with `build.ps1 -CMakeArguments`, using paths valid at the new location. For the
first header check after the move, include a source that uses the header so
Ninja can record the dependency again.

### Examples (PowerShell 7)

```powershell
./build.ps1 -Game EZ2,EZ1 -Configuration Debug -Jobs 8
./build.ps1 -Game HL2 -Target client_hl2 -Clean
./build.ps1 -Group tools -Configuration Release
./build.ps1 -Game All -ConfigureOnly -BuildDirectory build/all-debug -Configuration Debug
./build.ps1 -CMakeArguments '-DREVISION_USE_PCH=OFF'
```

### Root CMake cache variables

- REVISION_GAMES: semicolon-separated game list, default EZ2; valid entries are
  EZ2, EZ1, HL2 and EPISODIC. All is a build.ps1 convenience, not a CMake value.
- REVISION_BUILD_GROUP: game (default), maptools, tools, shaders or everything.
- REVISION_USE_PCH: game DLL precompiled headers, default ON.
- REVISION_BUILD_EXPANDED_STEAM: rebuild Expanded Steam from source, default OFF.
- REVISION_STEAMWORKS_VERSION: integer Steamworks header version, default 1261.
  See [Expanded Steam](expanded-steam.md) before changing Steamworks headers or libraries.
- REVISION_DOWNLOAD_SDK_LIBRARIES: download missing Windows x86 SDK libraries,
  default ON.
- REVISION_SDK_LIBRARY_CACHE: cache shared by build trees in this checkout.
  Defaults to `build/sdk-libraries`.

For example, to pass a game list directly as a CMake cache argument:

```powershell
./build.ps1 -CMakeArguments '-DREVISION_GAMES=EZ2;EZ1', '-DREVISION_USE_PCH=OFF'
```

Prefer -Game when selecting games so the default build directory matches the
selection. Keep distinct build trees for different configurations. Game DLLs,
tools and, in Debug and Release, their linker PDBs are linked into the selected
build tree. Each requested build publishes these artifacts to `sp/game/bin` for
tools or `sp/game/mod_<game>/bin` for game DLLs, even when Ninja can reuse the
linked files. To install an E:Z mod, copy its complete mod directory, including
the published bin files and required game content, to Steam/SteamApps/sourcemods.
The EZ2 content directory must be supplied separately.

### Use Revision map compilers in Hammer and Hammer++

Close both editors and any running Revision compilers. Use a complete EZ2
installation with an ASCII path and an existing **EZ2 Revision** profile in
each editor. From the SDK root, build and install all five files together:

```powershell
$engine = 'C:\Program Files (x86)\Steam\steamapps\common\EntropyZero2'
./build.ps1 -Group maptools
./scripts/Deploy-MapTools.ps1 -EngineDirectory $engine
```

The script copies the published compilers from `sp/game/bin` into the
engine's `bin` alongside its x86 runtime (including tier0, vstdlib and
filesystem_stdio). No global PATH change is needed. It saves each config
with a `.revision-original` suffix and changes only the three compiler
fields under **EZ2 Revision → Hammer** in `bin/GameConfig.txt` and
`bin/hammerplusplus/hammerplusplus_gameconfig.txt`:

| Field | Executable | Companion in the same directory |
| --- | --- | --- |
| BSP | `revision_vbsp.exe` | — |
| Vis | `revision_vvis.exe` | `revision_vvis_dll.dll` |
| Light | `revision_vrad.exe` | `revision_vrad_dll.dll` |

Select **EZ2 Revision** in each editor. Use **Run Map** with BSP, VIS
and RAD set to **Normal** on separate copies of a sealed VMF. Expert
presets must use `$bsp_exe`, `$vis_exe` and `$light_exe` rather than hard-coded
paths. Check the three command paths and the two **Revision module**
lines in the compile log. The renamed launchers require their own DLLs
even when the engine has a `vrad.redirect` or stock DLLs installed.

To uninstall or before deploying a new build, close the editors and tools:

```powershell
./scripts/Deploy-MapTools.ps1 -EngineDirectory $engine -Restore
```

This restores the six saved field values, retains unrelated editor changes
and removes the five copies and both backups. Stock compilers and other
profiles stay in place. For in-game cubemap baking, install BSPPack separately
as described below.

### BSP pakfiles

```powershell
./build.ps1 -Group maptools -Target bspzip,bsppack
```

The build publishes `bspzip.exe` and `bsppack.dll` to `sp/game/bin`. Run
BSPZip with the matching Source engine's `bin` on your `PATH` so it can load
the filesystem runtime. For example, list the pakfile or extract its raw ZIP:

```powershell
./sp/game/bin/bspzip.exe -dir ./maps/example.bsp
./sp/game/bin/bspzip.exe -extract ./maps/example.bsp ./example.zip
```

Run `bspzip.exe` with no arguments to see the file, list, cubemap and repack
commands. `-repack -compress` replaces the BSP with an LZMA-compressed copy,
keeping `.mp3`, `.wav` and `.vcs` pak entries stored. `-repack` without
`-compress` removes compression. BSPPack supplies `IBSPPACK003`, the
interface used by the EZ2 engine for writing cubemaps.

#### Deploying BSPPack to EZ2

EZ2 loads `bsppack.dll` from the **engine's** `bin` next to `hl2.exe`.
Publishing the mod DLLs or copying BSPPack into `ez2_revision/bin` leaves
the stock packer in use. It can crash while loading a Revision BSP such
as `ez2_revision_01a` (579 overlays; the stock limit is 512).

For a new checkout, copy `local_ez2_build.example.ps1` to
`local_ez2_build.ps1` in the repository root. This helper builds BSPPack
alongside the four mod DLLs. By default it installs only the mod DLLs.
To install BSPPack too,
close the game and pass the engine root (the directory containing `hl2.exe`):

```powershell
$engine = 'C:\Program Files (x86)\Steam\steamapps\common\EntropyZero2'
./local_ez2_build.ps1 -EngineDirectory $engine
```

To install just the last build from `sp/game/bin`, run
`./scripts/Deploy-BSPPack.ps1 -EngineDirectory $engine`. The first install
saves `bin/bsppack.dll.original` in the engine directory. Later installs
keep that backup. To restore it, close the game and run:

```powershell
./scripts/Deploy-BSPPack.ps1 -EngineDirectory $engine -Restore
```

Restoring moves the backup back into place. The next install creates a
fresh backup.

#### Baking Revision cubemaps in EZ2

1. Build BSPPack as above. Make separate, writable copies of the complete
   `EntropyZero2` and `ez2_revision` directories, including the map under
   its original name. Use real copies, not links. Start with an unbaked
   BSP or run BSPZip's `-deletecubemaps` on the copy before launching.
2. With the game closed, back up the packer in the **copy** and install
   the build. With Steam running, launch the copied executable from
   PowerShell at the SDK root:

   ```powershell
   $engine = 'D:\Bake\EntropyZero2'
   $mod = 'D:\Bake\ez2_revision'
   ./scripts/Deploy-BSPPack.ps1 -EngineDirectory $engine
   $options = "-game `"$mod`" -condebug -novid +mat_hdr_level 2 +sv_cheats 1 +mat_specular 0"
   $options += " +map ez2_revision_intro +ent_fire flashback_memory Kill +ent_fire flashback_fade Kill +fadein 0.1"
   Start-Process "$engine\hl2.exe" -WorkingDirectory $engine -ArgumentList $options
   ```

3. **Skip the intro sequence.** Baking during the opening can leave all
   24 HDR VTFs black. As soon as the map loads, run
   `ent_fire flashback_memory Kill; ent_fire flashback_fade Kill; fadein 0.1`
   in the console to catch any commands issued too early during startup.
   Check `getpos`: you should be at X/Y `-448 256`, not locked at
   `-192 256`. Then run `buildcubemaps` and wait for the map to restart.
4. Check the new lines in the mod copy's `console.log` for
   `Revision BSPPack: ...\EntropyZero2\bin\bsppack.dll loading maps/ez2_revision_intro.bsp`.
   Once the full path matches the copied engine, run `map ez2_revision_01a`
   and then `buildcubemaps`. No sequence needs to be skipped on 01a.
5. Use BSPZip's `-dir` to check for new
   `materials/maps/<map>/c<x>_<y>_<z>.hdr.vtf` entries (24 on intro,
   118 on 01a rev 6). Restart the game with `+mat_specular 1` instead
   of `+mat_specular 0`. On each map, run `sv_cheats 1; impulse 81`
   and check that the mirrored sphere reflects the surrounding scene.
   If 01a keeps the starting weapon equipped, in this disposable session
   run `ent_create player_weaponstrip; ent_fire player_weaponstrip Strip`
   and then `impulse 81` again. Quit without saving gameplay.

To roll back, close the copied game and launch the original installation.
To restore the packer in the copied engine, run
`./scripts/Deploy-BSPPack.ps1 -EngineDirectory $engine -Restore`. Restore
the original BSP separately if you want to undo the bake.

### Discord RPC runtime

All four game clients dynamically link `discord-rpc.dll`, built from the pinned
Discord RPC v3.4.0 sources in `sp/src/thirdparty/discord-rpc/`. Its RapidJSON 1.1.0
headers are vendored in `sp/src/thirdparty/rapidjson/`; neither dependency requires
a build-time download. Provenance and archive hashes are recorded in each
`README.revision.md`.

Building a client also builds the matching Windows x86 DLL and publishes it
alongside `client.dll` in `sp/game/mod_<game>/bin/`, with its PDB in Debug and
Release builds. Publishing runs even when the linker has no work, so rebuilding
the client restores a missing runtime
DLL. Copy `discord-rpc.dll` with the client when installing a mod; the prebuilt
`sp/src/lib/public/discord-rpc.lib` is superseded by the source-built import
library. Distribute `thirdpartylegalnotices-discord-rpc.txt` with these binaries,
in addition to the SDK's `LICENSE` and `thirdpartylegalnotices.txt`.

The library uses its own C++14 and exception options, leaving the game's settings
unchanged. The upstream I/O thread remains enabled. The upstream library is
deprecated; its pinned C API and dynamic linking match the existing integration.

### Windows x86 SDK libraries

CMake uses libraries supplied under `sp/src/lib/public` and `sp/src/lib/common`.
On a clean checkout, the first configure downloads the missing libraries from
[Entropy Zero's pinned Source SDK revision](https://github.com/entropy-zero/source-sdk-2013/tree/4c4fea9c4f8657bd66f964570e11a1714389bc77/sp/src/lib)
and verifies each SHA-256 before caching it. For an offline build, reuse a
populated cache or supply the matching x86 libraries in those source
directories. Set `REVISION_DOWNLOAD_SDK_LIBRARIES=OFF` to disable downloads.

## SOURCE LIST MAINTENANCE

The build uses native CMake source inventories in cmake/targets/*.cmake.
client_common.cmake and server_common.cmake contain the shared source intersection
for their respective game DLLs; client_<game>.cmake and server_<game>.cmake hold
the per-game differences. When adding or removing C++ sources, update the
appropriate inventory explicitly. Put a source in a common list only when every
supported game on that side uses it, and check the affected game/configuration
combinations. Other libraries and tools have their own target inventories.

## SHADERS (OPTIONAL)

Shader builds require Python 3.11 or later. Build the EZ2 LUX shaders with the
same CMake and Ninja entry point as the game DLLs.

```powershell
./build.ps1 -Game EZ2 -Group shaders
```

### EZ2 with LUX

CMake downloads the x64 `ShaderCompile2.exe` from the pinned [LUX revision](https://github.com/LUX-Shaders-Team/LUX-Shaders/tree/c71803c9ff132003da991a6e3b12b6c8c5adafdc),
verifies its SHA-256 and caches it under `build/shader-tools/`. The compiler uses
`D3DCompiler_47.dll`. An offline build can use an existing compiler by passing
`-CMakeArguments '-DREVISION_SHADERCOMPILE2_EXECUTABLE=D:/tools/ShaderCompile2.exe'`.
The EZ2 shader build can run on a build system without a Steam SDK installation.

The sources under `sp/src/materialsystem/lux/` build against the SDK 2013 SP
interfaces. `ShaderList_All.txt`, `ShaderList_Custom.txt` and
`ShaderList_PostProcess_vs20.txt` drive the LUX bytecode. The adjacent legacy
shader tree contains `lux_compat_*.txt` for the Mapbase compatibility passes.
They build DepthWrite, EyeGlint, MonitorScreen, WindowImposter and
WorldTwoTextureBlend against LUX's shaderlib. `SDK_Eyeball` still resolves to
`Wireframe`. The other legacy names map to their LUX implementations.

The EZ2 client DLL includes the [SDK2013CE SM3 caps fix](https://github.com/Nbc66/source-sdk-2013-ce/commit/e458d3007b142dffa6d11458f379d2d8551457fb).
Use the client and shader DLLs from the same build. The private caps write and
the stock-name registration override target the Win32 retail SDK 2013 SP
`shaderapidx9.dll` (PE timestamp `0x5429D743`) and `materialsystem.dll`
(`0x5429D70F`), respectively. The loader checks the expected binary layouts.
On an unknown material-system build it registers only `LUX_*` and `SDK_*`.
An unknown shader API that reports fewer than 224 pixel constants may still
need a compatibility update for the shaders that use `c32` and above.

### HL2, Episodic and EZ1

These targets use Valve's `shadercompile.exe` and the matching DLLs from Source
SDK Base 2013 Singleplayer (Steam App ID 243730). The `shaders` and `everything`
groups resolve the legacy compiler in this order.

1. Use the absolute executable path supplied through the CMake cache variable
   REVISION_SHADERCOMPILE_EXECUTABLE.
2. Use the absolute SDK bin directory supplied through REVISION_SHADER_SDK_BIN
   in .shader.env.local at the repository root. This file is ignored by Git.
3. Look up Steam App ID 243730 in the Windows uninstall registry and then in
   the Steam library manifests. This uses read-only access as a regular
   Windows user and works with Steam closed.

For an SDK in D:/SteamLibrary, .shader.env.local looks like this.

```dotenv
REVISION_SHADER_SDK_BIN=D:/SteamLibrary/steamapps/common/Source SDK Base 2013 Singleplayer/bin
```

To clear a compiler path saved by an older build, pass
`'-UREVISION_SHADERCOMPILE_EXECUTABLE'` once in `-CMakeArguments`. The
`stdshader_dx9_*.txt` files are the legacy bytecode input lists.

Both build paths accept `-DPython3_EXECUTABLE=<absolute path>` in
`-CMakeArguments`. Shader DLLs go to the mod's `bin/` directory and bytecode to
its `shaders/fxc/` directory. Shader intermediates remain in the build tree.

## VALIDATION

Build the affected targets in Debug and Release. Run the mod under
`steamapps/sourcemods` to verify gameplay changes.

GamepadUI is not part of this repository's build: only the existing game hooks
are compiled. Bring your own implementation and CMake target if you need that
integration. The shader groups stay opt-in because their Valve tooling is not
redistributable.
