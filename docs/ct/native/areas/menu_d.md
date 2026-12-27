# The menus, lot D: shops, saved games, choice of files

Routines of `src/ct/menu` without a native form. Each is merged into the routine named, or left out for the reason given.

- `C2:DA4F` ShopCountStays: the way of no direction; ShopCountMove changes nothing then
- `C2:FD1D` ShopDivide: a division by bits; begin_trade divides
- `C2:FD58` ShopMultiplyWord: a multiplication by bytes; ShopPriceOf multiplies
- `C2:FD68` ShopMultiplyByte: a part of it
- `C2:FD79` ShopMultiplyAdd: a part of it
- `C2:D19F` MenuSlotKeep: kept what is shown of each saved game; MenuSavedGame has the game itself

## The shop

- **The lists.** Buying and selling move by one function, `move_in_list`, with a ShopList for each: whose hand, whose first row, whose items, and the two that write.
- **A row that comes in** is written behind the last in sight (`shop_row_at(SHOP_ROWS_IN_SIGHT)`), from above as from below; MenuListSlide shows it where it belongs. When the list stands again all its rows are written anew.
- **Who is dark.** Those whom the hand cannot reach (`members_shown_count` and on) while it is among the members, and all but one while that one's equipment is open. A ware that somebody cannot wear leaves the figure still and the numbers as they are;
  whoever can wear it has a figure that moves, as in the original.
- **The hand's places** are the shop's 19 (menu_shops.h). While equipment is open the 12 of LIST_SHOP_EQUIPMENT are in their place, and ShopEquipmentClose puts the shop's back with the ways between the first and the last member.
- **`equipment_place`** is an ItemClass, from the hand's row by `class_in_row`, and back by the same.
- **The list of what fits** is made when the equipment opens, when the row or the member changes and when something has been put on, not in each frame.
- **What is put on** is what was tried last: ShopTryOn leaves it in `member_copy`.
- **Prices** are at the least 1; one over 65535 is 65000. Of a ware without a price 99 can be had.

## Saved games

- **The letters of a place** (number, chapter, or that there is no game) have tiles of their own for each of the three. The number is moved to the middle of its two tiles by the writer's first dot.
- **Windows** have the design and the colours of the game that is saved there, each place with a palette of its own (1 to 3).
- **The mark** on the place under the hand is the lines' mathematics: a run for each place, `1 + save_cursor` the one that is not darker. In the choice of files the new game's window is above the three, so its run is the first.
- **When the game cannot be written** the window of the question opens, or stays, with "Can't save!" ("セーブ できません") in the menus' own letters and window, and the sound for no. There is no hand until confirm or cancel. The place shows what it held
  before, for that is what is there.
- `menu_question_open` is true while a question or that notice is open.

## Choice of files

- **New Game +** is no place of its own for the hand: at FILES_NEW_GAME left and right move it between the two words, and where it stands says which is meant. It is there with `saved_new_game_plus` and at least one good game.
- **What cannot be chosen** is gone past, the way the hand was going, before a confirm in the same frame counts.
- **Deleting** is asked when BUTTON_L and BUTTON_R are held together and one of them is newly pressed; after a no they have to be let go first.
- **Leaving** is the second state of the step, for MenuLeaveToGame waits. MenuSaveRead and MenuSaveReadNewGame call `language_names_fit`; nobody calls it again here.
- **A new game** has `last_saved_place` at the first place without a game, or the first of all.
