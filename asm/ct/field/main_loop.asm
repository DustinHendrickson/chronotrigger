; The field program's front door, its start and its main loop: everything that happens on a place's map
; is one turn of this loop after another.

; @routine C0:0000 FieldEnter
; WHAT IT DOES: Where the rest of the game comes back to the field: goes to the place whose number,
; coordinates and facing stand in work RAM.
; HOW: A jump to the start of a place.
; WAITS: does not come back.
; Entry: nothing. Exit: none.
    %at($C00000, $C00000)
FieldEnter:
    bra FieldRunPlace

; @routine C0:0002 FieldEnterBattlePicture
; WHAT IT DOES: The battle program's way to the field's routine that readies the picture for a battle.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00002, $C00002)
FieldEnterBattlePicture:
    brl FieldDriftLayers

; @routine C0:0005 FieldEnterLineTables
; WHAT IT DOES: The battle program's way to the field's line tables.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: the HDMA channels to turn on.
    %at($C00005, $C00005)
FieldEnterLineTables:
    brl FieldBattleLineTables

; @routine C0:0008 FieldEnterBattleMusic
; WHAT IT DOES: The battle program's way to the sound that starts a battle.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00008, $C00008)
FieldEnterBattleMusic:
    brl FieldStartBattleMusic

; @routine C0:000B FieldEnterMusicBack
; WHAT IT DOES: The battle program's way to the music that follows a battle.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0000B, $C0000B)
FieldEnterMusicBack:
    brl FieldBringMusicBack

; @routine C0:000E FieldStartGame
; WHAT IT DOES: The start of the game proper, after the machine was switched on or the party was beaten:
; clears memory, starts the sound program, lets the player choose a file and goes to the place found
; there.
; HOW: Points the interrupts at the field's handlers, darkens the screen and clears three stretches of
; work RAM; the stack and the interrupt jumps between the first two stay. The display helper number 9 is
; called before the first place is entered.
; WAITS: does not come back.
; Entry: y is only handed on to the display helper, its low byte. Exit: none.
    %at($C0000E, $C0000E)
FieldStartGame:
    sep #$20
    rep #$10
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    jsr.w FieldDarkenScreen
    ldx.w #$0500
    stx.b video_copy_size
    ldx.w #$0000
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    ldx.w #$E900
    stx.b video_copy_size
    ldx.w #$0700
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    ldx.w #$5080
    stx.b video_copy_size
    stx.b video_copy_from
    lda.b #$7F
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    jsl SoundDoorStart
    lda.b #$09
    jsl MenuFieldHelperEntry

; @routine C0:005D FieldRunPlace
; WHAT IT DOES: Enters a place and runs it: the main loop of the field. A world map's number goes to the
; world map program instead, and a number past those to the error screen.
; HOW: Resets the field's state, loads the map, sets up the objects and their scripts, builds the picture
; and fades in. Then each turn: buttons pressed are gathered for the scripts, the buttons of the pause
; and the menus are looked at, whatever the scripts or the player have asked for is done (battle, exit,
; door, chest), the map scrolls, the talk button is looked at, windows and screen effects go on, the
; objects move, and the next frame is waited for.
; WAITS: the vertical blank, once in every turn; does not come back.
; Entry: the place's number, coordinates and facing, in work RAM. Exit: none.
    %at($C0005D, $C0005D)
FieldRunPlace:
    jsr.w FieldDarkenScreen
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    ldx.w place_number
    cpx.w #$01F0
    bmi .L1
    jml WorldEntry
.L1:
    cpx.w #$01FF
    bmi .L2
    ldx.w #$7C00
    brl FieldErrorScreen
.L2:
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    jsr.w FieldResetState
    jsr.w FieldLoadPlace
    jsr.w ObjectSpritesClear
    jsr.w EventStartPlace
    jsr.w FieldForgetDoors
    jsr.w FieldShowPlace
.L3:
    lda.w pad_pressed
    tsb.b script_pad_pressed
    lda.w action_pressed
    tsb.b script_action_pressed
    jsr.w FieldCheckMenuButtons
    jsr.w FieldDoRequests
    jsr.w MapWalkAndScroll
    jsr.w FieldCheckTalkButton
    jsl FieldRunTextWindow
    jsr.w FieldStepEffect
    jsr.w FieldRunLetterLines
    jsr.w FieldRunObjects
    jsr.w FieldWaitForBlank
    bra .L3

; @routine C0:00BF FieldRunObjects
; WHAT IT DOES: One frame of the objects: their scripts, their movement and their sprites, with the line
; tables and the scroll positions of the frame.
; HOW: Queues and runs the scripts, builds the line tables, copies the scroll positions, moves the
; objects, animates them for as long as there is time, and writes the sprite list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C000BF, $C000BF)
FieldRunObjects:
    sep #$10
    jsr.w EventQueueObjects
    jsr.w EventRunQueue
    jsl FieldBuildLineTables
    rep #$10
    jsl FieldMoveColoursEntry
    sep #$10
    jsr.w ObjectsMoveAndShow
    jsr.w ObjectPosesRun
    rep #$10
    brl SpriteListBuild+ver(-65536,-65536)

; @routine C0:00DE FieldBuildLines
; WHAT IT DOES: Builds the line tables and the scroll positions of the next frame while the objects stand
; still.
; HOW: Two calls.
; WAITS: no.
; Entry: nothing. Exit: y as the second routine leaves it.
    %at($C000DE, $C000DE)
FieldBuildLines:
    sep #$10
    jsl FieldBuildLineTables
    rep #$10
    jsl FieldMoveColoursEntry
    rts

; @routine C0:00EB FieldStandStillFrame
; WHAT IT DOES: One frame in which the map may scroll but no object moves.
; HOW: Scrolls, builds the line tables and waits.
; WAITS: the vertical blank.
; Entry: nothing. Exit: y as the line tables' routine leaves it.
    %at($C000EB, $C000EB)
FieldStandStillFrame:
    jsr.w MapWalkAndScroll
    jsr.w FieldBuildLines
    brl FieldWaitForBlank+ver(-65536,-65536)

; @routine C0:0B4E FieldDarkenScreen
; WHAT IT DOES: Turns the picture and all transfers off, so that video memory can be loaded freely.
; HOW: Interrupts are masked, the screen is blanked, and the vertical blank interrupt, DMA and HDMA are
; turned off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00B4E, $C00B4E)
FieldDarkenScreen:
    sei
    lda.b #$00
    pha
    plb
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    rts

; @routine C0:0B64 FieldHookBlank
; WHAT IT DOES: Makes the vertical blank interrupt go to the field's handler.
; HOW: Writes a long jump in work RAM, where the interrupt vector leads.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00B64, $C00B64)
FieldHookBlank:
    lda.b #$5C
    sta.w blank_interrupt_jump
    ldx.w #$EA63
    stx.w blank_interrupt_jump+1
    lda.b #$C0
    sta.w blank_interrupt_jump+3
    rts

; @routine C0:0B75 FieldHookLine
; WHAT IT DOES: Makes the line interrupt go to the field's handler.
; HOW: Writes a long jump in work RAM, where the interrupt vector leads.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00B75, $C00B75)
FieldHookLine:
    lda.b #$5C
    sta.w line_interrupt_jump
    ldx.w #$ECCC
    stx.w line_interrupt_jump+1
    lda.b #$C0
    sta.w line_interrupt_jump+3
    rts
