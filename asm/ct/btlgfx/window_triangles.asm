; Triangles cut out of the picture with a window. For every line of the screen the two edges of the
; triangle go into the window table, from the top corner down. Two such tables are filled by turns,
; one shown while the other is made.
; 
; The corners lie in scratch bytes, across and down for each of three, and so a word for a corner.
; The drawing keeps besides the first line, the line where one side ends and the next begins, and the
; last line; and the slopes of the two sides from the top and of the side between their ends. A slope
; is how far an edge goes for each line, in 256ths of a dot.

; @routine CD:3657 BattleGfxDrawTriangle
; WHAT IT DOES: Cuts a window to a triangle whose corners are ready.
; HOW: Brings the corners to the scratch bytes and runs on into the drawing.
; WAITS: no.
; Entry: the triangle, 0 or 1, which also is the window. Exit: 0.
    %at($CD3657, $CD3657)
BattleGfxDrawTriangle:
    tax
    sta.w window_number
    stz.w corner_scratch_clear
    lda.w triangle_corners,x
    sta.b corner_scratch
    lda.w triangle_corners+2,x
    sta.b corner_scratch+1
    lda.w triangle_corners+4,x
    sta.b corner_scratch+2
    lda.w triangle_corners+6,x
    sta.b corner_scratch+3
    lda.w triangle_corners+8,x
    sta.b corner_scratch+4
    lda.w triangle_corners+10,x
    sta.b corner_scratch+5

; @routine CD:367C BattleGfxDrawTriangleCorners
; WHAT IT DOES: Cuts a window to a triangle whose corners lie in the scratch bytes.
; HOW: Turns the data bank to the hardware for the drawing.
; WAITS: no.
; Entry: the corners and the window's number in work RAM. Exit: 0.
    %at($CD367C, $CD367C)
BattleGfxDrawTriangleCorners:
    phb
    tdc
    pha
    plb
    jsr.w BattleGfxTriangleLines
    plb
    rts

; @routine CD:3685 BattleGfxTriangleLines
; WHAT IT DOES: Puts the edges of a triangle into the window table, line by line.
; HOW: The corners are sorted from top to bottom. A triangle with a level top or bottom has two sloping
; sides all the way; any other changes to its third side at the middle corner, on the left or on the
; right. Lines above and below the triangle are left as they are.
; WAITS: no; the hardware's divisions are given their time.
; Entry: only the high byte of the accumulator, which is 0; it goes into the first slope. Exit: 0.
    %at($CD3685, $CD3685)
BattleGfxTriangleLines:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L1
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L1:
    lda.b corner_scratch+3
    cmp.b corner_scratch+5
    bcc .L2
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
.L2:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L3
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L3:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bne .L5
    lda.b corner_scratch
    cmp.b corner_scratch+2
    bcc .L4
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L4:
    jmp.w .L10
.L5:
    lda.b corner_scratch+2
    cmp.b corner_scratch+4
    bcc .L6
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
.L6:
    lda.b corner_scratch+3
    cmp.b corner_scratch+5
    bne .L7
    jmp.w .L11
.L7:
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sta.b gfx_scratch_00
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    cmp.b gfx_scratch_00
    bne .L8
    ldy.b first_side_slope
    cpy.b second_slope_or_wave_whole
    bcc .L8
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
    ldx.b first_side_slope
    ldy.b second_slope_or_wave_whole
    stx.b second_slope_or_wave_whole
    sty.b first_side_slope
.L8:
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    bcc .L9
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch+2
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b third_side_slope
    lda.b corner_scratch+3
    sta.b window_middle_line
    lda.b corner_scratch+5
    sta.b window_last_line
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L12
.L9:
    eor.b #$FF
    inc a
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch+4
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b third_side_slope
    lda.b corner_scratch+5
    sta.b window_middle_line
    lda.b corner_scratch+3
    sta.b window_last_line
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L17
.L10:
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch+2
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+5
    sta.b window_middle_line
    sta.b window_last_line
    rep #$20
    lda.b corner_scratch
    and.w #$00FF
    xba
    tax
    lda.b corner_scratch+2
    and.w #$00FF
    xba
    tay
    tdc
    sep #$20
    jmp.w .L12
.L11:
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+5
    sta.b window_last_line
    sta.b window_middle_line
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L12
.L12:
    lda.b window_first_line
    jsr.w BattleGfxWindowLine
    lda.b window_middle_line
    sec
    sbc.b window_first_line
    beq .L14
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L13:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b second_slope_or_wave_whole
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b window_lines_left
    bne .L13
    tdc
    sep #$20
.L14:
    lda.b window_last_line
    sec
    sbc.b window_middle_line
    beq .L16
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L15:
    txa
    adc.b third_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b second_slope_or_wave_whole
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b window_lines_left
    bne .L15
    tdc
    sep #$20
.L16:
    rts
.L17:
    lda.b window_first_line
    jsr.w BattleGfxWindowLine
    lda.b window_middle_line
    sec
    sbc.b window_first_line
    beq .L19
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L18:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b second_slope_or_wave_whole
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b window_lines_left
    bne .L18
    tdc
    sep #$20
.L19:
    lda.b window_last_line
    sec
    sbc.b window_middle_line
    beq .L21
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L20:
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
    dec.b window_lines_left
    bne .L20
    tdc
    sep #$20
.L21:
    rts

; @routine CD:38B2 BattleGfxWindowLineFar
; WHAT IT DOES: Sets the port into work RAM to a line of the window table, for callers in other banks.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: the line. Exit: 0 in the high byte.
    %at($CD38B2, $CD38B2)
BattleGfxWindowLineFar:
    jsr.w BattleGfxWindowLine
    rtl

; @routine CD:38B6 BattleGfxWindowLine
; WHAT IT DOES: Sets the port into work RAM to a line of the window table that is made in this frame.
; HOW: Four bytes a line, two for each window.
; WAITS: no.
; Entry: the line; the window's number in work RAM. Exit: 0 in the high byte.
    %at($CD38B6, $CD38B6)
BattleGfxWindowLine:
    phx
    rep #$20
    asl a
    asl a
    sta.b screen_scratch
    lda.b battle_frame_count
    and.w #$0001
    asl a
    sta.b screen_scratch+2
    lda.l window_number
    and.w #$0001
    clc
    adc.b screen_scratch+2
    asl a
    tax
    lda.l line_table_places,x
    clc
    adc.b screen_scratch
    sta.w WMADDL
    tdc
    sep #$20
    lda.b #$7E
    sta.w WMADDH
    plx
    rts

; @routine CD:38E5 BattleGfxSlope
; WHAT IT DOES: Works out a slope: a difference of two bytes over a third, times 256.
; HOW: The hardware divides; a negative difference is divided as a positive one, and the result
; negated. The high byte of the accumulator comes in as the fraction of the difference; it is 0.
; WAITS: for the division, with a row of instructions that do nothing.
; Entry: only the high byte of the accumulator; the end, the start and the divisor in scratch
; bytes. Exit: 1 for a negative slope and 0 otherwise, and the slope.
    %at($CD38E5, $CD38E5)
BattleGfxSlope:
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
    lda.b #$01
    rts

; @routine CD:3924 BattleGfxDrawFallingBeam
; WHAT IT DOES: Cuts a window to a beam that comes from the top of the screen and ends between two
; points.
; HOW: Takes the corners of a triangle, of which the drawing uses two, and turns the data bank to the
; hardware for it.
; WAITS: no.
; Entry: the triangle, 0 or 1, which also is the window. Exit: 0.
    %at($CD3924, $CD3924)
BattleGfxDrawFallingBeam:
    tax
    sta.w window_number
    stz.w corner_scratch_clear
    lda.w triangle_corners,x
    sta.b corner_scratch
    lda.w triangle_corners+2,x
    sta.b corner_scratch+1
    lda.w triangle_corners+4,x
    sta.b corner_scratch+2
    lda.w triangle_corners+6,x
    sta.b corner_scratch+3
    lda.w triangle_corners+8,x
    sta.b corner_scratch+4
    lda.w triangle_corners+10,x
    sta.b corner_scratch+5
    phb
    tdc
    pha
    plb
    jsr.w BattleGfxFallingBeamLines
    plb
    rts

; @routine CD:3952 BattleGfxFallingBeamLines
; WHAT IT DOES: Puts the edges of a beam into the window table: straight down to the higher of two
; points, and from there narrowing to the lower.
; HOW: A third corner is put above the lower point at the height of the higher one, so the triangle
; below has a level top. The lines above it get the edges of that top. The code for other triangles
; is still there but, with this third corner, is not reached.
; WAITS: no; the hardware's divisions are given their time.
; Entry: only the high byte of the accumulator, which is 0; it goes into the first slope. Exit: 0.
    %at($CD3952, $CD3952)
BattleGfxFallingBeamLines:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L1
    lda.b corner_scratch+3
    sta.b corner_scratch+5
    lda.b corner_scratch
    sta.b corner_scratch+4
    bra .L2
.L1:
    lda.b corner_scratch+1
    sta.b corner_scratch+5
    lda.b corner_scratch+2
    sta.b corner_scratch+4
.L2:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L3
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L3:
    lda.b corner_scratch+3
    cmp.b corner_scratch+5
    bcc .L4
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
.L4:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bcc .L5
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L5:
    lda.b corner_scratch+1
    cmp.b corner_scratch+3
    bne .L7
    lda.b corner_scratch
    cmp.b corner_scratch+2
    bcc .L6
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    stx.b corner_scratch+2
    sty.b corner_scratch
.L6:
    jmp.w .L11
.L7:
    lda.b corner_scratch+2
    cmp.b corner_scratch+4
    bcc .L8
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
.L8:
    lda.b corner_scratch+3
    cmp.b corner_scratch+5
    bne .L9
    jmp.w .L12
.L9:
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sta.b gfx_scratch_00
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    cmp.b gfx_scratch_00
    bne .L10
    ldy.b first_side_slope
    cpy.b second_slope_or_wave_whole
    bcc .L10
    ldx.b corner_scratch+2
    ldy.b corner_scratch+4
    stx.b corner_scratch+4
    sty.b corner_scratch+2
    ldx.b first_side_slope
    ldy.b second_slope_or_wave_whole
    stx.b second_slope_or_wave_whole
    sty.b first_side_slope
.L10:
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch+2
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b third_side_slope
    lda.b corner_scratch+3
    sta.b window_middle_line
    lda.b corner_scratch+5
    sta.b window_last_line
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L13
.L11:
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+3
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch+2
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+5
    sta.b window_middle_line
    sta.b window_last_line
    rep #$20
    lda.b corner_scratch
    and.w #$00FF
    xba
    tax
    lda.b corner_scratch+2
    and.w #$00FF
    xba
    tay
    tdc
    sep #$20
    jmp.w .L13
.L12:
    lda.b corner_scratch+3
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+2
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b first_side_slope
    lda.b corner_scratch+5
    sec
    sbc.b corner_scratch+1
    sta.b slope_lines
    lda.b corner_scratch+4
    sta.b slope_end
    lda.b corner_scratch
    sta.b slope_start
    jsr.w BattleGfxSlope
    sty.b second_slope_or_wave_whole
    lda.b corner_scratch+1
    sta.b window_first_line
    lda.b corner_scratch+5
    sta.b window_last_line
    sta.b window_middle_line
    lda.b corner_scratch
    rep #$20
    xba
    tax
    tay
    tdc
    sep #$20
    jmp.w .L13
.L13:
    lda.b window_first_line
    jsr.w BattleGfxBeamAbove
    lda.b window_middle_line
    sec
    sbc.b window_first_line
    beq .L15
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L14:
    txa
    adc.b first_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b second_slope_or_wave_whole
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b window_lines_left
    bne .L14
    tdc
    sep #$20
.L15:
    lda.b window_last_line
    sec
    sbc.b window_middle_line
    beq .L17
    sta.b window_lines_left
    stz.b wave_sine
    rep #$21
.L16:
    txa
    adc.b third_side_slope
    tax
    sta.w WMDATA-1
    tya
    adc.b second_slope_or_wave_whole
    tay
    sta.w WMDATA-1
    lda.w WMDATA-1
    lda.w WMDATA-1
    dec.b window_lines_left
    bne .L16
    tdc
    sep #$20
.L17:
    rts

; @routine CD:3B10 BattleGfxBeamAbove
; WHAT IT DOES: Gives all lines above a height the same two edges in the window table, and leaves the
; port into work RAM at the next line.
; HOW: The port goes on by 1 at each access, so the two bytes of the other window are passed over by
; reading them.
; WAITS: no.
; Entry: the number of lines, the left and the right edge in 256ths of a dot. Exit: 0.
    %at($CD3B10, $CD3B10)
BattleGfxBeamAbove:
    phx
    sta.b screen_scratch
    rep #$20
    lda.b battle_frame_count
    and.w #$0001
    asl a
    sta.b screen_scratch+2
    lda.l window_number
    and.w #$0001
    clc
    adc.b screen_scratch+2
    asl a
    tax
    lda.l line_table_places,x
    sta.w WMADDL
    tdc
    sep #$20
    lda.b #$7E
    sta.w WMADDH
    plx
    lda.b screen_scratch
    beq .L2
    stx.b screen_scratch+2
    sty.b screen_scratch+4
    phx
    phy
    sep #$10
    ldy.b screen_scratch+5
    ldx.b screen_scratch+3
.L1:
    stx.w WMDATA
    sty.w WMDATA
    lda.w WMDATA
    lda.w WMDATA
    dec.b screen_scratch
    bne .L1
    rep #$10
    ply
    plx
    tdc
.L2:
    rts
