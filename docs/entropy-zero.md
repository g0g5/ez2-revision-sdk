# Entropy : Zero

This repository contains the code for the Half-Life 2 modifications Entropy : Zero (EZ1) and Entropy : Zero 2 (EZ2).
https://store.steampowered.com/app/714070/Entropy__Zero/

The manhack weapon was originally created by the Half-Life 2: Short Stories Team for Human Error (HE) and modified for EZ. Likewise the drivable Combine APC was originally created by the Half-Life 2: Short Stories Team for HE and has been adapted for EZ2. The original v1 and v2 EZ1 code changes were originally made by Breadman AKA John Richardson. They have been adapted with preprocessor directives "EZ" and "EZ1" to separate them from the original Source SDK 2013 code.

Entropy : Zero 2 makes use of the Improved Advisor created by Alex 'Maestra Fénix' Bravo.
https://github.com/MaestroFenix/ImprovedAdvisor

## EZ2 soundscapes

Set a positive root-level `fadetime` in seconds to control the sine crossfade into
a soundscape. If omitted, `soundscape_fadetime` supplies the duration. Nested
soundscapes inherit the root's transition.

Use `origin "x, y, z"` in `playlooping` or `playrandom` to place a sound at fixed
world coordinates, or `position "random"` to pick a point near the listener.
Loops pick once when the soundscape starts; random sounds pick on each play.
A positional loop can set `radius` in world units. The loop retains its configured
volume inside the radius and attenuates with distance beyond it.

Set `soundscape_message 1` to print the active soundscape on a switch. With
cheats enabled, `soundscape_radius_debug 1` prints volume changes for positional
loops with a radius.
