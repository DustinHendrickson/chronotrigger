; The way between two points of the battle field: how long it is each way, and how a figure's steps
; divide it.

; @routine C1:6549 BattleGfxWayQuarter
; WHAT IT DOES: Shortens a way to its first quarter. Two of the leaping commands use it, to work out
; the start of a leap whose steps are then made four times as many.
; HOW: Measures the way, takes a quarter of both sides, and puts the end so far from the start.
; WAITS: no.
; Entry: the two points in the working places. Exit: nothing; the end has moved.
    %at($C16549, $C165CE)
BattleGfxWayQuarter:
    stz.b gfx_work_2
    stz.b gfx_work_2+1
    sec
    lda.b way_end_x
    sbc.b way_start_x
    sta.b way_difference_x
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_x+1
    bcs .L1
    inc.b gfx_work_2
.L1:
    sec
    lda.b way_end_y
    sbc.b way_start_y
    sta.b way_difference_y
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_y+1
    bcs .L2
    inc.b gfx_work_2+1
.L2:
    lda.b way_difference_x
    eor.b way_difference_x+1
    sec
    sbc.b way_difference_x+1
    sta.b way_length_x
    stz.b way_length_x+1
    lda.b way_difference_y
    eor.b way_difference_y+1
    sec
    sbc.b way_difference_y+1
    sta.b way_length_y
    stz.b way_length_y+1
    lda.b way_length_x
    lsr a
    lsr a
    sta.b way_length_x
    lda.b way_length_y
    lsr a
    lsr a
    sta.b way_length_y
    lda.b gfx_work_2
    bne .L3
    clc
    lda.b way_start_x
    adc.b way_length_x
    sta.b way_end_x
    bra .L4
.L3:
    sec
    lda.b way_start_x
    sbc.b way_length_x
    sta.b way_end_x
.L4:
    lda.b gfx_work_2+1
    bne .L5
    clc
    lda.b way_start_y
    adc.b way_length_y
    sta.b way_end_y
    bra .L6
.L5:
    sec
    lda.b way_start_y
    sbc.b way_length_y
    sta.b way_end_y
.L6:
    rts

; @routine C1:65BA BattleGfxWaySteps
; WHAT IT DOES: Works out the step a figure takes each time on a straight way: one dot along the longer
; side, and the right part of a dot along the shorter.
; HOW: Steps are words with 8 bits after the point. The shorter side times 256 is divided by the
; longer; both get their signs. Which side is longer is marked, and the longer side is kept too, whole
; and halved.
; WAITS: no.
; Entry: the two points in the working places. Exit: A's high byte.
    %at($C165BA, $C1663F)
BattleGfxWaySteps:
    tdc
    tax
    stx.b gfx_work_2
    stx.b gfx_work_3
    stx.b gfx_work_10
    sec
    lda.b way_end_x
    sbc.b way_start_x
    sta.b way_difference_x
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_x+1
    bcs .L1
    inc.b gfx_work_2
.L1:
    sec
    lda.b way_end_y
    sbc.b way_start_y
    sta.b way_difference_y
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_y+1
    bcs .L2
    inc.b gfx_work_2+1
.L2:
    lda.b way_difference_x
    eor.b way_difference_x+1
    sec
    sbc.b way_difference_x+1
    sta.b way_length_x
    stz.b way_length_x+1
    lda.b way_difference_y
    eor.b way_difference_y+1
    sec
    sbc.b way_difference_y+1
    sta.b way_length_y
    stz.b way_length_y+1
    lda.b way_length_x
    cmp.b way_length_y
    bcc .L3
    sta.b division_divisor
    sta.w dash_wait
    lsr a
    sta.b gfx_work_3
    lda.b way_length_y
    rep #$20
    jsr.w BattleGfxTimes256
    sta.b dividend
    tdc
    sep #$20
    jsr.w BattleGfxDivide
    ldx.b division_quotient
    stx.w way_step_y
    ldx.w #$0100
    stx.w way_step_x
    bra .L4
.L3:
    inc.b gfx_work_10
    lda.b way_length_y
    sta.b division_divisor
    sta.w dash_wait
    lsr a
    sta.b gfx_work_3
    lda.b way_length_x
    rep #$20
    jsr.w BattleGfxTimes256
    sta.b dividend
    tdc
    sep #$20
    jsr.w BattleGfxDivide
    ldx.b division_quotient
    stx.w way_step_x
    ldx.w #$0100
    stx.w way_step_y
.L4:
    lda.b gfx_work_2
    beq .L5
    rep #$20
    lda.w way_step_x
    eor.w #$FFFF
    inc a
    sta.w way_step_x
    tdc
    sep #$20
.L5:
    lda.b gfx_work_2+1
    beq .L6
    rep #$20
    lda.w way_step_y
    eor.w #$FFFF
    inc a
    sta.w way_step_y
    tdc
    sep #$20
.L6:
    rts

; @routine C1:6671 BattleGfxWayPeak
; WHAT IT DOES: Works out a high leap: its steps, and the point in the air above the middle of the way.
; HOW: The way is done in 64 steps, so a step is the length times four, with 8 bits after the point.
; The peak is 64 dots above the middle, but not above the edge of the field. A wait of 36 frames is
; set for a partner who is to meet the leaper there.
; WAITS: no.
; Entry: the two points in the working places. Exit: nothing.
    %at($C16671, $C166F6)
BattleGfxWayPeak:
    tdc
    tax
    stx.b gfx_work_2
    stx.b gfx_work_3
    sec
    lda.b way_end_x
    sbc.b way_start_x
    sta.b way_difference_x
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_x+1
    bcs .L1
    inc.b gfx_work_2
.L1:
    sec
    lda.b way_end_y
    sbc.b way_start_y
    sta.b way_difference_y
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_y+1
    bcs .L2
    inc.b gfx_work_2+1
.L2:
    lda.b way_difference_x
    eor.b way_difference_x+1
    sec
    sbc.b way_difference_x+1
    sta.b way_length_x
    stz.b way_length_x+1
    lda.b way_difference_y
    eor.b way_difference_y+1
    sec
    sbc.b way_difference_y+1
    sta.b way_length_y
    stz.b way_length_y+1
    rep #$20
    lda.b way_length_x
    asl a
    asl a
    sta.w way_step_x
    lda.b way_length_y
    asl a
    asl a
    sta.w way_step_y
    tdc
    sep #$20
    lda.b gfx_work_2
    beq .L3
    rep #$20
    lda.w way_step_x
    eor.w #$FFFF
    inc a
    sta.w way_step_x
    tdc
    sep #$20
    lda.b way_length_x
    lsr a
    sta.b gfx_work_2
    sec
    lda.b way_start_x
    sbc.b gfx_work_2
    sta.w leap_peak_x
    bra .L4
.L3:
    lda.b way_length_x
    lsr a
    clc
    adc.b way_start_x
    sta.w leap_peak_x
.L4:
    lda.b gfx_work_2+1
    beq .L5
    rep #$20
    lda.w way_step_y
    eor.w #$FFFF
    inc a
    sta.w way_step_y
    tdc
    sep #$20
    lda.b way_length_y
    lsr a
    sta.b gfx_work_2+1
    sec
    lda.b way_start_y
    sbc.b gfx_work_2+1
    sta.w leap_peak_y
    bra .L6
.L5:
    lda.b way_length_y
    lsr a
    clc
    adc.b way_start_y
    sta.w leap_peak_y
.L6:
    sec
    lda.w leap_peak_y
    sbc.b #$40
    bcs .L7
    lda.b #$00
.L7:
    sta.w leap_peak_y
    lda.b #$24
    sta.w leap_wait
    stz.w leap_wait+1
    rts
