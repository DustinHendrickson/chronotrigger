; The sums behind the paths of figures and effects: sine times a size, the heading from one place to another,
; how near two places are. An angle is a byte: 0 right, $40 down, $80 left, $C0 up.

; @routine CF:F957 BattleGfxIsNear
; WHAT IT DOES: Tells whether a moving thing has come near its goal.
; HOW: Both the distance across and the one down must be less than a limit. The distances are taken from a
; byte's sign, so one of 128 or more counts by its short way round.
; WAITS: no.
; Entry: in scratch the place across and down, the goal across and down, and the limit. Exit: a byte in
; scratch, 1 for near, 0 for not.
    %at($CFF957, $CFF957)
BattleGfxIsNear:
    stz.b mover_near_goal
    sec
    lda.b mover_place
    sbc.b mover_goal
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    cmp.b mover_near_limit
    bcs .L3
    sec
    lda.b mover_place+1
    sbc.b mover_goal+1
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    cmp.b mover_near_limit
    bcs .L3
    inc.b mover_near_goal
.L3:
    rts

; @routine CF:F9F7 BattleGfxDivideByEight
; WHAT IT DOES: Divides A by eight and hands it back. Nothing is known to call it.
; HOW: Three shifts of A alone, so nothing is left of it here.
; WAITS: no.
; Entry: the number in A. Exit: a caller would find the eighth in A.
    %at($CFF9F7, $CFF9F7)
BattleGfxDivideByEight:
    lsr a
    lsr a
    lsr a
    rts

; @routine CF:F9FB BattleGfxPathSine
; WHAT IT DOES: The sine of an angle times a size: how far a thing on a circle of that size is down. With a
; quarter turn more it is how far it is across.
; HOW: Four table entries lie between two angles. The table holds sizes without a sign; in the second half
; turn the sine is made negative. Then it goes on into the multiplication.
; WAITS: no.
; Entry: a, the angle in the low byte; the size in scratch. Exit: a, the way, signed, high byte 0; n, its top
; bit.
    %at($CFF9FB, $CFF9FB)
BattleGfxPathSine:
    rep #$20
    asl a
    asl a
    and.w #$03FF
    tax
    lda.l fine_sine_table,x
    and.w #$00FF
    cpx.w #$0200
    bcc .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b wave_sine
    sep #$20

; @routine CF:FA17 BattleGfxPathMultiply
; WHAT IT DOES: A byte times a word.
; HOW: Two multiplications by the hardware, the second begun while the first result is read. Only the low
; three bytes of the product are made, and those are right for a negative word too.
; WAITS: no.
; Entry: the byte and the word in scratch. Exit: a, the product's second byte, high byte 0; n, its top bit;
; the product in scratch.
    %at($CFFA17, $CFFA17)
BattleGfxPathMultiply:
    phb
    tdc
    pha
    plb
    lda.b gfx_scratch_00
    sta.w WRMPYA
    lda.b wave_sine
    sta.w WRMPYB
    php
    lda.b first_side_slope
    stz.b second_slope_or_wave_whole+1
    ldx.w RDMPYL
    sta.w WRMPYB
    stx.b wave_product
    rep #$21
    lda.b second_slope_or_wave_whole
    adc.w RDMPYL
    sta.b second_slope_or_wave_whole
    tdc
    plp
    sep #$20
    plb
    lda.b second_slope_or_wave_whole
    rts

; @routine CF:FA43 BattleGfxHeadingTo
; WHAT IT DOES: The angle from a moving thing to its goal.
; HOW: The ways across and down are measured and cut to steps of eight; a table of 32 by 32 angles gives the
; quarter turn, and the signs of the two ways turn it into the right quarter. A sum on the way is stored as a
; word, and its high byte lands on the mark that starts the damage numbers' bounce.
; WAITS: no.
; Entry: the place across and down, and the goal across and down, in the heading's own scratch. Exit: a, high
; byte 0; the angle in its scratch place.
    %at($CFFA43, $CFFA43)
BattleGfxHeadingTo:
    sec
    lda.w heading_from
    sbc.w heading_goal
    sta.w heading_way_x
    lda.b #$00
    sbc.b #$00
    sta.w heading_way_x+1
    sec
    lda.w heading_from+1
    sbc.w heading_goal+1
    sta.w heading_way_y
    lda.b #$00
    sbc.b #$00
    sta.w heading_way_y+1
    lda.w heading_way_x
    eor.w heading_way_x+1
    sec
    sbc.w heading_way_x+1
    sta.w heading_size_x
    stz.w heading_size_x+1
    lda.w heading_way_y
    eor.w heading_way_y+1
    sec
    sbc.w heading_way_y+1
    sta.w heading_size_y
    stz.w after_image_1_x_high_from_12
    rep #$20
    lda.w heading_size_x
    lsr a
    lsr a
    lsr a
    sta.w heading_column
    lda.w heading_size_y
    and.w #$FFF8
    asl a
    asl a
    clc
    adc.w heading_column
    sta.w heading_entry
    asl a
    tax
    tdc
    sep #$20
    ldx.w heading_entry
    lda.l quarter_directions,x
    sta.w heading_angle
    lda.w heading_way_x+1
    bmi .L2
    lda.w heading_way_y+1
    bmi .L1
    clc
    lda.b #$80
    adc.w heading_angle
    sta.w heading_angle
    rts
.L1:
    sec
    lda.b #$80
    sbc.w heading_angle
    sta.w heading_angle
    rts
.L2:
    lda.w heading_way_y+1
    bmi .L3
    tdc
    sec
    sbc.w heading_angle
    sta.w heading_angle
.L3:
    lda.w heading_angle
    rts

; @routine CF:FADD BattleGfxScreenTile
; WHAT IT DOES: In which sixteenth of the screen a place lies.
; HOW: The high four bits.
; WAITS: no.
; Entry: a, the place. Exit: a, the sixteenth; z, whether it is the first.
    %at($CFFADD, $CFFADD)
BattleGfxScreenTile:
    lsr a
    lsr a
    lsr a
    lsr a
    rts
