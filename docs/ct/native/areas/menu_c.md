# The menus, lot C: first screen, order, exchange, figures, names

Routines of `src/ct/menu` without a native form. Each is merged into the routine named, or left out for the reason given.

- `C2:CBEB` MenuSongPlay: a request to the sound program; SoundRequest
- `C2:CEC2` MenuExchangePatternWait: waited two frames between two movements of the pattern; it moves half as far in every frame
- `C2:F626` MenuFigureSlot: worked out where a figure's record is; `menu_figures[slot]`
- `C2:F6CE` MenuFigureDirectionFirst: added up the steps of each way a figure looks; present_pose multiplies
- `C2:F6D1` MenuFigureDirectionSecond: a part of it
- `C2:F6D2` MenuFigureDirectionThird: a part of it
- `C2:F6D4` MenuFigureDirectionFourth: a part of it
- `C2:F6F5` MenuFigureNextStepAlone: nothing calls it
- `FF:F548` ShopNumberTiles: the converter makes them (`menu_shop_number_tiles`)
- `FF:F7D9` MenuBarTiles: the same (`menu_loaded_tiles`)

## The first screen

- **The six pictures** use sprite palette 1 (colours 144 to 159): the dull colours, and behind them the bright ones of the chosen picture. The hand's palette is never written over, so nothing has to put it back.
- **The hand's places** lie on the pictures while a choice is made, 16 dots apart from 0x50 in line 0x70, though no hand is seen: so they can be touched. They go below the picture again when a screen is opened.
- **A confirm for another choice** in the same frame draws that choice's panel first, as every screen opens out of its own.

## The order and the exchange

- **The list of those who wait** glides in MenuOrderScroll. MenuOrderMove is a Flow because of it; MenuOrderSettle is its end alone, for a hand that is only to stand where it can. MenuOrderMoveHand is both with the sound.
- **Nobody can be moved**: the hand stays at the first place with ORDER_FIXED, and a confirm does nothing.
- **The exchange's song** is changed by a task of its own (SLOT_NUMBERS), so the screen comes up at once. `song_state` keeps what has become of the old song, also when the screen opens anew in the other language.
- **The pattern behind it** (SLOT_TEXT) goes up to the window's edges: `picture.wide` and `picture.tall` are set until picture_reset. It is counted in 256ths of a dot, and each line has its place in the wave.

## Lines that menu_lines cannot say

MenuPartyLines (pictures_made.c) is to be the last call in MenuCommit, behind the shading of the ground and the shifts. It gives the exchange's pattern its lines, above, below and beside the screen too, and shades the 48 lines of the notice over a
name's letters. On every other screen it does nothing.

## Figures

- A movement may have more steps than the four of its row and goes on into the next one: walking has six. A step that lasts no frames is the end.
- `still` keeps a figure in its pose; it is drawn nevertheless unless it is `hidden`. MenuFigureLoad takes both back.
- MenuFigureLight gives the colours anew, bright or dark, with those of the weapon in hand.

## Names

- **The letters** are 80 or 192 and have no places in `hand_places` but the one the hand is on. `name_letter_column`, `name_letter_row` and `name_letter_page` say which that is; `name_letter_x` and `name_letter_y` where it stands. A finger sets the first
  two in MenuTouchHand and answers with MENU_CONFIRM.
- **Letters chosen with the hand** go over those of the old name, one by one, as in the original. The first one typed takes the whole old name away, so that a typed name is what was typed.
- **Signs without a key** are the two quotation marks and the number sign: they are chosen with the hand.
- **A finished name** is given only when it is good; until then `game.names` has the old one. One with nothing but blanks is not taken, and one that somebody else has is refused with the sound for no.
- **The notice** is there once in a game, behind the choice of the battle mode. While it is, the hand is a sprite behind it (HAND_BEHIND_NOTICE).
