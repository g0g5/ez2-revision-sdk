# Volumetric lighting: make a spotlight beam visible in the air

An `env_projectedtexture` normally lights the wall or floor it points at. **Volumetric lighting** in EZ2 Revision also shows the beam in the air between the lamp and the surface. The projected picture shapes the beam, and objects that cast shadows can block it.

If you already have a working `env_projectedtexture`, set **Enable Shadows** to **Yes** and go straight to [step 2](#2-switch-on-the-beam).

## 1. Set up a spotlight

1. In Hammer, use the Entity Tool to place an `env_projectedtexture` in a dim room. Put it in open space, outside the lamp model or ceiling, and aim it at a wall about 400 Hammer units away.
2. Open **Object Properties** with **Alt+Enter**. Under **Flags**, check **Enabled**. Leave **Always Update (moving light)** off for this stationary example. Use it if the light moves or follows a target.
3. On the **Class Info** tab, enter these settings. Leave the other properties at their defaults.

| Property | Example value | What it does |
| --- | --- | --- |
| Name | `hall_spot` | Lets a button or trigger control this light. |
| Enable Shadows | Yes | Required for the visible beam. |
| Light World | Yes | Lets the light fall on the room's walls and floor. |
| FOV | `45` | Sets the spread in degrees. Smaller values make a narrower beam. |
| FarZ | `750` | Sets how far the light reaches in Hammer units. |
| Texture Name | `effects/flashlight001` | Gives the beam a flashlight pattern. This is a VTF path without `materials/` or `.vtf`. |

## 2. Switch on the beam

The beam is off by default. **You only need to add one property** to a light that already casts shadows.

1. On **Class Info**, turn off **SmartEdit** to see the raw property names.
2. Click **Add**. Enter `enablevolumetrics` for **Key** and `1` for **Value**, without quotes. If the key already exists, edit its value instead.
3. Click **OK**, then **Apply**. Compile the map and run it in Revision.

Stand to one side of the light and look across the beam against a dark background. You should see both the bright patch on the wall and the shaft leading to it. Try putting a shadow-casting prop halfway between the light and the wall.

## 3. Tune the beam

With **SmartEdit** turned off, add any of these optional keys the same way. Start with the defaults and change one value at a time.

| Key | Default | When to change it |
| --- | --- | --- |
| `volumetricsintensity` | `1` | Try `0.5` for a fainter beam or `2` for a stronger one. This leaves the bright patch on the wall alone. |
| `volumetricsquality` | `32` | If you can see separate bands, try `64`. If several lights slow the game down, try `16`. Use whole numbers from `3` to `128`. |
| `volumetricsfadedistance` | `0` | Hides the beam when the player is far from the lamp. `0` disables distance fading. At `1000`, the beam starts fading at 800 Hammer units and disappears at 1000. |

**FarZ** controls how far the light shines. **Fade distance** controls how far the player can stand from the lamp and still see the beam. A distant lamp can still light the wall after its beam has faded away.

## 4. Optional: switch just the beam with a button

For a quick comparison, make a `func_button` hide the beam for three seconds while the wall stays lit. On the **button's** Outputs tab, click **Add** twice and enter these two rows:

| My output | Target entity | Target input | Parameter | Delay (seconds) |
| --- | --- | --- | --- | --- |
| `OnPressed` | `hall_spot` | `EnableVolumetrics` | `0` | `0` |
| `OnPressed` | `hall_spot` | `EnableVolumetrics` | `1` | `3` |

If Hammer doesn't list `EnableVolumetrics`, type it into the input field. The editor may mark it in red if its entity definitions don't include the new input. Use `TurnOff` and `TurnOn` instead if you want to switch the **entire light**.

## If you can't see the beam

- **No light on the wall:** Check **Enabled**, the light's direction and **FarZ**. Make sure the lamp isn't inside a solid object.
- **The wall lights up but the air stays clear:** Check **Enable Shadows**, `enablevolumetrics = 1` and a positive intensity. Set the fade distance to `0` while testing. Look in the game from the player's view, not through an in-game monitor.
- **It works alone but disappears near other lights:** Revision needs a shadow map for each visible beam. Temporarily turn off nearby shadow-casting projected lights. If the beam returns, reduce the number of overlapping lights that need shadows.
- **The new settings have no effect anywhere:** Check that you're running the updated Revision mod with its matching shaders and `materials/engine/light_volumetrics.vmt`. This material is used automatically; leave **Texture Name** set to the picture you want to project.

For a wall with recessed bricks or tiles, see [Parallax occlusion mapping](parallax.md).
