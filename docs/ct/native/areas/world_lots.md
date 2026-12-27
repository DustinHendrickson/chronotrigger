# The world maps: three lots

The rules are PLAN.md's; the record is `src/ct/world/<name>.c`, the native file has the same name in `native/ct/src/world/`. A lot writes its files
and nothing else, and may add to the header that is named as its own. All other headers are the lead's. Routines without a native form go into
`areas/world_a.md`, `world_b.md`, `world_c.md`, one line each: `` - `C2:5893` Name: reason ``. Those that nothing calls, and the commands no script
has, are in [world.md](world.md) already. A fixed fault gets its row in ORIGINAL_BUGS.md.

Done by the lead: `text_*.c`, `engine_start.c`, `main_loop.c`, `frame_interrupt.c`, `map_load.c`, `map_draw.c`, `map_scroll.c`, `map_lookups.c`,
`map_keep.c`, `object_slots.c`, `sprites.c`, all headers and all of `data/world_*`.

| Lot | Files (record names) | Own header |
|---|---|---|
| A, the party and the Dactyls | leader_walk, walker_steps, leader_boarding, leader_place_triggers, place_watch, follower_walk, follower_path, follower_boarding, travel_change, dactyl_leader, dactyl_shadows, dactyl_followers, geometry, chance_places, music | world_people.h |
| B, the Epoch and its screens | epoch_flight, epoch_travel, epoch_shadow, epoch_dial, epoch_dial_graphics, epoch_needle, epoch_ripple, epoch_signs, era_map, era_map_objects, tilted_ground, place_name_banner, native_places, object_pictures, and `world_touch.c`, which is new | world_craft.h |
| C, scripts and effects | script_run, script_branches, script_places, script_map, script_motion, script_layers, script_lines, script_loads, tile_upload, palette_fade, screen_fade, native_lines, native_loads, native_shapes | world_scripts.h, world_effects.h |

## For all

- **An object** is a `WorldObject`, and its routine is `bool Name(WorldObject *object)`: true when it is over. `object->state` 0 is its first frame;
  `object->frames` counts up by itself. A table of states becomes a `switch` in it, the states an enum. All parts of the record that read "the
  slot at $4E" take the object as an argument. The record's fields: +04 state, +05 frames, +07 look, +08 script, +0B picture step, +0E tiles,
  +10 to +1F place and speed, +20.. script; from +2E on they are `object->walk` for whoever walks or flies, and `object->numbers` for scripts
  (numbers[0] is +34, numbers[16] is +30). A follower, its Dactyl and that one's shadow are told by numbers[2] which they are (1 or 2). A place that the
  record uses for two things is two members: add one to WorldWalk (lot A) when it is missing.
- **Look byte** (+07) of the record: bit 7 on_map, bits 4 and 5 depth, bits 1 to 3 palette, bit 0 in_front. The high byte of the tiles word (+0E):
  bit 7 unsorted, bit 6 large. 0xA0: on the map, depth 2, palette 0; 0xA8 palette 4; 0xB0 depth 3; 0xB8 depth 3, palette 4.
- **Places** are 16.16 dots, the world 0x600 by 0x400 dots; `world_way_across`, `world_way_down` give the short way round, `world_wrap_x` and `_y`
  the place on the map. A "column" or "row" of the record is 8 dots, a big tile 16.
- **The frame** (`WorldFrameWork`): buttons, all objects in turn, `WorldRunFades`, `WorldShowLines`, the layers' scrolls, sprites. Nothing is
  a frame late, and there is no list of copies: write into `picture`, tiles and maps at once. `picture.brightness` is the brightness; the
  original's blank bit is brightness 0.
- **Buttons**: `buttons.held` (the record's `world_pad`) and `buttons.pressed` (`world_pad_new`), in the names of input/pads.h. By the record's low byte:
  0x80 BUTTON_A enters, boards, lands, flies; 0x40 BUTTON_X the menu; 0x04 BUTTON_SELECT the era's map; 0x01 BUTTON_Y the exchange, and the dial in the Epoch;
  0x08 BUTTON_B closes the dial and the era's map; 0x20 and 0x10 BUTTON_L and BUTTON_R. The directions are the same.
- **Sound**: `SoundRequest` at once. The waiting order at $1B.. with its rank, and the place for one a frame, are gone.
- **The story**: `game.story[STORY_PROGRESS]` is the story point; `world_event_flags()[0..15]` the event flags, in the story itself.
- **No limit of the console** (PLAN.md, section 3). Nothing here may leave anything out because a list, a slot, a line or a palette is full.
  Whatever is turned, tilted, scaled or bent goes in float, for every line that is seen (`picture_first_line()` to `picture_last_line()`), never for
  pairs of lines: grounds with `picture_ground`, single figures with `picture_figure`, windows with slanting or round
  edges with `picture_window_edges` (the shapes of window_shapes.h do that), waves with the scrolls by line and their fractions
  (`picture_lines_tall(NSHVC_LINE_SCROLL_X + layer)` and `NSHVC_LINE_SCROLL_X_SUB + layer`). Sprites have fractions already: `sprites.c` takes
  them from the object's place. The ring of the world is the only thing that comes round.
- **Windows of all shapes** (WIDE_VIEW.md, "Worlds"): "on the screen", "just below the screen" and the like go by `picture_first_column()` and the
  three beside it where a thing comes in from the edge. What decides something in the game goes by the original's 256 by 224.

## Lot A

- `game.travel` has the state: `by`, `guidance`, `craft`, `walkers` (0 the leader), `dactyl`, `wings`, `dactyl_status`; `game.arrival.x, y, facing` go along
  with the leader (`WorldPartyTileFromPlace`). `world_map.trail`, `exit_found`, `walker_scripts` and the counters of idling are in world_map.h.
- The leader begins anew (state 0) when `by` or `guidance` is not what it was. On foot: start, stand, step by the pad; start, run, done by a script
  (`walker_scripts[0]`, NO_WORLD_STEP until a script gives one). A step is 8 dots at one a frame; the target is the next tile; a tile blocks by either
  of its two upper quarters, and is marked by both. `WorldGroundRound` replaces the four fields at +34 and the words that led there. Idle pictures:
  0xA2 after 240 frames for the leader, 0xA3 and 0xA4 for the followers. The looks: 0xA8, in world 0x1F5 0xB8; followers 0xAA with tiles from 0x20, 0xAC
  with tiles from 0x40, in 0x1F5 0xB0.
- The layers scroll along with the leader: `WorldScrollBoth`; `world_map.moved_x, moved_y` say by how much, for the effects.
- place_watch looks for the exit, mark and event on the leader's tile (`place_signs`): exits and the others lie in big tiles, minding `on`. The triggers:
  bit 0 exit, 1 mark, 2 event, eight handlers in the record, a few `if` here. `WorldReadExitName`, `WorldReadMark`, `WorldReadEventScript` do the reading.
- Boarding: down or up first, then across; each who has arrived counts itself in (`WorldCraftCountBoarder`), and at three it flies.
- travel_change also says for the touch controls and for itself whether a craft is in reach (`WorldEpochInReach`, `WorldDactylsInReach`): one place for the
  rule. The story byte 0xD2 starts SCRIPT_EPOCH_FIRST_FOUND and state WORLD_SCENE. The boxes of WorldThingsTouch are twelve words in the record (C2:324C on):
  they are `static const WorldBox` with left, right, up, down.
- Faults to fix, with a row each: a followers' sign of 127 tiles; the endless loop in WorldFollowerTurn when the two are at the same place; the Dactyls'
  hold speed across takes the map for 1024 dots wide; the speed for 48 frames is wrong from 256 dots on; the old way of a Dactyl is read from scratch.
- geometry: sines from world_figures_tables.h. WorldDirectionBetween uses the table of a quarter by distance, the short way round. WorldThingsTouch the
  same way round. The chance numbers begin at the same place in every world; `world_map.chance_place` is VALUE_CHANCE.
- chance_places are routines of scripts (`void Name(WorldObject *object, s32 given)`, world_scripts.h); an answer goes to `world_map.answer`.
  WorldSpeedUpDown has a routine number: write it.
- music: WorldMusicRun watches the region that the party stands in (one big tile up) while it is on foot, fades for a second and starts the region's song (`world_map.region_songs`);
  `game.travel.song` is the song that is asked for. WorldStepSound and WorldStepSong are commands of scripts (world_scripts.h); a song goes through
  only when battles do not keep theirs (`game.story[STORY_BATTLE_SONG_OFF]`) where the step's `to` is 1. The rank of an order has no use any more; a song
  or a sound that lost its frame to another in the original is heard now: a row.

## Lot B

- **The Epoch**: `game.travel.epoch`, `epoch_status` (bits in world_craft.h), `chosen_time` (0 none, STAY_IN_THIS_TIME), `world_of_epoch`. The ground under
  it: `WorldGroundRound` and `WorldGroundBelow` (walker_steps.c, lot A). It hovers 24 dots over its tile, rises 48 frames, sinks 49. Its shadow lies 24 below
  it in the air. epoch_travel: a negative chosen_time stays; places 0x1D9 and 0x1F7 lead to 0x1B0 or 0x1D8, 0x1F2 without wings to 0x0F3 with a flag. Two faults
  there: the object's place is lost in the case of 0x1F2, and a 16-bit clear takes a byte too many. A script of a sort leads it: SCRIPT_EPOCH_... with
  `WorldStartEngineScript`, or its own `object->step`.
- `WorldEpochMayNotLand` (native_places): boxes in small tiles, the last one out: 0x1F0 rows 0x64-0x7E columns 0x41-0x71; 0x1F1 rows 0x76-0x7E columns
  0x60-0x6D; 0x1F3 rows 0-0x33 columns 0-0x0D; 0x1F4 rows 0x60-0x7E columns 0-0x1F. `WorldEpochCanLand` is this, the ground (GROUND_NO_LANDING in none
  of the six quarters) and the Dactyls' place, for the button and for world_touch.c alike.
- **The dial** (`WorldShowEpochDial`, a Flow): the world is kept and the picture dark when it begins. `picture_reset()`, wide and tall, `world_shown = SHOWS_DIAL`,
  sprites 8 and 16 dots with `world_dial_sprite_tiles`; mathematics as in the record (main and sub 0x11, layers 0x17, fixed colour 15, 15, 15). Objects in this
  order: needle, SCRIPT_DIAL_HAND, SCRIPT_DIAL_COLOURS, ripple, seven signs, SCRIPT_DIAL_IN. 18 frames in; then until
  `world_map.main_state` is no longer WORLD_OPENS_DIAL (it becomes WORLD_SCENE); SCRIPT_DIAL_LEAVE and 18 frames. The needle turns 4 of 1024 a frame, passes over
  the era the party is in, and turns round at the ends. Places: `dial_places[story >= 0xCC]`. Colour 209 is made white after the dial's colours
  are loaded as the source of its fade (COLOURS_OF_DIAL).
- *The needle* is the triangle of `dial_needle` about (0x84, 0x70), turned by the true angle. It has no art: it is a window in which the mathematics
  lighten the ground. So it goes through `picture_window_edges(0)`: for each row's upper edge, in float, where the two outer sides of the triangle cross it, nothing
  above and below; use and mathematics of the window stay as in the record. That is the window's own resolution, and no lists of lines are needed.
- *The ripple*: the ground of the dial goes through `picture_ground(&world_dial_ground_tiles, &world_dial_ground_map, first, end)`, GROUND_REPEATS. The original's
  line L has a = d = cosine and b = c = sine an eighth of a turn further (0x80 of 1024), 4 of 1024 on for each line, and all of it a line up in each
  frame. The plane's dot at column x, line y was: `(a (x + scroll_x) + b (y + scroll_y)) / 256` across, with c and d down; scroll -128, -112, centre 0. For each
  edge take sine and cosine of its own angle in float (sinf, cosf; the original's reach 255/256), not from the table.
- `WorldDial.touched` and `touch_choice()`: a taken era turns the needle there, and goes when it is there already. The needle's order of eras is
  that of the targets.
- **The map of the era** (`WorldShowEraMap`, a Flow, SHOWS_ERA_MAP; 0x20 in the mathematics, the backdrop alone): `WorldDrawPlane(PLANE_LAYER_1_OVER_2, left_out)`,
  in world 0x1F5 PLANE_LAYER_2_ALONE; left_out 0x10 (colours 0x40 to 0x4F) in world 0x1F3, else 0. The plane has the whole world at full detail: a
  dot of the original's picture is 16 of the plane's across and 8 down, and its first dot was (16, 48). So the turning point (leader x / 16 + 16, y / 8 + 48)
  is the leader's own place on the plane, and the matrix is multiplied by 16 and by 8. Sizes from `era_map_sizes` by step, 32 steps in and out; a = 2048 cos / across
  and so on, in float. GROUND_ENDS. The marks' places are an eighth plus 0x20 and plus 0x30, as in the record. The backdrop's blue goes from 0 to 15 twice,
  7 lines a step: `WorldShowEraBackdrop`, with `picture_lines_tall(NSHVC_LINE_FIXED)`. Names: `era_map_names`, 0x6C before story point 0x36 and 0x6B
  before bit 0 of `world_event_flags()[6]` become 0x6F. 17 frames at the end.
- `WorldScreenLanguageChanged`: the dial's sprite tiles, or the era's name.
- **The tilted ground** is in one scene of the first world. ROUTINE_DRAW_WORLD_SMALL (native_loads, lot C) makes the plane, ROUTINE_GROUND_START and _DRAW lay it with
  `picture_ground`, GROUND_ENDS, `picture_first_line()` to `picture_last_line()`. The original: for line L (it worked out pairs) `near` = foot + tilt * (L / 2 - 56) / 256 and
  `far` = way + tilt * (L / 2 - 56) / 256, tilt from world_ground_tilts, a = size cos / near, b = size sin / near, c = -size sin / far, d = size cos / far, in the 8.8 of the
  matrix, sine and cosine to 255; begins with foot 0xA0, way 0x60,
  size 0x80, place (0x40, 0x70), ahead (0, 0x70). Middle: place + (b, d) of the middle line times ahead; scroll = that - 0x80 across, - 0xE0
  down. Do all in float for each edge, with the plane's 16 and 8, less its first dot (16, 48). `near` and `far` stay above 0 above the screen too: hold
  them at a small number. A script moves tilt, size and place by VALUE_GROUND_...; the picture is laid anew when it draws.
- **The place's name** (place_name_banner): 16 sprites at most of `world_sprite_tiles` from NAME_TILES, the upper row of letters 12 columns wide, the lower one 16 tiles on.
  A TextWriter of its own (`world_name_writer`), `world_name_sprites` by length, and in Japanese `world_name_offsets`. `place_name_again` draws it anew.
- **object_pictures**: a frame of a picture script. A step that shows with x 0 lasts for ever. `picture_left` counts; `stopped` shows on without
  counting. PICTURE_ADD and PICTURE_CLEAR go through `WorldValueGet` and `WorldValueSet`; PICTURE_PUT_TILES copies from world_moving_tiles.
- **native_places**: routines of scripts, as for lot A. WorldSpeedUpBySlot: a 32-bit speed in numbers 0 to 3.
- **world_touch.c**: `TouchGame WorldTouchGame(void)` as input/touch_game.h and docs/ct/native/TOUCH.md say; ff6/native/ff6/src/world/world_touch.c is the
  pattern. By `world_shown`: TOUCH_DIAL with a target for each era (dial_signs), `chosen` the needle's, `era` the party's; TOUCH_LOOK for the era's map; for the world
  TOUCH_WALK while `main_state` is WORLD_WALKS and the pad leads, else TOUCH_WATCH. The deed: on foot DEED_ENTER with an exit underfoot,
  DEED_BOARD_EPOCH or DEED_BOARD_DACTYLS with a craft in reach; flying DEED_LAND where it can land, DEED_GO over a place in the air. Spots: SPOT_MENU, SPOT_PARTY from
  story point 0x49 on, SPOT_MAP, and in the Epoch SPOT_TIME.

## Lot C

- **A script** is a run of `world_steps`; the commands, with what `what`, `to`, `x`, `y` are, and all values stand in data/world_script_tables.h.
  `WorldRunScript` runs steps until one says SCRIPT_WAITS; `command_state` and `wait` are 0 as each new step begins. The commands are functions
  `(object, step)` in the files world_scripts.h names, and script_run.c has the table by WorldCommand and that of the routines by WorldRoutine, the names being the ones in
  world_scripts.h. A field and a byte of the record are one command now: the merged function has all tags.
- The time of STEP_MOVE, STEP_SHOW, STEP_WAIT, STEP_SCROLL_...: x frames, 0 for ever. STEP_LOOP takes one off its value and jumps while that is not 0.
- `WorldValueSet` keeps a value in its own type: a byte goes round at 256, a fixed colour at 32, x and y keep their fraction. VALUE_LAYER_n_COLUMN and _ROW are
  the layer's place in tiles of 8 dots. VALUE_LINES_1 and _2 are `world_line_channels[n].shown`. VALUE_GROUND_... are world_tilted_ground's.
- script_map: STEP_OPEN_MAP ends in `WorldGoTo`; STEP_SET_TILE in `WorldPutBigTile`; STEP_DRAW_LAYER in `WorldDrawLayer`. A layer of the data is 1 or 2, of the program 0 or 1:
  look at how world_script.py gives it.
- script_motion: STEP_SCROLL_MAP takes the object's speed for both layers, and the fractions add up; the speed 16.16. Let the picture have the fraction too where
  it is slower than a dot a frame (`Layer.scroll_x_part`) when that is what moves slowly in the scene.
- script_loads, native_loads: "unpacking" is noting which block is asked for (`world_map.asked_kind`, `asked`, `asked_colours`). STEP_PUT_TILES copies from it, all at
  once: tile_upload spread it over frames for want of time. No more tiles than the block has. ROUTINE_MAKE_BLOCK_PATTERN: ten tiles, four patterns of
  world_dot_patterns in colour 1, two tiles each, then two full of colour 15. Story: FLAG_A 0xAA bit 0, FLAG_B 0x19A bit 3, ASK_FLAG 0xF7 bit 1, BYTE_A 0xCE, BYTE_B 0xDA,
  STORY_BYTE 0xCC, ASK_STORY_NUMBER `(world_event_flags()[2] & 0x3C) >> 2`, SONG_PLAYING `game.song`, KEEP and CHANGE_SONG_IN_BATTLE 0x1ED = 1 and 0.
  CLEAR_SHARED: a byte nobody reads. DRAW_WORLD_SMALL: `WorldDrawPlane(PLANE_LAYER_1_OVER_2, 0)`; ERA_TILE_MAP has nothing left to do, the plane has its map.
  The scene of the tilted ground sets VALUE_MODE to 7: `picture.mode` is not to become 7 then, the ground lays itself over its lines; any other value sets the mode
  and takes the ground away (`world_tilted_ground.on`, `picture_ground_off()`).
- palette_fade: a fade of `world_fades` for a line of 16 colours: 32 steps of so many frames, from the colours as they are to the ones asked for, each by its own
  way; the original's levels stay. Frames 0: at once. COLOURS_OF_WORLD is `world_map.colours`; COLOURS_BESIDE the record's second_colours; COLOURS_OF_ALL
  COLOURS_SHARED; COLOURS_ASKED_FOR `asked_colours`; COLOURS_FIXED world_fixed_colours; COLOURS_OF_DIAL dial_colours.
- screen_fade: brightness 15 to 0 and back, a level each `numbers[0]` frames. The fault: a fade out at once leaves its flag set and holds up the next.
- **Lines**: two channels for scripts and one for layer 3, `WorldLineChannel`. A routine sets the kind and moves `phase`; `WorldShowLines` (script_lines.c) works out all visible
  lines from it in every frame, with the fractions, and takes them off when nothing is shown. The round windows go through WindowRoundDraw, WindowRadiusForPicture
  where one opens the whole picture. Circles: radius numbers[0]; long ones radius numbers 0 and 1, length 2 and 3. A light list moves 8 lines a frame; ground light
  begins at the line in numbers[0]; the wipe has its speed in numbers[0]. Noise: layer 1 across and layer 2 across from world_noise, both 32 lines on in each frame. Sway:
  layer 2 across, strength numbers[0], angle numbers 2 and 3. Heave: down.
  Scripts make light flicker by showing the channels in turn, a frame each.
- script_layers: what moves layer 3 also takes `world_map.moved_x, moved_y`, so that it goes with the map. Layer 3's scrolls live in `picture.layer[LAYER_3]`.
- Faults to fix, with a row each: the heave's -256 at the angle 0x200; the interlaced waves of layer 3 read their angle at a wrong place; the fade out at once.

## Between the lots

A calls B: `WorldEpochIsHere`, `WorldEpochMayNotLand`, `WorldDactylsAreHere` (epoch_travel, B). B calls A: `WorldGroundRound`, `WorldGroundBelow`, `WorldTargetNextTile`, `WorldAtTarget`,
`WorldPartyTileFromPlace`, `WorldThingsTouch`, the sines, `WorldOrderPictureSong`, `WorldEpochInReach`. Both call C: `WorldRunScript`, `WorldValueGet`. C calls B: `WorldPictureScript`, `WorldSetPicture`,
`WorldMoveObject`. All are in the headers; nobody waits for anybody.
