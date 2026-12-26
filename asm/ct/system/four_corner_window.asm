; A window with four free corners: its four sides are drawn into a table of left and right edges by screen
; line.

; @routine C3:0EFA SystemFourCornerWindow
; WHAT IT DOES: Draws a window with four corners anywhere on the screen, a beam or a tilted frame, as a table
; of screen lines.
; HOW: Finds the topmost corner and goes round from there, four sides in all. The sides going down give one
; edge of the lines; from the first side that goes up on, they give the other.
; WAITS: no.
; Entry: the four corners in turn, column and line, and the table's address and bank in work RAM. Exit:
; nothing; the registers are kept.
    %at($C30EFA, $C30F3B)
SystemFourCornerWindow:
    phd
    phb
    php
    sep #$20
    pea.w $0300
    pld
    stz.b corner_window_top+1
    ldy.w #ver($0F35,$0F76)
    sty.b window_scratch+6
    lda.b window_corners+1
    cmp.b window_corners+3
    bcc .L1
    ldy.w #ver($0F48,$0F89)
    lda.b window_corners+3
.L1:
    cmp.b window_corners+5
    bcc .L2
    ldy.w #ver($0F5B,$0F9C)
    lda.b window_corners+5
.L2:
    cmp.b window_corners+7
    bcc .L3
    ldy.w #ver($0F6E,$0FAF)
    lda.b window_corners+7
.L3:
    sta.b corner_window_top
    rep #$20
    lda.w #$0004
    sta.b window_scratch+4
    sty.b window_scratch
    jmp.w (window_scratch)

; @routine C3:0F35 SystemWindowSideOne
; WHAT IT DOES: Draws the side from the first corner to the second and goes on round the window.
; HOW: The side drawing itself ends the round after four.
; WAITS: no.
; Entry: the corners in work RAM. Exit: nothing.
    %at($C30F35, $C30F76)
SystemWindowSideOne:
    lda.b window_corners
    sta.b corner_side_from_x
    lda.b window_corners+1
    sta.b window_shape_work_55
    lda.b window_corners+2
    sta.b corner_side_to_x
    lda.b window_corners+3
    sta.b corner_side_to_y
    jsr.w SystemWindowSide

; @routine C3:0F48 SystemWindowSideTwo
; WHAT IT DOES: Draws the side from the second corner to the third and goes on round the window.
; HOW: The side drawing itself ends the round after four.
; WAITS: no.
; Entry: the corners in work RAM. Exit: nothing.
    %at($C30F48, $C30F89)
SystemWindowSideTwo:
    lda.b window_corners+2
    sta.b corner_side_from_x
    lda.b window_corners+3
    sta.b window_shape_work_55
    lda.b window_corners+4
    sta.b corner_side_to_x
    lda.b window_corners+5
    sta.b corner_side_to_y
    jsr.w SystemWindowSide

; @routine C3:0F5B SystemWindowSideThree
; WHAT IT DOES: Draws the side from the third corner to the fourth and goes on round the window.
; HOW: The side drawing itself ends the round after four.
; WAITS: no.
; Entry: the corners in work RAM. Exit: nothing.
    %at($C30F5B, $C30F9C)
SystemWindowSideThree:
    lda.b window_corners+4
    sta.b corner_side_from_x
    lda.b window_corners+5
    sta.b window_shape_work_55
    lda.b window_corners+6
    sta.b corner_side_to_x
    lda.b window_corners+7
    sta.b corner_side_to_y
    jsr.w SystemWindowSide

; @routine C3:0F6E SystemWindowSideFour
; WHAT IT DOES: Draws the side from the fourth corner back to the first and goes on round the window.
; HOW: The side drawing itself ends the round after four.
; WAITS: no.
; Entry: the corners in work RAM. Exit: nothing.
    %at($C30F6E, $C30FAF)
SystemWindowSideFour:
    lda.b window_corners+6
    sta.b corner_side_from_x
    lda.b window_corners+7
    sta.b window_shape_work_55
    lda.b window_corners
    sta.b corner_side_to_x
    lda.b window_corners+1
    sta.b corner_side_to_y
    jsr.w SystemWindowSide
    bra SystemWindowSideOne

; @routine C3:0F83 SystemWindowSide
; WHAT IT DOES: Draws one side of the four-cornered window; after the fourth it closes the lines above and
; below it.
; HOW: The first side that goes up starts the other edge: the table's address goes one byte on, and the line
; the side starts on is kept as the window's last. After the fourth side the lines from that one to the
; table's end and those above the topmost corner are filled with closed lines by a block move, and the return
; address of the side that called is dropped, so that the whole window is done.
; WAITS: no.
; Entry: the side's two ends in work RAM. Exit: true if this was the last side.
    %at($C30F83, $C30FC4)
SystemWindowSide:
    lda.w #$FF00
    trb.b window_shape_work_55
    trb.b corner_side_to_y
    lda.b corner_side_to_y
    cmp.b window_shape_work_55
    bpl .L1
    lda.b window_scratch+6
    beq .L1
    inc.b window_shape_work_50
    lda.b window_shape_work_55
    sta.b corner_window_bottom
    stz.b window_scratch+6
.L1:
    jsl SystemWindowSlope
    dec.b window_scratch+4
    beq .L2
    rts
.L2:
    pla
    lda.b window_shape_work_52
    lsr a
    php
    dec.b window_shape_work_50
    lda.w #$0100
    clc
    sbc.b corner_window_bottom
    asl a
    dec a
    sta.b window_scratch
    lda.b corner_window_bottom
    asl a
    clc
    adc.b window_shape_work_50
    tay
    tax
    lda.w #$0001
    sta.b [window_shape_work_50]
    plp
    bcc .L3
    sta.l system_second_bank_start,x
    iny
    iny
    lda.b window_scratch
    beq .L4
    mvn $7F,$7F
    ldx.b window_shape_work_50
    txy
    iny
    iny
    lda.b corner_window_top
    beq .L4
    asl a
    dec a
    mvn $7F,$7F
    bra .L4
.L3:
    sta.l scene_over,x
    iny
    iny
    lda.b window_scratch
    beq .L4
    mvn $7E,$7E
    ldx.b window_shape_work_50
    txy
    iny
    iny
    lda.b corner_window_top
    beq .L4
    asl a
    dec a
    mvn $7E,$7E
.L4:
    jmp.w SystemWindowSideDone

; @routine C3:1001 SystemWindowFlatSide
; WHAT IT DOES: Draws a side that lies on a single line: that line gets both edges, the left one first.
; HOW: Orders the two columns and writes them into this line's and the next line's place in the table.
; WAITS: no.
; Entry: the side's two ends in work RAM. Exit: nothing.
    %at($C31001, $C31042)
SystemWindowFlatSide:
    rep #$20
    lda.b window_shape_work_55
    and.w #$00FF
    asl a
    tay
    sep #$20
    lda.b corner_side_from_x
    cmp.b corner_side_to_x
    bmi .L1
    lda.b corner_side_to_x
    sta.b [window_shape_work_50],y
    lda.b corner_side_from_x
    bra .L2
.L1:
    sta.b [window_shape_work_50],y
    lda.b corner_side_to_x
.L2:
    iny
    iny
    sta.b [window_shape_work_50],y
    jmp.w SystemWindowSideDone

; @routine C3:1025 SystemWindowSlope
; WHAT IT DOES: Draws one side of the window: one edge for each line from its upper end to its lower.
; HOW: Turns the side round if it goes up, then steps along it with an error term. A side to the left starts
; with the term's sign the other way about, and the carry runs from sum to sum, so the edge can lie a column
; off. A side on a single line goes to a routine of its own.
; WAITS: no.
; Entry: the side's two ends and the table's address in work RAM. Exit: nothing; the registers are kept.
    %at($C31025, $C31066)
SystemWindowSlope:
    phd
    phb
    php
    sep #$20
    pea.w $0300
    pld
    lda.b window_shape_work_52
    pha
    plb
    stz.b corner_side_from_x+1
    stz.b corner_side_to_x+1
    stz.b window_shape_work_55+1
    stz.b corner_side_to_y+1
    stz.b window_scratch+11
    lda.b corner_side_to_y
    sec
    sbc.b window_shape_work_55
    beq SystemWindowFlatSide
    bcs .L1
    ldy.b corner_side_to_x
    ldx.b corner_side_from_x
    sty.b corner_side_from_x
    stx.b corner_side_to_x
    ldy.b corner_side_to_y
    ldx.b window_shape_work_55
    sty.b window_shape_work_55
    stx.b corner_side_to_y
    txa
    sec
    sbc.b window_shape_work_55
.L1:
    sta.b window_scratch+10
    sta.b window_scratch+2
    rep #$20
    lda.b window_shape_work_55
    asl a
    clc
    adc.b window_shape_work_50
    tay
    ldx.b corner_side_from_x
    lda.b corner_side_to_x
    sec
    sbc.b corner_side_from_x
    bmi .L5
    sta.b window_scratch+8
    sec
    sbc.b window_scratch+10
    sta.b window_scratch+12
.L2:
    lda.b window_scratch+12
    bmi .L4
.L3:
    inx
    sbc.b window_scratch+10
    bpl .L3
.L4:
    adc.b window_scratch+8
    sta.b window_scratch+12
    txa
    sep #$20
    sta.w scene_over,y
    iny
    iny
    dec.b window_scratch+2
    rep #$20
    bne .L2
    bra SystemWindowSideDone
.L5:
    eor.w #$FFFF
    inc a
    sta.b window_scratch+8
    lda.b window_scratch+10
    sbc.b window_scratch+8
    sta.b window_scratch+12
.L6:
    lda.b window_scratch+12
    bmi .L8
.L7:
    dex
    sbc.b window_scratch+10
    bpl .L7
.L8:
    adc.b window_scratch+8
    sta.b window_scratch+12
    txa
    sep #$20
    sta.w scene_over,y
    iny
    iny
    dec.b window_scratch+2
    rep #$20
    bne .L6

; @routine C3:10BA SystemWindowSideDone
; WHAT IT DOES: The common way out of the four-cornered window's routines.
; HOW: The original takes back the flags, the data bank and the direct page its jumper had put on the stack;
; here there is nothing to do.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C310BA, $C310FB)
SystemWindowSideDone:
    tdc
    xba
    plp
    plb
    pld
    rtl
