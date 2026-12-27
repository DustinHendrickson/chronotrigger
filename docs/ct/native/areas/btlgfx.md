# The battle's display (src/ct/btlgfx/…): routines without a native form

Each is merged into the routine named, or left out for the reason given. These are those of the lead's files and the doors of the area; the lots list their own
in `btlgfx_scripts.md`, `btlgfx_ways.md`, `btlgfx_fighters.md`, `btlgfx_menus.md`, `btlgfx_shapes.md`, `btlgfx_layers.md`.

## battle_services.c: the rules call each service by its name

- `C1:0003` BattleGfxServiceEntry: a door; `btlgfx.h` has the services
- `C1:0006` BattleGfxLeaveEntry: BattleGfxLeave itself
- `C1:0009` BattleGfxFrameTransferEntry: merged into BattleGfxShowScreen
- `C1:000C` BattleGfxFrameSpritesEntry: BattleGfxFrameSprites itself
- `C1:000F` BattleGfxStartStepEntry: merged into BattleGfxStartVram
- `C1:0012` BattleGfxMenuStepEntry: BattleGfxMenuStep itself
- `C1:0015` BattleGfxNothingEntry: it does nothing
- `C1:0018` BattleGfxTextServiceEntry: BattleGfxSplitMarks itself
- `C1:001F` BattleGfxGoToLeave: a jump
- `C1:0045` BattleGfxService: the table of services is `btlgfx.h`
- `C1:0050` BattleGfxServiceDone: the end of BattleGfxService
- `C1:0065` BattleGfxTextService: its table has one entry, BattleGfxSplitMarks
- `C1:0072` BattleGfxGoToStartStep: a jump
- `C1:0076` BattleGfxGoToFrameTransfer: a jump
- `C1:007A` BattleGfxGoToFrameSprites: a jump
- `C1:007E` BattleGfxWaitFrame: `flow_wait()`

## screen_entries.c: nothing is left of the file, callers use the routine

- `CD:0000` BattleGfxScreenStartEntry: BattleGfxStartScreen
- `CD:0003` BattleGfxScreenLiveEntry: BattleGfxScreenLive
- `CD:0006` BattleGfxScreenEndEntry: BattleGfxEndBattle
- `CD:0009` BattleGfxScreenWorkEntry: BattleGfxScreenWork
- `CD:000C` BattleGfxScreenOpenEntry: BattleGfxOpenWindows
- `CD:000F` BattleGfxScreenCloseEntry: BattleGfxCloseWindows; nothing used this door
- `CD:0012` BattleGfxScreenMovingEntry: BattleGfxWindowsStandStill
- `CD:0015` BattleGfxFourSpriteSetsEntry: BattleGfxLoadFourSpriteSets
- `CD:0018` BattleGfxScreenEffectEntry: BattleGfxStartScreenEffect
- `CD:001B` BattleGfxScreenShakeEntry: BattleGfxScreenOrder
- `CD:001E` BattleGfxMessageStayEntry: nothing reaches it
- `CD:0021` BattleGfxMessageEntry: BattleGfxMessage
- `CD:0024` BattleGfxDissolveEntry: BattleGfxDissolveBattler
- `CD:0027` BattleGfxTechHelpEntry: BattleGfxTechHelp
- `CD:002A` BattleGfxTwoSpriteSetsEntry: BattleGfxLoadTwoSpriteSets
- `CD:002D` BattleGfxHelp11Entry: BattleGfxHelpMessage11
- `CD:0030` BattleGfxHelp12Entry: BattleGfxHelpMessage12
- `CD:0033` BattleGfxEnemySpeechEntry: BattleGfxEnemySpeech
- `CD:0036` BattleGfxScreenIdleEntry: it held the battle while an effect had the whole machine; none needs that now
- `CD:0039` BattleGfxScreenStart: a jump to BattleGfxStartScreen
- `CD:003E` BattleGfxScreenShakeStart: a jump to BattleGfxScreenOrder

## The other files of the lead

- `CF:FCFB` BattleGfxCloseWaitFrame (battle_open_close.c): `flow_wait()`
- `D1:FE71` BattleGfxRestoreSums (battle_interrupts.c): nothing is interrupted in the middle of a sum
- `CC:F063` BattleGfxSplitText (battle_start_records.c): a door to BattleGfxSplitMarks
- `CC:E290` BattleGfxSendSpareMarkerTiles (battle_start_vram.c): its tiles are never shown
- `CD:0607` BattleGfxSendEffectMap (screen_frame.c): a transfer; BattleGfxShowEffectMap writes the map
- `CD:09CE` BattleGfxSendColours (screen_frame.c): a transfer; FieldBattlePicture shows the colours
- `CD:0C89` BattleGfxFieldColours (screen_frame.c): a door to the field's own routine
- `CD:0C9D` BattleGfxSetScreenDefaultsFar (screen_frame.c): a door to BattleGfxSetLayerDefaults

## Opcodes of the screen's scripts that no script has

- `CD:2958` BattleGfxScreenSavePositions (0C) with `CD:2969`, `CD:2975`, `CD:2981`, `CD:298D` BattleGfxSavePositions0 to 3
- `CD:2999` BattleGfxScreenLoadPositions (0D) with `CD:29AA`, `CD:29B6`, `CD:29C2`, `CD:29CE` BattleGfxLoadPositions0 to 3
- `CD:3029` BattleGfxScreenSubLayers (1E)
- `CD:3020` BattleGfxScreenMainWindowLayers (1F)
- `CD:1BAB` BattleGfxScreenTriangleToEnemyHeight (47)
- `CD:1B1F` BattleGfxPointDirection (4C)
- `CD:1AE1` BattleGfxScreenEchoWindowOpposite (4F) with `D1:FD7E` BattleGfxScreenMirrorWindow
- `CD:1932` BattleGfxScreenEchoWindow (5B) with `D1:F5F5` BattleGfxEchoWindow
- `CD:17DF` BattleGfxScreenColorStage (77)
- `CD:17A9` BattleGfxScreenSetByte (79)
- `CD:1D93` BattleGfxScreenWaitLine (41): it waited until a line of the picture had been drawn; the scripts that have it lose nothing
- `CD:1907` BattleGfxScreenNoLineWait (62): the opposite of it

## Transfers, waits and sums, wherever they are

- `CD:3B82` BattleGfxWaitRasterLine: no line of the picture is waited for
- `CD:3E44` BattleGfxHoldWhilePaused: the pause screen holds the battle (`pause/pause.h`)
- `CD:3E7D` BattleGfxEffectWaitFrame: `flow_wait()`; an explanation's letters come at once
- `CD:3E8E`, `CD:3EB4`, `CD:3ECE`, `CD:3ED2` BattleGfxSendToVideoMemory, -SendAskedPart, -SendInPartsFar, -SendInParts: tiles are written where they are made
- `C1:0089` to `C1:011B` BattleGfxMultiply, -MultiplyWord, -Divide, -Times256, -Times128, -Times16, -Times8, -HighByte, -Over64, -Over32, -Over16, -Over8: C's own
- `CD:3BAB`, `CD:3BD4`, `CD:3E21`, `CF:F9F7`, `CF:FA17` BattleGfxDivideWords, -MultiplyByWord, -EffectMultiplyBytes, -DivideByEight, -PathMultiply: C's own
- `CF:FADD` BattleGfxScreenTile: `>> 4`
- `CF:FD9E` BattleGfxFindFighter: `fighters[n]`
- `CC:F102` BattleGfxForgetPicturesSent: forget_picture for each figure
- `CD:0235`, `CD:38B2`, `CE:EA7E`, `CE:E7C8` BattleGfxClearMessageFar, -WindowLineFar, -DrawLineWindowFar, -SpreadEdgesFar: doors
- `CD:0215` BattleGfxMessageStay: nothing reaches it
- `C1:15B6` BattleGfxItemFrameLeft: nothing reaches it
