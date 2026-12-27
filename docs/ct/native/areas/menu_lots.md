# The menus: four lots and the touch side

The rules are PLAN.md's, "No limits of the console" (section 3) first of all; the record is `src/ct/menu/<name>.c`, the native file has the same name in `native/ct/src/menu/`. A lot writes its files and nothing
else, and may add to the header that is named as its own. All other headers are the lead's. Routines without a native form go into `areas/menu_a.md` to `menu_d.md`, one line each: `` - `C2:5893` Name: reason ``. A fixed
fault gets its row in ORIGINAL_BUGS.md.

Done by the lead: `menu_open.c`, `task_loop.c`, `frame_interrupt.c`, `memory_setup.c`, `window_commands.c`, `tile_blocks.c`, `picture_transfers.c`, `picture_fade.c`, `list_slide.c`, `second_hand.c`, `pad_cursor.c`,
`text_codes.c`, `text_numbers.c`, `help_text.c`, `sound_effects.c`, `screen_loading.c`, `save_files.c`, `field_jobs.c`, all headers, and `data/menu_*` with their converters.

| Lot | Files (record names) | Own headers |
|---|---|---|
| A, equipment, the bag, settings | bag_items, member_values, equip_screen, equip_choice, equip_drawing, equip_opening, settings_screen, settings_choices, button_setting, settings_bytes (no native file: its routines are lines of menu_a.md, as nothing is packed) | menu_gear.h, menu_settings.h |
| B, items, healing, techniques | item_screen, item_list, item_use, healing, tech_known, tech_lists, tech_members, tech_screen, tech_steps, tech_target | menu_items.h, menu_tech.h |
| C, first screen, order, exchange, figures, names | main_screen, order_screen, order_moves, order_drawing, exchange_screen, pictures_made, figure_slots, name_entry, mode_choice | menu_party.h |
| D, shops and saved games | shop_steps, shop_lists, shop_count, shop_members, shop_sums, save_screen, save_slots, choose_file | menu_shops.h, menu_saves.h |
| E, touch | `menu_touch.c`, which is new | menu_touch.h |

## For all

- **Read first**: menu_core.h whole, then your own headers. A variable that an area header names is defined in the file its section names in brackets; where no file is named, in the first of the lot's files that sets it. Each
  is defined once.
- **A screen** draws into its pages with `MenuCommandsRun(LIST_...)` and the routines for texts and numbers, then says `MenuShow(SHOW_...)` for the parts that are to be seen. The names stand for the record's sendings:

  | Record (US; `VER` beside it in the source has the Japanese one) | Here |
  |---|---|
  | $FBCE, $FBD5, $FBDC, $FBE3, $FBEA, $FBF1 | layer 1: rows 0 to 47; 0 to 31; 16 to 24; 2 to 26; 32 to 63; 24 to 47 |
  | $FBF8, $FBFF, $FC06, $FC0D | layer 2: all; rows 2 to 27; 32 to 63; 2 to 13 |
  | $FC14, $FC1B, $FC22, $FC29, $FC30 | layer 3: all; rows 0 to 25; 4 to 21; 3 to 19; 16 to 31 |
  | $FC37, $FC3E, $FC4C | layer 3: page rows 0 and 1 seen in rows 62 and 63; 60 to 63; page rows 0 to 15 seen in rows 48 to 63 |
  | $FC45 | the shifted columns: MenuShiftColumns does it at once, so there is nothing to send |
  | $BECE, $BED5 | layer 1: rows 2 to 9 (Japanese all of its text); 32 to 47 |

  `MenuShowRows` is for rows that have no name. Tiles and colours are changed in their sets and in `picture.colours` and are seen in the same frame.
- **Nothing waits for a copy.** A step of the record that drew a part a frame, a pause between two sendings, a figure loaded a frame after the other: all of it in one go. A routine is a `Flow` only for something that is
  seen to move, for the player, or for the help's letters. So most `MenuTaskPause` of the record go away; those that stay are slides, windows that open, blinking and fades.
- **`flow_wait()` and `flow_done()` only in a routine that has called `FLOW_ENTER` or `FLOW_ENTER_PLAIN`.** A step that does the same in every frame has neither and returns `FLOW_WAITS`, or `FLOW_DONE` when it has done its part;
  the main task calls the step of `menu_step` again in the next frame in both cases. A Flow that calls another hands `FLOW_WAITS` on.
- **The player**: `MenuReadButtons()` once a frame in every step that waits for the player, and only there. Then `menu_buttons` (MENU_CONFIRM and so on), `pressed_directions`, `menu_cursor`, `cursor_before`. No screen looks at the
  pad itself, so that touch works everywhere. In the first frame of a step no button counts.
- **The one table of places**: every screen has all the places of its hand in `hand_places`, with `hand_place_count` behind the last. They come from the lists of commands; a screen that moves or adds some changes them there.
  That is all that touch needs. The size of what can be touched it works out from the distances between the places.
- **Questions**: a step that waits for yes or no sets `menu_question_open`, and clears it when it is answered. Meanwhile the language does not change.
- **The language can change between two frames** of any step that asks for the player's buttons: the screen begins anew at its step 0. Hold nothing in a static variable that step 0 does not set, except what the player is to find
  again (kept cursors).
- **Lines**: `menu_lines_on` is the record's `line_table_marks`, bits 0 to 6; its bit 7 ("the table was changed") is not needed. Tables of the record at $969A, $9710 and $9750 are `slide_table`, `slide_table_before` and
  `edge_table`. `MenuListSlide` moves a list by a row: `rows` is the number of rows in sight, and the row that comes in is drawn behind the last of them before the slide begins.
- **Shifted columns**: the word at column c of the record's three rows ($5CC2, $5D42, $5DC2: groups $1D0, $1E0, $1F0, all of them down) acts on column c + 1 of the screen. `MenuShiftColumns` takes the screen's column, so
  add 1. Bits 0 to 9 are the scroll, $2000 layer 1, $4000 layer 2. Only the window with the facts of an item is shifted across.
- **Figures**: `menu_figures`, one for each character by the character's number, each with its own tiles and colours (menu_party.h). Nobody shares a slot, so nothing is loaded over and nothing is hidden while it is made.
- **Numbers and texts**: `MenuNumberWrite` with `NUMBER_DIGITS(n)`; window texts by `MenuTextShow` with the converter's number; names are `item_names` and `technique_names` (data/text_tables.h). Item records are `item_facts`, `item_uses`,
  `figure_raises`, techniques `technique_records` and `technique_groups` (data/items_tables.h).
- **Sound**: `MenuCursorSound` when the hand has moved or something was confirmed, `MenuSoundOne` for a refusal and for the way back, `MenuSoundPlay(n)` for another. Songs and the rest by `SoundRequest` of sound/sound.h.
- **Small tables** that are the same in both versions stay in the file that uses them, as `static const`: the places of equipment, the letters of buttons, the layout of the six choices, the tiles of a slot's edge. Everything
  that is art, text or balance is in `data/menu_*`.
- **Rules of the game stay**: 99 of a thing, 256 places in the bag, three saved games, three active members, 9999999 G, levels, prices. Lists have as many rows as there are things.

## Lot A

- `member_copy` and what belongs to it (`member_shown`, `member_name`, `member_row`, `member_is_waiting`) is in bag_items.c, `new_abilities` and the three beside it in member_values.c. `MenuCopyMember` and `MenuUpdateMemberValues` are called for
  all seven when the menus open and by lots B, C and D: write these two files first.
- `MenuHalveColours` (menu_core.h) is in equip_drawing.c: it halves the colours in place.
- Classes of items begin at 0x00, 0x5A, 0x7B, 0x94 and 0xBC and end at 0xF2 (data/items_tables.h has names for them). The places of the equipment in the record's order are weapon 0x29, armour 0x28, helmet 0x27, accessory 0x2A of a
  character's record: `worn_item(of, class)`.
- The settings are `game.settings`, one value each. `MenuSettingsLoadWindow` copies the player's design from TILES_DESIGNS into TILES_WINDOW and its colours into palette 0; menu_open calls it for every screen.
- The buttons: bits as LAYOUT_ in menu_settings.h; order as BUTTON_FOR_. `first_layout` (menu_core.h) is the standard. `MenuButtonsPutInForce` is `game.settings.buttons` = `first_layout` or `own_layout`; frame_interrupt.c reads the layout itself.
  Letters of A, B, X, Y, L, R, Select in English A0, B7, AB, B1, A1, B8, B2, in Japanese F1, 3E, F4, F5, F2, F3, 3F, by the record's table.
- Bugs of the record to put right: MenuEquipOpenList shows for one frame the help of the thing 37 places further on; MenuListEquipment looks through 242 of the bag's 256 places, and a thing of strength 0 ends its sorting early; MenuBagFind
  goes on with another number after a place whose count is 0.

## Lot B

- `bag_scroll` counts rows, and a row is `bag_places_a_row()` places. The kept cursors are in `game.kept_cursors` when the player wants them kept (`game.settings`), and are 0 otherwise.
- An item is used by `item_uses[item - FIRST_USED_ITEM]`: `kind` in place of the jump by its highest bit. The tabs raise `Character.abilities` and `Character.raised` alike.
- `item_usable_here(item)` (menu_items.h) is the record's table of usable items; `tech_for_menu` that of techniques. `triples_usable` is read by MenuUpdateParty, also while the menus are shut: MenuTriplesKnown needs nothing that only an open menu has.
- `numbers_shown` jump over the figures by `menu_number_heights`; all three members' at once, each with sprites of its own. They run as TASK_NUMBERS.
- The task that explains techniques is `MenuHelpStart(&menu_technique_help, ...)`; only the English texts 123 and 128 have two lines. Seen from row 21 of layer 3.
- `MenuItemFiguresHide` and `MenuItemFiguresShow` are left out: figures are ready at once.
- Bugs of the record to put right: MenuTechDrawMembers draws as many empty panels as there are members in place of as many as are missing; MenuTechDrawTargets looks the limit of few hit points up by the place and not by the character.

## Lot C

- The first screen's six choices each show a panel: MenuEquipShowPanel, MenuItemsShowPanel, MenuTechDraw, MenuSettingsDraw, MenuOrderDraw, MenuSaveDraw, and back with MenuEquipReturnToPanel, MenuItemsReturnToPanel, MenuTechClose, MenuSettingsClose,
  MenuOrderClose, MenuSaveClose.
- `leave_button_held` stays until the menus open again, so each screen in turn gets MENU_CANCEL and closes; the first screen then leaves by SCREEN_LEAVE.
- The order: `game.march` with `NOBODY` as bit 7. Exchanging ends with MenuListMembers, and leaving the menus with MenuUpdateParty (menu_open.c does it).
- Figures come from data/field_figures_tables.h (`figure_tiles`, `figure_poses`, `figure_animations`, the looks, `figure_colours`), which the field's area has made. Characters' tiles for each size are there already;
  each slot has as many tiles in `menu_sprite_tiles` as its largest pose, and palettes from FIGURE_PALETTE on (menu_core.h).
- The picture behind the exchange: `menu_exchange_tiles`, `menu_exchange_waves`; for every line that is seen, from `picture_first_line()` to `picture_last_line()`, in dots and their fractions, not in the record's groups of lines.
- ShopNumberTiles and MenuBarTiles are done by the converter (`menu_shop_number_tiles`, `menu_loaded_tiles`): lines in menu_c.md.
- Names: `typing_next()` in each frame of MenuNameStep (input/typing.h): TYPED_ERASE is the last letter away, TYPED_DONE the end, anything else a letter if `menu_name_letters` has it. When a name is given: `language_name_given(&game, n)`. `name_being_entered()` is for
  the pad: Start ends the name, and Select turns the page in Japanese.
- Bugs of the record to put right: MenuNameMove (Japanese) ignores confirm and cancel in a frame in which the letters scroll; MenuOrderList has an instruction whose answer nobody looks at.

## Lot D

- `ShopPriceOf` works in whole numbers: no division or multiplication by bytes, and no `ShopDivide` and its three neighbours. The purse has room for 9999999.
- `shop_wares` is as long as the bag, `menu_shop_wares` has the lists by the shop's number, which is `member_row` in step 0 of SCREEN_SHOP.
- The numbers in the lower part are cells with `menu_shop_number_tiles` (TILES_SHOP_NUMBERS), those who cannot wear the ware are `MenuFigureLight(slot, true)`.
- Saving is `MenuSaveWrite(place)`: false when the file could not be written, which is a notice to the player and the place as it was. `MenuSaveCheck(place)` says what is there, `MenuSavedGame(place)` is the saved Game with its names in the present
  language: MenuSlotsRead keeps nothing but `save_places_used`, and MenuSlotParty reads the saved game itself. All three slots can have their own window's colours, as each has a palette.
- The choice of files: with BUTTON_L and BUTTON_R held together on pad 0 it asks whether the game under the hand is to be deleted (the original: on the second pad), then `MenuSaveDelete(place)`. `finished_game_asked` while a
  finished game is chosen for New Game +: `MenuNewGameMemory()`, then `MenuSaveReadNewGame(place)`, `game_in_memory` 1, `game.number_begun = menu_frame_count`. A loaded game: `MenuSaveRead(place)`. Both leave by MenuLeaveToGame.
- `saved_new_game_plus` offers New Game +.
- Bugs of the record to put right: ShopPutOnStep compares two bytes that are none of its own for the sound while the list slides; ShopCountOwned goes on with another number after a place whose count is 0; ShopMoneyTake would take the purse below 0;
  ShopSellMost leaves the sum of the trade before when the purse is full.

## Lot E, touch

The model is `ff6/native/ff6/src/menu/menu_touch.c`, and docs/som/native/TOUCH.md of secretofmana for how it is to feel. `MenuTouchHand`, `MenuTouchOpen` (menu_touch.h) and `MenuTouchGame` (menu.h) are the whole of it for others.

- MenuReadButtons calls `MenuTouchHand()` before the pad counts. It returns true when a finger has done something, and has then set `menu_cursor`, `menu_buttons`, `pressed_directions` and `direction_number` as the pad would have. The screens
  do the rest as ever.
- What is touched comes from `hand_places`, `hand_place_count` and, for lists, `list_top`, `list_rows_shown`, `list_last_top`, `list_can_scroll`, `list_first_cursor` and `list_last_cursor`. The place of a hand is the dot at the left of its row; a row reaches to the next
  place on its line, or to its window's edge.
- A table by `menu_screen` and `menu_step` in menu_touch.c says the rest: a list that slides with the finger (and goes on when it is let go), pages, members that are gone through, values that the finger changes where they stand, places that are dragged onto
  another, and the spots.
- A touch on a place puts the hand there; a touch on the place where the hand is confirms. Yes, no, the six choices and a letter of a name count at the first touch.
- Things exchanged by dragging: two members in the order and in the exchange of members, two things in the bag. That is a confirm at the first, the hand carried to the second, and a confirm there, a frame each.
- Settings: a touch on one of eight choices sets it: the hand to its line, then as many steps left or right as it takes, a frame each, before anything else counts.
- Spots: SPOT_BACK everywhere that MENU_CANCEL leads back; SPOT_LEAVE deeper than the first screen; SPOT_LESS, SPOT_MORE, SPOT_LESS_TEN, SPOT_MORE_TEN at the counts of a shop; SPOT_BEFORE and SPOT_AFTER where the page buttons change the member; SPOT_NEXT at a notice;
  SPOT_DONE and SPOT_ERASE at a name, SPOT_TYPE when `typing_needs_keyboard()`; SPOT_DELETE in the choice of files on a place with a game.
- `free_from` and `free_to` are the lines below the last window, if there are 32 of them.
