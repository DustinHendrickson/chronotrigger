# The field: five lots

The rules are PLAN.md's; the record is `src/ct/field/<name>.c`, the native file has the same name in `native/ct/src/field/`. A lot writes its files and
nothing else. All headers are the lead's. Routines without a native form go into
`areas/field_a.md` to `field_e.md`, one line each, as in [field.md](field.md). A fixed fault gets its row in ORIGINAL_BUGS.md; the faults known already are
named below, with the lot that fixes them.

Done by the lead: `main_loop`, `place_setup`, `field_interrupts`, `battle_handover`, `battle_return`, `layer_drift`, `map_layers_load`, `map_layer_setup`,
`map_tiles_draw` (with `map_layer_fill`), `tile_graphics_load`, `sprite_palettes`; new: `field_state` (the shared state), `field_video`, `field_view`, `map_sides`,
`field_touch`, `event_commands` (the table of commands), `event_movies`; all headers and all of `data/field_*`. Merged into those or without a native form:
`screen_registers`, `error_screen`, `object_picture_upload`, `object_tile_buffer`, `sprite_slots`, `map_strip_places`, `map_strip_draw`, `map_strip_upload`,
`map_row_send`, `map_scroll_edges`, `block_transfers`, `processor_entries`.

| Lot | Files (record names) | Headers |
|---|---|---|
| A, walking, scrolling, requests | map_scroll_frame, map_scroll_pixels, map_scroll_limits, walk_pad, walk_walls, walk_ground, map_block_copy, map_tile_changes, place_requests, talk_and_chests, menu_trip, field_sound | field_map.h, field_frame.h |
| B, the objects | object_rows, sprite_list, object_move, object_ahead, object_heading, object_poses_run, object_shown, object_sprite_place, object_poses, party_follow, party_pictures, event_object_animation, event_party_formation, event_player_control | field_objects.h, field_events.h |
| C, scripts: how they run, and their numbers | event_run, event_start, event_functions, event_object_switches, event_branches, event_values, event_compare, event_conditions, event_memory, event_variables, event_waits, event_characters, event_object_facing | field_events.h |
| D, scripts: what they do | event_object_walk, event_object_jumps, event_object_place, event_dialogue, event_belongings, event_party, event_map_change, event_layers, event_palettes, event_sound, event_screen_colour, event_special_scenes, palette_animation, screen_fades | field_events.h, field_colours.h, field_frame.h |
| E, windows, lines, effects | dialogue_window, window_tile_map, choice_pointer, dialogue_shades, credits_lines, screen_lines, screen_shapes, tile_animation, colour_fades, colour_parts, tunnel_scene, tunnel_picture | field_frame.h, field_colours.h, field_video.h |

## For all

- **Read first**: the heads of field_video.h, field_map.h, field_objects.h, field_events.h, field_colours.h and field_frame.h. They say how each part works, and
  each field has the address it stands for.
- **Three units** (field_map.h): a tile (16 dots), a place (256ths of a tile, so 16ths of a dot), a dot. The view's edges are in units of 8 dots.
- **Objects**: the record's index is twice the number, here it is the number. The low byte of its x and y is where in the tile it stands. `out_of_play` is bit 7
  of its type. A routine that read "the object at $6D" takes a `FieldObject *`, or uses OBJECT_NOW in a script command. `NO_OBJECT` is nobody, where
  the record has 0x80. A place in the list goes from `object_count - 1` down to 1 where the record goes from the last to the second.
- **No limit of the console** (PLAN.md, section 3). Each object has tiles and a palette of its own, so nothing is searched for, given back or refused, and
  nobody stays hidden for want of room. Each change of picture is shown in its own frame, all sprites are drawn, no list is cut short, and all scripts have
  their turn in the frame that is theirs. What is turned, tilted, scaled or bent is worked out in float and drawn at the window's resolution: the tunnel's
  ground with `picture_ground`, round and slanting windows with `picture_window_edges` or the shapes of system/window_shapes.h, for all lines from
  `picture_first_line()` to `picture_last_line()`. What scripts can see (which slot, which number, how many) keeps the original's answers.
- **Wide pictures** (WIDE_VIEW.md, "Places"): rules, scripts, talk and walls go by the original's screen, `on_screen`; only drawing goes by `in_picture` and
  FieldInPicture. Sprites and spots are given on the original's screen; `field_slide_x`, `field_slide_y` are added when they are shown, and nowhere else but in
  windows and lines, which are the picture's.
- **Drawing**: only the routines named ...Show write `picture`; the frame work calls them, from the state the last turn has left. FieldScreenShow has taken away all
  lines and windows of the frame before.
- **Sprite colours** are changed with field_colours_change, field_colours_turn, field_colours_set, FieldColoursPut or
  FieldColourSet and nothing else. All of them reach those who have the palette's number, and those who are only seen at
  the side of a wide picture by the number that they would have.
- **Waiting**: a Flow that lets a frame pass ends the step with `return FieldFrameEnds();`, or with `return FieldStandStillFrame();` where the map goes on
  scrolling. Script commands never wait.
- **A fade out of the main loop** ("darkens"), a frame: brightness 1 less, MapWalkAndScroll, FieldMoveColours, FieldFrameEnds, until it is 0. Each file has its own
  few lines for it; battle_return.c shows the form.
- **Buttons**: `buttons.held` and `buttons.pressed` are by the player's settings: ask them for the WORK_ names of menu/menu.h, never for BUTTON_ (a work can lie on another
  button than its own). The record's `action_` bits: 0x80 WORK_CONFIRM, 0x02 WORK_DASH, 0x40 WORK_MENU, 0x01 WORK_EXCHANGE. The directions are BUTTON_UP and so on in
  both. The pad as it is: `buttons.bare` held, `pad_pressed` just gone down; ask those for BUTTON_.
- **Leaving a place**: set game.arrival, then `event_leave(...)`; the routines above see it in `field_leaves` and come to their end.
- **Numbers and tables**: random_numbers, sine_table, fine_sine_table, facing_of_angle, quarter_directions, small_wave_offsets, ground_slopes are in
  data/field_numbers_tables.h.

- **Shared variables** are all defined already: field_state.c, map_layer_setup.c, field_video.c, sprite_palettes.c, place_setup.c, battle_handover.c. A lot defines only its own statics.

### Routines that the record does not have by these names

Each is declared in a header and wanted by others, so it has to be there when the lot is done.

| File | Routines |
|---|---|
| map_block_copy | MapDrawCopy |
| map_tile_changes | MapOpenDoor, MapOpenChest |
| walk_walls, walk_ground | MapObjectBlocksStep, MapChestOn, MapGroundAtSpot, MapHeightCloses, MapStepTaken |
| talk_and_chests | FieldTalkPartner, FieldChestAhead |
| field_sound | FieldBattleMusic, FieldMusicBack |
| object_shown | ObjectLetGo |
| object_heading | FieldRandom |
| party_follow, party_pictures | PartyTrailRestart, PartyFollowerStep; PartyMoveBySpeeds |
| event_run | EventBeginFunction |
| event_memory | EventMemoryGet, EventMemorySet |
| event_compare | EventCompareBytes, EventCompareWords |
| palette_animation | FieldMoveColours, FieldClearMovingColours, FieldColourMoveStart |
| colour_parts | colour_parts_dark, colour_parts_light, colour_darken, colour_lighten |
| dialogue_window | FieldDialogueStart, FieldDialogueClose, FieldDialogueAgain |
| choice_pointer, dialogue_shades | FieldChoiceShow; FieldDialogueShade |
| screen_lines | FieldLinesShow, FieldWavesStep |
| screen_shapes | FieldStepEffect, FieldEffectShow |
| tunnel_scene | FieldTunnel |

## Lot A: walking, scrolling, requests

- **MapWalkAndScroll** (map_scroll_frame), in this order: nobody to talk to (`field_party.talk`); the step is the ground's push, the pad's 0; MapWalkByPad if there is no
  choice and `player_control`; MapStepAgainstWalls if `field_map.scrolls`; the leader gets the step unless a limit's edge takes it (MapLeaderStepAtEdges);
  MapViewStepAtLimits; MapLayerTravel; MapScrollLayers.
- **The view stops** (map_scroll_limits) when its row or column is past the limit; in the limit's own tile it may go to the end (dot + step >= 16) or to the
  beginning, not past it; else it waits for the leader's place on the original's screen, low byte: to the right and down it stands still while 0x80 or
  0x88 >= the leader's, to the left and up while the leader's >= 0x80 or 0x88.
- **MapLayerTravel**: a goal of a script (`goal_state`): one dot a frame towards goal_left, goal_top, which are in units of 8 dots; when both are reached,
  SCROLL_ARRIVED. The sums are s8: layer 1 step + rest + event; a layer that goes along step + drift + rest + event; one on its own drift + rest + event. Whole dots
  go toward zero, the rest keeps its sign. `event_scroll_frames` counts down and clears the events' steps at 0; 0 from the start means for good.
  A layer of half speed counts in halves of a dot. MapScrollLayers writes both `field_map.layers[].x, y` and `field_screen.scroll_x, scroll_y`.
- **Shaking** (`field_map.shakes`) by the frames of the time played: every other frame a dot to the side or up or both. It is shown and moves nobody: `field_screen.shake_x, shake_y`,
  0 or 1, each frame anew, 0 when it is off. The sprites and the layers shake but for those that are on their own. Where the view stands at 0 the original had none; here it
  always shakes, as nothing past the edge is seen.
- **MapAlignViewToTile**: 1 begins (across: to the right if the leader's screen x >= 0x80, else left; down: y >= 0x88 down, else up), 2 goes on until both are on
  a whole tile, then 0.
- **The pad** (walk_pad): a dot a frame, two with WORK_DASH held. Step 0x10 is a dot.
- **Walls** (walk_walls): the body is 7 dots to each side; the corners are tested and it slides along them. MapObjectBlocksStep: objects from the last to 1, not the
  party's, closer than 0xE0 places both ways: it is `field_party.talk`, and stops the step if it is solid. The record has carries left over in a few of the distances: leave
  them out and list them.
- **Ground** (walk_ground): on a slope `across` is the low byte of x, shifted (complemented for one from the right), height = beginning + across - (low byte of y >> 2), beyond it
  when (side ^ height) & 0x80. A ladder makes the step y +-0x10. MapHeightCloses: apart: closed only for a leader at height 3; level 0 closed; 3 open; else open if equal or
  the leader is at 3. MapStepTaken: the exit if none is waiting; the door a tile below (above when going up); the height kept unless apart; priorities; marks; the push,
  0x08, 0x10 or 0x20 in the ground's way. `MapGroundAtSpot` is MapGroundAt and MapTreasureOrGround's ground; the test for a chest is MapChestOn.
- **MapCopyBlock** goes forward row by row, so a block over itself repeats: keep it. The parts are MapCopyParts. MapDrawCopy draws the target anew in the layers asked for.
- **Doors** (map_tile_changes), by the tile of layer 1 at the door: 0xE6 narrow, 1 by 2 tiles; 0xEC right half, 2 by 2, foot at the left; 0xEE left half; 0xFA high, right half,
  2 by 3; 0xFC high, left half. Opening is each tile's number plus 1. Reopened after a menu the numbers are fixed: narrow E7 below E7; right ED EF, above EB at the right, E9
  at the left; left EF ED, above E9, EB; high right FB FD, above F9 right, F7 left, then F3 left, F5 right; high left FD FB, above F7 left, F9 right, then F5 right, F3
  left. The record sends them as big tiles by offset: offset / 8 + 256 is the map's tile. The original remembered 16 doors; so does `opened`, which no place fills.
- **FieldDoRequests**, in this order: the two fades a step (FieldFadeBrightness, FieldFadeColour); leave; menu; door; chest; map copy; battle.
  - leave: the fade out, then game.left = the place, the leader's tile and facing ^ 1, game.arrival = exit_taken, `event_leave(WAY_PLACE, 0)`, done. Nothing else in that turn.
  - menu (`menu_asked`): the picture fades out while the map scrolls without the pad and the colours go on; 0 is FieldOpenExchange; with bit 7 the argument is its low 6 bits
    and the menu `menu_asked >> 6`: 2 MENU_SHOP, 3 MENU_NAMING; else odd MENU_START, even MENU_SAVE. FieldLeaveForMenu before it. MENU_GAME_BEGINS:
    `event_leave(WAY_PLACE, 0)`. Else FieldComeBackFromMenu, menu_asked 0, menu_done set, FieldShowAgain.
  - map copy: FieldAlignView runs while the objects move (a frame each), then MapCopyBlock and MapDrawCopy with `layers_to_redraw`.
  - battle: if FieldPrepareBattle says nobody: battle_done and a FieldStandStillFrame. Else BattleRun, request and done, FieldReturnFromBattle; if `field_leaves` says
    nothing, FieldReopenDoors and a FieldStandStillFrame. The battle puts the frame work back itself; FieldReturnFromBattle takes the picture.
- **menu_trip**: START was the original's own pause; the pause screen has its place, so leave that out. Exchange button: FieldAskExchange: an open window goes to the other
  place (`dialogue.place ^= 3`); else it needs STORY_PROGRESS >= 0x49, player_control, no choice and not menu_forbidden. Menu button: player_control, no choice, not
  menu_forbidden. Without it FieldMoveChoice while `dialogue.choice` is not CHOICE_NONE. The way out: a step darker a frame with play_time_stopped, then
  FieldLeaveForMenu, MenuOpen(MENU_MAIN), FieldComeBackFromMenu, FieldTakeNewParty, ObjectSpritesClear, FieldShowAgain. MENU_GAME_BEGINS as above.
  - FieldLeaveForMenu: an open dialogue begins anew (FieldDialogueAgain); game.arrival's tile and facing are the leader's. The objects stay as they are in memory, so nothing
    else has to be put aside but the waves of layer 3 (`field_screen.waves`), which MapClearLayerState clears.
  - FieldComeBackFromMenu: FieldLoadTileGraphics, MapLoadLayer3Tiles, MapLoadColours, MapClearLayerState, MapLayersLoad, EventLoadScript, the waves back,
    EventRunPlaceScript, ObjectPoseMake for `large_object`. If gathering is PARTY_TWO_GO or PARTY_ONE_GOES the followers are put where the leader is, player_control true,
    gathering PARTY_IS_THERE.
  - FieldTakeNewParty: if game.march is not `known`, EventRestartObject for each of `characters` in the order 0, 1, 2, 4, 3, 5, 6; known = march; the new members get the
    places, depths and trail places of those whose place in the march they have.
- **talk_and_chests**: a text that waits FOR_THE_BUTTON goes on (`dialogue.wait = 0`) and that is all. Without control nothing. FieldTalkPartner takes the first from the last object down that is
  on_screen: 28 dots ahead (0x1C0 places), 12 aside (0xC0); it writes nothing, the record's search did. FieldChestAhead looks at the leader's tile and the one ahead as the record does.
  Both are used by the touch controls too. A chest is looked for in any case. Texts: CHEST_TEXT_ITEM (dialogue.writer.item), CHEST_TEXT_MONEY (inserts), CHEST_TEXT_EMPTY; nothing
  while a window is open; `what` with bit 14 opens without a word. Items and money through battle/battle.h: BattleHasItem,
  BattleAddItem, BattleTakeItem, BattleCanPay, BattleAddMoney, BattlePay.
- **field_sound**: FieldStartMusic: if game.story[STORY_BATTLE_SONG_OFF] is not 0, game.song is asked for again and nothing else. Else song volume (0, FF, FF); if the record's song has
  bit 7, that is all; else game.song = it, SOUND_SONG. Doors and chests: SOUND_EFFECT_LOWER, side = low byte of the leader's screen_x. FieldBattleMusic: with BATTLE_MUSIC_PLAYS_ON
  SOUND_EFFECT_SET 1; else SoundWantEffectSet(SOUND_SET_OF_BATTLES), SOUND_SONG_KEEP battle_song. FieldMusicBack: lost and not allowed: set of places, song volume (0, 0, FF), SOUND_SONG_KEEP 0x26,
  song volume (0x80, FF, FF), both effect volumes (0, FF); music played on: SOUND_EFFECT_SET 0; else set of places, song volume (0, 0, FF), SOUND_SONG_SECOND_PART game.song, song volume
  (0x40, FF, FF), effects full.

## Lot B: the objects

- **FieldRunObjects** (main_loop.c) calls, in this order: scripts, colours, ObjectsMoveAndShow, ObjectPosesRun, SpriteListBuild.
- **Shown or not** (object_shown). By the original's screen: tile * 2 >= view left - 4 (not below 0), < right + 4, >= top - 2, < bottom + 5; OBJECT_BARE without the margin at the top.
  `in_picture` is the same with the picture's edges (FieldInPicture round the figure). Taken in: animation_step 0, pose_ticks 0, NO_POSE, ObjectTakePalette. Let go: palette number, row, and if it
  speaks (`dialogue.speaker`) and place_wanted is DIALOGUE_BY_GAME its window rolls up. A counted animation of one who is not there is held at 2. Somebody who is only in_picture has
  colours, poses and a row like the others, but none of that counts for scripts. OBJECT_FREE is passed over.
- **Moving** (object_move): screen place = (place >> 4) - the view's dots. Jumps: s16 steps, `fall` added to step_y a frame.
- **object_ahead**: the four edges: right column >= limit; left limit >= column; upper limit + 1 >= row; lower beyond the limit. ObjectFindBlocker: both on_screen, solid, less than a tile ahead by
  the facing and a tile aside.
- **object_heading**: 0 right, 0x40 down, 0x80 left, 0xC0 up. Both distances are halved while either is >= 32, quartered from 64; quarter_directions[rows][columns]; quarters 2 and 4 with rows and columns
  changed over. A step is speed * sine >> 8. ObjectStepOnGround tries the way, and if that is closed another by FieldRandom; the priorities follow the ground or stay as a script has set them.
- **Animation** (object_poses_run): when pose_ticks is 0 or comes to 0, pose_waits, the step goes on, the time is figure_animation_times[time_first + animation * 4 + step]. A time of 0: the first step's. Counted: turns 1
  stays; 2 becomes 1 and stays; else 2 less, and it begins anew. ANIMATION_POSE_END in the poses: a counted one has a turn less and its pose stays; others show the first pose and go to step
  ANIMATION_RESTARTS. The idle animation 0x21 after 767 still frames and at each 128th after that, when the random number is below 8.
- **Pose, tiles, sprites** (object_poses, object_sprite_place, sprite_list). A pose is figure_pose(&look, pose): look_sprites(size) records of four tiles and an offset. Decoded tiles are copied to `object_tile(object, n)`
  with POSE_TILE_FLIPPED carried out; object_sprites gets the offsets and `upper`: for LOOK_SMALL those with dy from 1 to 24 above are the lower part, for larger ones the first four are the upper
  part (compare with the record). A sprite in field_sprites: 16 by 16, palette FIELD_FIGURE_PALETTES + number, screen place + offset, priority by `upper`. All priorities, no search for free
  places, and a pose is seen in the frame it is made. All sprites of the picture go in, up to FIELD_SPRITES.
- **Drawing order** (object_rows): rows of four lines, screen_y >> 2, the lowest of the screen first; the second member, then the leader, at the head of their rows. DepthList puts an object behind or before all.
  The original forgot this rule for the party when the last object was one of it; here it always holds. List it.
- **Party** (party_follow, party_pictures): a ring of TRAIL_STEPS. A follower waits while it is fewer than 24 steps behind the one before it, 16 when the leader stands. PartyTrailStart: the ground at the arrival tile, spot x 0x80, y 0xFF, height
  0 counts as 1. ANIMATION_RUN with the dash.
- **EventSendParty** ($D9), states of `sending`: at 0 player_control false, each member starts the own script OWN_SCRIPT_WALK + n * OWN_SCRIPT_WALK_APART at level 0, its goal from the command's byte pairs (low 7 bits the
  tile, the top bits the facing, 2 * a + b), written into script_data; then PARTY_ALL_STARTED less the members on their way. Each arrival counts up; from 4 on the trail begins anew; the command waits until nobody
  is at level 0, then goes on by 7 bytes, sending 0. **EventGatherParty** ($DA): no second member: on by 1; else gathering 1 (two come) or 2, gather_command; at 3 that is cleared, the trail begins anew, on by 1.
- **EventControl** ($B0, $AF): nothing while field_view_align; steps_left = 1; for the leader PartyLeaderStep, then if `talk` is somebody EventTouchObject (function 2 at level 2) and EventPushObject: can_be_pushed, the tile ahead by the leader's
  facing, not at level 0, not while push_under_way, not onto closed_to_objects; the tile is written at OWN_SCRIPT_PUSH_TILE and OWN_SCRIPT_PUSH runs at level 0. `$FF $9D` allows the next push. For a follower PartyFollowerStep.

## Lot C: how scripts run, and their numbers

- **A script** is offsets into its block, as in the original, so jumps are the original's bytes: `event_if(holds, jump)` does a jump that asks. `tools/convert/field_scripts.py` has the length of each command. Its table is event_commands.c.
- **event_run**: EventQueueObjects: the leader goes to the queue's front, others to its back if they are not in it; script_off and out_of_play are passed over; when the countdown is 0 or comes to 0 it is due, and it is
  script_delay again. EventRunQueue runs them all, in that order. A turn: up to EVENT_COMMANDS_A_TURN commands, or to one that hands back `more` false. In front of each command `if (EventMovieBefore(at))` the turn is
  over at that place. Once `field_leaves.way` is not WAY_NONE nobody else runs in that frame.
- EventRunPlaceScript runs object 0's function 1 to its command 0. EventRestartObject: the object as at the start, function 0 to its 0, the position behind it, all of saved_at 0, level 7. EventTalkToObject: not with functions_off,
  out_of_play, script_off or below level 2; EventBeginFunction(object, 1, function 1). EventBeginFunction: the position is saved at the level it was at; the level; command_under_way, steps_left and countdown are cleared. EventStartGathering: OWN_SCRIPT_GATHER
  at level 0, not out of play, not at level 0 already.
- **event_start**: EventStartObjects: all to 0 but level 7, script_delay 4, type OBJECT_BARE (beyond the count out_of_play too), x and y NO_PLACE_YET, speed 0x10, drawing_state 1, both switches of moving set, depth_by_ground, palette NO_PALETTE_NUMBER,
  colour_effect NO_COLOUR_EFFECT, battle_place NO_OBJECT, row NO_ROW. Then function 0 of each to its 0, the position behind it; PartyTrailStart; EventRunPlaceScript. The menus' job 11 behind it does nothing. EventLoadScript: the block of place_record->script without its first byte into script_data, object_count from that byte, own_scripts behind it. When the place is the one
  that runs already (after a menu, a battle, in another language) a block of another size than the one there is left alone: positions would not fit. EventCheckScript, EventFindEnemyGraphics and EventForgetEnemyGraphics have no native form.
- **event_functions**: the call's byte has the level in its high half and the function in its low one. A more urgent level interrupts; at the same level the call is lost; a less urgent one is saved at its level if nothing is. $02 does not wait, $03 waits until it has begun, $04 until it is over
  (awaits_call). EventReturn: at level 7 it stays; else saved_at of its level is cleared, and it goes up to the next level that has something saved.
- **event_conditions**: the commands that ask for a button ($2D, $30, $31, $34 to $39, $3B, $3C, $3F to $44) call `touch_script_asks(game.arrival.place, button)` each time, before they look (input/touch_game.h: SCRIPT_ASKS_ANY, _CONFIRM, _DASH, or the BUTTON_). The "pressed" ones
  look at script_action_pressed or script_pad_pressed and take their bit away. Held letters by `pad_held(0)`.
- **event_memory**: EventMemoryGet and EventMemorySet by EventMemory (data/field_scripts_tables.h), whose names say the thing; `which` is the byte in it. Words are two of them. MEMORY_TILE_SPEED: which = 32 * slot + byte. MEMORY_COLOURS by FieldColourMeant and FieldColourSet. $4E is
  EventCopyBlock, with $4E of script $17 (place 0) onto MEMORY_NAMES: `language_names_begin(&game)` in place of the copy, and on by its length.
- **event_variables**: a variable is a u16; commands on bytes leave its high byte (`event_low_byte`). Numbers of objects and members in operands are twice the number.
- **event_characters**: a new object: both priorities 2, animation 0, step 0, facing FACE_DOWN, solid; `look` is the row of character_looks, person_looks or enemy_looks, `colours` = look.colours, ObjectLoadColours. A member of the party: type by place in the march, moving switches off, drawing_state 1, kind the
  character, script_delay 1 (script_off stays), field_party.members and .characters. The leader at the arrival tile: facing = arrival.facing & 3, y low 0x7F with bit 3, else 0xFF, x low 0x00 with bit 2, else 0x80. A follower has the leader's place and facing; if `placed` is not 0 it becomes 2 and pose_ticks 0. A
  character who is not with the party is out_of_play, with its kind. An enemy: byte n: battle_place = (n & 0x7F) - 3 if that is 0 to 7, else NO_OBJECT; bit 7 OBJECT_ENEMY_STAYS; LOOK_HUGE: `large_object`, pose 0 made at once (ObjectPoseMake). No enemy is refused for want of room for its picture. EventLoadCharacter ($80) and Apart ($81) differ in what happens to
  one who is not there: see the record.

## Lot D: what scripts do

- **Walks** (event_object_walk, event_object_jumps): the bytes of a destination and command_under_way as in the record; a blocked walker steps aside by a direction 0x30 further. arrives_mid_tile: x low 0x80, y low 0xF0; arrives_exactly: at the other's own place. $8F keeps the outer two columns or lines off. $7A, $7B: `jumps`, steps in 16ths.
- **event_dialogue**: without a list the object stays there. text_shown set and the dialogue over: clear it, go on (2 bytes, 3 for the asking ones, `result` = dialogue.answer, choice CHOICE_NONE). A dialogue still open: wait at the command. Else text_shown, FieldDialogueStart. $C0's third byte: last line bits 0 and 1, first line
  bits 2 and 3; dialogue.choice = CHOICE_WANTED. $B8: the operand is the list's number, 0, 0.
- **event_belongings**: $C8: menu_asked, field_requests.menu; wait for menu_done and clear it. Items and money as in Lot A. $FF $9F marks: MenuSetSavedMark. Rests: MenuFillHitPoints, MenuFillMagicPoints. $D7 MenuCountItem.
- **event_party**: join: MenuPutInParty, `placed` 1, the object to the second or third place of members, type and palette number by it; leave: OBJECT_APART, those behind move up with type and palette (5, 6, 7), MenuTakeFromParty; drop: the place is emptied in members and in game.march; $D5 MenuEquipForField.
- **event_map_change**: a destination word: 9 bits place, bits 9 to 12 facing ((high >> 1) & 0x0F), bit 15 to facing's bit 7; then x and y. $DD, $DE, $E0, $DF set exit_taken and field_requests.leave with brightness 15 as the record has it; $DE and $DF no_fade_in; $E1, $E2 at once: game.left, game.arrival, `event_leave(WAY_PLACE, 0)`. $D8:
  battle_request.setup and options, field_requests.battle, then wait for battle_done.
- **event_layers**: $E4 MapCopyBlock at once and MapDrawCopyUnseen of the layers it names (what is on the screen is seen only once the view has moved on); $E5 map_copy, layers_to_redraw = how & 7, the request. $E6: a word for the layers of byte 3's bits, byte 4 frames. $E7: goal = tile * 2, goal_state SCROLL_UNDER_WAY, player_control false, wait for SCROLL_ARRIVED. $29: layer 3
  on its own, no drift, MapLoadOtherLayer3Tiles, empty, credits.text the low 7 bits; the original's smaller map (bit 7) is not needed. $2A, $2B, $32: the asks in `credits`. $2C: layer 3's scroll in tiles of 8 dots, its event step 0. $2F: column, row.
- **event_palettes**: $33: palette_numbers_stay, palette_number = operand & 7, ObjectLoadColours. $88: 0 ends the effect (only one that was begun): slot to COLOURS_REST, ObjectLoadColours. $20, $30 turn: byte 2 low half count, high half the first in its palette, byte 3 frames: it is noted in colour_effect. $40, $50 fade: byte 2 first and count, byte 3 strengths (each half times
  0x11), byte 4 frames, step 8, parts the kind's low half: not noted. $80 colours: first = its palette | low half, a word L, L - 2 bytes of colours, FieldColoursPut, length 2 + L. `object` = the object. $2E the same for any colours: fades 6 bytes (first, count, strengths, frames); $80 first at +2, L at +3. The free slot is the first of EVENT_COLOUR_MOVES; when a script finds none
  the command is passed over and the turn ends, as before.
- **palette_animation**: a slot: clock + 1; at `frames` clock 0, the step goes on for orders and turns (round at `steps`), then the kind's work. FieldLoadPaletteAnimations: the first PLACE_COLOUR_MOVES from place_moving_colours, `object` NO_OBJECT, the others at rest. A turn is one colour longer than its count in the original and draws in the neighbour: here it is `count`. List it.
- **event_sound**: $E8 SOUND_EFFECT n, SOUND_MIDDLE. $EA game.song and SOUND_SONG. $EB SOUND_SONG_VOLUME (time, volume, FF), then both effect volumes (0, FF). $EC any. $ED waits for SoundFadeLeft 0, $EE for SoundSongVoices' low 4 bits 0.
- **Fades** (screen_fades, event_screen_colour): brightness: at the goal it is over; left not 0: 1 less; else left = frames, a step towards the goal; it is over too when it comes down to 0. The tint without that last rule. $F0: high half goal, low half frames (0 at once), the turn ends. $F1: colour 0: tint off, mixing the place's, 2 bytes, goes on. Else goal = its
  strength, the parts chosen with the strength there is, third byte: bit 7 takes away (FieldMixingOf(0x97)), else adds (0x17); low 7 bits frames: 0 at once and on, else the turn ends. $F2, $F3 wait. $F4: field_map.shakes; 0 clears shake_x, shake_y.
- **event_special_scenes**: $FF below $90: `event_leave(WAY_SCENE, n)`; 90 and 97 x, y, last radius, from radius 0; the gates 92 (form 0), 93 (1), 94 (3), 95 (2) with ways 1 and 2, asked again each frame until gate_way is 0: 92 and 93 then take the windows away, 94 and 95 leave brightness 0; 96 `event_leave(WAY_POWER_ON, 0)`; 9E effect 12, waits for EFFECT_RESTS. $FE:
  frames, then 8 pairs (start, goal): step = (goal - start) * 256 / frames toward zero.
  EventLeaveForScene: the fade unless at_once; then from 0x80 FieldTunnel: 0x80 long, 0x81 middle, 0x82 short, else flickering; below: scene_request.number, SceneRun. After it game.arrival is entered.

## Lot E: windows, lines, effects

- **The dialogue** (dialogue_window): 80 lines when open; it unrolls 4 lines a frame from its middle (open_lines + 2 each frame to DIALOGUE_OPEN_LINES: compare with the record), a letter a frame. The canvas: `(TextCanvas){ &field_over_tiles, FIELD_OVER_LETTERS + 64 * line, 32, 32 }` (see text.h), margin TEXT_MARGIN_WINDOW.
  - After a stop of the text: OVER, 11, 12 wait for the button; 9, 10 stand with the count there is; PAUSE: `pause` units of 15 frames, 0 units is the end; 7, 8 wait for the button; 5, 6 the next line at once, on the last line it stands. After waiting: 9 to 12 the next page; 5 to 8 the next page from line 3, else write on; PAUSE with units write on; else roll up. A choice opens
    when the text is over.
  - Place by the game: at the top when the speaker's screen y has bit 7, else at the bottom. FieldDialogueAgain: DIALOGUE_OPENS, place 0, open_lines 0, the same text by TextStart.
  - A choice: up and down go round from first_line to last_line; confirm takes it. By touch: `touch_choice()`: `.on` is the line the hand goes to, a new number in `.taken` takes it (input/touch.h). field_touch.c hands out the targets.
- **window_tile_map**: the frame, 10 rows of 32 cells into rows FIELD_DIALOGUE_ROWS on of layer 1's map, tiles FIELD_FRAME_TILES on, a chessboard with 0x300 added; the letters, 8 rows into the same rows of layer 3's map, tiles FIELD_OVER_LETTERS on, palette 2, priority 1. The hand is 2 by 2 tiles from FIELD_OVER_POINTER at column 2, letter rows 0, 2, 4, 6.
- **screen_lines**, FieldLinesShow: the window's middle is line 48 at the top, or for the bottom 129 + 41 lines (open_lines on each side); its first and last 10 lines have layer 1 alone, those between layers 1 and 3, nothing on the sub screen. Scrolls: at the top layer 1 (0, 55), layer 3 (0, -15); at the bottom (0, -68) and (0, -138), counted from the window's first row
  in the map: add FIELD_DIALOGUE_ROWS * 8. The original's window was as wide as its screen: lines go by `picture_lines_beside` for the ground beside it, which shows the place on, and the columns 0 to 255 have the window. Shades (dialogue_shades): 80 lines, 8 steps of 5 lines each, adding 8 down to 1, then taking away 0 to 8; index 40 - open_lines + line; the window's last line has none.
  FieldLinesShow(true) for a battle: no window, only waves.
- **Waves**: small_wave_offsets, 16 lines over and over, from wave_line & 0x3E, one on each frame while any wave is on (FieldWavesStep); it moves 4 a dot with layer 3's scroll down. In a tall picture they go on above and below. The original gave layer 2 the scroll of layer 3 and a carry left over: layer 2 has its own. List it. The fractions of a dot are there in
  the sine: the lines may be bent in float (NSHVC_LINE_SCROLL_X_SUB).
- **Effects** (screen_shapes), with field_slide added and over the whole window: 1 the circle opens in layers 1 and 2, a dot more a frame to last_radius, 2 closes (where last_radius uncovers the original's whole screen, it goes on by WindowRadiusForPicture until the window is open, and closes from there); 3 WindowWipe at brightness 15, forms 0 and 1 take the windows away at the end; 4 a spot in the colour window, flat below, grows, 5 shrinks and then tint and goal are off (EFFECT_TINT_ENDS); 6 WindowFourCorners; 7 layer 3 only in a circle of radius 41 at
  (0x7C, 6), layer 2 0x100 down, layer 3 at (0x1C0, 0xF01D); 9 layer 3 cut by a circle of radius 39, main SHOW_3, sub SHOW_1, SHOW_2, SHOW_SPRITES, mixing 0x04, layer 2 0x100 down; 11: FieldPrepareBattle, then `event_leave(WAY_SCENE_AT_ONCE, 0x85)`; 12 layer 1 alone behind a circle at (0x78, 0x20): 32 frames, 20 steps of +2, 32, 20 of -2, then 13: MapRestartLayer for 2 and 3, and
  layer 2 shows layer 1's map with waves meanwhile. Whatever they change of field_screen they put back.
  The gate's wipe is begun by its command (event_special_scenes), with gate_way, gate_form and EFFECT_GATE. FieldStepEffect
  only goes on with WindowWipeStep and sets gate_way to 0 when that says false; the number stays EFFECT_GATE until the
  command takes it. FieldEffectShow takes the windows away when the number is EFFECT_NONE.
- **credits_lines**: a line at row credits.row & 0x3F, column & 0x1F up to column 32, a row further each line, one more at a text's end. In credits_texts '.' is tile 0x1B, a space 0, a letter its place in the alphabet, palette 3, priority 1. FieldRunLetterLines without anything to do: a chest's own_text rolls up when the chest is off the view.
  $29 sets field_map.layers[LAYER_3].loop_columns and loop_rows (32 by 64 cells, or 64 by 32). field_maps has 128 rows, so
  a line and a wipe go into every repeat of the layer, as map_tiles_draw does it for tiles.
- **tile_animation**: half of the slots in a call, the other half in the next. A slot's step is bits 9 to 11 of its clock, the clock goes on by speeds[step]; pictures[step] four tiles to `tile` in field_ground_tiles. The original lost a slot's place after an empty one: here none does. List it.
- **colour_fades, colour_parts**: a fade to a level: level_fixed: only shown. Going up: + step; past 255 the plain colours (dark) or it ends (light); at or past end_level it is that and the slot is free. Going down the same with 0. Dark: 255 nearly full, 0 black; light: 0 plain, 255 nearly white. A wave: level += step (u8), (level & 0x80 ? -level : level) * 2 *
  end_level >> 8; the dark one the other way. The parts by number: dark 0 all, 1 green and blue, 2 red and blue, 3 blue, 4 red and green, 5 green, else red; light 0 all, 1 red, 2 green, 3 red and green, 4 blue, 5 red and blue, else green and blue. The original dropped a part in light green-blue and light red-green, and darkened a colour too many: here each does what
  it says. List them. All of it with field_colours_change and a ColourWork.
- **The tunnel** (tunnel_scene, tunnel_picture): `Flow FieldTunnel(TunnelKind)`: a FrameWork of its own, 768, 256 or 160 frames (flickering as in the record), the window opens in the first 32 and closes in the last (from 672 to 704, 160 to 192, 64 to 96); the caller has set game.arrival; it only returns. The ground: a TileSet and a 128 by 128 TileMap made as the record makes it, seen with `picture_ground` in float: the row's
  distance and the walls' curve worked out for each row of the window from the record's formula, not from its table of 224 lines, GROUND_REPEATS. The stars: tunnel_star_sprites, 32 by 32, at the picture's own places in a wide window (more of them at the sides, with `side_sprites` or beyond 0 to 255). Colours by tunnel_ground_reds and _blues, tunnel_star_blues, tunnel_tint_shades. The
  routines that only save memory or set registers have no native form. FieldTunnelTurnGround has no caller.

## What nothing calls

FieldOld... (dialogue_window), FieldMakeDialogueShadesOld... (dialogue_shades), SpriteSlotNone, SpriteSlotFind, ObjectPaletteLetGo, ObjectStepAlongOneAxis, FieldTunnelTurnGround, EventKeepWalking, FieldNothing, MapNothing, FieldAfterSmallSprites: a line in the lot's file, no code.
