; A tilted, turning mode 7 ground for world scripts: far lines are drawn smaller than near ones. Four
; channels write the four numbers of the mode 7 matrix line by line, from lists made anew each
; time. The running object carries what is to be seen: at $22 the angle, 1024 to the circle; $24 the
; size, $80 to begin with; $26 and $28 the distance of the middle line, across and down; $2A and $2C the
; place on the ground; $30 how far ahead of it the turning point lies; $1A how steep the ground is.

; @routine C6:E90F WorldTiltedGroundStart
; WHAT IT DOES: Starts the tilted ground: four channels, the object's numbers, and the first picture.
; HOW: Channels 2 to 5 write the matrix numbers A to D, two bytes to the same register in every
; line. The angle and the tilt begin at 0, the size at $80, the middle line's distances at $A0
; across and $60 down, the place at $40 and $70, the turning point $70 ahead. The next routine draws,
; and notes the lists' halves again.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry as the next routine leaves it.
    %at($C6E90F, $C6E90F)
WorldTiltedGroundStart:
    phd
    pea.w $4300
    pld
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    sta.l world_channel_3_upper_lines
    sta.l world_channel_3_lower_lines
    sta.l world_channel_4_upper_lines
    sta.l world_channel_4_lower_lines
    sta.l world_channel_5_upper_lines
    sta.l world_channel_5_lower_lines
    tdc
    sta.l world_channel_2_end
    sta.l world_channel_3_end
    sta.l world_channel_4_end
    sta.l world_channel_5_end
    lda.b #$42
    sta.b DMAP2
    sta.b DMAP3
    sta.b DMAP4
    sta.b DMAP5
    lda.b #$1B
    sta.b BBAD2
    inc a
    sta.b BBAD3
    inc a
    sta.b BBAD4
    inc a
    sta.b BBAD5
    ldy.w #$8A42
    sty.b A1T2L
    ldy.w #$8A4F
    sty.b A1T3L
    ldy.w #$8A5C
    sty.b A1T4L
    ldy.w #$8A69
    sty.b A1T5L
    lda.b #$7E
    sta.b A1B2
    sta.b DASB2
    sta.b A1B3
    sta.b DASB3
    sta.b A1B4
    sta.b DASB4
    sta.b A1B5
    sta.b DASB5
    pld
    lda.b #$3C
    tsb.b world_line_channels
    rep #$20
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$91E6
    sta.l world_lines_lower_2
    lda.w #$9796
    sta.l world_lines_upper_3
    lda.w #$9806
    sta.l world_lines_lower_3
    lda.w #$9DB6
    sta.l world_lines_upper_4
    lda.w #$9E26
    sta.l world_lines_lower_4
    lda.w #$A3D6
    sta.l world_lines_upper_5
    lda.w #$A446
    sta.l world_lines_lower_5
    ldx.b world_current_object
    stz.w world_object_tiles_above,x
    lda.w #$0080
    sta.w world_object_member_or_tiles,x
    lda.w #$00A0
    sta.w world_object_foot_or_limit,x
    lda.w #$0060
    sta.w world_object_way,x
    lda.w #$0040
    sta.w world_object_target_x,x
    lda.w #$0070
    sta.w world_object_target_y,x
    lda.w #$0000
    sta.w world_object_x_distance_or_tiles,x
    lda.w #$0070
    sta.w world_object_y_distance,x
    stz.w world_object_x_speed_fraction,x

; @routine C6:E9F5 WorldTiltedGroundDraw
; WHAT IT DOES: Makes the matrix numbers of all lines from what the object carries.
; HOW: Cosine and sine of the angle, without their signs, are multiplied by the size. Two sets of lists
; take turns, by a count; the one drawn now is noted to be shown. The tilt picks a step from a table, by
; which the distance grows from line pair to line pair. One of four routines goes on, by the two signs.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, what the last sum of the scroll left.
    %at($C6E9F5, $C6E9F5)
WorldTiltedGroundDraw:
    rep #$20
    ldx.b world_current_object
    stz.b world_object_tiles
    txy
    lda.w world_object_tiles_above,y
    jsl WorldCosineFine
    sta.w world_argument_1
    tax
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
    lda.w #$0001
    tsb.b world_object_tiles
.L1:
    lda.w world_object_tiles_above,y
    jsl WorldSineFine
    sta.b world_object_state
    tax
    bpl .L2
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.w #$0002
    tsb.b world_object_tiles
.L2:
    lda.w world_object_member_or_tiles,y
    sta.b world_sprite_x_or_work_word
    sep #$10
    ldx.b world_sprite_x_or_work_word
    ldy.b world_argument_1
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b world_object_state
    rep #$20
    lda.w RDMPYL
    sta.b world_look_x
    sty.w WRMPYB
    nop
    rep #$30
    lda.w RDMPYL
    sta.b world_look_y_or_script_wait
    sep #$20
    inc.w world_line_lists_shown
    lda.w world_line_lists_shown
    lsr a
    rep #$20
    bcc .L3
    stz.b world_tile_kinds_pointer
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$9256
    sta.l world_lines_lower_2
    lda.w #$9796
    sta.l world_lines_upper_3
    lda.w #$9876
    sta.l world_lines_lower_3
    lda.w #$9DB6
    sta.l world_lines_upper_4
    lda.w #$9E96
    sta.l world_lines_lower_4
    lda.w #$A3D6
    sta.l world_lines_upper_5
    lda.w #$A4B6
    sta.l world_lines_lower_5
    bra .L4
.L3:
    lda.w #$02A0
    sta.b world_tile_kinds_pointer
    lda.w #$9416
    sta.l world_lines_upper_2
    lda.w #$94F6
    sta.l world_lines_lower_2
    lda.w #$9A36
    sta.l world_lines_upper_3
    lda.w #$9B16
    sta.l world_lines_lower_3
    lda.w #$A056
    sta.l world_lines_upper_4
    lda.w #$A136
    sta.l world_lines_lower_4
    lda.w #$A676
    sta.l world_lines_upper_5
    lda.w #$A756
    sta.l world_lines_lower_5
.L4:
    sep #$20
    ldy.b world_current_object
    lda.w world_object_foot_or_limit,y
    sta.b world_object_animation_bank
    stz.b world_other_x
    lda.w world_object_way,y
    sta.b world_object_look
    stz.b world_other_y_or_animation_wait
    ldx.w world_object_x_speed_fraction,y
    lda.l world_ground_tilts,x
    sta.b world_object_y_fraction
    stz.b world_step_high
    sta.w WRMPYA
    lda.b #$38
    sta.w WRMPYB
    rep #$20
    sec
    lda.b world_other_x
    sbc.w RDMPYL
    sta.b world_other_x
    sec
    lda.b world_other_y_or_animation_wait
    sbc.w RDMPYL
    sta.b world_other_y_or_animation_wait
    sep #$20
    tdc
    lda.b #$70
    sta.b world_object_x_fraction
    lda.b world_object_tiles
    asl a
    tax
    jmp.w (WorldTiltedGroundQuarter,x)

; @routine C6:EB3B WorldTiltedGroundQuarter1
; WHAT IT DOES: Fills the lists for an angle whose sine and cosine are not below 0.
; HOW: The numbers go in as they come out of the division, each for two lines.
; WAITS: no.
; Entry: sine and cosine at $08 and $0A, distances and steps at $0C to $17. Exit: X, the object; carry, what
; the last sum of the scroll left.
    %at($C6EB3B, $C6EB3B)
WorldTiltedGroundQuarter1:
    jsr.w WorldTiltedGroundLine
    ldx.b world_tile_kinds_pointer
    lda.b world_argument_1
    sta.l world_line_lists_2,x
    sta.l world_line_lists_2+2,x
    lda.b world_object_state
    sta.l world_line_lists_3,x
    sta.l world_line_lists_3+2,x
    lda.b world_sprite_x_or_work_word
    sta.l world_line_lists_4,x
    sta.l world_line_lists_4+2,x
    lda.b world_try_y
    sta.l world_line_lists_5,x
    sta.l world_line_lists_5+2,x
    inx
    inx
    inx
    inx
    stx.b world_tile_kinds_pointer
    clc
    lda.b world_other_x
    adc.b world_object_y_fraction
    sta.b world_other_x
    clc
    lda.b world_other_y_or_animation_wait
    adc.b world_object_y_fraction
    sta.b world_other_y_or_animation_wait
    sep #$20
    dec.b world_object_x_fraction
    bne WorldTiltedGroundQuarter1
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    sta.b world_object_animation_bank
    lda.w world_object_way,x
    sta.b world_object_look
    jsr.w WorldTiltedGroundLine
    rep #$20
    jmp.w WorldTiltedGroundScroll

; @routine C6:EB96 WorldTiltedGroundQuarter2
; WHAT IT DOES: Fills the lists for an angle whose cosine is below 0.
; HOW: The first and the fourth number of the matrix are turned round.
; WAITS: no.
; Entry: as for the first quarter. Exit: the same.
    %at($C6EB96, $C6EB96)
WorldTiltedGroundQuarter2:
    jsr.w WorldTiltedGroundLine
    ldx.b world_tile_kinds_pointer
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_2,x
    sta.l world_line_lists_2+2,x
    lda.b world_object_state
    sta.l world_line_lists_3,x
    sta.l world_line_lists_3+2,x
    lda.b world_sprite_x_or_work_word
    sta.l world_line_lists_4,x
    sta.l world_line_lists_4+2,x
    lda.b world_try_y
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_5,x
    sta.l world_line_lists_5+2,x
    inx
    inx
    inx
    inx
    stx.b world_tile_kinds_pointer
    clc
    lda.b world_other_x
    adc.b world_object_y_fraction
    sta.b world_other_x
    clc
    lda.b world_other_y_or_animation_wait
    adc.b world_object_y_fraction
    sta.b world_other_y_or_animation_wait
    sep #$20
    dec.b world_object_x_fraction
    bne WorldTiltedGroundQuarter2
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    sta.b world_object_animation_bank
    lda.w world_object_way,x
    sta.b world_object_look
    jsr.w WorldTiltedGroundLine
    rep #$20
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
    lda.b world_try_y
    eor.w #$FFFF
    inc a
    sta.b world_try_y
    jmp.w WorldTiltedGroundScroll

; @routine C6:EC09 WorldTiltedGroundQuarter4
; WHAT IT DOES: Fills the lists for an angle whose sine is below 0.
; HOW: The second and the third number of the matrix are turned round.
; WAITS: no.
; Entry: as for the first quarter. Exit: the same.
    %at($C6EC09, $C6EC09)
WorldTiltedGroundQuarter4:
    jsr.w WorldTiltedGroundLine
    ldx.b world_tile_kinds_pointer
    lda.b world_argument_1
    sta.l world_line_lists_2,x
    sta.l world_line_lists_2+2,x
    lda.b world_object_state
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_3,x
    sta.l world_line_lists_3+2,x
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_4,x
    sta.l world_line_lists_4+2,x
    lda.b world_try_y
    sta.l world_line_lists_5,x
    sta.l world_line_lists_5+2,x
    inx
    inx
    inx
    inx
    stx.b world_tile_kinds_pointer
    clc
    lda.b world_other_x
    adc.b world_object_y_fraction
    sta.b world_other_x
    clc
    lda.b world_other_y_or_animation_wait
    adc.b world_object_y_fraction
    sta.b world_other_y_or_animation_wait
    sep #$20
    dec.b world_object_x_fraction
    bne WorldTiltedGroundQuarter4
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    sta.b world_object_animation_bank
    lda.w world_object_way,x
    sta.b world_object_look
    jsr.w WorldTiltedGroundLine
    rep #$20
    lda.b world_object_state
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
    jmp.w WorldTiltedGroundScroll

; @routine C6:EC7C WorldTiltedGroundQuarter3
; WHAT IT DOES: Fills the lists for an angle whose sine and cosine are both below 0.
; HOW: All four numbers of the matrix are turned round.
; WAITS: no.
; Entry: as for the first quarter. Exit: the same.
    %at($C6EC7C, $C6EC7C)
WorldTiltedGroundQuarter3:
    jsr.w WorldTiltedGroundLine
    ldx.b world_tile_kinds_pointer
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_2,x
    sta.l world_line_lists_2+2,x
    lda.b world_object_state
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_3,x
    sta.l world_line_lists_3+2,x
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_4,x
    sta.l world_line_lists_4+2,x
    lda.b world_try_y
    eor.w #$FFFF
    inc a
    sta.l world_line_lists_5,x
    sta.l world_line_lists_5+2,x
    inx
    inx
    inx
    inx
    stx.b world_tile_kinds_pointer
    clc
    lda.b world_other_x
    adc.b world_object_y_fraction
    sta.b world_other_x
    clc
    lda.b world_other_y_or_animation_wait
    adc.b world_object_y_fraction
    sta.b world_other_y_or_animation_wait
    sep #$20
    dec.b world_object_x_fraction
    bne WorldTiltedGroundQuarter3
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    sta.b world_object_animation_bank
    lda.w world_object_way,x
    sta.b world_object_look
    jsr.w WorldTiltedGroundLine
    rep #$20
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
    lda.b world_object_state
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
    lda.b world_try_y
    eor.w #$FFFF
    inc a
    sta.b world_try_y

; @routine C6:ED04 WorldTiltedGroundScroll
; WHAT IT DOES: Sets the middle point of mode 7 and the scroll so that the object's place on the ground lies
; ahead of the turning point by the distance it carries.
; HOW: That distance times the second and the fourth number of the matrix is added to the place.
; The multiplier has no signs, so they are split off first and put back afterwards. The scroll puts the
; point at the screen's column 128 and line 224.
; WAITS: no.
; Entry: the middle line's four numbers at $00 to $07. Exit: X, the object; carry, what the last sum left.
    %at($C6ED04, $C6ED04)
WorldTiltedGroundScroll:
    stz.b world_object_tiles
    lda.b world_argument_1
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
    lda.w #$0001
    tsb.b world_object_tiles
.L1:
    lda.b world_object_state
    bpl .L2
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.w #$0002
    tsb.b world_object_tiles
.L2:
    lda.b world_sprite_x_or_work_word
    bpl .L3
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
    lda.w #$0004
    tsb.b world_object_tiles
.L3:
    lda.b world_try_y
    bpl .L4
    eor.w #$FFFF
    inc a
    sta.b world_try_y
    lda.w #$0008
    tsb.b world_object_tiles
.L4:
    ldy.b world_current_object
    lda.w world_object_x_distance_or_tiles,y
    sta.b world_look_x
    lda.w world_object_y_distance,y
    sta.b world_look_y_or_script_wait
    sep #$30
    ldx.b world_look_y_or_script_wait
    ldy.b world_object_state
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b world_object_frames
    tdc
    lda.w RDMPYL
    tax
    lda.w RDMPYH
    sty.w WRMPYB
    rep #$30
    clc
    adc.w RDMPYL
    sta.b world_other_x
    txa
    bit.w #$0080
    beq .L5
    inc.b world_other_x
.L5:
    lda.b world_object_tiles
    bit.w #$0002
    beq .L6
    lda.b world_other_x
    eor.w #$FFFF
    inc a
    sta.b world_other_x
.L6:
    sep #$30
    ldx.b world_look_y_or_script_wait
    ldy.b world_try_y
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b world_object_script
    tdc
    lda.w RDMPYL
    tax
    lda.w RDMPYH
    sty.w WRMPYB
    rep #$30
    clc
    adc.w RDMPYL
    sta.b world_other_y_or_animation_wait
    txa
    bit.w #$0080
    beq .L7
    inc.b world_other_y_or_animation_wait
.L7:
    lda.b world_object_tiles
    bit.w #$0008
    beq .L8
    lda.b world_other_y_or_animation_wait
    eor.w #$FFFF
    inc a
    sta.b world_other_y_or_animation_wait
.L8:
    ldx.b world_current_object
    clc
    lda.w world_object_target_x,x
    adc.b world_other_x
    sta.b world_middle_x_or_object_goal
    clc
    lda.w world_object_target_y,x
    adc.b world_other_y_or_animation_wait
    sta.b world_middle_y
    clc
    lda.b world_middle_x_or_object_goal
    adc.w #$FF80
    sta.b world_object_y_speed
    clc
    lda.b world_middle_y
    adc.w #$FF20
    sta.b world_object_foot_or_limit
    rtl

; @routine C6:EDE1 WorldTiltedGroundLine
; WHAT IT DOES: Makes the four matrix numbers of one line without the angle's signs.
; HOW: Cosine and sine are divided by the whole part of the line's distance across, then of its
; distance down; the third number is turned round. The divider is given the next number while the
; last division still runs, to save time.
; WAITS: no.
; Entry: cosine and sine, times the size, at $08 and $0A; the distances at $0C and $0E. Exit: the numbers at
; $00, $02, $04 and $06.
    %at($C6EDE1, $C6EDE1)
WorldTiltedGroundLine:
    ldx.b world_look_x
    lda.b world_object_animation_bank
    stx.w WRDIVL
    sta.w WRDIVB
    ldx.b world_look_y_or_script_wait
    stx.w WRDIVL
    nop
    nop
    ldy.w RDDIVL
    sta.w WRDIVB
    sty.b world_argument_1
    nop
    stx.w WRDIVL
    lda.b world_object_look
    ldy.w RDDIVL
    sta.w WRDIVB
    sty.b world_object_state
    ldx.b world_look_x
    stx.w WRDIVL
    nop
    ldy.w RDDIVL
    sta.w WRDIVB
    rep #$20
    tya
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
    ldy.w RDDIVL
    sty.b world_try_y
    rts

; The jump table of WorldTiltedGroundDraw.
    %at($C6EB1B, $C6EB1B)
WorldTiltedGroundQuarter:
    dw lo16(WorldTiltedGroundQuarter1)
    dw lo16(WorldTiltedGroundQuarter2)
    dw lo16(WorldTiltedGroundQuarter4)
    dw lo16(WorldTiltedGroundQuarter3)
