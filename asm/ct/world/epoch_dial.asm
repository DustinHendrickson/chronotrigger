; The Epoch's time travel screen: seven eras round a dial, and a needle the player turns to choose one.

; @routine C2:6A34 WorldShowEpochDial
; WHAT IT DOES: The screen on which the player chooses the era the Epoch flies to.
; HOW: The caller has saved the world map. Mode 7 and its scroll and matrix are noted, the
; needle is shown through a window that lets the fixed colour through, the graphics are loaded
; and the objects started; they run until one of them sets another state. Then a script fades out,
; and mode 1 is noted again.
; WAITS: every vertical blank until the state changes, and 18 each for the two fades.
; Entry: the screen is dark and the interrupts are off. Exit: the same.
    %at($C26A34, $C26988)
WorldShowEpochDial:
    jsr.w WorldClearVideoMemory
    jsr.w WorldClearTransfers
    jsr.w WorldClearObjects
    lda.b #$07
    sta.b world_object_y_speed_fraction
    lda.b #$03
    sta.w OBSEL
    ldx.w #$FF80
    stx.b world_object_y_speed
    ldx.w #$FF90
    stx.b world_object_foot_or_limit
    ldx.w #$0000
    stx.b world_object_tiles_above
    stx.b world_object_way
    stx.b world_object_member_or_tiles
    stx.b world_object_target_x
    stx.b world_object_x_distance_or_tiles
    stx.b world_object_y_distance
    stx.b world_middle_x_or_object_goal
    stx.b world_middle_y
    lda.b #$01
    sta.b world_matrix_a_high
    sta.b world_matrix_d_high
    stz.b world_window_layers_1_2
    stz.b world_window_layers_3_4
    lda.b #$20
    sta.b world_window_sprites_colour
    lda.b #$11
    sta.b world_window_main
    sta.b world_window_sub
    lda.b #$10
    sta.b world_colour_maths_where
    lda.b #$17
    sta.b world_colour_maths_layers
    lda.b #$0F
    sta.b world_fixed_blue
    sta.b world_fixed_red
    sta.b world_fixed_green
    stz.w world_line_lists_shown
    jsr.w WorldEpochLoadDial
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN
    ldx.w #$0012
    jsr.w WorldWaitFrames
.L1:
    jsr.w WorldLoopWaitFrame
    lda.w world_main_state
    cmp.b #$08
    beq .L1
    lda.b #$C2
    ldx.w #ver($74B3,$7407)
    jsr.w WorldStartScript
    ldx.w #$0012
    jsr.w WorldWaitFrames
    lda.b #$09
    sta.b world_object_y_speed_fraction
    lda.b #$60
    sta.w OBSEL
    tdc
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    rts

; @routine C2:6AC8 WorldEpochNeedle
; WHAT IT DOES: The object of the needle, once a frame.
; HOW: Its state picks one of three routines: start, wait for the pad, turn.
; WAITS: no.
; Entry: X, the object. Exit: carry as that routine leaves it, always clear.
    %at($C26AC8, $C26A1C)
WorldEpochNeedle:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEpochNeedleState,x)

; @routine C2:6AD7 WorldEpochNeedleStart
; WHAT IT DOES: Sets the needle to the era the party is in and draws it the first time.
; HOW: Channel 1 writes the window's two edges in every line, from lists in work RAM that both begin
; empty: a left edge right of the right one.
; WAITS: no.
; Entry: nothing. Exit: carry as the next routine leaves it.
    %at($C26AD7, $C26A2B)
WorldEpochNeedleStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    jsr.w WorldEpochFindEra
    ldx.b world_current_object
    sta.w world_object_tiles_above,x
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    lda.b #$7E
    sta.b world_object_y
    ldy.w #$2641
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    lda.b #$84
    sta.b world_argument_1
    lda.b #$70
    sta.b world_argument_2
    rep #$20
    phb
    lda.w #$0001
    sta.l world_line_list_1a
    dec a
    sta.l world_line_list_1a_right
    ldx.w #$8B56
    ldy.w #$8B58
    lda.w #$01BD
    mvn $7E,$7E
    ldx.w #$8B56
    ldy.w #$8DF6
    lda.w #$01BF
    mvn $7E,$7E
    plb
    ldy.b world_current_object
    lda.w world_object_tiles_above,y
    and.w #$00FF
    asl a
    tax
    lda.l epoch_dial_angles,x
    sta.w world_object_y,y
    sta.w world_object_x,y
    sep #$20
    lda.w world_object_tiles_above,y
    sta.w epoch_dial_era
    jsr.w WorldDrawNeedle

; @routine C2:6B5E WorldEpochNeedleWait
; WHAT IT DOES: The needle rests on an era. The pad turns it, one button flies there and
; another closes the screen.
; HOW: Up, right and R go one era back in the list, down, left and L one on; past the ends the needle stays.
; To fly, the era must be another one than the party's own: else a sound says no. The era chosen,
; or $FFFF for none, is left for the caller, and the engine's state is set back to walking.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C26B5E, $C26AB2)
WorldEpochNeedleWait:
    rep #$20
    ldx.b world_current_object
    lda.b world_pad
    bit.w #$0010
    bne .L1
    bit.w #$0020
    bne .L3
    bit.w #$0100
    bne .L1
    bit.w #$0200
    bne .L3
    bit.w #$0800
    bne .L1
    bit.w #$0400
    bne .L3
    bit.w #$0080
    bne .L5
    bit.w #$0008
    bne .L7
    clc
    rts
.L1:
    sep #$20
    dec.w world_object_tiles_above,x
    bpl .L2
    stz.w world_object_tiles_above,x
.L2:
    rep #$20
    lda.w #$FFFC
    sta.w world_object_y_speed,x
    bra .L8
.L3:
    sep #$20
    inc.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    cmp.b #$07
    bcc .L4
    lda.b #$06
    sta.w world_object_tiles_above,x
.L4:
    rep #$20
    lda.w #$0004
    sta.w world_object_y_speed,x
    bra .L8
.L5:
    lda.w place_number
    and.w #$01FF
    sta.b world_look_x
    jsr.w WorldEpochEraPlace
    cmp.b world_look_x
    beq .L6
    sta.w world_chosen_time
    sep #$20
    lda.b #$07
    sta.w world_main_state
    clc
    rts
.L6:
    sep #$20
    lda.b #$18
    sta.w sound_command
    lda.b #$01
    sta.w sound_value_1
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
    clc
    rts
.L7:
    lda.w #$FFFF
    sta.w world_chosen_time
    sep #$20
    lda.b #$07
    sta.w world_main_state
    clc
    rts
.L8:
    txy
    lda.w world_object_tiles_above,x
    and.w #$00FF
    asl a
    tax
    lda.l epoch_dial_angles,x
    sta.w world_object_x,y
    sep #$20
    tyx
    inc.w world_object_state,x

; @routine C2:6C14 WorldEpochNeedleTurn
; WHAT IT DOES: Turns the needle to the era chosen.
; HOW: Four steps of angle a frame. If the era it comes to is the one the party is in, it goes on to the
; next in the same direction; at either end it turns round and stops at the one before.
; Then the era is noted for the signs, and the needle waits for the pad again.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C26C14, $C26B68)
WorldEpochNeedleTurn:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_y,x
    cmp.w world_object_x,x
    bne .L5
    jsr.w WorldEpochEraPlace
    sta.b world_look_x
    lda.w place_number
    and.w #$01FF
    cmp.b world_look_x
    bne .L4
    lda.w world_object_y_speed,x
    sep #$20
    bmi .L1
    inc.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    cmp.b #$07
    bcc .L3
    sec
    sbc.b #$02
    sta.w world_object_tiles_above,x
    bra .L2
.L1:
    dec.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    bpl .L3
    clc
    adc.b #$02
    sta.w world_object_tiles_above,x
.L2:
    rep #$20
    lda.w world_object_y_speed,x
    eor.w #$FFFF
    inc a
    sta.w world_object_y_speed,x
.L3:
    rep #$20
    ldy.b world_current_object
    lda.w world_object_tiles_above,x
    and.w #$00FF
    asl a
    tax
    lda.l epoch_dial_angles,x
    sta.w world_object_x,y
    clc
    rts
.L4:
    sep #$20
    lda.w world_object_tiles_above,x
    sta.w epoch_dial_era
    lda.b #$01
    sta.w world_object_state,x
    clc
    rts
.L5:
    clc
    lda.w world_object_y,x
    adc.w world_object_y_speed,x
    sta.w world_object_y,x
    sep #$20
    jsr.w WorldDrawNeedle
    clc
    rts

; @routine C2:745A WorldEpochEraPlace
; WHAT IT DOES: Says which place the era chosen on the dial leads to.
; HOW: A list of seven, one for the time before story counter $CC and one from there on: the sixth
; era leads to another world then.
; WAITS: no.
; Entry: X, the object that has the era's number. Exit: A, the place.
    %at($C2745A, $C273AE)
WorldEpochEraPlace:
    sep #$20
    tdc
    ldy.w #ver($6C97,$6BEB)
    lda.w world_story_point
    cmp.b #$CC
    bcc .L1
    ldy.w #ver($6CA5,$6BF9)
.L1:
    sty.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    lda.w world_object_tiles_above,x
    asl a
    tay
    rep #$20
    lda.b [world_object_tiles],y
    rts

; @routine C2:747A WorldEpochFindEra
; WHAT IT DOES: Finds the era on the dial that the party is in.
; HOW: Looks for the place in the list of seven; if it is not there the answer is the last one.
; WAITS: no.
; Entry: nothing. Exit: A, the era, 0 to 6.
    %at($C2747A, $C273CE)
WorldEpochFindEra:
    sep #$20
    tdc
    ldy.w #ver($6C97,$6BEB)
    lda.w world_story_point
    cmp.b #$CC
    bcc .L1
    ldy.w #ver($6CA5,$6BF9)
.L1:
    sty.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    rep #$20
    ldx.w #$0007
    ldy.w #$0000
.L2:
    lda.w place_number
    and.w #$01FF
    cmp.b [world_object_tiles],y
    beq .L3
    iny
    iny
    dex
    bne .L2
    dey
    dey
.L3:
    tya
    lsr a
    sep #$20
    rts

; The jump table of WorldEpochNeedle.
    %at($C26AD1, $C26A25)
WorldEpochNeedleState:
    dw lo16(WorldEpochNeedleStart)
    dw lo16(WorldEpochNeedleWait)
    dw lo16(WorldEpochNeedleTurn)
