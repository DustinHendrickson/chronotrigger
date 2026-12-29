# The shell

`native/ct/src/system` (but for the shapes of windows), `src/input`, `icon`, `CMakeLists.txt`. The record has almost nothing of it: the
controls, the settings of the program, the two languages in one game, the quick save and the build are new.
[TOUCH.md](../TOUCH.md) has the controls on a touch screen, [PAUSE.md](../PAUSE.md) the pause screen.

## No native form

- `C3:0557` SystemUnpackData, `C3:0002` SystemUnpackDataEntry: the converter unpacks everything
- `FD:C000` SystemPowerOnRegisters: hardware only; every variable begins as it is declared

## Merged

- `C3:000E` SystemWindowWipeEntry: is SystemWindowWipe
- `C3:0011` SystemFourCornerWindowEntry: is SystemFourCornerWindow
- `C3:10BA` SystemWindowSideDone: in SystemWindowSide
- `C3:01BD` SystemWindowDone, `C3:01C6` SystemCloseLinesFromTop, `C3:01CA` SystemCloseLines: in SystemCircleWindow

The scenes' part of the record's `system` is in `scene`'s list.

## New

- **One player.** The original's second pad deletes a saved game, and nothing else in it goes by that pad. That has a control of
  its own now, so every controller that is connected does the same.
- **Actions** are named for what they do (`input/controls.h`). The settings of the game's own menu still give its works to other
  buttons (`input/pads.h`); what is touched does not go by them.
- **Languages** (`system/language.h`). The game goes over to the other language wherever it is, by a door of each area. The names of
  the seven and of the Epoch are kept in both, as neither language has the other's letters. Until the player gives one it is the
  game's own, in each language its own.
- **Quick save** (`system/quick_save.h`). It has the whole state, which only the same build with the same data can use, and
  before it a saved game with the party's place, which any build can load.
- **Icon.** `icon/icon_phone.png` is the picture, a square, and `icon/make.sh` makes a computer's icon of it.
- **Phones and tablets** are held on their side: `CMakeLists.txt` and the packages in `release/` allow no upright picture.
