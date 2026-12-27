# The battle's display, lot 6 (layers): routines without a native form, and what is decided

What is listed in [btlgfx.md](btlgfx.md) is not listed here again.

## Merged or left out

- `CD:04A6` BattleGfxHoldForFullScreen: the pause screen holds the battle by itself (`pause/pause.h`)
- `CD:107D` BattleGfxUnpackEffectMaps: the data has the pictures as cells (`effect_maps`)
- `CD:1221` BattleGfxTileTurned, `CD:1229` -TileUpsideDown, `CD:1275` -TileMirrored, `CD:127A` -MirrorTile, `CD:12B8` -TileAsIs: the data has the tiles as they are shown (`effect_screen_tiles`)
- `CD:13CA` BattleGfxTilePlaneField and `CD:13DC` to `CD:13E2` BattleGfxPlaneField3 to 0: the same for the sprites' tiles (`effect_sprite_tiles`)
- `CD:13EE` BattleGfxSpriteTileTurned, `CD:13F6` -SpriteTileUpsideDown, `CD:13FE` -SwapPlaneRows, `CD:1445` -SpriteTileMirrored, `CD:144A` -MirrorSpriteTile, `CD:1488` -WidenTile, `CD:1509` -SpriteTileAsIs: the same

## An effect's course

- `BattleGfxStartScreenEffect` only gets the effect ready. The action's script starts it by counting up variable 0x1B, which is `screen_effect.running`, and waits for its end by the same. `BattleGfxPlayScreenEffect` starts it itself.
- Effect 0x88 has the form 0x88 when the fighter 7 is the second target (`action_show.targets[1]`), 0x89 when he is the first, else 0x8A.
- The place fades and the frames that go with it are as they were (31 in the last battle, 15 where layer 3 is seen, 2 to take the layers off). The frames that went by with sending tiles are gone.
- `BattleGfxShowEffectMap` notes the picture in `shown_map`, sets `map_quarter` back to 0 and `map_waits` to false. The cells are written by `BattleGfxSpreadEffectPicture`, which `BattleGfxBuildScrollTables` calls in each frame in which an effect has layer 3.
- A number past the effect's pictures empties the quarter: scripts do that to clear it.

## The effect's picture in a larger window

The original's screen saw 256 by 224 dots of a square of 512, made of four quarters. What it saw is always shown as it was. Round it, `effect_tile_maps.c` decides for each side of the quarters that the screen touches, by the picture there (P) and the one in the next quarter (N):

| P | N | what is seen past P |
|---|---|---|
| the same picture as N | | N, as the square has it |
| goes on at that edge | has its dots where P's are | N |
| goes on at that edge | does not join | P over and over; mirrored in turn if its two edges do not fit |
| ends | fills its quarter | nothing: it is kept ready there, or was moved away to flicker |
| ends | does not | N below and above, nothing beside |

- A picture that fills its quarter goes on at each edge that it reaches. To fill a quarter is to reach both sides, and the head or the foot. A picture whose lowest row of cells is empty is taken as 15 rows high; one of 14 rows is a ring and reaches neither head nor foot.
- Effects and commands have hexadecimal numbers here and below.
- The table `reaches` has the effects whose pictures go on without filling a quarter. All pictures of 00, 02, 1C, 22, 23, 2B, 3A, 3E, 3F, 48, 66, 6A, 70 and 77 go on to all sides: discs, lightning, lumps, bubbles, a grid, of which the screen saw a cutting. If such an effect has several pictures they are mirrored, never repeated, so that a movement looks the same beside the screen from picture to picture. Whirlwinds, beams and lightning that strike somebody (06, 1D, 35, 36, 3C, 45, 5B, 5F, 63, 73, 83) go on upwards, columns (17, 31, 61) up and down, the pillars of 67 downwards.
- What does not go on is there once across, whole: the screen always touches just one copy of a quarter, and that one is shown. If the screen lies beside the quarter to the dot, as when effect 48 moves its picture away by 256 dots in every other frame, it is shown nowhere.
- Down nothing is left out: the square goes round after 512 rows, and the tallest picture has 262.
- The map is 2048 dots wide and 512 high, laid out about the middle of the screen. It reaches 896 dots past the screen at each side. At 32:9 a place's edge can move the screen by its margin, and then 540 are seen at one side; waves take up to 96 more.
- In LAYOUT_LINES a line that stands more than 96 dots from the layer's place has drifted off by itself (effect 75, whose lines go round many times). Such lines show the picture as the original's layer had it, again after every 512 dots; it is a second time in the map for them, from EFFECT_ROUND_ROWS on.
- It is laid out again only when the layer comes to other cells of 16 dots, or shows other pictures. Waves and shaking do not count.

## Layer 3 and the look

- `RestoreLayers` gives layer 3 back and sets the look (`battle_look`) in the same step, so no frame has one without the other.
- After effect 40 (special command 11) a part of a special enemy is gone and `special_enemy.ends` is true: from then on the look stays as each effect leaves it. Followed through all their ways, no effect's scripts end with layer 3 on the main or the second screen, so it is not seen from there on, as before. `RestoreLayers` takes it out of the look in the step in which the layer becomes the place's again. `keeps_picture` goes the same way; nothing in the game sets it.
- The ending without the enemy (effect 87) has no picture and mixes nothing: layer 3 is off, and its map is empty, until the field takes the screen again. The one with the enemy (84) ends with layer 3 off and is restored while the scenery comes to rest.

## Scrolls and waves

- All lines of the picture have a scroll of their own. `line & 31`, or 63 in the layout of the tall waves, counts from the battle's line 0, and goes on above and below the screen.
- In LAYOUT_LINES two lines have one value: lines 2n - 1 and 2n are pair n, `(line + 1) >> 1`, below 0 too. `effect_line_scroll` has the layer's own place in it, so nothing is added but the slide.
- Layer 2 of the last battle goes by its own waves alone once the windows stand, as before: no scroll of the place, no shake. It is shown from the nearest multiple of 256 dots, so it does not jump when the layout changes.
- A shake reads its distance across at the number of frames between two distances and one more, the one down at 65, each plus the battle's frames: so they differ.
- The two records of a flash begin with clocks of their own (`flash_times`), so `BattleGfxShakeScreen` copies them whole and does not use FieldColourMoveStart, which would set them to 0.
- WindowLogic with its top bit made the second window the screen's last column where no effect draws it. It is empty here: in a wide picture that column would stand as a line in the place.
