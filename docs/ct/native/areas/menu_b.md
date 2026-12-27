# The menus, lot B: items, healing, techniques

Routines of `src/ct/menu` without a native form. Each is merged into the routine named, or left out for the reason given.

- `C2:AD01` MenuItemListShiftRows: moved the list's rows after a glide; MenuItemListDraw draws the list whole
- `C2:AF85` MenuItemFiguresHide: hid the figures while their tiles were made; they are ready at once
- `C2:AF9D` MenuItemFiguresShow: the same
- `C2:B0ED` MenuItemNoUse: did nothing, for the kinds of items the menus have no use for; WORK_NONE in item_use.c
- `C2:8FCB` MenuHitPointDigits: turned a number into digits beforehand; MenuDrawNumber takes it as it is
- `C2:8FEF` MenuMagicPointDigits: the same
- `C2:BE6B` MenuTechPartsNone: did nothing, for single techniques; MenuTechExplain asks for the kind
- `C2:B7CC` MenuTechListMoveRows: moved the list's rows after a glide; MenuTechListWrite writes the list whole

## What others have to know

- **Glides.** The bag, the list of techniques and the characters beside it end their glide in the frame in which the last step would be shown, as the original does. The step then ends as well, so that the next frame reads the pad: a direction that is held
  repeats just there.
- **Using an item** has no step of its own: menu_step stays that of the second choice (3) while MenuItemUse asks for whom. The hand is then on the places from `target_first_row` on.
- **The hand among those to be healed** is kept by MenuTargetKeepHand (tech_target.c), for items and techniques alike; with something for the whole party it stays at the first.
- **Figures** beside the panels and in the small windows are the characters' own; the one who uses a technique is FIGURE_ALONE, so that somebody can heal themselves.
- **The Japanese bag** has two things in a row. `bag_scroll` counts rows, `bag_cursor` places; `list_last_cursor` is the left place of the last row, for turning pages.
- **The cost of a pair's or a three's technique** is what each one's own part costs, by `tech_needs`, as the original's menu has it. In the battle three of them (103, 106 and 114) cost one of the members something else, by `technique_records`.
