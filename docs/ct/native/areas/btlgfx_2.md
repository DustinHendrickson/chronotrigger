# The battle's display, lot 2 (ways): routines without a native form

Each is merged into the routine named, or left out for the reason given. Those that stand in [btlgfx.md](btlgfx.md) are not repeated here. Where one native routine
does the work of several, its header has all their `@routine` lines.

- `C1:6C44` BattleGfxScriptWalkFreeCount: nothing reaches it; `BattleGfxScriptWalkStepsFree` counts those who still walk

Merged, under the header of the routine that does the work:

- `CF:F9FB` BattleGfxPathSine: BattleGfxSineTimes
- `CF:FA43` BattleGfxHeadingTo: BattleGfxAngleBetween
- `CF:F3BA` BattleGfxShakeFigure: BattleGfxShake
- `C1:6730` BattleGfxScriptLeapToMemory: BattleGfxScriptLeapMemory and BattleGfxScriptDipMemory
- `C1:73A3`, `C1:73A8` BattleGfxScriptLeapStay, -LeapOver: BattleGfxScriptMoveUntilDone
- `C1:6D10` BattleGfxScriptCircleMotion: BattleGfxScriptGoRound
- `C1:6BE9`, `C1:6C46`, `C1:6C4A`, `C1:6C54`, `C1:6CE9`, `C1:6CEE` BattleGfxScriptWalkFreeTarget, -Next, -Done, -Sprite, -Stay, -Over: BattleGfxScriptWalkStepsFree

The tables BattleGfxFigurePath and BattleGfxEffectPath are in `path_stepper.c`.

## How the parts lie together

- **Commands that last** share `ways_begin` and `ways_are_over` (btlgfx_ways.h). A command begins when none of its movers is marked `moving`. Those of all targets who are there keep the mark until the
  last has arrived, and then it is taken off all of them, so nobody sets out twice. A command returns its own length: `ScriptPart.move_length` and `walk_length` are not needed.
- **A line** is set out by `start_line`, for figures and sprites; `BattleGfxStartFighterLine` is that for a figure. A sprite also heads that way, a figure keeps the heading a script gave it.
- **Steps**: `way_at_speed` makes the steps as long as the speed is and counts them. What is left of a way after the last whole step is not gone, as it was.
- **Leaps**: `rise`, `gravity` and `height` are in 1/65536 dot. `leap_height` 0 doubles the height, 2 starts with half the speed, every other number is the usual one.
- **A high leap** tells the script three times that it is over: at the top, close to the goal, and on it. BattleGfxScriptMoveUntilDone takes the mark away each time.
- **Walking round** keeps a map for each fighter; `taken_squares` is only read.
- **`attack_reach`** is 1 when the attacker can walk up to the target and 0 when he strikes from where he stands. The scripts for 1 are those that begin with a walk (`BLOW_NEAR`); the
  record has the names of the two tables the other way about.

## Kept as the original has it

- A leap to the marked point has a byte for its height in the scripts, but the original never read it: what it found in its place was 6, left by the round over the effect's points in the same frame, which makes the usual
  single height. All these leaps have it; with the numbers that stand in the scripts, mostly 0 and 2, they would look different.
- For all targets, going in a straight line does not wait: the script goes on at once while they are on their way.
- A walk of so many steps makes one less; one that stops at what is in the way counts each step twice.
- A walk ends 16 dots before the picture's sides and its top, and only at its lower edge. In a wide picture that is the wide picture's edge: a mover that has come past the original's goes on to it, and its steps are not
  counted out there. One that sets out beyond the original's edge does not walk, as before.
- A mover above the screen or left of it aims at its goal as if from the edge, by which the curves keep their course.
- A way from a point to itself leads to the left.
