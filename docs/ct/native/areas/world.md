# The world maps (src/ct/world): routines without a native form

Each is merged into the routine named, or left out for the reason given. The text program's are in [text.md](text.md); how the rest is shared
out is in [world_lots.md](world_lots.md).

The original's screen is a small window on video memory that is filled strip by strip as the picture moves. Here a world's layers are whole in their
maps, a scroll is a number, and other screens have tiles of their own. So all that packs, sends, waits or keeps for the machine is gone.

- `C2:0000` WorldEntry: a jump of the bank; the rest of the game calls WorldRun
- `C2:0003` WorldTextStartEntry: a jump of the bank to TextStart
- `C2:0006` WorldTextStartEntryUnused: the same, and nothing calls it
- `C2:0009` WorldTextStepEntry: a jump of the bank to TextStep
- `C2:000C` WorldTextStepEntryUnused: the same, and nothing calls it
- `C2:0110` WorldSetInterrupts: system_frame_work in WorldRun is what takes its place
- `C2:0345` WorldTimerInterrupt: it does nothing
- `C2:0346` WorldWaitFrame: flow_wait
- `C2:03EF` WorldClearTransfers: there is no list of copies
- `C2:0405` WorldSendTransfers: the same
- `C2:0454` WorldWaitFrames: flow_wait_frames
- `C2:046E` WorldLoopWaitFrame: flow_wait
- `C2:0773` WorldBuildLeftColumn: the layers are whole in their maps, no strip is built or sent
- `C2:07C2` WorldBuildRightColumn: the same
- `C2:0811` WorldColumnPlaces: the same
- `C2:0843` WorldBuildUpperRow: the same
- `C2:088F` WorldBuildLowerRow: the same
- `C2:08DB` WorldRowPlaces: the same
- `C2:090D` WorldSendColumn: the same
- `C2:0961` WorldSendRow: the same
- `C2:0A6C` WorldBuildWholeColumn: the same
- `C2:0ADC` WorldSendWholeColumn: the same
- `C2:0BF6` WorldPrepareSpriteLinks: the frame's pictures are a plain list, sorted in WorldLayOutSprites
- `C2:23EF` WorldMainSound: a request goes to the sound program at once (SoundRequest), and none waits
- `C2:250D` WorldMainStop: no script asks for the main loop's state 4
- `C2:26A8` WorldClearVideoMemory: each screen has its own tiles and maps and clears those
- `C2:26D6` WorldTakeEventFlags: the flags are read and written where the story has them (world_event_flags)
- `C2:26F0` WorldGiveEventFlags: the same
- `C2:27BC` WorldUnpackKeptSpriteTiles: nothing is packed; world_sprite_blocks has the block
- `C2:2902` WorldUnpackKeptTiles: the same, world_tile_blocks
- `C2:2930` WorldUnpackKeptColours: the same, world_colour_blocks by the record's second_colours
- `C2:295E` WorldUnpackBigTiles: the same, world_big_tiles
- `C2:29BA` WorldUnpackTileKinds: the same, world_ground_kinds
- `C2:29E8` WorldUnpackRegions: the same, world_regions
- `C2:2A16` WorldUnpackScripts: the scripts are world_steps, made by the converter
- `C2:2BFB` WorldClearLineTables: the values by line are worked out anew in each frame

Nothing calls these, or no script has the command:

- `C2:1169` WorldScriptHalt: no script has the command
- `C2:1A2B` WorldScriptHaltAgain: no script has the command
- `C2:1336` WorldScriptCopyField: no script has the command
- `C2:1444` WorldScriptIfNoFieldBits: no script has the command
- `C2:15DF` WorldScriptSkipByte: no script has the command
- `C2:18B4` WorldScriptStopIfOlder: no script has the command
- `C2:1A43` WorldScriptStartObjectInKeptSlot: no script has the command
- `C2:1BE0` WorldScriptShowTile: no script has the command
- `C2:232A` WorldLoadAngleUnused: nothing calls it
- `C2:37D6` WorldLeaderBoardCraftOne: the craft it is for is never there
- `C2:4012` WorldFollowerPlanShortFirst: no plan leads to it
- `C2:6291` WorldReadBlock: nothing calls it, and it does nothing
- `C2:7860` WorldEmptyParty: nothing calls it
- `C2:7888` WorldRestoreParty: nothing calls it
- `C2:78E3` WorldCircleStart: nothing calls it
- `C6:E583` WorldShakeLayer2: nothing calls it
- `C6:E6D0` WorldScatterByChance: nothing calls it
- `C6:EE38` WorldClearStoryBit: nothing calls it
