; A round window: a table of a left and a right edge for each screen line, for the window registers.

; @routine C3:0077 SystemCircleWindow
; WHAT IT DOES: Draws a round window, the light that closes or opens around a spot, as a table of screen
; lines.
; HOW: The upper half is worked out by stepping along an eighth of a circle with an error term, two lines a
; step, and written upwards from the centre line. The lower half is the upper one read backwards, every line
; of it, or every second for the pressed shape. The lines left above and below are closed. The carry of each
; sum goes into the next in several places, so an edge can lie a column off; that is the original's drawing.
; A radius of 0 closes the whole table.
; WAITS: no.
; Entry: shape 0 or 1, with bit 7 for the upper half alone; the centre's column and line, the radius, and the
; table's address and bank in work RAM. Exit: nothing; the registers are kept.
    %at($C30077, $C300B8)
SystemCircleWindow:
    phb
    phd
    php
    rep #$30
    pha
    phx
    phy
    and.w #$00FF
    pha
    lda.w #$0300
    tcd
    sep #$20
    stz.b window_shape_work_51
    stz.b corner_side_from_x
    stz.b window_shape_work_55
    lda.b corner_side_to_x+1
    lsr a
    bcs .L1
    lda.b #$7E
    bra .L2
.L1:
    lda.b #$7F
.L2:
    pha
    plb
    rep #$20
    lda.b corner_side_from_x+1
    bne .L3
    pla
    lda.w #$01C0
    jsr.w SystemCloseLinesFromTop
    jmp.w SystemWindowDone
.L3:
    tax
    asl a
    sta.b window_scratch+2
    lda.w #$0003
    sbc.b window_scratch+2
    sta.b window_scratch+2
    ldy.w #$0000
    lda.b window_shape_work_52
    asl a
    clc
    adc.b window_shape_work_55+1
    sta.b window_scratch+4
    pha
    lsr a
    sta.b window_scratch+6
.L4:
    stx.b window_scratch
    lda.b window_scratch+6
    sbc.b window_scratch
    asl a
    tax
    tya
    eor.w #$FFFF
    inc a
    adc.b window_shape_work_50
    bpl .L5
    lda.w #$0000
.L5:
    sta.w scene_over,x
    tya
    adc.b window_shape_work_50
    cmp.w #$00FF
    bmi .L6
    lda.w #$00FF
.L6:
    sep #$20
    sta.w scene_over+1,x
    rep #$20
    ldx.b window_scratch
    sty.b window_scratch
    ldy.b window_scratch+4
    dey
    dey
    sty.b window_scratch+4
    txa
    eor.w #$FFFF
    inc a
    adc.b window_shape_work_50
    bpl .L7
    lda.w #$0000
.L7:
    sta.w scene_over,y
    txa
    clc
    adc.b window_shape_work_50
    cmp.w #$00FF
    bmi .L8
    lda.w #$00FF
.L8:
    sep #$20
    sta.w scene_over+1,y
    rep #$20
    ldy.b window_scratch
    lda.b window_scratch+2
    bpl .L9
    tya
    asl a
    asl a
    adc.w #$0006
    bra .L10
.L9:
    tya
    stx.b window_scratch
    dex
    sbc.b window_scratch
    asl a
    asl a
    adc.w #$000A
.L10:
    adc.b window_scratch+2
    sta.b window_scratch+2
    sty.b window_scratch
    iny
    cpx.b window_scratch
    bpl .L4
    ply
    tyx
    lda.b corner_side_from_x+1
    inc a
    sta.b window_scratch
    pla
    sta.b window_scratch+2
    and.w #$007F
    beq .L12
    cmp.w #$0001
    bne SystemWindowDone
    lsr.b window_scratch
    lda.b window_scratch
    bmi SystemWindowDone
    beq SystemWindowDone
.L11:
    dex
    dex
    dex
    dex
    lda.w scene_over,x
    sta.w scene_over,y
    iny
    iny
    dec.b window_scratch
    bne .L11
    lda.b window_scratch+2
    bit.w #$0080
    bne SystemWindowDone
    lda.b corner_side_from_x+1
    lsr a
    bra .L13
.L12:
    dex
    dex
    lda.w scene_over,x
    sta.w scene_over,y
    iny
    iny
    dec.b window_scratch
    bne .L12
    lda.b window_scratch+2
    bit.w #$0080
    bne SystemWindowDone
    lda.b corner_side_from_x+1
.L13:
    clc
    adc.b window_shape_work_52
    cmp.w #$00DF
    bpl .L14
    sta.b window_scratch
    asl a
    clc
    adc.b window_shape_work_55+1
    tax
    lda.w #$00E0
    sec
    sbc.b window_scratch
    dec a
    asl a
    dec a
    sta.b window_scratch
    jsr.w SystemCloseLines
.L14:
    lda.b window_shape_work_52
    sec
    sbc.b corner_side_from_x+1
    cmp.w #$0001
    bmi SystemWindowDone
    beq SystemWindowDone
    dec a
    asl a
    dec a
    jsr.w SystemCloseLinesFromTop

; @routine C3:01BD SystemWindowDone
; WHAT IT DOES: The common way out of the round window and the window wipe.
; HOW: The original takes back the registers it had put on the stack; here there is nothing to do.
; WAITS: no.
; Entry: across and down the caller's Y and X. Exit: nothing.
    %at($C301BD, $C301FE)
SystemWindowDone:
    rep #$30
    ply
    plx
    pla
    plp
    pld
    plb
    rtl

; @routine C3:01C6 SystemCloseLinesFromTop
; WHAT IT DOES: Closes the window on the first lines of the table.
; HOW: Notes the count and goes on with the routine below, from the table's start.
; WAITS: no.
; Entry: count the bytes to close after the first line's, less one; the table's bank. Exit: nothing.
    %at($C301C6, $C30207)
SystemCloseLinesFromTop:
    sta.b window_scratch
    ldx.b window_shape_work_55+1

; @routine C3:01CA SystemCloseLines
; WHAT IT DOES: Closes the window on a run of lines.
; HOW: Writes one closed line and lets a block move carry it on over the lines after it.
; WAITS: no.
; Entry: line where in the table, bank its bank; the count, less one, in work RAM. Exit: nothing.
    %at($C301CA, $C3020B)
SystemCloseLines:
    txy
    iny
    iny
    lda.w #$0001
    sta.w scene_over,x
    lda.b corner_side_to_x+1
    lsr a
    bcs .L1
    lda.b window_scratch
    mvn $7E,$7E
    rts
.L1:
    lda.b window_scratch
    mvn $7F,$7F
    rts
