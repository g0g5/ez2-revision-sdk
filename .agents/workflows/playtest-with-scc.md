# Verify in-game changes with `scc`

Use `scc` only when the user explicitly requests an in-game test.

1. [Deploy the affected build](deploy-game-binaries.md) and choose a map or save that exercises the change.
2. Run `scc games`, then follow the [Revision section of the Steam Claude Controller skill](../skills/steam-claude-controller/SKILL.md#revision). Confirm the launched process and map before sending input. AppID `1583720` alone selects stock EZ2.
3. Trigger the change and compare the result with the expected behavior. Inspect screenshots for visual changes, listen for audio changes, and use player state or console output to check game logic.
4. Report the map, reproduction steps and observed result with relevant evidence. If the playtest is blocked, state what remains unverified and why.
