# The battle's rules, lot 3 (the party): routines without a native form

Each is merged into the routine named, or left out for the reason given. Those that stand in [battle.md](battle.md) are not repeated here. Where one
native routine does the work of several, its header has all their `@routine` lines.

- `C1:B961` BattleCloseMenuFar: it is `BattleGfxMayNotChoose`, called itself
- `C1:BD6B` BattleMemberTurnOver: the end of `BattleMemberTurn`; the member's mark and menu are taken off by battle_turns.c
- `C1:BFA4` BattleShowAction: it is `BattleGfxAct`, in `BattleShowActionAndSettle`
- `C1:CB93` BattleTechCharacters: the field `technique_records[].characters`
- `FD:AF8B` BattleListWeapon: nothing reaches it
- `FD:B67F` BattleWinWeapon: nothing reaches it

## Members without a piece of gear

A member always wears a piece of each class, so `battle_setup.c` takes weapon, armour, helmet and accessory from their tables without asking:

- All seven of `start_characters` have a weapon, an armour, a helmet and an accessory, and a battle that plays by itself takes its party from there.
- The menu only exchanges pieces.
- Where the party's things are taken away (event script `$10D`, the command that puts something on, with item 0), each class gets its own number for
  "nothing worn": `$00`, `$5A`, `$7B`, `$94`, the first of each class, whose records are all 0. Ayla keeps her bare hands.
- The other scripts that touch these bytes (`$10F`, `$113`, `$116`, `$117`) keep them, put them back or look at them, and `$1BE` gives Frog his sword.

## How it is now

- `BattlePartnersActed` takes the marks and whether menus are closed; the original had two forms of it.
- The member who acts is the one that `command_queue` names. In a battle that plays by itself `BattleSetUpFixedOrders` puts the one there who has an order.
- An item that is won: `BattleWinItem` puts it into `items_won` of the member who took it, and `item_won_waits` is set once it has been told, for everybody
  who has something there. The display then puts it into `battle_items` and empties both. If something is still there when the next one is won, or at
  the end of the battle, `BattleListWonItem` does the same.
- The wait after a technique: the table's number for the first who does it is passed over, as in the original; only the second and the third wait longer.
- Points for techniques: when what is left over is not enough for the next technique, the points in hand count for it once more. That is the original's
  pace of learning, and it stays.
- Someone who waits outside and has fallen gets no levels, but the experience is in the sum of all he ever got.
- The accessory whose wearer would have his wait cut to 1 when he is struck is in no data; every accessory of that kind lets him strike back.
