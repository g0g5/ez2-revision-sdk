# Entropy Zero 2: Revision

Entropy Zero 2: Revision builds on the original EZ2 single-player code and incorporates community patches, fixes, and the LUX-Shaders project.

## Features adapted from other projects

- [`fff7e1e`](https://github.com/g0g5/ez2-revision-sdk/commit/fff7e1ef48a7e6e547ed74c5c4ca1649c246fa26) - Ported BSPZip and BSPPack from Mapbase for BSP asset management, repacking, and in-engine cubemap generation.
- [`b45e413`](https://github.com/g0g5/ez2-revision-sdk/commit/b45e4135fc2ec9428a5e1b58204f98bb1fd88555) - Restored active soundscape loops after audio channel loss.
- [`77617cb`](https://github.com/g0g5/ez2-revision-sdk/commit/77617cbbea90139c8efacb98c5767755be5f902b) - Ported Alien Swarm's soundscape system from Mapbase, with configurable crossfades, sound positioning, and distance attenuation.
- [`4e0b2ba`](https://github.com/g0g5/ez2-revision-sdk/commit/4e0b2ba89f1b6aec590334b1989764ca0cba56e9) - Ported Mapbase's client-side 2D skybox renderer to prevent missing sky faces at high FOV.
- [`1150db9`](https://github.com/g0g5/ez2-revision-sdk/commit/1150db9035707de522b25ff25f5a867b421839a1) - Ported Mapbase's water refraction fix to reduce bleeding along waterlines.
- [`7787df2`](https://github.com/g0g5/ez2-revision-sdk/commit/7787df2cf9de2cf5a17efe389b584a7c9121368f) - Added subtitle support for random soundscape clips based on Cvoxalury's implementation.
- [`6e8b02f`](https://github.com/g0g5/ez2-revision-sdk/commit/6e8b02f7fb05bd260d6068180d8f4745c9d7f451) - Integrated LUX-Shaders with legacy Mapbase material support and the SDK2013CE Shader Model 3 fix.
- [`9730398`](https://github.com/g0g5/ez2-revision-sdk/commit/973039827c2d7bef848914d87169f111c21c6a6c) - Ported Bronzehawk75's Mapbase patch for per-NPC jump limit overrides.

## Build

Requirements: Windows, PowerShell 7, and Visual Studio 2022 or 2026 with the Desktop C++ workload (including its bundled CMake and Ninja). Keep the x86 ABI.

```powershell
./build.ps1                  # EZ2, Release
./build.ps1 -Game All        # HL2, Episodic, EZ1, EZ2
./build.ps1 -Group tools     # map and asset tools
```

Game DLLs go to `sp/game/mod_<game>/bin`, tools to `sp/game/bin`.

## Documentation

- [docs/building.md](docs/building.md) — build options, shaders and CI notes
- [docs/entropy-zero.md](docs/entropy-zero.md) — Entropy : Zero credits
- [docs/mapbase.md](docs/mapbase.md) — Mapbase v8.0 notes, attribution and external content
- [Parallax occlusion mapping](docs/parallax.md) — height maps and an example brush material
- [Volumetric lighting](docs/volumetric-lighting.md) — set up a visible spotlight beam in Hammer and control it with a button
- [LUX-Shaders](docs/lux.md) — upstream project overview and documentation
- [Expanded Steam](docs/expanded-steam.md) — Steamworks, Steam Input and Steam Deck integration
- [LICENSE](LICENSE) and [thirdpartylegalnotices.txt](thirdpartylegalnotices.txt) — Source 1 SDK license and third-party notices
