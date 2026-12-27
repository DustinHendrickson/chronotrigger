# The battle's display, lot 1 (the scripts of actions): routines without a native form

Each is merged into the routine named, or left out for the reason given. Those that stand in [btlgfx.md](btlgfx.md) are not repeated here. Where one native
routine does the work of several, its header has all their `@routine` lines.

## Merged

- `C1:75BB` BattleGfxScriptAdvance: a command answers by its length; BattleGfxRunScriptPart
- `C1:4EF7` BattleGfxScriptShowFirstSprite: BattleGfxScriptShowFirst
- `C1:561F` BattleGfxScriptPut: `put` in script_places.c
- `C1:580A` BattleGfxScriptSetInFront: `set_front` in script_marks.c
- `C1:5848` BattleGfxScriptSetHidden: `set_hiding` in script_marks.c
- `C1:5CF3` BattleGfxScriptSetAway: BattleGfxScriptComeBack and BattleGfxScriptGoAway
- `C1:5DDC` BattleGfxScriptSetFighterColours: `take_effect_colours` in script_palettes.c
- `C1:5E8B` BattleGfxScriptGiveColoursBack: `give_colours_back` in script_palettes.c
- `C1:5F59` BattleGfxFlickerOwn and the pieces from `C1:5F5C` to `C1:5F95`: BattleGfxScriptFlicker
- `C1:5FC3` BattleGfxScriptCountSpriteShown: `shown` is set, by BattleGfxScriptShowSprite and by BattleGfxScriptPlayOnce
- `C1:6063` BattleGfxScriptSpriteWith: `order_sprite` in script_marks.c
- `C1:61FD` BattleGfxScriptSoundOfActor: `play_weapon` in script_sounds.c
- `C1:692B` BattleGfxScriptSetAfterImages: BattleGfxScriptAfterImages and BattleGfxScriptAfterImagesEnd
- `C1:6FA8` BattleGfxScriptShiftTo: `shift_to` in script_figure_looks.c
- `C1:75D7` to `C1:7612`, the four kinds of direction: BattleGfxScriptFacing
- `C1:767E` to `C1:7697` and `C1:7914`, the points half way: BattleGfxPointHalfWay
- `C1:7920` BattleGfxPointBetweenSprite: BattleGfxPointBetween
- `CC:F102` BattleGfxForgetPicturesSent: `forget_picture` for each figure, in BattleGfxAct
- `C1:4833` BattleGfxLoadAction: BattleGfxStartAction
- `CC:F365` BattleGfxMultiplyBytes: the arithmetic of C

## Left out

- `C1:475A` BattleGfxStartNothing: ACTION_NOTHING has no look, and the action is over at once
- `C1:48EC` BattleGfxFindFrameLists: the data has the lists apart (`action_frame_sets`)
- `C1:4943` BattleGfxBuildLayouts: the data has the pictures as pieces (`effect_layouts`)
- `C1:4EF6` BattleGfxScriptLeftOver: a bare return that nothing reaches
- `C1:5F57` BattleGfxFlickerLeftOver: nothing reaches it
- `C1:5F88` BattleGfxFlickerTargetsLeftOver: nothing reaches it
- The three bytes for testing at the head of BattleGfxShowAction: they are 0 in both cartridges

## Who the targets are

`action_show.targets` begins with the first target ($7EA017), and the others follow ($7EA018). The part of a script for all targets is for those others only:
the first one has a part of its own. An action without a target is played on the first member of the party, as in the original.

## Kept as the original has it

These look like slips, but the scripts were made with them, and to mend one would change what is seen or how long it lasts:

- Playing an animation once, or showing a step of it, for all targets leaves the mark of the first one standing. A second such command in the same action goes
  on at once. Showing the first picture takes its mark back.
- Showing a step of a sprite's animation starts it as one that goes on, and the command's third byte is taken for the next command.
- The headings that are set for all targets by "as", "along" and "aside" go to the helpers, the first target and the others, and to nobody when an enemy acts
  without helpers. Only the plain command for a heading has the list right.
- The point between three has its way across for the way down too.
- The flicker of all targets changes all of them when the first of their countdowns is over.
- A shift for all targets lets the script go on as soon as one of them is there.
- The numbers over the fighters stop the action's colour loops, and they stay stopped.
- An action whose effect lies on the layers has its figures begin eleven frames behind the effect. In the original these went by with loading, but the
  effect ran on meanwhile, and the scripts of both keep time with each other. Where there is no such effect nothing was seen in these frames, and they are gone.

## How it is now

- All figures whose picture is due get the next one in the same frame. The original made one picture a frame, so that of several targets each was a frame
  behind the one before.
- A set of colours ends at the end of the action's line.
- A point that asks for a helper who is not there is that of who acts.
