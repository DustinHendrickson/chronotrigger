; Drawing a four-sided shape with a window's edges, a line at a time.
; 
; The four corners stand in scratch as pairs of bytes, across and down, sorted from top to bottom. A side's
; slope is how far it goes across from line to line, in 256ths. The edges go through the work RAM port, which
; counts its address up by itself: a word store one place below the port sends the word's high byte, the
; whole part.

; @routine D1:F8EB BattleGfxSortCorners
; WHAT IT DOES: Sorts four corners from top to bottom.
; HOW: Four passes over the three neighbouring pairs. Corners of one height are exchanged each time as well.
; WAITS: no.
; Entry: the corners in scratch. Exit: nothing.
    %at($D1F8EB, $D1F8EB)
BattleGfxSortCorners:
    lda.b #$04
.L1:
    pha
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L2
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L2:
    lda.b corner_scratch+3
    cmp.b corner_scratch+5
    bcc .L3
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
.L3:
    lda.b corner_scratch+5
    cmp.b corner_scratch+7
    bcc .L4
    ldx.b corner_scratch+4
    ldy.b corner_scratch+6
    stx.b corner_scratch+6
    sty.b corner_scratch+4
.L4:
    pla
    dec a
    bne .L1
    rts

; @routine D1:F91D BattleGfxFourSlopes
; WHAT IT DOES: Works out the slopes of a four-sided shape's sides.
; HOW: From the first corner to the third, the third to the fourth, the first to the second, the second to
; the fourth. The first corner's height is kept as the line to begin on.
; WAITS: no.
; Entry: a, high byte used (0 in use); the corners in scratch. Exit: a, high byte 0; the slopes in scratch.
    %at($D1F91D, $D1F91D)
BattleGfxFourSlopes:
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSideSlope
    sty.b first_side_slope
    lda.b corner_scratch+7
    sec
    sbc.b corner_scratch+5
    sta.b slope_lines
    lda.b corner_scratch+6
    sta.b slope_end
    lda.b corner_scratch+4
    sta.b slope_start
    jsr.w BattleGfxSideSlope
    sty.b second_slope_or_wave_whole
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSideSlope
    sty.b third_side_slope
    lda.b corner_scratch+7
    sec
    sbc.b corner_scratch+3
    sta.b slope_lines
    lda.b corner_scratch+6
    sta.b slope_end
    lda.b corner_scratch+2
    sta.b slope_start
    jsr.w BattleGfxSideSlope
    sty.b gfx_scratch_00+9
    rts

; @routine D1:F972 BattleGfxSideSlope
; WHAT IT DOES: How far a side goes across on each line, in 256ths, with its sign.
; HOW: The hardware divides the way across, as the high byte, by the lines; for a way to the left the result
; is made negative.
; WAITS: only for the sixteen cycles that the division takes.
; Entry: a, high byte used (0 in use); the two places across and the number of lines in scratch. Exit: a,
; high byte 0; y, the slope.
    %at($D1F972, $D1F972)
BattleGfxSideSlope:
    lda.b slope_end
    sec
    sbc.b slope_start
    bcc .L1
    xba
    tay
    sty.w WRDIVL
    lda.b slope_lines
    sta.w WRDIVB
    tdc
    nop
    nop
    nop
    nop
    nop
    nop
    ldy.w RDDIVL
    rts
.L1:
    eor.b #$FF
    inc a
    xba
    tay
    sty.w WRDIVL
    lda.b slope_lines
    sta.w WRDIVB
    tdc
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDDIVL
    eor.w #$FFFF
    inc a
    tay
    tdc
    sep #$20
    rts

; @routine D1:F9AF BattleGfxDrawShape
; WHAT IT DOES: Draws a four-sided shape with one of the windows.
; HOW: Takes the shape's corners from the record given, sorts them and draws. The record's number is noted
; for the routine that finds the line in the table.
; WAITS: no.
; Entry: x, the record. Exit: a, high byte 0.
    %at($D1F9AF, $D1F9AF)
BattleGfxDrawShape:
    txa
    sta.w window_number
    lda.w beam_corners,x
    sta.b corner_scratch
    lda.w beam_corners+2,x
    sta.b corner_scratch+1
    lda.w beam_corners+4,x
    sta.b corner_scratch+2
    lda.w beam_corners+6,x
    sta.b corner_scratch+3
    lda.w beam_corners+8,x
    sta.b corner_scratch+4
    lda.w beam_corners+10,x
    sta.b corner_scratch+5
    lda.w beam_corners+12,x
    sta.b corner_scratch+6
    lda.w beam_corners+14,x
    sta.b corner_scratch+7
    jsr.w BattleGfxSortCorners
    phb
    tdc
    pha
    plb
    jsr.w BattleGfxFillShape
    plb
    rtl

; @routine D1:F9E7 BattleGfxFillShape
; WHAT IT DOES: Fills a four-sided shape whose corners are sorted, with the window's edges on each line.
; HOW: With a level top side it puts the upper two and the lower two from left to right and draws one
; stretch, down to the third corner. Otherwise the left one of the second and third corners is made the
; third, and three stretches follow: to the upper of the two, to the lower of them, and to the last corner,
; each time with the slopes of the sides that are there.
; WAITS: no.
; Entry: a, high byte used (0 in use); the corners in scratch. Exit: a, high byte 0.
    %at($D1F9E7, $D1F9E7)
BattleGfxFillShape:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bne .L3
    lda.b corner_scratch
    cmp.b corner_scratch+2
    bcc .L1
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L1:
    lda.b corner_scratch+4
    cmp.b corner_scratch+6
    bcc .L2
    ldx.b corner_scratch+4
    ldy.b corner_scratch+6
    stx.b corner_scratch+6
    sty.b corner_scratch+4
.L2:
    jmp.w .L6
.L3:
    lda.b corner_scratch+4
    cmp.b corner_scratch+2
    bcc .L4
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
    jmp.w .L5
.L4:
    jsr.w BattleGfxFourSlopes
    jmp.w .L9
.L5:
    jsr.w BattleGfxFourSlopes
    jmp.w .L16
.L6:
    jsr.w BattleGfxFourSlopes
    lda.b window_first_line
    jsl BattleGfxWindowLineFar
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    tax
    stx.b screen_scratch
    lda.b corner_scratch
    rep #$21
    xba
    tax
    lda.b corner_scratch+2
    and.w #$00FF
    xba
    tay
    lda.b screen_scratch
    beq .L8
    clc
.L7:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b gfx_scratch_00+9
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch
    bne .L7
    tdc
.L8:
    sep #$20
    rts
.L9:
    lda.b window_first_line
    jsl BattleGfxWindowLineFar
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    tax
    stx.b screen_scratch
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    tax
    stx.b screen_scratch+2
    lda.b corner_scratch+7
    sec
    sbc.b corner_scratch+5
    tax
    stx.b screen_scratch+4
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    lda.b screen_scratch
    beq .L11
    clc
.L10:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b third_side_slope
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch
    bne .L10
.L11:
    lda.b screen_scratch+2
    beq .L13
    clc
.L12:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b gfx_scratch_00+9
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch+2
    bne .L12
.L13:
    lda.b screen_scratch+4
    beq .L15
    clc
.L14:
    txa
    adc.b second_slope_or_wave_whole
    tax
    sta.w WMDATA-1
    tya
    adc.b gfx_scratch_00+9
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch+4
    bne .L14
    tdc
.L15:
    sep #$20
    rts
.L16:
    lda.b window_first_line
    jsl BattleGfxWindowLineFar
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    tax
    stx.b screen_scratch
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+5
    tax
    stx.b screen_scratch+2
    lda.b corner_scratch+7
    sec
    sbc.b corner_scratch+3
    tax
    stx.b screen_scratch+4
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    lda.b screen_scratch
    beq .L18
    clc
.L17:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b third_side_slope
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch
    bne .L17
.L18:
    lda.b screen_scratch+2
    beq .L20
    clc
.L19:
    txa
    adc.b second_slope_or_wave_whole
    tax
    sta.w WMDATA-1
    tya
    adc.b third_side_slope
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch+2
    bne .L19
.L20:
    lda.b screen_scratch+4
    beq .L22
    clc
.L21:
    txa
    adc.b second_slope_or_wave_whole
    tax
    sta.w WMDATA-1
    tya
    adc.b gfx_scratch_00+9
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b screen_scratch+4
    bne .L21
    tdc
.L22:
    sep #$20
    rts
