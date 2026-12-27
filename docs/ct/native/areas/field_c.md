# The field, lot C: how scripts run, and their numbers

`event_run`, `event_start`, `event_functions`, `event_object_switches`, `event_branches`, `event_values`, `event_compare`, `event_conditions`, `event_memory`, `event_variables`,
`event_waits`, `event_characters`, `event_object_facing`.

## No native form

- `C0:5929` EventForgetEnemyGraphics, `C0:5C90` EventFindEnemyGraphics: every object has its picture from the data, and none is unpacked or shared
- `C0:5CC7` EventCheckScript: the data has no script that is not one
- `C0:6788` EventSetSpriteTime has no meaning any more: the command is passed over

## Merged

- `C0:5709` EventStartObjects: is start_objects (event_start.c), `C0:5CEC` EventAddOwnScripts: is add_own_scripts there
- `C0:5A93` EventRunObject: is run_object (event_run.c)
- `C0:5FBE` EventCallObject, `C0:6086` EventCallObjectWaitStart, `C0:6122` EventCallObjectWaitEnd: are call, call_wait_start and call_wait_end (event_functions.c); `C0:61AF` EventAwaitObject,
  `C0:6114` EventSkipCall, `C0:611A` EventCallWaitEndBegin, `C0:61A7` EventCallWaitEndGoOn: in call_wait_end
- `C0:6247` EventNextCommand, `C0:62C6` EventGoOnAt: in event_go_on; `C0:6349` EventJumpUnless: in event_if
- `C0:6487` to `C0:64C7`, the eight comparisons of bytes, and `C0:64CF` to `C0:652F`, those of words: in EventCompareBytes and EventCompareWords
- `C0:655C` EventSetResult: in EventResultFromVariable; `C0:65B2` EventStorePlace, `C0:6600` EventStoreFacing: are store_place and store_facing (event_values.c)
- `C0:66D0` EventJumpFrom, `C0:6701` EventSkipJump, `C0:6784` EventSkipJumpAfterPress: in event_if
- `C0:67A2` EventReadAddressAndVariable, `C0:67E3` EventReadTargetAddress: are meant_at (event_memory.c)
- `C0:2FD4` EventWaitTurns: is wait_turns (event_waits.c)
- `C0:421A` EventLoadCharacterNumber, `C0:426A` EventPlaceCharacter: are place_character; `C0:448D` EventLoadCharacterLooks, `C0:4557` EventBeginLoading: are become (event_characters.c)
- `C0:554B` EventFaceSide, `C0:554D` EventTurnObject: are turn (event_object_facing.c); `C0:55A9` EventTurnTowards: is turn_towards

## Rules worth knowing

- **The variables 0xFE and 0xFF** are `field_party.sending` and `field_party.gathering`. The game's own scripts count them with ordinary commands. run_command puts the two into the variables before a command, and
  takes back what the command has made of them.
- **A call** leaves the called object's count of frames to its turn alone. Talk, and the gathering of the party, make the turn come at once.
- **A script that is there already.** EventLoadScript is called again after a menu, a battle and a change of language. It leaves the game's own scripts behind the place's as they are, and the place's too where
  the other language's has another length. EventStartPlace, by which a place is entered, takes everything anew.
- **A movie in a start-up part**: the script stands at the command that the movie comes in front of, the other objects start up as always, and that object goes on there after the movie.
- **Ways to compare** 6 and 7: the two have a bit in common; either has any bit.
- **The game's state** (event_memory.c). `reached` has a line for every plain number a script can mean: the first byte, the bytes of each, how many, in how many records. The scripts of both versions use the same
  addresses. A byte that has no line reads 0 and is passed over when it is written. The scripts write two such: $7E0350, by which a gate's wipe was known to be over, and $7E02A1, which showed the numbers in a
  text in base 16. Both are only ever given 0, and no script reads them.
- **The numbers of a text** ($7E0200) lie as closely as the text reads them: four bytes for four small ones (script $170), three words for three large ones ($159, $15A). `inserts` has one place for each number, so
  a write goes to the place `which` divided by its own size.
- **The story's bytes**: the highest that a script names by a 16-bit number is $1F7.
- **Sprite pictures.** A command that makes somebody else of an object leaves its old pose in place; ObjectPosesRun (lot B) sees the other figure and makes the pose anew.
