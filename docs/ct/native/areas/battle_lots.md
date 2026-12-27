# The battle's rules: three lots

The rules are PLAN.md's; the record is `src/ct/battle/<name>.c`, the native file has the same name in `native/ct/src/battle/`. A lot writes its files and
nothing else, and may add prototypes to the header that is named as its own; what stands there stays. Routines without a native form go into
`areas/battle_attacks.md`, `battle_enemies.md`, `battle_party.md`, one line each: `` - `C2:5893` Name: reason ``. Those that nothing reaches, and the codes no data
has, are in [battle.md](battle.md) already. A fixed fault gets its row in ORIGINAL_BUGS.md.

Done by the lead: `fighters.c`, `battle_main.c`, `battle_turns.c`, `battle_clocks.c`, `battle_setup.c`, `battle_random.c`, `battle_clearing.c`, all headers, `data/items_*`,
`data/battle_*`. `battle_arithmetic.c` and `battle_services.c` have no native file.

| Lot | Files (record names) | Own header | Works against |
|---|---|---|---|
| 1, attacks | attack_effects, attack_figures, attack_kinds, attack_steps, attack_strength, damage_lists, healing, hit_chance, item_theft, share_of_number, states_cleared, states_given, state_timers, action_targets, target_areas | battle_attacks.h | battle_flow.h, battle_party.h (BattleSaveMp, BattleSpeedStatesOnWait, BattleWinItem, BattleCollectSpoils), battle_enemies.h (BattleShowActionAndSettle, BattleOrderMainTarget, enemy_turns), data/battle_attacks_tables.h |
| 2, enemies | enemy_action_checks, enemy_actions, enemy_actions_self, enemy_actions_strike, enemy_conditions_battle, enemy_conditions_hit, enemy_conditions_place, enemy_conditions_target, enemy_records, enemy_script_run, enemy_script_steps, script_stat_changes, target_choice_lists, target_choice_search, target_choice_states, target_lists | battle_enemies.h | battle_flow.h, battle_attacks.h (Attack, BattleStepKind, BattleChooseActionTargets, BattleAddUpResults, BattleEnterPoints), data/battle_enemies_tables.h |
| 3, party | battle_spoils, equipment_effects, equipment_in_battle, fighter_state_marks, fighters_down, item_and_money_services, item_menu_list, item_won, items_and_records_back, level_gain, member_gauges, member_turn, menus_taken_back, party_records, shared_tech_partners, tech_lists, technique_learning, unasked_attacks | battle_party.h; the last part of battle_flow.h (states); battle.h | battle_flow.h, battle_attacks.h (BattleMemberTechnique, BattleItemHeal, -Cure, -State, BattleChooseActionTargets, BattleEnterResult, BattleShowPoints, theft_outcome), battle_enemies.h (BattleScriptOf, BattleShowActionAndSettle, BattleOrderMainTarget, -OtherTargets), data/battle_party_tables.h, data/items_tables.h |

## For all

- **Who is who.** A fighter is one number 0 to 10 everywhere, `fighters[n]` his record; the original's record addresses, places times 128, words of A and Y
  and the "slots" in lists are all this number. Enemies' own lists go by `fighter - FIRST_ENEMY`. Nobody: FIGHTER_NONE; nobody at a place: WHO_NONE.
  `who_stands` says who can act or be struck; `who_takes_part` who belongs to the battle, fallen or not.
- **States** are `fighter->states[row]`; what gear gives for good is in `gear_states`, and `states_of` has both. Look at the original: some places read the
  one, some both.
- **Clocks.** `clocks[timer][fighter]` is the usual time, what is left, the rounds until the state is over, runs and ran_out. The original's timer marks
  are `runs` (the byte is not 0) and `ran_out` (its 0x80). `turn_waits` is `clocks[TIMER_TURN][n].left`, `usual_turn_waits` its `.length`. A timer's
  routine takes the fighter from `clock_fighter(timer)` and calls `clock_is_served(timer)` where the original takes its bit off `timers_run_out`.
- **State of the area** is defined and emptied in battle_clearing.c. A lot has no `static` variables that outlive an action. What only lives for one call
  goes in a local or in the `Attack` that is handed down; the many places at $0A to $30 and $EB.. of the original are such.
- **Flow.** What plays a picture or a message returns Flow, and so does everything above it. The headers say which; the plain ones never wait. A target's
  fall, points, states and marks are all worked out at once, and only the showing waits.
- **Arithmetic** is C's. A division whose quotient the original cut to a byte or a word on purpose (a cap follows, or a figure of a record is written)
  stays cut; where a high byte was left over from something else, it is a fault. Percentages by `BattleRandomBetween(100, 0)`: keep whether the test is `<`
  or `<=`; it is the odds.
- **No limit of the console** (PLAN.md, section 3). What was done bit by bit for want of time is done at once. But the rules and the balance stay as they
  are: points, chances, 9999 and 99, eight enemies, how long each clock runs, and that the timers are looked through in every other round. Where something
  that looks like the machine's time makes the pace or the odds (a clock that stands, a turn that is lost, a number that is drawn although it is not used),
  it stays, and a comment says so.
- A battle that plays by itself: `battle_request.setup & SETUP_SHOW`. Every draw is then the lowest number.
- **Draws.** Keep the order and the number of the draws where that costs nothing; a draw that is only the original's way to find a free place may go.
- **Routines that are another one now**, to be listed by the lot that has them: BattleTargetSlot, BattleAttackerSlot (the fighter's number itself), BattleShowAction
  (`BattleGfxAct`), BattleSettleDamage (`BattleEnterPoints`), BattleScriptStartOfTurnPart (`BattleScriptOf`, `BattleScriptTryPart`), BattleListItem and its parts (in
  `BattleListItems`), BattleTechCharacters (`technique_records[].characters`), BattleFetchAttackFlags, BattleActionReachCode (fields of the records), BattleCloseMenuFar.

## Lot 1, attacks

- `action_targets.c`: `BattleChooseActionTargets` goes by TargetReach: own side, other side, a fallen friend, the whole party with the fallen; other
  numbers have a `strike_areas` row, looked for with search_area and `BattleGfxFindGroup`. A target who fell meanwhile is replaced
  (BattleReplaceFallenTarget); in a show it is the first enemy who stands. Enemies who are kept back are left out. A technique that then strikes nobody is
  shown with TECHNIQUE_MISS_ONE, _TWO or _THREE by how many take part, which is why it waits. Faults to mend: a full list of 11 counts as a failure; a
  fallen one is taken out at a place and the one behind him is passed over; BattleStandInForTarget takes the fallen friend of an enemy by the wrong
  index. Kept: of an enemy's two partners only the first is looked at.
- `target_areas.c`: `size` is that of the data, already as SearchArea wants it.
- `attack_steps.c`: up to three steps; step n is done by the member who is `technique_records[].characters[n]` (member_place_of), and the technique's own
  turn_actor is as before behind it. `cannot_miss` and `strikes_every_kind` go into each step's AttackStep; `miss_ends`; `steps_added` to
  `BattleAddUpResults`. Costs by `BattleSaveMp`. Each step has its own part and page. Everybody who takes part has to have the points and must not be
  locked, only a plain attack goes on regardless; just enough points is enough, and does not spare the look at the lock (a fault of the original). A plain
  attack whose target is gone takes the stand-in, else another enemy by chance. Its picture's number is strength_kind - 1. `theft_outcome` is set to
  THEFT_NONE for each technique.
- `attack_kinds.c`: targets from the last to the first. STEP_HEAL_FOR_LIFE takes all hit points of the one who does it, and shows that at him (the original
  at the last target's place). STEP_STRIKE_AGAIN: behind a round that hit the next one cannot miss; each round has its page, and the whole is entered once.
- `attack_figures.c`: all of it only fetched bytes; the fields are read where they are used, so nothing may be left of the file. The same for
  `share_of_number.c` (n / 5, 3 * n / 10, n / 10, rounded as there).
- `attack_strength.c`, `damage_lists.c`: `BattleDamageTarget`: wakes the target (sleep and confusion go, his turn clock starts again), strength * (256 -
  defence) / 256 and a spread, at least 1; added effects; one barrier of the two takes 3 tenths, STATE_BARRIER against magic unless past_barrier, else
  STATE_SHIELD unless past_shield, never when barriers_passed; at most 9999; does_good turns it into a gain. Nothing for a target without hit points. Struck
  down: his turn clock stops, an enemy's `enemy_falls`, `any_enemy_falls` and MOVE_NONE, and enemies who aim at him begin anew.
- `BattleEnterResult`: a gain is a negative loss. BattleDropMisses: when any part had no effect on a fighter, all of them count for nothing, and an enemy's
  fall is taken back. `BattleEnterPoints`: hit points unless the first part is of magic, held between 0 and the most; who comes to 0 gets STATE_FALLEN, and
  an enemy `BattleCollectSpoils`. `BattleAddUpResults` is for all fighters (the original only for enemies, and a gain came out as 9999: that is only what is shown). BattleEnterMiss:
  POINTS_MISS, and battle_action.second_look by second_look_miss and second_look_spared.
- `attack_effects.c`: effects by EffectKind. Kept: BattleEffectByClock leaves the damage as it is at the figures 5 and 6, for the word it adds half of
  is always 0 there; BattleEffectRandomState at the draw of 100 gives three states at once; `critical_struck` stays for a technique behind a critical blow;
  behind EFFECT_ALL_BUT_ONE no barrier counts any more (`barriers_passed`).
- `hit_chance.c`: the difference of levels in evasion is divided by 20 twice and then thrown away unless it is over 255. Keep what it comes to, without it,
  and say so.
- `states_given.c`: a guard is not told to the caller, and nothing is shown for it, as in the original. Chance is magic / magic_divisor + chance, and it works at a draw `<=` it. Guards for ROW_FALLEN to ROW_HOLDS. Haste and slow lift each
  other; but any other state given to a slow one ended his haste too (a fault). STOP, HASTE, NIMBLE, SHIELD, BARRIER have CLOCK_ROUNDS rounds.
- `state_timers.c`: C1:8A05 BattleTimerRow4Bit6 is `BattleTimerNimble`; the original's timers 9, 10 and 12 are gone. Poison: most hit points / (8 + stamina
  / 2), next time after the usual length + stamina. Bleeding: 1 point each time, half the time with haste, double when slow. Magic points: 5 in every tenth
  round, whose time only the haste of gear halves, not the state. Slow never wears off by itself (its timer only takes its clock off): whether that was meant cannot be told; it stays.
- `item_theft.c`: 0xFE, 0xFF of the original are theft_outcome; three times the chance with ACCESSORY_THIEF; the thing goes to `BattleWinItem`. The thing
  is marked as taken only when there was one. No data steals inside of a strike.
- `states_cleared.c`: `BattleEndPartyStates` empties the states and guards, gear_states and the near-death mark of the members; `BattleLiftTheFallen` only
  takes the mark of the fallen.

## Lot 2, enemies

- `enemy_records.c`: `BattleListFighters` empties `fighters`, sets the gauges shown to 0xFF, and lists battle_request.party and .enemies. `enemy_kept_back`
  from `kept_back`. An enemy begins with the states he has for good. BattleEnemyBringsBack: `comes_with`; behind it `who_stands`, a full wait, PART_NONE,
  his own stand-in, not gone.
- `BattleScriptPrepareAll`: for every enemy result SCRIPT_HOLDS; then for each who stands or is kept back and is not ready the parts of his turn in order
  until one holds, `result` as the last one came out. `BattleScriptTryPart` tests all conditions of a part, then its action: in the same part the one
  behind the last, past the end the first again; another part from its first (part_begun). A part that begins with ACTION_ONE_OF_FOUR starts over at it
  each time: the draws < 25, < 50, < 75. A check that fails is SCRIPT_NOTHING_TO_DO, and the search goes on. `ready` stays until the action is done.
- The checks: a walk sets the wanted move and enemy_aims; an attack the same; a technique EnemyTurn.target. Of several targets one is taken, the first
  of them in `enemy_order_drawn` as the original compares it, which is kept (`first_drawn_target`). No target: nothing to do.
  An answer attacks its target at once.
- `BattleScriptRunAction`: resets battle_action (partners FIGHTER_NONE), turn_actor = the enemy. part_begun PART_NONE outside of an answer: the turn is
  lost. changes and line first. An attack aims at enemy_aims, a technique at EnemyTurn.target. The target is gone: an enemy, then MOVE_STANDS and the turn
  is lost; else a member at random who stands (draws of 0x30, over 16). Nobody left: the tidying up is still done (the original left without). It is shown
  when chosen_targets has somebody and the actor is able: not fallen unless enemy_falls, not stopped or asleep. Then the next action, unless in an answer
  or without success. Tidying up: ready false, `BattleClearShownResults`; the first target an enemy and the attack without SORT_UNANSWERED: answers_due. The strikes themselves set party_may_answer when the first of turn_targets is a member.
- `enemy_actions.c`: an `Attack` from enemy_techniques or enemy_blows; blow by `number` (own_attack or 0).
- Conditions: `BattleScriptCondition` is a switch or a table by ScriptConditionKind; targets by `BattleTargetByNumber`; nobody to look at does not hold.
  HIT_BY_ asks last_attack_notes of himself; ENEMY_PRESENT, FEW_ENEMIES ask who_stands. Faults: C1:9656 (only kind left) never holds in its second form, which stays (Mad Bat);
  HALF_LIFE passes over the stopped where the fallen are meant, which is kept.
- Places: `place_asked` and `BattleGfxAskPlaces`.
- Target choices: the weakest member is never the first while another has hit points, which is kept; other enemies by chance leave out himself; TARGET_LAST_ATTACKER is
  last_attack_notes[self].attacker, the first member as long as nobody struck him; TARGET_FIRST_ENEMY_PLACE + n as in the header.
  `BattleTargetMemberByChance`: draws below 99, cut at 33 and 66, until one stands.
- `script_stat_changes.c`: a change that takes away does not go below 0, also where 128 or more is taken (a fault); one that adds stops at 255.
  `fighter_field(fighter, field)` is the place.
- ACTION_REPLACE: the new kind takes a place that is kept back or free, fighter_stand_in of the old place leads to it. ACTION_RAISE wrote the stand-in of
  the wrong place (a fault).
- `target_lists.c`: `BattleShowActionAndSettle` is `BattleGfxAct`, then `BattleEnterPoints`. `BattleShowEnemiesFall` is `BattleGfxClearFallen`, not in a
  show, when any_enemy_falls.

## Lot 3, party

- `fighter_state_marks.c`: `BattleMarkStates` says which clocks run by states_of; sleep stops the turn clock, and an enemy's move is MOVE_NONE; who is
  stopped has MOVE_STANDS. When an enemy's confusion begins or ends his part_begun is PART_NONE. `confusion_seen` keeps what was before.
  member_techs_locked by STATE_LOCKED.
- `fighters_down.c`: `BattleUpdateFighterStands`. Hit points: STATE_FALLEN off, who_stands, the turn clock runs. None, or kept back: all states and clocks
  off, not near death; an enemy gets enemy_falls unless he is gone or kept back. A member with GUARD_COMES_BACK comes back once: 5 times his magic in hit
  points, with TECHNIQUE_COMES_BACK and MESSAGE_CAME_BACK. An enemy whose aim no longer stands is not ready. `BattleClearFallenEnemies` looks at all who
  were struck (the original at eight), and passes over those whose answers begin with CONDITION_STRUCK_DOWN.
- `member_turn.c`: `BattleMemberTurn(member)`: his order's kind and number to turn_kind, turn_action, chosen_target; the display takes the item off
  battle_items. After a technique the magic points are paid, theft tells MESSAGE_ITEM or MESSAGE_NOTHING_TO_STEAL, and each partner's gauge starts again
  with his `waits` tenths on top (at most 255); but the first who does it waits no longer than usual, which
  is kept as the pace of the game. The first target an enemy:
  answers_due. `BattleMemberAttack` strikes with PLAIN_TECHNIQUES + character.
- `member_gauges.c`, `menus_taken_back.c`, `shared_tech_partners.c`: a menu is taken back with `BattleGfxMayNotChoose`; an item that was chosen goes back
  with `BattleGiveBackChosenItem`. A partner who cannot act any more takes the order of all of them back. FD:A8A5 to A95F are parts of one: whether each of
  an order's partners can still take part. `BattleSetUpFixedOrders`: show_orders.
- `BattleSpeedStatesOnWait`: see the header. `BattleGiveAllMenus` is used by the show.
- `unasked_attacks.c`: `BattleActOnItsOwn`: berserk strikes an enemy at random, confused anybody but himself. `BattleAnswerAttack`: up to three of
  fighters_struck who stand, with AILMENTS_CANNOT_ACT, LOCKED and BLIND off, by answer_chance; it stops when the attacker has fallen.
- `equipment_*.c`: `gear` from weapon_records and accessory_records; figures of weapon, armour and helmet by item_facts.extras. BattleMemberElements:
  ELEMENT_USUAL, 5 for character_elements, and item_facts.element_bonus for elements. ACCESSORY_ numbers in items_tables.h; ACCESSORY_SURER_CRITICAL with
  weapons 0x3D and 0x42 has 50 in 100. Most hit points at most 999. The original's look for the strength (C1:FA8B) and its defence are in battle_setup.c
  already.
- `tech_lists.c`: technique_menu: eight of his own, the pairs from FIRST_PAIR_ENTRY, the triple in TRIPLE_ENTRY; from game.techniques and technique_groups.
  `BattleSaveMp`: each halving is rounded up.
- `item_menu_list.c`, `item_won.c`, `items_and_records_back.c`: battle_items is the bag with reach and users; `BattleWinItem` into items_won[turn_actor]
  with item_won_waits when it can be used in the battle, else into the bag. `BattleKeepItems` first gives back what was chosen and not used. With a full
  bag nothing is lost over the first place (a fault), and an item won with a full list is not written past its end.
- `battle_spoils.c`: into `spoils`. The thing that is dropped always when it is the one he can be robbed of too, else 9 times of 10 as long as
  dropped_item_left. `BattleTellSpoils` tells what is not 0: experience and points only with tells_experience, tells_points; then items, levels,
  techniques. battle_main.c empties experience, money and points for a battle that is to bring none.
- `level_gain.c`, `technique_learning.c`: a level's figures are first + growth * (level - 1) / 100, at most 99, speed as it is; 999 and 99 most points. The
  reserve gets 15 of 20 parts, and as many levels as that is worth (the original one at most); the fallen get none. Experience, points and MOST_MONEY stop
  at 9999999. What a technique's points leave over counts for the next. Notes go to `member_news`, pair_news, triple_news, always to the member it is about
  (a fault: to the last one).
- `party_records.c`: `BattleMakeShowParty` returns at once unless SETUP_SHOW; the show's records from start_characters and show_points.
  `BattleCopyMemberRecord` from game.characters.
- `item_and_money_services.c`: battle.h, for the field and the menus too; it works on game's bag and money, never on battle_items.
