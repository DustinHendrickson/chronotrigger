# The battle's rules, lot 2 (enemies and their scripts): routines without a native form

What is listed in [battle.md](battle.md) is not listed here again.

## Merged

- `C1:AC85` BattleSettleDamage: `BattleEnterPoints` is called itself
- `C1:AC89` BattleNoteEnemyAction: merged into the attack's note in `enemy_actions.c`
- `C1:ACF2` BattleOrderEnemyAction: `battle_action` is filled where the action is worked out (`enemy_script_steps.c`, `enemy_actions_self.c`)
- `C1:AD68` BattleTargetMemberByAnyState: only choices call it that no script names
- `C1:AE21` BattleTargetTakeMarked: which one of those a condition holds for is asked by nothing; that there is one is enough
- `C1:AEFD` BattleRememberScriptTarget: no script goes back to the one remembered

## Left out

- `C1:8CF8` BattleScriptPrepared: a bare return
- `C1:9978` BattleActionCheckNothing10: a bare return
- `C1:997D` BattleActionCheckNothing12: a bare return
- `C1:997E` BattleActionCheckNothing13: a bare return
- `C1:9980` BattleActionCheckNothing15: a bare return
- `C1:9B47` BattleScriptNothing4: a bare return
- `C1:AE20` BattleTargetTaken: a bare return
- `C1:ACCE` BattleActionReachCode: its number is read by nothing

## Left out inside of other routines

- `C1:AE70` BattleTargetAddIfInState, `C1:ADA1` BattleTargetTakeOne: the two marks of the row of haste that draw an enemy's choice to a member or away
  from him; nothing gives them
- `C1:D7C4` BattleEnemyTechnique, `C1:D8D1` BattleEnemyAttack: the flags at the front of the record (more pages added to the first, a miss that ends it, never
  misses): they are 0 in every record; EnemyAttack goes by the flags of its step alone
- `C1:A452` BattleTargetMemberByChance: settling anew who still stands; that was done just before every search
- `C1:9DCE` BattleScriptCounters: the battle's clock and the mark in the first row of states; no script has them

## Kept as the original has it

- Of two conditions of a part the first makes the action ready when it holds, before the second is asked, unless it is one that looks for somebody among
  several. If the second fails, the part counts as begun: the next one that holds starts from its first action again, and where none holds the enemy does
  what was made ready (`BattleScriptTryPart`).
- An enemy who is kept back is prepared by the script of kind 255, which is what a place where nobody stands has. The first thing he does when he comes is
  what that script has made ready (`BattleScriptFindPart`).
- A walk goes by the first of several targets, an attack and a technique by the first in the order that was drawn,
  which has not everybody in it (`first_drawn_target`).
- The member with the fewest and the most hit points is looked for among all three, whether they stand or not.
- What an enemy says with a technique is said only when the technique has targets.
