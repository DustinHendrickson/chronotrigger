# Scenery beside narrow places: how far it is

State of 2026-12-26: every place that needs sides has them, 450 in all. What each has is in
[WIDE_VIEW.md](../WIDE_VIEW.md), "Beside narrow places".

- `src/field/map_sides.c` lays the finished tiles beside the layers and takes them away again.
- `tools/convert/field_sides.py` has the rule for rims of one colour, the cutting of pieces into each other and the
  format; `tools/convert/field_side_patches.py` the composed places, a line each.
- `PART(field_sides)` is in `src/data/parts.h`. game.dat has to be made anew.

These have only a plain rule, and could be made finer:

| Place | What stands there |
|---|---|
| 09F | the sand goes on; the rock at the right rim ends there |
| 16F | black beside the hall |
| 1DF | the outer rays once more |
| 133 0EE 143 194 | the dark, with the wall ending near the rim |
| 0A5 | dark round the hill, and its edge |
