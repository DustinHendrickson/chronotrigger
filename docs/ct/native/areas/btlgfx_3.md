# The battle's display, lot 3 (fighters): routines without a native form

Each is merged into the routine named, or left out for the reason given. Those that stand in [btlgfx.md](btlgfx.md) are not repeated here. Where one native routine
does the work of several, its header has all their `@routine` lines.

## fighter_animation.c

- `C1:2F1F` BattleGfxAnimateNothing: it does nothing
- `C1:34A6` BattleGfxAnimateDone: a return

## fighter_questions.c

- `C1:2CF3` BattleGfxAskDifference: no data asks it, and `PlaceQuestion` has no such question

## target_groups.c

- `C1:2328` BattleGfxTargetNothing: it does nothing, and no reach leads to it
- `C1:1FEA` BattleGfxAreaShape, `C1:1FF8` BattleGfxTargetKind: tables; `BattleGfxFindGroup` and `find_by_reach` have a `switch`

## enemy_wander.c

- `C1:3760` BattleGfxEnemyMove: a table; `BattleGfxEnemyStep` has a `switch`

# How the parts lie together

## Pictures and animation

- **BattleGfxBuildPicture** makes a picture at once. The largest enemies (`LOOK_HUGE`: 111, 147 and 215) keep their first picture for the whole battle, as in the original, though their lists name others: their fights were made and seen so.
- **BattleGfxAnimate** does one group a call and counts `figure_show.turn` on itself: the party, then the enemies by three. Four calls are a round.
- **The weak pose** stays in its first picture, as in the original, until the member chooses, turns, or has another pose.
- `pose_step` is a member's alone. `is_out` stays true for whoever has fallen or falls in this action.

## Places

- **BattleGfxTouchesFighter(figure, other)** asks about two; **BattleGfxTouchesAnybody(figure)** goes through all others, as the original's routine of the first name did.
- **Distances** are 16 bits wide where the rules ask: two in opposite corners of the field count as near. Whom an enemy picks hangs on that.
- **Whether a way is closed** goes by the ground alone. The original meant to look at the fighters in between too, but nothing ever switches that on.
- **A circle's sum of squares** is one byte wide, as it was: whom an attack hits hangs on that.

## The enemies' walks

- The rules give `fighter_wanted_moves` and `enemy_aims`; back go `stands_watching`, and the kept move into `fighter_wanted_moves` when the one watched has moved.
- **Who floats** is stopped by holes and by others as all are; only others are not stopped by them. Three ways of moving pass everything but walls: MOVE_WITHIN_4, MOVE_PACE_FLYING, MOVE_ORBIT_FLYING.
- **Spots** that an enemy makes for lie in 0 to 255 and go round there. An enemy near the edge turns at the same places as in the original.
- **way_to_spot** takes the side of the spot that the enemy is on in all four quarters. The record's comment has the last quarter the wrong way about; its sums are right.

## Targets

- **BattleGfxFindTargets(member, reach, area)** is called as the choice begins, before `picking` is set, and in every turn of the menu while it lasts. The reach says everything, so `area` is 0.
- **`hand`** is a place in the list of those who can be chosen, without gaps: for the reaches 0x0B, 0x0C, 0x0D, 0x0F, 0x12 and 0x1A the enemies by their numbers. For these the buttons move it inside of BattleGfxFindTargets, and `found` and `shown` have those
  whom the area holds. `kind` keeps the whole reach with its bit 7.
- **Lists of a side**: the member who chooses comes first, then the others by number.
- **The rules' areas** go through the same four FindIn routines over `search_area` and answer in `area_found`. They leave the menu's lists alone.

## The end of an enemy

- **BattleGfxRemoveFallen** goes from the last enemy to the first and takes `enemy_falls` off. The dissolving enemy is drawn in PALETTE_ROUND, so that nobody fades with it.
- **BattleGfxDissolveBattler**: enemies whose kind has KIND_LOOK_1 go in effect 0x38 alone. That is the mark the record reads from $7EA020, and not the usual priority of their sprites.
- A step of the dissolving lasts one frame, two for a large picture and four for the largest, as long as the transfers took: that is its pace.
