# The field, lot D: what scripts do

`event_object_walk`, `event_object_jumps`, `event_object_place`, `event_dialogue`, `event_belongings`, `event_party`, `event_map_change`, `event_layers`, `event_palettes`, `event_sound`,
`event_screen_colour`, `event_special_scenes`, `palette_animation`, `screen_fades`.

## No native form

- `C0:54B0` EventKeepWalking: nothing calls it

## Merged

- `C0:5228` EventWalkAfter, `C0:52D3` EventSlideAfter: are go_after (event_object_walk.c); `C0:536B` EventStepAfter: is step_after; `C0:54B6` EventStepAfterMember: in EventKeepNearMember
- `C0:4CD9` EventSetShown: is set_shown (event_object_place.c)
- `C0:3674` EventStartAsking: is ask (event_dialogue.c)
- `C0:37BC` EventGiveItem: in EventAddItem and EventAddItemByVariable; `C0:3E67` EventCallMenuService: in the commands that called it (event_belongings.c)
- `C0:39E1` FieldMoveUpSecondPalette, `C0:39F4` FieldMoveUpThirdPalette: are change_number (event_party.c)
- `C0:3ED8` EventSetCreditsFlags: in the three commands that called it (event_layers.c)
- `C0:4B2C` EventFindPaletteEffect: is free_slot (event_palettes.c)
- `C0:41BA` EventStartEffect: is start_effect (event_special_scenes.c)
- `FD:E275` FieldClearPaletteSlots, `FD:FFEE` FieldClearPaletteSlotsEntry: are FieldClearMovingColours; `FD:FFF4` FieldLoadPaletteAnimationsEntry, `FD:FFF7` FieldMoveColoursEntry: the bank's
  doors to FieldLoadPaletteAnimations and FieldMoveColours
- `FD:E437` FieldColoursInOrder, `FD:E485` FieldColoursByList: are show_picture; `FD:E4E8` FieldTurnColoursRight, `FD:E532` FieldTurnColoursLeft: are turn (palette_animation.c), which field_colours_turn does wherever the colours are

## Rules worth knowing

- **When a turn ends.** Beside the commands that wait, these end the object's turn though they are done: $D0, $D1, $D3, $D5, $D8, $E4, $E5, $F0, $F8 to $FA, $FE, all of $FF, all that show or
  hide somebody, all of sound, those of the staff's names but $29 and $2F. $D4 and $D6 go on only when the member looked at last is the one who leaves or has a higher number: scripts are timed by it.
- **The count of a turn of colours** ($88 with $20 or $30, and the places' own) is how far the last colour is from the first. The data is written so: a ring of eight colours has the count 7. So
  a turn takes `count + 1` colours; pictures and fades take `count`.
- **A fade whose frames have bit 7** stands at one level, and that is the byte of the frames itself. `MovingColours.parts` is the number as the script gives it; colour_parts.c makes PART_ bits of it.
- **Who joins** ($D3) becomes the second or the third by `field_party.members` alone. The object keeps its type, its place and its colours until its script loads the character again.
- **Who leaves** ($D4) and those who move up change their type and with it their palette number. Their colours stay as they are seen, and a turn that a script has begun with them goes on.
- **$E0 and $E2** ask the main loop, which darkens the picture first. **$E1 and $DF** leave at once.
- **A gate** ($FF $92 to $95) begins with WindowWipeStart in the command. Who steps the wipe sets `field_effect.gate_way` to 0 at its end, and the command does the rest.
- **The third layer for the staff's names** goes round after `loop_columns` and `loop_rows`: 32 by 64 cells with bit 7 of $29's operand, else 64 by 32.

## Done otherwise

- **A battle** ($D8) no longer asks for the last copy of a piece of the map once more along with it.
- **Who is put on a tile** ($8B to $8E) takes the depths of the two halves from the tile as walkers do. In both versions 39 spots of the places show the difference: always the tile of the feet is covered (a chair's back, the head of a bed, a railing, a bush), never the head. Where a script wants somebody over such a thing it says so with $8E 33. The glint (person 112) keeps the original's order for the one on the counter of place 34.
- **A copied piece of the map** ($E4) is drawn at once only where it is off the game's own screen, in every layer whose tiles it changes, those too of which it changes the ninth bits alone. What is on the screen waits until it has been off it, as in the original, where only the edges that scroll in were drawn. The scripts rely on it: a place's own script runs again after a battle, and that of the Dragon Tank's bridge (01C) has broken the bridge in the map's numbers by then, while the script shows it with $E5 only when the tank bursts.
- **A member who is not there** counts as out of play for the commands that walk to one: the walk is over.
