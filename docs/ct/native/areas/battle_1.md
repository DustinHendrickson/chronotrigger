# The battle's rules, lot 1 (attacks): routines without a native form

What is listed in [battle.md](battle.md) is not listed here again. Where one native routine does the work of several, its header has all their `@routine`
lines.

## Merged

- `C1:D132` BattleFetchHealFigures: the fields of the step are read where they are used
- `C1:D14F` BattleFetchStepPair: the fields of the step are read where they are used
- `C1:D160` BattleFetchKindFigures: `spared_kinds` and `kind_bits` are read in `BattleEnemyShrugsOff`
- `C1:D174` BattleFetchHitFigures: `accuracy_field` and `evasion_field` are read in `BattleHitRoll`
- `C1:D1A4` BattleFetchStrengthFigures: the fields of the step are read where they are used
- `C1:D1B5` BattleFetchMissFlags: `second_look_miss` and `second_look_spared` are read in `BattleEnterMiss`
- `C1:D1BB` BattleFetchGearEffect: `gear.weapon_effect` is read in `BattleAddedEffects`
- `C1:D1D3` BattleFetchItemHealFigures: the fields of `item_uses` are read where they are used
- `C1:D1F9` BattleFetchItemCure: the fields of `item_uses` are read where they are used
- `C1:D20A` BattleFetchItemState: the fields of `item_uses` are read where they are used
- `C1:EB0E` BattleFetchAttackFlags: the flags are fields of `AttackStep`
- `C1:E89F` BattleTargetSlot: `shown_points` goes by the page and the fighter's number
- `C1:E8C0` BattleAttackerSlot: `shown_points` goes by the page and the fighter's number
- `C1:E9A3` BattleFindAttacker: `Attack.actor`, the number in `fighters`
- `C1:E9B8` BattleFindTarget: `Attack.target`, the number in `fighters`
- `C1:E76E` BattleRandomUpTo: `BattleRandomBetween` is called itself
- `C1:C02A` BattleFifthOf: a division by 5, which it comes to for every byte
- `C1:C063` BattleThreeTenthsOf: 77 parts of 256, which it comes to for every byte (`attack_strength.c`)
- `C1:C1B2` BattleTenthOfWord: `tenth_of` in `battle_attacks.h`, with the same rounding

`attack_figures.c` and `share_of_number.c` have no native file for it.

## Left out inside of other routines

- `C1:C1DD` BattleChooseActionTargets: the reaches 9 (one of four things by chance) and 10, an area sought by distance, and more than one area to an action;
  no action has them
- `C1:D2DE` BattleKindStrike: the theft inside of a strike; no step has it
- `C1:E976` BattleWeaponState: the note of what else the weapon brings, which nothing reads
- `C1:DEF0` BattleTargetEvasion: the state that doubles evasion, which nothing gives; and the difference of the levels, which came to nothing
- `C1:D3BF` BattleKindSteal: a theft from a member; no enemy has one, and it finds nothing

## Kept as the original has it

- Strikes: at a chance of 99 or less the draw is from 0 to 99 and hits at the number itself; states, critical blows and most effects work at it too, only the
  choice of the better thing in a theft does not.
- `BattleKindStrikeAgain`: behind the first round that hit, a step that goes past the shield of its target no longer does.
- A barrier lessens what `EFFECT_HALVE_LIFE` takes, but not what `EFFECT_ALL_BUT_ONE` does; and from then on no barrier lessens anything until the battle is
  over (`barriers_passed`).
- Of an enemy's two partners only the first has to be able to act.
- A guard against a state is not shown as a miss, and does not count as one.
- The mark of a critical blow stays until the next plain attack of a member or the next action of an enemy (`critical_struck`): a technique with the
  ShivaEdge behind it does twice the damage.
- The blow by the clock (WonderShot): a tenth at the figure 0, half at 1 and 2, the damage itself at 3 to 6, twice as much at 7 and 8, three times at 9.
- A state by chance: at the last of the 101 numbers it is poison, slowness and confusion at once.
- Magic points from time to time come faster with the haste of gear, but not with the state.
- Magic ends sleep and confusion without starting the target's wait again; every other strike starts it, also one that was nearly over.
- The figure 64 for an element, which two kinds of enemies have for all four, leaves 4 parts of 254 of the damage.
- Slowness never wears off by itself.

## How it is now

- `BattleMemberTechnique` leaves `turn_actor` as it is; who does a step is `Attack.actor`. What is stolen goes to `turn_actor`, who gave the order.
- The pages of a technique count the steps that are done, one after the other; `part` is the number of the step.
- `BattleEnterPoints` adds losses and gains before it looks whether anything is left, and also for one who does not stand.
