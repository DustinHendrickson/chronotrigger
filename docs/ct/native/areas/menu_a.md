# The menus, lot A: equipment, the bag, settings

Routines of `src/ct/menu` without a native form. Each is merged into the routine named, or left out for the reason given.

- `C2:87D2` MenuBagDone: the shared end of MenuBagAdd and MenuBagTake
- `C2:88AD` MenuItemGeneralData: found an item's general record; `item_facts[item]`
- `C2:88D8` MenuItemEffectData: found the record of what it does; `item_uses`, `figure_raises`
- `C2:92F4` MenuUnpackSettings: `game.settings` has a value for each setting, and nothing is packed
- `C2:934F` MenuPackSettings: the same
- `C2:9FDE` MenuShiftItemRows: moved the list's rows after a glide; MenuEquipDrawList draws the list whole
- `C2:C43A` MenuSettingsCopy: copied the settings to where the marks were drawn from; MenuSettingsMark reads the settings

## What others have to know

- **Rows and classes.** What is worn stands as weapon, helmet, armour, accessory; an ItemClass counts weapon, armour, helmet, accessory. `class_in_row` (menu_gear.h) turns a row into its class, and back.
- **The hidden bag.** MenuHideBag and MenuShowBagAgain may be called at any time and in any order: the first does nothing when the bag is put by already, the second nothing when it is there.
- **The doubled evasion.** MenuWorkOutValues leaves it out; whoever shows or keeps `new_abilities` calls MenuDoubleEvasion behind it.
- **Places of the hand.** MenuEquipHandPlaces and MenuSettingsHand say which are in use in a step. The others keep where they are on the screen, and lead nowhere.
- **The buttons on the settings screen** are there while `controls_can_change()` says so: the line, its mark and picture, the names and the letters. When a controller comes or goes the screen is drawn anew with the hand on its lines; a layout
  that was being made is dropped, as with cancel.
