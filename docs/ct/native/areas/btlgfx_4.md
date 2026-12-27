# The battle's display, lot 4 (menus): routines without a native form, and what is decided

What is listed in [btlgfx.md](btlgfx.md) is not listed here again.

## Without a native form

- `C1:0BB5` BattleGfxTechNothing: it returned; `technique_line_stops_hand` and the list's lines go by TechniqueLine
- `C1:103D` BattleGfxTechDone: the end of BattleGfxCheckTechs
- `C1:15C8` BattleGfxHideTargetHands: `menu_sprite_count = 0` in `leave_targets`
- `C1:1617` BattleGfxTargetButtonsDone: a jump to BattleGfxClearButtons
- `C1:179C` BattleGfxClearButtons: `battle_buttons.presses = 0`, at the end of the menu's turn (BattleGfxMenuHands)
- `CD:020A` BattleGfxWaitSixteenFrames: BattleGfxWaitFrames with 16
- `CD:027F` BattleGfxPrintMessage: the text is whole when it is prepared; the two frames and the band are steps of BattleGfxMessage and BattleGfxEnemySpeech
- `CD:044A` BattleGfxWaitLeavingFrame: `flow_wait()`
- `D1:E8D9` BattleGfxSendMapHalf: a transfer

## Where everything stands

Cells of a page: rows 0 to 5, columns 0 to 31. Line n of a window is the rows 2n (marks) and 2n + 1 (letters). What is not said to be otherwise is the same in both languages.

| What | Place |
|---|---|
| Command window of member m | columns 6m to 6m + 6, all rows; beside an open one on its left without its first column |
| its hand | columns 6m and 6m + 1, line `command_hand[m]`: 0 attack, 1 technique, 2 item |
| Techniques, the hand | columns 1 and 2, line `row`; Japanese columns 1 and 2 or 11 and 12, line `row / 2`, by `row % 2` |
| a technique's name | English 11 letters from column 6, Japanese 8 from column 3 or 13; a heading from column 3 (18 letters) or as a name |
| magic points of member m | row 2m + 1, columns 24 and 25, a stroke at 27, the cost at 29 and 30 |
| Items, the hand | columns 1 and 2; Japanese also 15 and 16 |
| an item | English name from column 3, sign 14, count 15 and 16, word 22 to 25; Japanese name from 3 or 17, sign 12 or 26, count 13 and 14 or 27 and 28 |
| the arrows of the items | column 30, rows 1 and 5 |
| Panel, names of the enemies | from column 1, line by line without gaps |
| Panel, member m | row 2m + 1. Without gauges: name 13, hit points 20, most 24, magic points 29. With names behind: hit points 13, magic points 17, name 20, gauge 25 to 30. With gauges at the end: name 13, hit points 19, magic points 23, gauge 25 to 30 |

- `ListPlace.row` counts entries in view, 0 to 2 in English and 0 to 5 in Japanese (across, then down). `technique_hand.top` counts lines: the entry is `top * list_columns() + row`. `item_hand.top`
  counts items in both languages, in steps of `list_columns()`: the place in `battle_items` is `top + row`. It goes up to 0xFA (`LAST_ITEM_TOP`).
- `menu_sprites`: the marker of four, or a hand for each fighter shown, 16 dots left of the middle of the body. They are places on the battle's screen; the sprite list adds the slide.
- What all windows are written with is in `command_window.c` (`window_letters`, `window_name`, `window_hand` and so on).

## Whose turn it is

- Every step of the menu is in its turn, one frame in four: a window opens, the menu is drawn, the buttons are dealt with, the hands are put, the presses are forgotten. Whoever adds presses or moves a cursor
  between two turns finds it done in the next one.
- `technique_line_stops_hand(member, line)`: `line` is the entry's index in `technique_list[member]`. The window of the techniques is written anew in every turn, that of the items only when its list moves or
  `item_window_redraw` is set; then list, hand and arrows are drawn in that turn, before the buttons are looked at.
- `battle_targets`: BattleGfxFindTargets fills the lists anew in every turn of the choice. The hand of the menu goes through `found` only where `whole_group` is off; for the areas round an enemy BattleGfxFindTargets
  moves it itself.
- An order: `member_orders`, then `command_queue`. An item is taken off `count` when the order is given. `number` of an attack is 0.

## The band

- `message_band.timed` is set for what goes by itself: explanations, names and what enemies say. BattleGfxMessage leaves it off, sets `message_shown`, and from its 17th frame on ends by
  `battle_buttons.held & BUTTON_A`; the one that says that the party has got away takes no button.
- While `message_shown` or `speech_shown` is set nothing is explained, and nothing is noted as explained. The techniques' list asks in every turn, so the explanation comes when the band is free.
- An enemy's number and a technique's are kept apart in `subject` (enemies from 0xE0 on). HELP_NONE only forgets; the band stays for its time.
- All letters of a text are there at once. The time begins with them.

## The pace

- As in the original: the menu's turns, 16 frames before a message can be ended and 16 behind it, 8 behind what an enemy says, 60 for the one about running away, 15 for the music to begin to fade, 23 steps, two
  in a frame, for the windows. Only the letters of an explanation do not come one by one.
