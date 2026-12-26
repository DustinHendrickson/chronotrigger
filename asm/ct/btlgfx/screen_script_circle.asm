; Full-screen effects of battle, script opcodes: the circles that windows are cut to. There are two,
; each with a middle, a radius and a style; the bytes of the two lie side by side, so the number of
; the circle, 0 or 1, is added to every place.
; 
; A circle is drawn in two halves of its lines. First the edges of all lines from the middle to the
; rim are worked out, then they are copied to the lines of the window table the effect shows. That
; table is there twice, for odd and even frames.

; @routine CD:182A BattleGfxScreenRadiusFromVariable
; WHAT IT DOES: Screen script opcode: gives a circle the radius an animation script counts up.
; HOW: The operand is the circle; the radius is the last of the shared variables.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD182A, $CD182A)
BattleGfxScreenRadiusFromVariable:
    lda.b [screen_script_pointer]
    tax
    lda.w script_variables+15
    sta.w circle_radius,x
    rts

; @routine CD:1A8B BattleGfxScreenCircleShrink
; WHAT IT DOES: Screen script opcode: makes a circle smaller, down to nothing.
; HOW: The operand is the circle; the step is one of the shared variables.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 where the radius stopped at 0.
    %at($CD1A8B, $CD1A8B)
BattleGfxScreenCircleShrink:
    lda.b [screen_script_pointer]
    tax
    lda.w circle_radius,x
    sec
    sbc.w script_variables+9
    bcs .L1
    tdc
.L1:
    sta.w circle_radius,x
    rts

; @routine CD:1A9C BattleGfxScreenCircleGrow
; WHAT IT DOES: Screen script opcode: makes a circle larger, up to its full radius.
; HOW: The operand is the circle; the step and the full radius are shared variables.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD1A9C, $CD1A9C)
BattleGfxScreenCircleGrow:
    lda.b [screen_script_pointer]
    tax
    lda.w circle_radius,x
    clc
    adc.w script_variables+12
    cmp.w script_variables+14
    bcc .L1
    lda.w script_variables+14
.L1:
    sta.w circle_radius,x
    rts

; @routine CD:1E36 BattleGfxScreenCircleStyle
; WHAT IT DOES: Screen script opcode: chooses how a circle is drawn.
; HOW: The operand's upper half is the style, its lowest bit the circle.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD1E36, $CD1E36)
BattleGfxScreenCircleStyle:
    lda.b [screen_script_pointer]
    and.b #$01
    tax
    lda.b [screen_script_pointer]
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w circle_style,x
    rts

; @routine CD:1F53 BattleGfxScreenDrawSquare
; WHAT IT DOES: Screen script opcode: draws a square window with a circle's middle and radius.
; HOW: The operand is the circle. All lines get the same two edges, which stop at the edges of the
; screen; the copying is that of a plain circle. With a radius of 0 nothing is drawn. Whatever the
; operand, the copying takes the first circle's place on the screen.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 once it is drawn.
    %at($CD1F53, $CD1F53)
BattleGfxScreenDrawSquare:
    lda.b [screen_script_pointer]
    tax
    lda.w circle_x,x
    sta.b screen_scratch+4
    lda.w circle_radius,x
    sta.b screen_scratch
    sta.b screen_scratch+1
    lda.b screen_scratch+4
    sec
    sbc.b screen_scratch
    bcs .L1
    tdc
.L1:
    sta.b screen_scratch
    lda.b screen_scratch+1
    clc
    adc.b screen_scratch+4
    bcc .L2
    lda.b #$FF
.L2:
    sta.b screen_scratch+1
    lda.w circle_radius,x
    beq .L4
    rep #$20
    asl a
    sta.b screen_scratch+2
    tdc
    tax
    ldy.w #$00FE
    lda.b screen_scratch
.L3:
    sta.w circle_edges_below,x
    sta.w circle_edges_above,y
    inx
    inx
    dey
    dey
    cpx.b screen_scratch+2
    bne .L3
    tdc
    sep #$20
    stz.w circle_number
    jsr.w BattleGfxCopyCircle
.L4:
    rts

; @routine CD:24F3 BattleGfxScreenCircleOnTarget
; WHAT IT DOES: Screen script opcode: puts a circle's middle on one of the points of the action.
; HOW: The operand is the point, and its top bit chooses the circle. The first two points are kept on
; the screen before that.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD24F3, $CD24F3)
BattleGfxScreenCircleOnTarget:
    jsr.w BattleGfxKeepFirstPairOnScreen
    lda.b [screen_script_pointer]
    asl a
    tay
    lda.b [screen_script_pointer]
    bmi .L1
    lda.w action_points,y
    sta.w circle_x
    lda.w action_points+1,y
    sta.w circle_y
    rts
.L1:
    lda.w action_points,y
    sta.w circle_x+1
    lda.w action_points+1,y
    sta.w circle_y+1
    rts

; @routine CD:2FB7 BattleGfxScreenDrawCircle
; WHAT IT DOES: Screen script opcode: draws a circle in its style.
; HOW: The operand is the circle.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 once it is drawn.
    %at($CD2FB7, $CD2FB7)
BattleGfxScreenDrawCircle:
    lda.b [screen_script_pointer]
    jmp.w BattleGfxDrawCircle

; @routine CD:2FBC BattleGfxScreenCircleMove
; WHAT IT DOES: Screen script opcode: moves a circle and changes its radius.
; HOW: Operands: the circle; numbers to add to its middle across and down and to its radius. The
; middle stays above line 212.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD2FBC, $CD2FBC)
BattleGfxScreenCircleMove:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.w circle_x,x
    clc
    adc.b [screen_script_pointer],y
    sta.w circle_x,x
    iny
    lda.w circle_y,x
    clc
    adc.b [screen_script_pointer],y
    cmp.b #$D3
    bcc .L1
    lda.b #$D3
.L1:
    sta.w circle_y,x
    iny
    lda.w circle_radius,x
    clc
    adc.b [screen_script_pointer],y
    sta.w circle_radius,x
    ldy.b screen_script_pointer
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:2FED BattleGfxScreenCircleSet
; WHAT IT DOES: Screen script opcode: sets a circle.
; HOW: Operands: the style in the upper half and the circle in the lowest bit, the middle across and
; down, the radius.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD2FED, $CD2FED)
BattleGfxScreenCircleSet:
    lda.b [screen_script_pointer]
    and.b #$01
    tax
    lda.b [screen_script_pointer]
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w circle_style,x
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w circle_x,x
    iny
    lda.b [screen_script_pointer],y
    sta.w circle_y,x
    iny
    lda.b [screen_script_pointer],y
    sta.w circle_radius,x
    ldy.b screen_script_pointer
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:3189 BattleGfxDrawCircle
; WHAT IT DOES: Draws one of the two circles in its style.
; HOW: The half widths of its lines are worked out first; the style is the index of the routine that
; goes on from there. A circle without a radius is not drawn.
; WAITS: no.
; Entry: the circle in the low byte. Exit: the same high byte, or 0 once it is drawn.
    %at($CD3189, $CD3189)
BattleGfxDrawCircle:
    sta.w circle_number
    jsr.w BattleGfxCircleWidths
    bcc .L1
    lda.w circle_number
    tax
    lda.w circle_style,x
    asl a
    tax
    jmp.w (BattleGfxDrawCircleStyle,x)
.L1:
    rts

; @routine CD:31AA BattleGfxCircleWidths
; WHAT IT DOES: Works out how far a circle reaches to each side on every line up to an eighth of the
; circle.
; HOW: Goes from the middle line outwards with whole numbers only: an error term says when the width
; must drop by 1. It stops where the line is as far from the middle as the width. The port into work
; RAM is then set to the place of the edges for the lower half of the circle.
; WAITS: no.
; Entry: only the high byte of the accumulator; the circle in work RAM. Exit: 0 in the high byte and
; true, or false for a radius of 0. The number of lines is in a scratch byte.
    %at($CD31AA, $CD31AA)
BattleGfxCircleWidths:
    lda.w circle_number
    tax
    lda.w circle_radius,x
    and.b #$7F
    bne .L1
    clc
    rts
.L1:
    sep #$10
    sta.b screen_scratch+4
    tax
    stz.b screen_scratch+12
    tdc
    tay
    dec a
.L2:
    sta.b screen_scratch+2
    txa
    cmp.b screen_scratch+12
    bcc .L3
    sta.w circle_widths,y
    iny
    lda.b screen_scratch+12
    asl a
    eor.b #$FF
    clc
    adc.b screen_scratch+4
    sta.b screen_scratch+4
    inc.b screen_scratch+12
    cmp.b screen_scratch+2
    bcc .L2
    dex
    txa
    asl a
    clc
    adc.b screen_scratch+4
    sta.b screen_scratch+4
    bra .L2
.L3:
    sty.b screen_scratch+2
    lda.b #$00
    sta.l WMADDL
    lda.b #$BA
    sta.l WMADDM
    lda.b #$7E
    sta.l WMADDH
    rep #$10
    sec
    rts

; @routine CD:31FE BattleGfxCircleEdges
; WHAT IT DOES: Works out the left and right edge of every line of a circle.
; HOW: The lines above the middle go downwards in one buffer, those below it upwards in the next.
; WAITS: no.
; Entry: nothing; the circle and its widths in work RAM. Exit: 0.
    %at($CD31FE, $CD31FE)
BattleGfxCircleEdges:
    sep #$10
    tdc
    tay
    lda.w circle_number
    tax
    lda.w circle_x,x
    sta.b screen_scratch+6
    sta.b screen_scratch+8
    ldx.b #$FE
.L1:
    lda.b screen_scratch+6
    sec
    sbc.w circle_widths,y
    bcs .L2
    tdc
.L2:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.w circle_widths,y
    clc
    adc.b screen_scratch+8
    bcc .L3
    lda.b #$FF
.L3:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    dex
    dex
    iny
    cpy.b screen_scratch+2
    bne .L1
    tdc
    sta.w circle_widths,y
    dey
    lda.w circle_widths,y
    dec a
    sta.b screen_scratch+2
.L4:
    lda.w circle_widths,y
    cmp.w circle_width_before,y
    beq .L7
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+2
    bcs .L5
    tdc
.L5:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.b screen_scratch+2
    clc
    adc.b screen_scratch+8
    bcc .L6
    lda.b #$FF
.L6:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    dex
    dex
.L7:
    dec.b screen_scratch+2
    dey
    bne .L4
    rep #$10
    rts

; @routine CD:3273 BattleGfxFlatCircleEdges
; WHAT IT DOES: Works out the edges of a circle whose lower half is only half as high.
; HOW: As for a round one, but every other line is not put into the lower half's buffer.
; WAITS: no.
; Entry: nothing; the circle and its widths in work RAM. Exit: 0.
    %at($CD3273, $CD3273)
BattleGfxFlatCircleEdges:
    sep #$10
    tdc
    tay
    lda.w circle_number
    tax
    lda.w circle_x,x
    sta.b screen_scratch+6
    sta.b screen_scratch+8
    ldx.b #$FE
    lda.b #$FF
    sta.b screen_scratch+10
.L1:
    inc.b screen_scratch+10
    lda.b screen_scratch+10
    and.b #$01
    bne .L4
    lda.b screen_scratch+6
    sec
    sbc.w circle_widths,y
    bcs .L2
    tdc
.L2:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.w circle_widths,y
    clc
    adc.b screen_scratch+8
    bcc .L3
    lda.b #$FF
.L3:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    dex
    dex
    iny
    cpy.b screen_scratch+2
    bne .L1
    bra .L7
.L4:
    lda.b screen_scratch+6
    sec
    sbc.w circle_widths,y
    bcs .L5
    tdc
.L5:
    sta.w circle_edges_above,x
    lda.w circle_widths,y
    clc
    adc.b screen_scratch+8
    bcc .L6
    lda.b #$FF
.L6:
    sta.w circle_edges_above+1,x
    dex
    dex
    iny
    cpy.b screen_scratch+2
    bne .L1
.L7:
    tdc
    sta.w circle_widths,y
    dey
    lda.w circle_widths,y
    dec a
    sta.b screen_scratch+2
.L8:
    lda.w circle_widths,y
    cmp.w circle_width_before,y
    beq .L15
    inc.b screen_scratch+10
    lda.b screen_scratch+10
    and.b #$01
    bne .L11
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+2
    bcs .L9
    tdc
.L9:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.b screen_scratch+2
    clc
    adc.b screen_scratch+8
    bcc .L10
    lda.b #$FF
.L10:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    bra .L14
.L11:
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+2
    bcs .L12
    tdc
.L12:
    sta.w circle_edges_above,x
    lda.b screen_scratch+2
    clc
    adc.b screen_scratch+8
    bcc .L13
    lda.b #$FF
.L13:
    sta.w circle_edges_above+1,x
.L14:
    dex
    dex
.L15:
    dec.b screen_scratch+2
    dey
    bne .L8
    rep #$10
    rts

; @routine CD:3337 BattleGfxWideCircleEdges
; WHAT IT DOES: Works out the edges of an ellipse that is twice as wide as it is high.
; HOW: As for a round one, with every width doubled.
; WAITS: no.
; Entry: nothing; the circle and its widths in work RAM. Exit: 0.
    %at($CD3337, $CD3337)
BattleGfxWideCircleEdges:
    sep #$10
    tdc
    tay
    lda.w circle_number
    tax
    lda.w circle_x,x
    sta.b screen_scratch+6
    sta.b screen_scratch+8
    ldx.b #$FE
.L1:
    lda.w circle_widths,y
    asl a
    sta.b screen_scratch+12
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+12
    bcs .L2
    tdc
.L2:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.b screen_scratch+12
    clc
    adc.b screen_scratch+8
    bcc .L3
    lda.b #$FF
.L3:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    dex
    dex
    iny
    cpy.b screen_scratch+2
    bne .L1
    tdc
    sta.w circle_widths,y
    dey
    lda.w circle_widths,y
    dec a
    sta.b screen_scratch+2
.L4:
    lda.w circle_widths,y
    cmp.w circle_width_before,y
    beq .L7
    lda.b screen_scratch+2
    asl a
    sta.b screen_scratch+12
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+12
    bcs .L5
    tdc
.L5:
    sta.w circle_edges_above,x
    sta.l WMDATA
    lda.b screen_scratch+12
    clc
    adc.b screen_scratch+8
    bcc .L6
    lda.b #$FF
.L6:
    sta.w circle_edges_above+1,x
    sta.l WMDATA
    dex
    dex
.L7:
    dec.b screen_scratch+2
    dey
    bne .L4
    rep #$10
    rts

; @routine CD:33B5 BattleGfxCircleStyleRound
; WHAT IT DOES: Circle style 0: a plain circle.
; HOW: Its edges, then the copy with one entry of the window table for each line of the circle.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33B5, $CD33B5)
BattleGfxCircleStyleRound:
    jsr.w BattleGfxCircleEdges
    jmp.w BattleGfxCopyCircle

; @routine CD:33BB BattleGfxCircleStyleFlat
; WHAT IT DOES: Circle style 1: a circle with a flat lower half.
; HOW: The edges with the lower half thinned out, and the copy for it.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33BB, $CD33BB)
BattleGfxCircleStyleFlat:
    jsr.w BattleGfxFlatCircleEdges
    jmp.w BattleGfxCopyFlatCircle

; @routine CD:33C1 BattleGfxCircleStyleColumn
; WHAT IT DOES: Circle style 2: a column of light, straight down from the top of the screen, with a
; rounded foot.
; HOW: The edges of the flat circle; the copy puts the widest line on everything above the middle.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33C1, $CD33C1)
BattleGfxCircleStyleColumn:
    jsr.w BattleGfxFlatCircleEdges
    jmp.w BattleGfxCopyColumn

; @routine CD:33C7 BattleGfxCircleStyleTall
; WHAT IT DOES: Circle style 3: an ellipse twice as high as a circle of the same width.
; HOW: The edges of a plain circle, copied to two entries of the window table each.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33C7, $CD33C7)
BattleGfxCircleStyleTall:
    jsr.w BattleGfxCircleEdges
    jmp.w BattleGfxCopyTallCircle

; @routine CD:33CD BattleGfxCircleStyleWide
; WHAT IT DOES: Circle style 4: an ellipse twice as wide as a circle of the same height.
; HOW: The doubled edges, copied as for a plain circle.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33CD, $CD33CD)
BattleGfxCircleStyleWide:
    jsr.w BattleGfxWideCircleEdges
    jmp.w BattleGfxCopyCircle

; @routine CD:33D3 BattleGfxCircleStyleLarge
; WHAT IT DOES: Circle style 5: a circle of twice the size, made of coarser steps.
; HOW: The doubled edges, copied to two entries of the window table each.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD33D3, $CD33D3)
BattleGfxCircleStyleLarge:
    jsr.w BattleGfxWideCircleEdges
    jmp.w BattleGfxCopyTallCircle

; @routine CD:33D9 BattleGfxCopyTallCircle
; WHAT IT DOES: Copies the edges of a circle to the window table, each to two entries.
; HOW: Works out the range that lies on the screen, then copies it to the table that is not shown in
; this frame.
; WAITS: no.
; Entry: only the high byte of the accumulator, which is 0. Exit: 0.
    %at($CD33D9, $CD33D9)
BattleGfxCopyTallCircle:
    lda.w circle_number
    tax
    lda.w circle_radius,x
    tay
    sty.b screen_scratch
    lda.w circle_y,x
    tay
    sty.b screen_scratch+2
    rep #$20
    lda.w #$0080
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+4
    lda.w #$0080
    clc
    adc.b screen_scratch
    sta.b screen_scratch+6
    asl.b screen_scratch
    lda.b screen_scratch+2
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+10
    bpl .L1
    eor.w #$FFFF
    inc a
    lsr a
    sta.b screen_scratch+12
    lda.b screen_scratch+4
    clc
    adc.b screen_scratch+12
    sta.b screen_scratch+4
    stz.b screen_scratch+10
.L1:
    lda.b screen_scratch
    clc
    adc.b screen_scratch+2
    cmp.w #$00DE
    bcc .L2
    sec
    sbc.w #$00DE
    sta.b screen_scratch
    lsr.b screen_scratch
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+6
.L2:
    lda.b screen_scratch+4
    asl a
    tay
    asl.b screen_scratch+6
    lda.w circle_number
    and.w #$0001
    asl a
    sta.b screen_scratch
    lda.b screen_scratch+10
    asl a
    asl a
    clc
    adc.b screen_scratch
    tax
    lda.b battle_frame_count
    and.w #$0001
    beq .L4
.L3:
    lda.w circle_edges_above,y
    sta.w line_table_two,x
    sta.w line_table_two+4,x
    iny
    iny
    txa
    clc
    adc.w #$0008
    tax
    cpy.b screen_scratch+6
    bne .L3
    bra .L5
.L4:
    lda.w circle_edges_above,y
    sta.w line_table_one,x
    sta.w line_table_one+4,x
    iny
    iny
    txa
    clc
    adc.w #$0008
    tax
    cpy.b screen_scratch+6
    bne .L4
.L5:
    tdc
    sep #$20
    rts

; @routine CD:347D BattleGfxCopyColumn
; WHAT IT DOES: Copies the edges of a circle with a flat lower half, and carries its widest line up to
; the top of the screen.
; HOW: The circle first, then everything above its middle line is written over. A middle on the top
; line would write the whole 64 KB; the scripts do not ask for it.
; WAITS: no.
; Entry: only the high byte of the accumulator, which is 0. Exit: 0.
    %at($CD347D, $CD347D)
BattleGfxCopyColumn:
    lda.w circle_number
    tax
    lda.w circle_radius,x
    tay
    sty.b screen_scratch
    lda.w circle_y,x
    tay
    sty.b screen_scratch+2
    rep #$20
    lda.w #$0080
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+4
    lda.b screen_scratch
    lsr a
    clc
    adc.w #$0080
    sta.b screen_scratch+6
    lda.b screen_scratch+2
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+10
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b screen_scratch+12
    lda.b screen_scratch+4
    clc
    adc.b screen_scratch+12
    sta.b screen_scratch+4
    stz.b screen_scratch+10
.L1:
    lda.b screen_scratch
    lsr a
    clc
    adc.b screen_scratch
    clc
    adc.b screen_scratch+10
    cmp.w #$00DE
    bcc .L2
    sec
    sbc.w #$00DE
    sta.b screen_scratch
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+6
.L2:
    lda.b screen_scratch+4
    asl a
    tay
    asl.b screen_scratch+6
    lda.w circle_number
    and.w #$0001
    asl a
    sta.b screen_scratch
    lda.b screen_scratch+10
    asl a
    asl a
    clc
    adc.b screen_scratch
    tax
    cpy.b screen_scratch+6
    beq .L3
    jsr.w BattleGfxCopyEdges
.L3:
    lda.b screen_scratch+2
    asl a
    asl a
    sta.b screen_scratch
    lda.w circle_number
    and.w #$0001
    asl a
    tax
    clc
    adc.b screen_scratch
    sta.b screen_scratch
    lda.b battle_frame_count
    and.w #$0001
    beq .L5
    lda.w circle_edges_below
.L4:
    sta.w line_table_two,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L4
    bra .L7
.L5:
    lda.w circle_edges_below
.L6:
    sta.w line_table_one,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L6
.L7:
    tdc
    sep #$20
    rts

; @routine CD:352D BattleGfxCopyFlatCircle
; WHAT IT DOES: Copies the edges of a circle with a flat lower half to the window table.
; HOW: Works out the range that lies on the screen; nothing is copied if it is empty.
; WAITS: no.
; Entry: only the high byte of the accumulator, which is 0. Exit: 0.
    %at($CD352D, $CD352D)
BattleGfxCopyFlatCircle:
    lda.w circle_number
    tax
    lda.w circle_radius,x
    tay
    sty.b screen_scratch
    lda.w circle_y,x
    tay
    sty.b screen_scratch+2
    rep #$20
    lda.w #$0080
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+4
    lda.b screen_scratch
    lsr a
    clc
    adc.w #$0080
    sta.b screen_scratch+6
    lda.b screen_scratch+2
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+10
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b screen_scratch+12
    lda.b screen_scratch+4
    clc
    adc.b screen_scratch+12
    sta.b screen_scratch+4
    stz.b screen_scratch+10
.L1:
    lda.b screen_scratch
    lsr a
    clc
    adc.b screen_scratch
    clc
    adc.b screen_scratch+10
    cmp.w #$00DE
    bcc .L2
    sec
    sbc.w #$00DE
    sta.b screen_scratch
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+6
.L2:
    lda.b screen_scratch+4
    asl a
    tay
    asl.b screen_scratch+6
    lda.w circle_number
    and.w #$0001
    asl a
    sta.b screen_scratch
    lda.b screen_scratch+10
    asl a
    asl a
    clc
    adc.b screen_scratch
    tax
    cpy.b screen_scratch+6
    beq .L3
    jsr.w BattleGfxCopyEdges
.L3:
    tdc
    sep #$20
    rts

; @routine CD:35A5 BattleGfxCopyCircle
; WHAT IT DOES: Copies the edges of a circle or square to the window table, one entry a line.
; HOW: Works out the range that lies on the screen, and copies it.
; WAITS: no.
; Entry: only the high byte of the accumulator, which is 0. Exit: 0.
    %at($CD35A5, $CD35A5)
BattleGfxCopyCircle:
    lda.w circle_number
    tax
    lda.w circle_radius,x
    tay
    sty.b screen_scratch
    lda.w circle_y,x
    tay
    sty.b screen_scratch+2
    rep #$20
    lda.w #$0080
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+4
    lda.w #$0080
    clc
    adc.b screen_scratch
    sta.b screen_scratch+6
    lda.b screen_scratch+2
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+10
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b screen_scratch+12
    lda.b screen_scratch+4
    clc
    adc.b screen_scratch+12
    sta.b screen_scratch+4
    stz.b screen_scratch+10
.L1:
    asl.b screen_scratch
    lda.b screen_scratch
    clc
    adc.b screen_scratch+10
    cmp.w #$00DE
    bcc .L2
    sec
    sbc.w #$00DE
    sta.b screen_scratch
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+6
.L2:
    lda.b screen_scratch+4
    asl a
    tay
    asl.b screen_scratch+6
    lda.w circle_number
    and.w #$0001
    asl a
    sta.b screen_scratch
    lda.b screen_scratch+10
    asl a
    asl a
    clc
    adc.b screen_scratch
    tax
    jsr.w BattleGfxCopyEdges
    tdc
    sep #$20
    rts

; @routine CD:3616 BattleGfxCopyEdges
; WHAT IT DOES: Copies a run of edges to the window table that is not shown in this frame.
; HOW: The copying is one long row of moves without a loop, 6 bytes of code for each. The number of
; edges decides where it is entered: that many moves before its end.
; WAITS: no.
; Entry: the offset in the window table, the offset of the first edge; the offset behind the last in
; work RAM. Exit: nothing.
    %at($CD3616, $CD3616)
BattleGfxCopyEdges:
    sty.b screen_scratch
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch
    sta.b screen_scratch+6
    asl a
    clc
    adc.b screen_scratch+6
    sta.b screen_scratch+6
    lda.w #$E7C7
    sec
    sbc.b screen_scratch+6
    sta.b screen_scratch+6
    lda.b battle_frame_count
    and.w #$0001
    beq .L1
    tya
    clc
    adc.w #$B900
    tay
    txa
    clc
    adc.w #$C4E1
    tax
    jsl BattleGfxSpreadEdgesFar
    bra .L2
.L1:
    tya
    clc
    adc.w #$B900
    tay
    txa
    clc
    adc.w #$C161
    tax
    jsl BattleGfxSpreadEdgesFar
.L2:
    rts

; The jump table of BattleGfxDrawCircle.
    %at($CD319E, $CD319E)
BattleGfxDrawCircleStyle:
    dw lo16(BattleGfxCircleStyleRound)
    dw lo16(BattleGfxCircleStyleFlat)
    dw lo16(BattleGfxCircleStyleColumn)
    dw lo16(BattleGfxCircleStyleTall)
    dw lo16(BattleGfxCircleStyleWide)
    dw lo16(BattleGfxCircleStyleLarge)
