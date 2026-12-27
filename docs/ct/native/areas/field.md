# The field

`native/ct/src/field`, `data/field_*` and `tools/convert/field_*.py`. What each part is, the headers say; who writes what, [field_lots.md](field_lots.md).

The scripts, the maps and the dialogue are the original's data, decoded: tiles of one byte a dot, maps of cells, ground of named properties, palettes, poses. A script stays a block of
bytes and its jumps stay offsets into it, with two of its operands written anew: the list of a dialogue is a number, and an address in the game's memory is the name of what lies there
(`EventMemory`). The original's packed and long pointers are gone.

## No native form

- `C0:09DD` FieldLoadTileSet, `C0:0A14` FieldLoadTileSet3: the sets lie decoded in the data
- `C0:2E1E` FieldErrorScreen: nothing leads there; a place with no meaning starts the game anew (GameMain)
- `C0:2DC8` FieldCopyToVideo, `C0:2DF1` FieldClearMemory: hardware only
- `C0:EC77` FieldSendCreditsLine, `C0:712E` MapSendColours, `C0:6ECB` DialogueSendLine: what is made is shown, nothing is sent
- `C0:ED14` FieldNothing, `C0:A508` MapNothing, `C0:7154` FieldAfterSmallSprites: they do nothing
- `C0:7F58` MapSendLayer3SecondPage, `C0:7F5D` MapSendLayer3FirstPage, `C0:7F60` MapSendPageTo, `C0:7F62` MapSendPage, `C0:7F67` MapSendBuffer, `C0:7F77` MapSendTwoPages: the same
- `C0:B1B2` ObjectPicturesUpload: poses are written into the objects' own tiles at once
- `C0:E935` ObjectTileRoomClear, `C0:E952` ObjectTileRoomTake1, `C0:E97A` ObjectTileRoomTake2, `C0:E9AA` ObjectTileRoomTake3, `C0:E9E2` ObjectTileRoomFree1, `C0:E9FF` ObjectTileRoomFree2,
  `C0:EA1F` ObjectTileRoomFree3, `C0:EA42` ObjectTileRoomFreeAll: each object has its room for good (`object_tile`)
- `C0:6F79` SpriteSlotsFree, `C0:6F9A` SpriteSlotTake, `C0:6FB9` SpriteSlotNone, `C0:6FBA` SpriteSlotFind, `C0:7056` SpriteSlotGiveBack: the list of sprites is made anew in each frame, as long as it has to be
- `C0:7F9A` MapPlaceStrips, `C0:813D` MapPlaceUpperRow, `C0:81A1` MapPlaceLowerRow, `C0:81D6` MapPlaceLeftColumn, `C0:8218` MapPlaceRightColumn: the map is drawn whole
- `C0:8243` to `C0:8425`, the sixteen routines of `map_strip_draw` (MapDrawLayer1LowerRowStrip and its like): the same
- `C0:8445` to `C0:87BF`, those of `map_row_send` and `map_strip_upload` (MapSendLayer1LowerRow and its like, MapRowDmaStart, MapColumnDmaStart): the same
- `C0:979B` to `C0:98F2`, the eight of `map_scroll_edges` (MapDrawRightEdge and its like): the same
- `C0:FF00` SystemReset, `C0:FF10` SystemVerticalBlank, `C0:FF14` SystemLineInterrupt, `C0:FF18` SystemBreakTrap: hardware only
- `FD:C1EE` FieldSetLineChannels: hardware only

## Merged

- `C0:0008` FieldEnterBattleMusic: is FieldBattleMusic; `C0:000B` FieldEnterMusicBack: is FieldMusicBack (field_sound.c)
- `C0:A509` MapScreenSettings: in draw_map (place_setup.c) and FieldScreenShow
- `C0:6D65` MapLoadMovingTiles: in FieldLoadTileAnimations, which has the pictures from the data
- `C0:E534` ObjectTileCopyFlipped, `C0:E687` ObjectTileCopy: in ObjectPoseMake (object_poses.c)
- `FD:C124` FieldSetLineValues: in FieldLinesShow (screen_lines.c)

## New

- **The picture** (field_video.c) is made anew in each frame from `field_screen`, the maps and the sprites; a battle in a place shows it with the same routines.
- **Its own colours for everybody** (sprite_palettes.c). Scripts and effects mean sprite colours by the number of a palette, so each object still carries the number it had in the original.
- **Movies** (event_movies.c), by the command each comes in front of.
- **The sides of a place** (field_view.c, map_sides.c): [WIDE_VIEW.md](../WIDE_VIEW.md), "Places".
- **Touch** (field_touch.c).
