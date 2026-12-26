; Objects that world scripts start to move the picture's layers: drifting, waving and sliding.

; @routine C2:75C3 WorldLayer3Drift
; WHAT IT DOES: The object that lets layer 3, clouds or the like, drift over the world.
; HOW: One dot to the right every fourth frame and one up every eighth, and along with the
; map's own scrolling. Nothing moves while the world is held.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C275C3, $C27517)
WorldLayer3Drift:
    lda.w world_epoch_status
    bit.b #$10
    bne .L3
    rep #$20
    ldx.b world_current_object
    inc.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    and.w #$0003
    bne .L1
    dec.b world_object_member_or_tiles
.L1:
    lda.w world_object_tiles_above,x
    and.w #$0007
    bne .L2
    inc.b world_object_target_x
.L2:
    lda.b world_object_member_or_tiles
    clc
    adc.w world_moved_x
    sta.b world_object_member_or_tiles
    lda.b world_object_target_x
    clc
    adc.w world_moved_y
    sta.b world_object_target_x
    stz.w world_moved_x
    stz.w world_moved_y
.L3:
    clc
    rts

; @routine C2:75FD WorldLayer3WaveDrift
; WHAT IT DOES: Lets layer 3 drift while another object makes it wave.
; HOW: One dot to the right and one up every fourth frame, and along with the map. The wave's
; list is a word a line; so that the wave stays with the picture its start moves by two bytes for each
; dot the map scrolls down or up, and stays inside its 64 lines.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C275FD, $C27551)
WorldLayer3WaveDrift:
    lda.w world_epoch_status
    bit.b #$10
    bne .L4
    rep #$20
    ldx.b world_current_object
    inc.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    and.w #$0003
    bne .L1
    dec.b world_object_member_or_tiles
    inc.b world_object_target_x
.L1:
    lda.b world_object_member_or_tiles
    clc
    adc.w world_moved_x
    sta.b world_object_member_or_tiles
    lda.b world_object_target_x
    clc
    adc.w world_moved_y
    sta.b world_object_target_x
    asl.w world_moved_y
    lda.l world_wave_list
    clc
    adc.w world_moved_y
    cmp.w #$A925
    bcs .L2
    clc
    adc.w #$0080
    bra .L3
.L2:
    cmp.w #$A9A5
    bcc .L3
    sec
    sbc.w #$0080
.L3:
    sta.l world_wave_list
    stz.w world_moved_x
    stz.w world_moved_y
.L4:
    clc
    rts

; @routine C2:7652 WorldLayer3Wave
; WHAT IT DOES: The object that makes layer 3 wave from side to side.
; HOW: Channel 1 writes the layer's scroll in every line, from a list that repeats every 64
; lines. A line is a quarter of a sine added to the layer's place; the sine moves on by 16 a line and
; by 1 a frame. While the screen is dark the channel is off, and while the world is held nothing changes.
; WAITS: no.
; Entry: X, the object. Exit: carry clear, the object goes on.
    %at($C27652, $C275A6)
WorldLayer3Wave:
    lda.b world_object_x_speed
    bpl .L1
    lda.b #$02
    trb.b world_line_channels
    clc
    rts
.L1:
    lda.w world_epoch_status
    bit.b #$10
    beq .L2
    clc
    rts
.L2:
    lda.w world_object_state,x
    bne .L3
    inc.w world_object_state,x
    stz.w world_object_tiles_above,x
    stz.w world_layer_2_x_high,x
    rep #$20
    lda.w #$A925
    sta.l world_wave_list
    sep #$20
.L3:
    lda.b #$C0
    sta.l world_wave_lines_1
    sta.l world_wave_lines_2
    sta.l world_wave_lines_3
    lda.b #$A0
    sta.l world_wave_lines_4
    tdc
    sta.l world_wave_end
    ldy.w #$1142
    sty.w DMAP1
    ldy.w #$A918
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    ldy.w #$A925
    sty.b world_object_tiles
    lda.b #$7E
    sta.b world_object_x_fraction
    rep #$20
    lda.w world_object_tiles_above,x
    sta.b world_look_y_or_script_wait
    clc
    adc.w #$0001
    sta.w world_object_tiles_above,x
    ldy.w #$0000
.L4:
    lda.b world_look_y_or_script_wait
    jsl WorldSineFine
    sta.b world_look_x
    lda.b world_look_y_or_script_wait
    clc
    adc.w #$0010
    sta.b world_look_y_or_script_wait
    lda.b world_look_x
    bpl .L5
    lsr a
    lsr a
    ora.w #$C000
    bra .L6
.L5:
    lsr a
    lsr a
.L6:
    clc
    adc.b world_object_member_or_tiles
    sta.b [world_object_tiles],y
    iny
    iny
    cpy.w #$0080
    bne .L4
    phb
    ldx.w #$A925
    ldy.w #$A9A5
    lda.w #$007F
    mvn $7E,$7E
    plb
    clc
    rts

; @routine C2:7702 WorldLayer3Slide
; WHAT IT DOES: The object that slides layer 3 across the world, a little more than three dots to
; the right and two up each frame.
; HOW: Uses the object's own place and speed for the fractions: the layer's scroll goes in, one
; step is made, and it comes out again.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C27702, $C27656)
WorldLayer3Slide:
    lda.w world_epoch_status
    bit.b #$10
    bne .L2
    ldx.b world_current_object
    lda.w world_object_state,x
    rep #$20
    bne .L1
    inc.w world_object_state,x
    lda.w #$8931
    sta.w world_object_x_speed_fraction,x
    lda.w #$FFFC
    sta.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    lda.w #$0002
    sta.w world_object_y_speed,x
.L1:
    lda.b world_object_member_or_tiles
    sta.w world_object_x,x
    lda.b world_object_target_x
    sta.w world_object_y,x
    jsr.w WorldMoveObject
    lda.w world_object_x,x
    sta.b world_object_member_or_tiles
    lda.w world_object_y,x
    sta.b world_object_target_x
    lda.b world_object_member_or_tiles
    clc
    adc.w world_moved_x
    sta.b world_object_member_or_tiles
    lda.b world_object_target_x
    clc
    adc.w world_moved_y
    sta.b world_object_target_x
    stz.w world_moved_x
    stz.w world_moved_y
.L2:
    clc
    rts

; @routine C2:7759 WorldLayer3Interlace
; WHAT IT DOES: An object that makes every second line of layer 3 wave and leaves the others still.
; HOW: Channel 1 writes the layer's scroll in every line. The even lines get the plain scroll, the
; odd ones a sine on top, one step of angle a line. The angle is meant to be the object's own, but
; the original reads and counts up the word at $01E2: X no longer holds the object, it holds the end of the
; loop before.
; WAITS: no.
; Entry: X, the object. Exit: carry clear, the object goes on.
    %at($C27759, $C276AD)
WorldLayer3Interlace:
    lda.b world_object_x_speed
    bpl .L1
    lda.b #$02
    trb.b world_line_channels
    clc
    rts
.L1:
    lda.w world_epoch_status
    bit.b #$10
    beq .L2
    clc
    rts
.L2:
    lda.w world_object_state,x
    bne .L3
    inc.w world_object_state,x
    stz.w world_object_tiles_above,x
    stz.w world_layer_2_x_high,x
.L3:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    rep #$20
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8C36
    sta.l world_lines_lower_1
    sep #$20
    ldy.w #$1142
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rep #$20
    ldx.w #$0000
.L4:
    lda.b world_object_member_or_tiles
    sta.l world_line_list_1a,x
    inx
    inx
    inx
    inx
    cpx.w #$01C0
    bne .L4
    lda.w world_object_tiles_above,x
    sta.b world_look_y_or_script_wait
    clc
    adc.w #$0004
    sta.w world_object_tiles_above,x
    ldx.w #$0002
.L5:
    txy
    lda.b world_look_y_or_script_wait
    jsl WorldSineFine
    inc.b world_look_y_or_script_wait
    tyx
    clc
    adc.b world_object_member_or_tiles
    sta.l world_line_list_1a,x
    inx
    inx
    inx
    inx
    cpx.w #$01C2
    bne .L5
    clc
    rts

; @routine C2:77F2 WorldLayer3SlideFast
; WHAT IT DOES: The object that slides layer 3 across the world fast, about 17 dots to the right and
; 10 down each frame.
; HOW: The same as the slower one, with another speed.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C277F2, $C27746)
WorldLayer3SlideFast:
    lda.w world_epoch_status
    bit.b #$10
    bne .L2
    ldx.b world_current_object
    lda.w world_object_state,x
    rep #$20
    bne .L1
    inc.w world_object_state,x
    lda.w #$ADF4
    sta.w world_object_x_speed_fraction,x
    lda.w #$FFEE
    sta.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    lda.w #$FFF6
    sta.w world_object_y_speed,x
.L1:
    lda.b world_object_member_or_tiles
    sta.w world_object_x,x
    lda.b world_object_target_x
    sta.w world_object_y,x
    jsr.w WorldMoveObject
    lda.w world_object_x,x
    sta.b world_object_member_or_tiles
    lda.w world_object_y,x
    sta.b world_object_target_x
    lda.b world_object_member_or_tiles
    clc
    adc.w world_moved_x
    sta.b world_object_member_or_tiles
    lda.b world_object_target_x
    clc
    adc.w world_moved_y
    sta.b world_object_target_x
    stz.w world_moved_x
    stz.w world_moved_y
.L2:
    clc
    rts

; @routine C2:7849 WorldLayer1Creep
; WHAT IT DOES: The object that moves the first layer by one dot every fourth frame.
; HOW: Asks the map's own scrolling for one dot to the right on the first layer.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C27849, $C2779D)
WorldLayer1Creep:
    ldx.b world_current_object
    inc.w world_object_tiles_above,x
    lda.w world_object_tiles_above,x
    and.b #$03
    bne .L1
    lda.b #$01
    sta.b world_argument_2
    sta.b world_argument_1
    jsr.w WorldScrollAcross
.L1:
    clc
    rts
