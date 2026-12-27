# The field, lot A: walking, scrolling, requests

The routines of its twelve record files that have no native form, or are merged into another. What is not here has a routine of its own name.

## No native form

- `C0:87F1` MapDrawRightColumns: the maps are drawn whole, no edge is sent
- `C0:1B36` MapFindCell: a place in a map is a column and a row
- `C0:0905` FieldTakeBackMemory, `C0:0918` FieldKeepMemory: a menu has memory of its own, and the field's stays

## Merged

- `C0:88E5` MapStepFromGround: in MapWalkAndScroll (map_scroll_frame.c); `C0:9175` MapLeaderStepAtEdges: leader_step_at_edges there
- `C0:944B` MapLayer1Right, `C0:947D` MapLayer1Left, `C0:94AD` MapLayer1Down, `C0:94DF` MapLayer1Up, `C0:950F` MapLayer2Right, `C0:9545` MapLayer2Left, `C0:9579` MapLayer2Down,
  `C0:95AF` MapLayer2Up, `C0:95E3` MapLayer2SlowRight, `C0:9619` MapLayer2SlowLeft, `C0:964D` MapLayer2SlowDown, `C0:9683` MapLayer2SlowUp, `C0:96B7` MapLayer3Right, `C0:96ED` MapLayer3Left,
  `C0:9721` MapLayer3Down, `C0:975F` MapLayer3Up: in MapScrollLayers (map_scroll_pixels.c), which MapLayerTravel calls with its dots
- `C0:9A1F` MapViewStopsDown, `C0:9A3D` MapViewStopsUp, `C0:9A60` MapViewStopsRight, `C0:9A7E` MapViewStopsLeft: in MapViewStepAtLimits (map_scroll_limits.c)
- `C0:8924` MapWalkNone, `C0:8925` MapWalkRight, `C0:8944` MapWalkLeft, `C0:8963` MapWalkUp, `C0:8982` MapWalkDown, `C0:89A1` MapWalkDownRight, `C0:89D2` MapWalkDownLeft, `C0:8A07` MapWalkUpRight,
  `C0:8A3C` MapWalkUpLeft: in MapWalkByPad (walk_pad.c)
- `C0:8A9E` MapTestSpot: test_spot (walk_walls.c)
- `C0:8AB5` MapStepRight, `C0:8BC4` MapStepLeft, `C0:8AE4` MapStepSideways: step_sideways; `C0:8BF9` MapStepUp, `C0:8D11` MapStepDown: step_up_or_down; `C0:8E21` MapStepUpRight, `C0:8EF1` MapStepUpLeft,
  `C0:8FC1` MapStepDownLeft, `C0:909C` MapStepDownRight: step_slanting (walk_walls.c)
- `C0:9AA1` MapTreasureOrGround: is MapChestOn; `C0:9AB2` MapTakeGround, `C0:9AC8` MapGroundAt: in MapGroundAtSpot (walk_ground.c)
- `C0:B096` MapCopyBlockPlane: in MapCopyBlock (map_block_copy.c)
- `C0:ED15` FieldSendTileChanges: a tile is drawn when it changes (MapOpenDoor, MapOpenChest); the pointer of a choice is FieldChoiceShow's
- `C0:28C0` FieldRememberDoor, `C0:28F9` FieldReopenDoor: in MapOpenDoor (map_tile_changes.c)
- `C0:1CFC` FieldFindTalkPartner, `C0:1D5E` FieldTalkUp, `C0:1D84` FieldTalkDown, `C0:1DA7` FieldTalkTooFar, `C0:1DAB` FieldTalkLeft, `C0:1DD1` FieldTalkRight: are FieldTalkPartner (talk_and_chests.c)
- `C0:1E9A` FieldSearchUp, `C0:1EC7` FieldSearchDown, `C0:1EDE` FieldSearchNothing, `C0:1EE0` FieldSearchLeft, `C0:1EF7` FieldSearchRight: are FieldChestAhead; `C0:1DF4` FieldSearchChest: search_chest;
  `C0:1F0E` FieldShowOwnText: show_chest_text (talk_and_chests.c)
- `C0:1985` FieldAskExchange: in FieldCheckMenuButtons (menu_trip.c)
- `C0:1B92` FieldPlaySoundAtLeader: play_at_leader; `C0:1BAB` FieldStartBattleMusic: is FieldBattleMusic; `C0:1BE6` FieldBringMusicBack: is FieldMusicBack (field_sound.c)

## Done otherwise

- **The original's pause** (START) is gone from FieldCheckMenuButtons: the pause screen has its place.
- **A copied piece of the map** is seen in the frame after the view has come to a whole tile. The two to four frames that the original stood still to send the layers are gone, and a layer that goes round by
  itself stays where it is, where the original began it at its corner again. Any choice of the three layers is drawn.
- **A place without a leader**: nobody walks, and the view goes by scripts alone.
