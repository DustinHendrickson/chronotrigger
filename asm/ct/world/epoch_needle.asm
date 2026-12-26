; Drawing the needle of the Epoch's dial: a triangle, turned to an angle and
; written as window edges line by line.

; @routine C2:6CC1 WorldDrawNeedle
; WHAT IT DOES: Draws the dial's needle at the angle it has now.
; HOW: Two lists of window edges take turns; the next vertical blank shows the one written here.
; The 80 lines the needle can reach are emptied by copying line 72 on, then its three corners
; are turned: a tip 40 dots out and a foot 8 dots wide. The triangle's sides become a list,
; each with its step across in
; 256ths of a dot, and every line gets the left and the right crossing, the smaller first.
; The two scratch bytes $0001 and $0003 are the whole dots of the first two crossings.
; WAITS: no.
; Entry: the running object has the angle. Exit: nothing.
    %at($C26CC1, $C26C15)
WorldDrawNeedle:
    lda.w world_line_lists_shown
    bit.b #$01
    bne .L1
    lda.b #$01
    tsb.w world_line_lists_shown
    rep #$20
    lda.w #$8DF6
    sta.l world_lines_upper_1
    lda.w #$8ED6
    sta.l world_lines_lower_1
    sep #$20
    ldy.w #$8DF6
    bra .L2
.L1:
    lda.b #$01
    trb.w world_line_lists_shown
    rep #$20
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8C36
    sta.l world_lines_lower_1
    sep #$20
    ldy.w #$8B56
.L2:
    sty.b world_object_y_fraction
    lda.b #$84
    sta.b world_argument_1
    lda.b #$70
    sta.b world_argument_2
    rep #$20
    ldx.b world_current_object
    lda.w world_object_y,x
    tay
    jsl WorldCosineFine
    sta.b world_look_x
    tya
    jsl WorldSineFine
    sta.b world_look_y_or_script_wait
    phb
    lda.w #$0001
    tay
    sta.b [world_object_y_fraction]
    dec a
    sta.b [world_object_y_fraction],y
    lda.b world_object_y_fraction
    clc
    adc.w #$0090
    tax
    tay
    iny
    iny
    lda.w #$009D
    mvn $7E,$7E
    plb
    stz.b world_other_x
    lda.w #$1BB8
    sta.w WMADDL
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.b #$03
    sta.b world_try_y
.L3:
    ldx.b world_other_x
    lda.l epoch_needle_shape,x
    sta.b world_object_state
    inx
    lda.l epoch_needle_shape,x
    sta.b world_object_frames
    inx
    stx.b world_other_x
    ldx.b world_look_x
    stx.b world_other_y_or_animation_wait
    lda.b world_object_state
    sta.b world_object_script
    jsr.w WorldMultiplySigned
    ldx.b world_trail_try
    stx.b world_sprite_x_or_work_word
    ldx.b world_look_y_or_script_wait
    stx.b world_other_y_or_animation_wait
    lda.b world_object_frames
    sta.b world_object_script
    jsr.w WorldMultiplySigned
    rep #$20
    lda.b world_trail_try
    clc
    adc.b world_sprite_x_or_work_word
    xba
    sep #$20
    adc.b world_argument_1
    sta.w WMDATA
    ldx.b world_look_y_or_script_wait
    stx.b world_other_y_or_animation_wait
    lda.b world_object_state
    sta.b world_object_script
    jsr.w WorldMultiplySigned
    ldx.b world_trail_try
    stx.b world_sprite_x_or_work_word
    ldx.b world_look_x
    stx.b world_other_y_or_animation_wait
    lda.b world_object_frames
    sta.b world_object_script
    jsr.w WorldMultiplySigned
    rep #$20
    lda.b world_trail_try
    sec
    sbc.b world_sprite_x_or_work_word
    xba
    sep #$20
    adc.b world_argument_2
    sta.w WMDATA
    dec.b world_try_y
    bne .L3
    lda.b #$03
    sta.b world_argument_1
    ldx.w #$0000
    stx.b world_trail_try
    stx.b world_object_tiles
    stx.b world_tile_kinds_pointer
.L4:
    ldx.b world_object_tiles
    lda.w epoch_needle_corners,x
    sta.b world_look_x
    lda.w epoch_needle_corners+1,x
    sta.b world_look_y_or_script_wait
    lda.b world_argument_1
    cmp.b #$01
    bne .L5
    lda.w epoch_needle_corners
    sta.b world_other_x
    lda.w epoch_needle_corners+1
    sta.b world_other_y_or_animation_wait
    bra .L6
.L5:
    lda.w epoch_needle_corners+2,x
    sta.b world_other_x
    lda.w epoch_needle_corners+3,x
    sta.b world_other_y_or_animation_wait
.L6:
    cmp.b world_look_y_or_script_wait
    bne .L7
    jmp.w .L12
.L7:
    bcs .L8
    ldy.b world_look_y_or_script_wait
    sty.b world_other_y_or_animation_wait
    sta.b world_look_y_or_script_wait
    lda.b world_look_x
    ldy.b world_other_x
    sty.b world_look_x
    sta.b world_other_x
.L8:
    dec.b world_other_y_or_animation_wait
    lda.b world_other_y_or_animation_wait
    sec
    sbc.b world_look_y_or_script_wait
    sta.b world_sprite_x_or_work_word
    lda.b world_other_x
    sec
    sbc.b world_look_x
    sta.b world_object_state
    php
    bpl .L9
    eor.b #$FF
    inc a
    sta.b world_object_state
.L9:
    tdc
    sta.w WRDIVL
    lda.b world_object_state
    sta.w WRDIVH
    lda.b world_sprite_x_or_work_word
    sta.w WRDIVB
    ldx.b world_tile_kinds_pointer
    stz.w epoch_needle_side_runs,x
    lda.b world_look_x
    sta.w epoch_needle_side_across+1,x
    stz.w epoch_needle_side_across,x
    lda.b world_look_y_or_script_wait
    sta.w epoch_needle_side_top+1,x
    stz.w epoch_needle_side_top,x
    lda.b world_other_y_or_animation_wait
    sec
    sbc.b world_look_y_or_script_wait
    sta.w epoch_needle_side_lines,x
    stz.w epoch_needle_side_lines+1,x
    lda.b world_other_y_or_animation_wait
    sta.w epoch_needle_side_bottom+1,x
    stz.w epoch_needle_side_bottom,x
    plp
    rep #$20
    bpl .L10
    lda.w RDDIVL
    eor.w #$FFFF
    inc a
    bra .L11
.L10:
    lda.w RDDIVL
.L11:
    sta.w epoch_needle_side_step,x
    inc.b world_trail_try
    inc.b world_tile_kinds_pointer
    inc.b world_tile_kinds_pointer
.L12:
    rep #$20
    inc.b world_object_tiles
    inc.b world_object_tiles
    sep #$20
    dec.b world_argument_1
    beq .L13
    jmp.w .L4
.L13:
    ldy.b world_trail_try
    dey
    lda.w epoch_needle_side_top+1
    sta.b world_look_x
    ldx.w #$0002
.L14:
    lda.w epoch_needle_side_top+1,x
    cmp.b world_look_x
    bcs .L15
    sta.b world_look_x
.L15:
    inx
    inx
    dey
    bne .L14
    ldy.b world_trail_try
    dey
    lda.w epoch_needle_side_bottom+1
    sta.b world_look_y_or_script_wait
    ldx.w #$0002
.L16:
    lda.w epoch_needle_side_bottom+1,x
    cmp.b world_look_y_or_script_wait
    bcc .L17
    sta.b world_look_y_or_script_wait
.L17:
    inx
    inx
    dey
    bne .L16
    lda.b world_look_y_or_script_wait
    sec
    sbc.b world_look_x
    sta.b world_tile_kinds_pointer
    rep #$20
    lda.b world_look_x
    and.w #$00FF
    asl a
    adc.b world_object_y_fraction
    sta.w WMADDL
    sep #$20
    lda.b world_object_y
    sta.w WMADDH
.L18:
    ldy.b world_trail_try
    ldx.w #$0000
.L19:
    lda.w epoch_needle_side_top+1,x
    cmp.b world_look_x
    bne .L20
    inc.w epoch_needle_side_runs,x
.L20:
    inx
    inx
    dey
    bne .L19
    lda.b world_trail_try
    sta.b world_object_tiles
    ldx.w #$0000
    ldy.w #$0000
.L21:
    lda.w epoch_needle_side_runs,x
    beq .L22
    rep #$20
    lda.w epoch_needle_side_across,x
    sta.w world_argument_1,y
    clc
    adc.w epoch_needle_side_step,x
    sta.w epoch_needle_side_across,x
    iny
    iny
    sep #$20
    dec.w epoch_needle_side_lines,x
    bpl .L22
    stz.w epoch_needle_side_runs,x
.L22:
    inx
    inx
    dec.b world_object_tiles
    bne .L21
    lda.b world_argument_2
    cmp.b world_object_frames
    bcc .L23
    lda.b world_object_frames
    sta.w WMDATA
    lda.b world_argument_2
    sta.w WMDATA
    bra .L24
.L23:
    lda.b world_argument_2
    sta.w WMDATA
    lda.b world_object_frames
    sta.w WMDATA
.L24:
    inc.b world_look_x
    dec.b world_tile_kinds_pointer
    beq .L25
    jmp.w .L18
.L25:
    rts

; @routine C2:6F33 WorldMultiplySigned
; WHAT IT DOES: Multiplies a signed word by a signed byte.
; HOW: The sign of the answer is noted and both are made positive; then two multiplications,
; the second for the word's high byte, are added up. The answer has three bytes and is made
; negative at the end if need be. Both numbers stay positive in their places.
; WAITS: no.
; Entry: the word at $000E, the byte at $0007. Exit: nothing; the answer is at $0019.
    %at($C26F33, $C26E87)
WorldMultiplySigned:
    sep #$30
    lda.b world_object_look
    eor.b world_object_script
    php
    lda.b world_object_script
    bpl .L1
    eor.b #$FF
    inc a
    sta.b world_object_script
.L1:
    rep #$20
    lda.b world_other_y_or_animation_wait
    bpl .L2
    eor.w #$FFFF
    inc a
    sta.b world_other_y_or_animation_wait
.L2:
    ldx.b world_object_script
    ldy.b world_other_y_or_animation_wait
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b world_object_look
    ldx.b #$00
    stx.b world_work_1b
    lda.w RDMPYL
    sty.w WRMPYB
    sta.b world_trail_try
    nop
    clc
    lda.w RDMPYL
    adc.b world_object_x_speed_fraction
    sta.b world_object_x_speed_fraction
    plp
    bpl .L3
    rep #$20
    sec
    tdc
    sbc.b world_trail_try
    sta.b world_trail_try
    sep #$20
    tdc
    sbc.b world_work_1b
    sta.b world_work_1b
.L3:
    rep #$10
    rts
