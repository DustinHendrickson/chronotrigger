; Pictures drawn larger or smaller by the processor: a source picture is read at any step into tiles for
; sprites.

; @routine C3:0307 SystemScalePicture
; WHAT IT DOES: Draws a picture at another size: the bikes of the race and the flying craft as they come near
; or go away.
; HOW: Line by line. A sum with 7 bits of fraction gives the source line of each line drawn; where it is the
; same as for the line before, that line is copied, else it is drawn anew, 16 points for each count of the
; width, the step across being a word with 8 bits of fraction. The points are read as bytes and split into
; four planes, one byte each, four to eight points. When the lines asked for are done, or the source ends,
; what the picture before this one had left below is cleared, and the new end is kept. The carries run on
; from sum to sum.
; WAITS: no.
; Entry: carry any; the source's address and end, the steps, the counts and the place to draw to in work RAM.
; Exit: the last carry.
    %at($C30307, $C30348)
SystemScalePicture:
    stz.b scaler_line_sum
.L1:
    dec.b scaler_lines
    beq .L2
    lda.b scaler_line_sum
    adc.b scaler_scale
    sta.b scaler_line_sum
    lsr a
    and.w #$FFC0
    cmp.b scaler_size
    bmi .L4
.L2:
    lda.b scaler_end_before
    sbc.b scaler_target
    bmi .L3
    beq .L3
    ldx.b scaler_target
    stz.w system_second_bank_start,x
    txy
    iny
    mvn $7F,$7F
.L3:
    lda.b scaler_target
    sta.b scaler_end_before
    rtl
.L4:
    clc
    adc.b scaler_picture
    cmp.b scaler_line_drawn
    bne .L5
    lda.b scaler_target
    tay
    sec
    sbc.w #$0020
    tax
    lda.w #$001F
    mvn $7F,$7F
    jmp.w .L7
.L5:
    sta.b scaler_line_drawn
    ldx.w #$0000
    lda.b scaler_blocks
    sta.b scaler_blocks_left
.L6:
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+1
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+2
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+3
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+4
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+5
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+6
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+7
    ldy.b scaler_target_next
    sep #$20
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w system_second_bank_start,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+1,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+2,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+3,y
    rep #$20
    tya
    clc
    adc.w #$0004
    sta.b scaler_target_next
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+1
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+2
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+3
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+4
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+5
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+6
    txa
    adc.b scaler_step
    tax
    xba
    and.w #$00FF
    tay
    lda.b (scaler_line_drawn),y
    sta.b scaler_points+7
    ldy.b scaler_target_next
    sep #$20
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w system_second_bank_start,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+1,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+2,y
    lsr.b scaler_points
    rol a
    lsr.b scaler_points+1
    rol a
    lsr.b scaler_points+2
    rol a
    lsr.b scaler_points+3
    rol a
    lsr.b scaler_points+4
    rol a
    lsr.b scaler_points+5
    rol a
    lsr.b scaler_points+6
    rol a
    lsr.b scaler_points+7
    rol a
    sta.w story_progress+3,y
    rep #$20
    tya
    clc
    adc.w #$0004
    sta.b scaler_target_next
    dec.b scaler_blocks_left
    beq .L7
    jmp.w .L6
.L7:
    lda.b scaler_target
    clc
    adc.w #$0020
    sta.b scaler_target
    sta.b scaler_target_next
    jmp.w .L1
