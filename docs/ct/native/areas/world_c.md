# world, lot C: the scripts and the effects

What the files of this lot leave out, what they do otherwise, and what the rest of the world has to know of them. The rest is in [world.md](world.md).

## Routines without a native form

- `C2:1A76` WorldFindExit: world_map.exits is an array
- `C2:1A8A` WorldFindEventPlace: world_map.events is an array
- `C2:1A9B` WorldFindThirdPlace: no script switches a mark on or off
- `C6:E2AF` WorldClearSharedByte: it clears a byte that nothing reads; ROUTINE_CLEAR_SHARED does nothing

## Merged

Their tags stand over the function that does their work.

- The commands for a field of the object and for a byte of memory are one each: a step names a WorldValue, and `script_places.c` knows where each value is and how far it counts.
- The parts of a picture, of the tiles and of the colours that were sent in several frames go in one.
- A block that a script unpacks is only noted (`world_map.asked_kind`, `asked`, `asked_colours`); STEP_PUT_TILES and STEP_COLOURS take it from the data.
- A change of colours is no object: `world_fades` has one for each line of 16.
- The two flags for fades under way are gone: an object that fades looks for others of its kind with state 1.

## Lines

- A channel (`world_line_channels`) has what kind of lines it gives, how far they have moved and how strong they are. WorldShowLines works all of them out anew in each frame, from the first to the last line that is seen.
- There are four channels: the scripts' two, LINE_CHANNEL_LAYER_1 for the heaving of layer 1, which goes on while both others cut windows, and LINE_CHANNEL_LAYER_3.
- Only fields that a channel has given lines are switched off (`fields_on`): the dial, the era's map and the tilted ground have lines of their own.
- A window channel that is hidden leaves its window as picture.window has it.
- Waves of layers have fractions of a dot. The two that run up through layer 2 keep each line's swing, since the script changes the strength meanwhile; below the screen is the wave as it will come in, above it the lines go on.
- A beam that begins at the screen's upper edge or ends at the lower one goes on to the picture's.
- The light that falls goes up faster in a picture that is higher than the screen, and is gone in the same 58 frames.
- The torn picture takes for each line the place nearest to the layer's own that looks the same, 512 dots being one round of the original's map.

## Layers

- WorldMoveLayer moves layer 1, 2 or 3 by 256ths of a dot: the whole dots go where the layer's place is, the rest into scroll_x_part and scroll_y_part. Scripts that scroll slowly do it evenly, and end on the same whole dot as in the record.
- A script that scrolls back or up by more than a dot and a part of one a frame goes by whole dots, the part counting as one more, as in the record: three speeds of one scene are so, and its places are set by that.

## The tilted ground

VALUE_MODE 7 does not change picture.mode: the ground lies over the lines. It takes layers 2 to 4 off both screens, which had none of them in that mode. Any other mode puts the ground away.
