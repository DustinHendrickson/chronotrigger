# The battle's display, lot 5 (shapes): routines without a native form, and what is decided

What is listed in [btlgfx.md](btlgfx.md) is not listed here again.

## Merged

- `CD:3616` BattleGfxCopyEdges: `window_hull` gives every row its edges itself
- `CD:38B6` BattleGfxWindowLine: the same
- `CE:E1C7` BattleGfxSpreadAllEdges: the turning line gives every row its edge itself (`window_line.c`)
- `CE:E7CC` BattleGfxSpreadEdges: the same

## How shapes are drawn

- **One routine for all with straight sides**: `window_hull(window, corners, count)` cuts a window to what lies between some corners, in any order. Triangles, beams, cones and the falling beam are only
  their corners. The sorting of corners, the four slopes and the cases by which side is longer are gone with it.
- **A corner is a dot.** The edge on the right is one more than the corner's column, so a cone that is shut is a line one dot wide, as it always was. A shape has the rows from its highest corner up to its
  lowest one, without the lowest.
- **Rows above and below stay.** No shape clears a window: the scripts do that with a command of their own.
- **The foot is line 212** (`SHAPES_FOOT`). `shapes_end()` is the row behind the last one of a shape that reaches it: 212 as long as the picture has the original's height, and the picture's own end in a tall one.
- **Sines** are true ones for what is drawn (`shape_sine`), with their fractions. `BattleGfxEffectSineTimes` keeps the battle's table and its whole dots, because layers move by it.

## Beyond the original's screen

- **Triangles** (`corners_in_picture`): a side that lies on the screen's border goes out to the picture's, and the two sides that meet it go on as they lean. A single corner on the border goes straight out. Corners
  that lie anywhere else stay.
- **Circles** (`growth`): one that covers the whole of the original's screen covers the whole picture from the same step on. When it closes again it comes in from the picture's corners, evenly, and has its own size
  when it leaves the screen's. The radius that the scripts count stays as it is, and goes round at 128 when it is drawn, as in the original.
- **The band across the middle** opens in proportion, so it is at the picture's edges when it would have been at the screen's. **The cross's bars** go from edge to edge. **The swaying beam** and **the falling
  beam** begin at the picture's upper edge.
- **Points of the action** are kept 8 dots inside the picture's sides and its upper edge and above its lowest 12 lines, so a beam reaches who stands beside the original's screen.
- **The turning line** cuts the whole picture through the middle of the original's screen. `slanting_line` is only the point of the border that it goes through.

## Others that belong to it

- A beam is as wide as `script.variables[14]` says, at right angles to its own direction. The original took the direction from a table with steps of 8 dots, so the beam's ends stood a little askew.
- A square takes its rows and its window from the first circle, whichever circle its operand names; its middle across and its width are the named one's.
- `BattleGfxScreenFightersOtherPalettes` leaves out who is drawn in the action's colours, in those that go round, or in its own (PALETTE_ACTION, PALETTE_ROUND), and the hands.
- The sprites before everybody (special 9) go through `battle_sprites_in_front`: a list that is there already gets them behind the menus' sprites.
