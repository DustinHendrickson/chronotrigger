# The field, lot E: windows of text, lines, effects, the tunnel

`dialogue_window`, `window_tile_map`, `choice_pointer`, `dialogue_shades`, `credits_lines`, `screen_lines`, `screen_shapes`, `tile_animation`, `colour_fades`, `colour_parts`, `tunnel_scene`,
`tunnel_picture`.

## No native form

- `C0:F18B` FieldOldClearChoiceLine4, `C0:F1A0` FieldOldPutLowerPair, `C0:F1A6` FieldOldClearChoiceLine3, `C0:F1BD` FieldOldClearChoiceLine2, `C0:F1D4` FieldOldClearChoiceLine1: older copies, nothing calls them
- `FD:D7AD` FieldMakeDialogueShadesOld, `FD:D848` FieldMakeDialogueShadesOldTwo: the same
- `FD:DD1D` FieldTunnelTurnGround: nothing calls it
- `FD:EAA6` FieldTunnelKeepRam, `FD:EAB7` FieldTunnelGiveBackRam: the tunnel has its own state and needs nobody's
- `FD:EADA` FieldTunnelScreenOn, `FD:EAEB` FieldTunnelNextFrame, `FD:EAF4` FieldTunnelSetInterrupts, `FD:EB13` FieldTunnelSetRegisters, `FD:DE87` FieldTunnelIrq: the frame work and the picture's description stand for them
- `FD:EC80` FieldTunnelEmptyLines, `FD:EC91` FieldTunnelSendStar, `FD:ECC0` FieldTunnelClearStar, `FD:F1C1` FieldTunnelSendGround, `FD:F222` FieldTunnelSendSprites, `FD:F24C` FieldTunnelHideSprites,
  `FD:F266` FieldTunnelSendColours: nothing is sent

## Merged

- `C0:F110` FieldClearChoiceLine4, `C0:F125` FieldPutLowerPair, `C0:F12B` FieldClearChoiceLine3, `C0:F142` FieldClearChoiceLine2, `C0:F159` FieldClearChoiceLine1: in FieldShowChoicePointer (choice_pointer.c)
- `C0:2C32` FieldPutTileRun: with FieldMakeLetterMap (window_tile_map.c)
- `C0:27EB` FieldPlaceLetterLine: is write_line (credits_lines.c)
- `FD:C2C1` to `FD:D27E`, the line tables: all in FieldLinesShow (screen_lines.c). There were two sets, one shown while the other was made
- `C0:220E` FieldCircleOpens and `C0:232A` FieldSpotGrows: are grow; `C0:2269` FieldCircleCloses and `C0:238A` FieldSpotShrinks: are shrink; `C0:2329` FieldEffectRests: a number without a step; `C0:2725`
  FieldDrawStandingCircle: is draw_circle (screen_shapes.c)
- `FD:FFFA` FieldLoadTileAnimationsEntry, `FD:FFFD` FieldMoveTilesEntry, `FD:FFE5`, `FD:FFE8`, `FD:FFEB`, `FD:FFF1` (the tunnel's four entries): the bank's doors
- `FD:E64F` to `FD:EA5C`, a routine for each set of parts: are colour_darken and colour_lighten (colour_parts.c)
- `FD:DA00`, `FD:DA5F`, `FD:DABE`, `FD:DB1D`, the four flights: are rows of `courses` (tunnel_scene.c)

## Rules worth knowing

- **The steps change state, the Show routines draw it.** An effect takes its number off by itself and what it made stays: screen_shapes.c keeps the shape apart from `field_effect.number`. A hole goes when
  `field_effect.radius` is 0 and no effect is on; a spot and the four corners when `field_screen.unmixed` is REGION_NEVER.
- **The dialogue window's lines** are the picture's middle, made as wide as the screen by picture_middle(0, 255); their sides go on showing the place. Whoever changes a line field for the whole picture while the window is
  open calls FieldDialogueLinesAre(field, value) for what the window needs.
- **An empty sub screen** is mixed as the fixed colour and never halved. FieldLinesShow says so with `math_with_sub` off: the light of a spot is drawn at the window's resolution then.
- **Command $32** writes one text and `credits.text` goes on, so each of them writes the text after the last one.
- **Effect 12** holds everything for 106 frames; the waves go on. Effects 7 and 9 are over in the frame they begin in.
- **The wave** has 16 lines and comes round after 64 frames.

## Done otherwise

- **Letters of the endings** are written into every repeat of layer 3's loop, and are cut to the game's own screen: beside it and below it the layer has the same names again, or the next ones.
- **The waves** have fractions of a dot, and each layer waves about its own place.
- **The four corners** go on to the picture's edge where the screen's edge cuts the shape off.
- **The tunnel's ground** is worked out for each edge of each visible row, as a plane in depth. The star's quarter is 512 by 320 dots instead of 128 by 128: inside the old quarter it is the same dot for dot, beyond it the rays
  go on with the speed they had there. The round window grows with the picture's diagonal.
- **Moving tiles** are sent only when the picture of a slot is another one.
