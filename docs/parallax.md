# Give a brick wall depth with parallax occlusion mapping (POM)

In EZ2 Revision, you can make mortar look recessed without building a separate brush for every brick. As you walk past the wall, the near edges of the bricks appear to hide parts of the joints. The wall itself stays flat, so use real geometry for ledges, corners and anything the player can stand on.

Already have a `LightmappedGeneric` wall material? Make a copy of its `.vmt` file, prepare a height map, then add just the four lines starting with `$parallax` or `$heightmap` from the example below.

## 1. Paint a height map

A height map is a grayscale picture of **how high each part of the surface sits**. It describes shape, not lighting. A dark brick can sit just as high as a light one.

1. Open your brick texture in an image editor. Add a new layer so you can trace the joints without changing the original.
2. Paint the brick faces white, the deepest parts of the joints black and the sloped edges gray. Keep the pattern lined up with the original, including where the texture repeats.
3. Export just the grayscale layer at the original size. Use a Source texture tool such as VTFEdit to import it and save it as a `.vtf`. If the tool offers an **sRGB** option, leave it off for this file. Revision reads the red channel as linear height; a grayscale image already puts the same value in all three color channels.

## 2. Make the material

For this example, put these files in `ez2_revision/materials/brick/`. The names are examples; supply your own pictures.

| File | What goes in it |
| --- | --- |
| `wall.vtf` | The color texture of your brick wall. |
| `wall_height.vtf` | The height map you just painted. |
| `wall_pom.vmt` | A plain text file that tells the game how to use both pictures. |

Open `wall_pom.vmt` in a text editor, paste the following and save it. In Notepad, choose **Save as type → All files** so the name doesn't end in `.txt`.

```vmt
"LightmappedGeneric"
{
    "$basetexture"     "brick/wall"
    "$parallax"        "1"
    "$heightmap"       "brick/wall_height"
    "$parallaxdepth"   "0.03"
    "$parallaxcenter"  "1"
}
```

Texture paths start inside `materials/` and leave off `.vtf`. If you're editing a copy of an existing material, keep its original `$basetexture`, normal map (`$bumpmap`) and reflection settings. POM uses a separate file, so an existing reflection mask in the normal map's alpha channel (`$normalmapalphaenvmapmask`) still works.

## 3. Try it on a wall

In Hammer's Texture Browser, find **brick/wall_pom** and apply it to a brush face. Compile the map and open it in Revision. Stand close to the wall, look along it and walk sideways. The joints should look deeper from this angle than when you face the wall straight on.

To compare, put the original wall material on an adjacent face at the same scale. Alternatively, make a second copy of the example with `$parallax` set to `0`.

## Adjust the result

| What you see | What to change |
| --- | --- |
| The bricks look stretched or too deep. | Lower `$parallaxdepth` to `0.01`. The default, `0.03`, means 3% of one texture repeat for a square pattern, not 3 Hammer units. |
| The joints stick out instead of sinking in. | Invert the height map so the joints are dark and the brick faces are light. |
| You want raised details, like metal studs. | Set `$parallaxcenter` to `0` to keep black areas on the brush face. Use `1` to keep white areas on the face, as in the brick example. The default, `0.5`, keeps mid-gray on the face. |
| The wall still looks flat in game. | Check that `$parallax` is `1` (it defaults to `0`), the depth is positive and the height map path points to a separate, valid VTF with visible light and dark areas. |

POM leaves baked lighting and collision unchanged. Use it where players get close enough to notice, such as a tiled passage or a brick doorway.

For a visible shaft of light across the wall, see [Volumetric lighting in Hammer](volumetric-lighting.md).
