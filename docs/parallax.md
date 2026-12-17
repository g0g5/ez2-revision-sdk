# Parallax occlusion mapping

To give a brick wall recessed mortar in EZ2 Revision, supply a height map alongside the normal map in a `LightmappedGeneric` material. Replace the three texture paths with your own VTFs:

```vmt
"LightmappedGeneric"
{
    "$basetexture"             "brick/wall"
    "$bumpmap"                 "brick/wall_normal"
    "$envmap"                  "env_cubemap"
    "$normalmapalphaenvmapmask" "1"

    "$parallax"                "1"
    "$heightmap"               "brick/wall_height"
    "$parallaxdepth"           "0.03"
    "$parallaxcenter"          "1"
}
```

- Paint brick faces white (height 1) and the deepest joints black (height 0). LUX reads the **linear red channel** of `$heightmap` using the base texture's UV transform. Normal-map alpha remains available for reflections.
- `$parallaxcenter` is the height that stays on the brush surface. Use `1` for recesses only, `0` for raised details only, or the default `0.5` for both.
- `$parallaxdepth` sets the full black-to-white relief in base UV units. The default `0.03` corresponds to 3% of one repeat for square mapping. Start small to avoid stretching near edges.

`$parallax` defaults to `0`. LUX skips the height search unless it is enabled with a valid height texture and positive depth. The effect shifts material samples in the surface and projected-light passes; geometry, silhouettes and baked lightmap coordinates stay fixed.
