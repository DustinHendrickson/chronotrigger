# The scenes and their part of the system (src/ct/scene, src/ct/system): routines without a native form

All others are named in the headers of `scene/*.c`, `system/window_wipe.c`, `system/circle_window.c` and `system/four_corner_window.c`.

## Merged

- `7E:31BF` SceneMultiply, `7E:33D6` SceneMultiplySignedWords, `C3:094C` SceneMultiplySigned: the arithmetic of C
- `7E:3443` SceneRandom, `7E:3448` SceneRandomByte: SystemRandom
- `7E:377E` SceneSoundDirect, `7E:377A` SceneSoundDirectEntry: SoundSendDirect is called itself
- `C3:0E29` SceneFindDivisor: the race works out where a distance lies on the picture (`scene/race_view.c`)
- `7E:42BD` SceneRaceTurnPads: the race reads the buttons of the frame itself
- `C3:01C6` SystemCloseLinesFromTop, `C3:01CA` SystemCloseLines: part of SystemCircleWindow
- `C3:01BD` SystemWindowDone, `C3:10BA` SystemWindowSideDone: ways out that did nothing
- `C3:000E` SystemWindowWipeEntry, `C3:0011` SystemFourCornerWindowEntry: jumps; the routines are called themselves
- `7E:892F` SceneFlyerDone, `7E:8AF0` SceneFlightPartDone: ways out that did nothing

## Done by the converter (`tools/convert/scene_*.py`)

- `C3:0002` SystemUnpackDataEntry, `C3:0557` SystemUnpackData, `7E:3691` SceneUnpack, `7E:89ED` SceneUnpackToHighRam: unpacking
- `7E:36AA` SceneCopyPiece, `C3:099C` SceneCopyFromRom, `C3:09A0` SceneCopyFromRomToSecondBank: pieces that are not packed
- `7E:B574` ScenePictureToTiles, `7E:37A6` SceneDoubleTiles, `7E:37CA` SceneSpaceTiles, `7E:350E` SceneSpreadPoints, `7E:353C` SceneSendPointsSpread: the
  forms that tiles have in the video memory
- `7E:3EB7` SceneRacePlaceTile, `7E:3ECD` SceneRaceMirrorPicture, `7E:3ED3` SceneRaceMirrorLines: the bikes' pictures

## Needless: pictures are scaled as they are drawn

- `C3:0307` SystemScalePicture, `7E:5E54` SceneDotTile16, `7E:5EF8` SceneDotTile256
- `7E:51D1` SceneRaceScaleBikes, `7E:51F4` SceneRaceScaleBike, `7E:5221` SceneRaceSendBikes
- `7E:824A` SceneCraftUpload, `7E:96FB` SceneFlightStopScaling

## Needless: what they did for the console alone

- `C3:0529` SystemLoaderLineIrq, `C3:0548` SystemLoaderNmi, `C3:08C9` SceneBusyNmi, `7E:31B0` SceneWaitForBlank: interrupts and waits
- `FD:C000` SystemPowerOnRegisters, `C3:09E9` SceneWriteCopyRoutine, `7E:36CC` SceneSetLineTransfers: registers and transfers
- `7E:38C3` SceneSendGiven, `7E:38E7` SceneSendUnpacked, `7E:78A8` SceneWhirlEndVblankTask: sending to the video memory
- `7E:9F59` SceneRollUpload, `7E:9F53` SceneRollUploadAndEnd, `7E:9F73` SceneRollClearTiles: the staff roll's letters came in a few at a time; all of
  them are there from the beginning
- `7E:90AA` SceneClearVideo, `7E:90A7` SceneClearVideoLowBytes, `7E:8C05` SceneClearSpriteSizes: a scene begins with an empty picture

## Left out: nothing reaches them

- `C3:0945` SceneIdleIrq
- `C3:0DF3` SceneDrawLargePart
- `C3:0BEF` SceneScriptSoundDirect
- `7E:340D` SceneDivideSigned
- `7E:363C` SceneGroundLineFlat, `7E:3658` SceneGroundLineTwice
- `7E:3709` SceneWriteFourInTurn
- `7E:390B` SceneShowPlaneFromPads
- `7E:39E8` SceneReplaceBlankTask: it would also have run the frame's tasks in the blank
- `7E:576A` SceneCopy32
- `7E:81FB` SceneCraftDriftCentre
- `7E:9DB2` SceneFlightDriftAcross
- `7E:A090` SceneDrawSpritesTest
