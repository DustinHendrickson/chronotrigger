; The world map's main loop and its states: waiting, going into a place, the menu, the era's map,
; time travel.

; @routine C2:23A8 WorldOpenMap
; WHAT IT DOES: Opens the world map: clears video memory, the sprites and the objects, loads the
; world, starts its script, and goes into the main loop.
; HOW: The event flags of the world are copied to where its scripts can reach them. The
; script of the world, unpacked with it, starts everything else.
; WAITS: the main loop it ends in waits for every vertical blank and never comes back.
; Entry: the map and the leader's place at $0100 to $0103; the screen and interrupts off.
; Exit: never.
    %at($C223A8, $C223A8)
WorldOpenMap:
    jsr.w WorldClearVideoMemory
    jsr.w WorldSeedChance
    jsr.w WorldPrepareSpriteLinks
    jsr.w WorldClearObjects
    stz.w world_sound_waiting
    stz.w world_screen_fades
    jsr.w WorldTakeEventFlags
    jsr.w WorldPlaceLeader
    jsr.w WorldPlacePicture
    jsr.w WorldLoad
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN

; @routine C2:23CF WorldMainLoop
; WHAT IT DOES: The world map's main loop: waits for the next frame and does what the state at
; $027C says. The map itself lives in the interrupt.
; HOW: Ten states: 0, 1 and 7 hand sound orders over; 2 opens another map; 3 goes into the
; place the leader stands on; 4 stops everything; 5 and 9 open the menu; 6 shows the era's map;
; 8 travels in time. Each comes back here with a jump.
; WAITS: for the vertical blank interrupt, every time round.
; Entry: nothing. Exit: never.
    %at($C223CF, $C223CF)
WorldMainLoop:
    jsr.w WorldLoopWaitFrame
    tdc
    lda.w world_main_state
    asl a
    tax
    jmp.w (WorldMainState,x)

; @routine C2:23EF WorldMainSound
; WHAT IT DOES: The main loop's quiet states: hands a waiting sound order to the sound program.
; HOW: $FF at $1BEC keeps the interrupt from leaving another while this one is on its way.
; WAITS: for the sound program to take the order, then goes on in the main loop.
; Entry: nothing. Exit: never.
    %at($C223EF, $C223EF)
WorldMainSound:
    lda.w world_sound_waiting
    beq WorldMainLoop
    lda.b #$FF
    sta.w world_sound_waiting
    jsl SoundDoorRequest
    stz.w world_sound_waiting
    bra WorldMainLoop

; @routine C2:2402 WorldMainEnterPlace
; WHAT IT DOES: The main loop's state for going into the place the leader stands on.
; HOW: The exit's record names the map, with the way to look above it, and the place there. If
; the map's number is all ones the exit starts one of the world's scripts instead. Otherwise
; the picture fades out, the map that is left and the place of the picture's middle are noted
; twice for coming back, and the new map is opened.
; WAITS: for 18 vertical blanks if it leaves.
; Entry: the exit's record at $1B32, as an offset in the list. Exit: never.
    %at($C22402, $C22402)
WorldMainEnterPlace:
    tdc
    sta.w NMITIMEN
    rep #$20
    ldx.w world_exit_found
    lda.l world_exits+3,x
    and.w #$01FF
    cmp.w #$01FF
    bne .L1
    lda.l world_exits+5,x
    and.w #$00FF
    asl a
    tax
    lda.l world_event_scripts,x
    sta.w world_event_script
    sep #$20
    lda.b #$7F
    ldx.w world_event_script
    jsr.w WorldStartScript
    ldx.w #$0000
    stx.w world_walker_scripts
    stx.w world_walker_scripts+2
    stx.w world_walker_scripts+4
    stz.w world_event_over
    lda.b #$01
    sta.w world_guidance
    lda.b #$01
    sta.w world_main_state
    lda.b #$81
    sta.w NMITIMEN
    jmp.w WorldMainLoop
.L1:
    sep #$20
    lda.b #$C2
    ldx.w #$2EC1
    jsr.w WorldStartScript
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0012
.L2:
    phx
    jsr.w WorldWaitFrame
    plx
    dex
    bne .L2
    tdc
    sta.w NMITIMEN
    rep #$20
    lda.w place_number
    sta.w left_place_number
    sta.w world_return_number
    lda.b world_layer2_column
    clc
    adc.w #$0010
    cmp.w #$00C0
    bcc .L3
    sbc.w #$00C0
.L3:
    sta.w left_x
    sta.w world_return_x
    lda.b world_layer2_row
    clc
    adc.w #$0010
    and.w #$007F
    sep #$20
    sta.w left_y
    sta.w world_return_y
    ldx.w world_exit_found
    rep #$20
    lda.l world_exits+3,x
    and.w #$01FF
    sta.w place_number
    sep #$20
    lda.l world_exits+4,x
    lsr a
    sta.w party_way
    lda.l world_exits+5,x
    sta.w party_tile_x
    lda.l world_exits+6,x
    sta.w party_tile_y
    tdc
    lda.w party_way
    and.b #$03
    tax
    lda.l world_way_to_look,x
    sta.w left_facing

; @routine C2:24D5 WorldMainLeave
; WHAT IT DOES: The main loop's state for leaving the world map: the field program opens the
; map at $0100.
; HOW: The event flags go back to where the game keeps them, and two of the sound program's
; three loudnesses are set to full.
; WAITS: for the sound program to take the orders; the field program does not come back.
; Entry: the map and place at $0100 to $0109. Exit: never.
    %at($C224D5, $C224D5)
WorldMainLeave:
    sei
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    jsr.w WorldGiveEventFlags
    lda.b #$82
    sta.w sound_command
    stz.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    jsl SoundDoorRequest
    lda.b #$83
    sta.w sound_command
    stz.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    jsl SoundDoorRequest
    jml FieldEnter

; @routine C2:250D WorldMainStop
; WHAT IT DOES: The main loop's state 4: stops everything for good.
; HOW: Goes round and round with the interrupts off, writing the event flags back each time.
; WAITS: for ever.
; Entry: nothing. Exit: never.
    %at($C2250D, $C2250D)
WorldMainStop:
    sei
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    jsr.w WorldGiveEventFlags
    jmp.w WorldMainStop

; @routine C2:251E WorldMainMenu
; WHAT IT DOES: The main loop's states 5 and 9: opens the menu, or the screen for exchanging
; members of the party, and brings the world map back afterwards.
; HOW: The picture fades out, the engine's work RAM goes to bank 7F, and the menu runs. Then the
; registers, the interrupts, the work RAM and the graphics are put back, and the picture
; fades in.
; WAITS: for 17 vertical blanks before and after, and as long as the menu is open.
; Entry: nothing. Exit: never.
    %at($C2251E, $C2251E)
WorldMainMenu:
    tdc
    sta.w NMITIMEN
    lda.b #$C2
    ldx.w #$2EC1
    jsr.w WorldStartScript
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0011
    jsr.w WorldWaitFrames
    sei
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    sta.b world_line_channels
    jsr.w WorldKeepWorkRam
    lda.w world_main_state
    cmp.b #$05
    bne .L1
    lda.b #$01
    bra .L2
.L1:
    lda.b #$05
.L2:
    jsl MenuOpenEntry
    sei
    jsr.w WorldSetRegisters
    jsr.w WorldSetInterrupts
    jsr.w WorldBringBackWorkRam
    jsr.w WorldClearTransfers
    jsr.w WorldLoadAgain
    lda.b #$C2
    ldx.w #$2EC4
    jsr.w WorldStartScript
    lda.w world_place_name
    beq .L3
    inc.w world_place_name_again
.L3:
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0011
    jsr.w WorldWaitFrames
    lda.b #$01
    sta.w world_main_state
    jmp.w WorldMainLoop

; @routine C2:258D WorldMainEraMap
; WHAT IT DOES: The main loop's state 6: shows the map of the whole era and brings the world map
; back afterwards.
; HOW: The picture dissolves into blocks and fades out. Only the engine's variables and
; its objects are kept in bank 7F meanwhile; the graphics are loaded again.
; WAITS: for 34 vertical blanks before, 41 after, and as long as the era's map is shown.
; Entry: nothing. Exit: never.
    %at($C2258D, $C2258D)
WorldMainEraMap:
    tdc
    sta.w NMITIMEN
    lda.b #$C2
    ldx.w #$2EC7
    jsr.w WorldStartScript
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0022
    jsr.w WorldWaitFrames
    sei
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    sta.b world_line_channels
    rep #$20
    phb
    ldx.w #$0000
    ldy.w #$3F00
    lda.w #$00EF
    mvn $7F,$00
    ldx.w #$0B30
    ldy.w #$2800
    lda.w #$0FFF
    mvn $7F,$00
    plb
    sep #$20
    jsr.w WorldShowEraMap
    rep #$20
    phb
    ldx.w #$3F00
    ldy.w #$0000
    lda.w #$00EF
    mvn $00,$7F
    ldx.w #$2800
    ldy.w #$0B30
    lda.w #$0FFF
    mvn $00,$7F
    plb
    sep #$20
    jsr.w WorldClearTransfers
    jsr.w WorldLoadAgain
    lda.b #$C2
    ldx.w #$2ED0
    jsr.w WorldStartScript
    lda.w world_place_name
    beq .L1
    inc.w world_place_name_again
.L1:
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0029
    jsr.w WorldWaitFrames
    lda.b #$01
    sta.w world_main_state
    jmp.w WorldMainLoop

; @routine C2:261D WorldMainTimeTravel
; WHAT IT DOES: The main loop's state 8: shows the Epoch's screen for travelling in time, and
; brings the world map back.
; HOW: As for the menu. If one of three event flags is set afterwards, the graphics are not
; loaded, the picture does not fade in, and the main loop goes on in the state it is in.
; WAITS: for 18 vertical blanks before, 17 after if the map comes back, and as long as the
; screen is shown.
; Entry: nothing. Exit: never.
    %at($C2261D, $C2261D)
WorldMainTimeTravel:
    tdc
    sta.w NMITIMEN
    lda.b #$C2
    ldx.w #$2EC1
    jsr.w WorldStartScript
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0012
    jsr.w WorldWaitFrames
    sei
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    sta.b world_line_channels
    lda.b #$82
    sta.w sound_command
    stz.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    jsl SoundDoorRequest
    jsr.w WorldKeepWorkRam
    jsr.w WorldShowEpochDial
    jsr.w WorldBringBackWorkRam
    jsr.w WorldClearTransfers
    lda.l world_stays_closed_flags
    bit.b #$0A
    bne .L1
    lda.l story_flags_world_song
    bit.b #$02
    bne .L1
    jsr.w WorldLoadAgain
    lda.b #$C2
    ldx.w #$2EC4
    jsr.w WorldStartScript
    lda.w world_place_name
    beq .L1
    inc.w world_place_name_again
.L1:
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN
    lda.l world_stays_closed_flags
    bit.b #$0A
    bne .L2
    lda.l story_flags_world_song
    bit.b #$02
    bne .L2
    ldx.w #$0011
    jsr.w WorldWaitFrames
    lda.b #$01
    sta.w world_main_state
.L2:
    jmp.w WorldMainLoop

; The jump table of WorldMainLoop.
    %at($C223DB, $C223DB)
WorldMainState:
    dw lo16(WorldMainSound)
    dw lo16(WorldMainSound)
    dw lo16(WorldMainLeave)
    dw lo16(WorldMainEnterPlace)
    dw lo16(WorldMainStop)
    dw lo16(WorldMainMenu)
    dw lo16(WorldMainEraMap)
    dw lo16(WorldMainSound)
    dw lo16(WorldMainTimeTravel)
    dw lo16(WorldMainMenu)
