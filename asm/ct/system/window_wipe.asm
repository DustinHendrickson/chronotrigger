; A window whose edge runs across the screen at another speed on each line, and the random numbers it uses.

; @routine C3:01E4 SystemWindowWipe
; WHAT IT DOES: One frame of a ragged wipe: each screen line's edge runs to the right (or back to the left)
; at a speed of its own until the whole screen is covered or free.
; HOW: The first frame fills the work table with 0, or with $FF for the way back. Each frame then moves every
; line's edge by 8 to 11 columns, the same for a handful of lines at a time, holds it at the screen's rim and
; writes it to the work table and to one of the two tables shown, by the step's lowest bit. The sizes of the
; handfuls and their speeds come from a chain of bytes in bank $C0 that begins at a random place. On the way
; back, a line that stops at the rim leaves a 3 in the high half of the count, so that the next speed drawn
; then holds for all the lines that are left. After 32 steps the wipe stops itself.
; WAITS: no.
; Entry: noise any number, it stirs the random numbers; the way (0 nothing, 1, 2), the step, and the tables'
; address and bank in work RAM. Exit: nothing; the registers are kept.
    %at($C301E4, $C30225)
SystemWindowWipe:
    phb
    phd
    php
    rep #$30
    pha
    phx
    phy
    lda.w #$0300
    tcd
    sep #$20
    lda.b window_shape_work_50
    beq .L5
    lda.b window_shape_work_51
    bne .L4
    stz.b window_scratch
    lda.b window_shape_work_50
    cmp.b #$01
    beq .L1
    lda.b #$FF
    sta.b window_scratch
.L1:
    rep #$21
    lda.b window_shape_work_52
    adc.w #$01C0
    tax
    txy
    iny
    phb
    lda.b corner_side_from_x+1
    lsr a
    bcc .L2
    lda.b window_scratch
    sta.l system_second_bank_start,x
    lda.w #$00DE
    mvn $7F,$7F
    bra .L3
.L2:
    lda.b window_scratch
    sta.l scene_over,x
    lda.w #$00DE
    mvn $7E,$7E
.L3:
    plb
    sep #$20
    tdc
.L4:
    inc a
    sta.b window_shape_work_51
    cmp.b #$20
    bmi .L6
.L5:
    stz.b window_shape_work_51
    stz.b window_shape_work_50
    jmp.w SystemWindowDone
.L6:
    lda.b #$C0
    sta.b corner_side_to_x
    lda.b #$FE
    sta.b window_shape_work_55+1
    jsl SystemRandom
    sta.b window_shape_work_55
    rep #$20
    lda.b window_shape_work_52
    clc
    adc.w #$01C0
    tax
    clc
    adc.w #$00E0
    sta.b window_scratch+4
    lda.b window_shape_work_51
    lsr a
    lda.b window_shape_work_52
    bcs .L7
    adc.w #$00E0
.L7:
    sta.w WMADDL
    sep #$20
    lda.b corner_side_from_x+1
    sta.w WMADDH
    pha
    plb
    tdc
    xba
    ldy.w #$0001
    lda.b window_shape_work_50
    cmp.b #$02
    beq .L11
.L8:
    dey
    bne .L9
    lda.b [window_shape_work_55]
    sta.b window_shape_work_55
    and.b #$1F
    adc.b #$03
    tay
    lda.b [window_shape_work_55]
    sta.b window_shape_work_55
    and.b #$03
    adc.b #$08
    sta.b window_scratch+2
.L9:
    lda.w scene_over,x
    adc.b window_scratch+2
    bcc .L10
    lda.b #$FF
.L10:
    sta.l WMDATA
    sta.w scene_over,x
    inx
    cpx.b window_scratch+4
    bne .L8
    jmp.w SystemWindowDone
.L11:
    dey
    bne .L12
    lda.b [window_shape_work_55]
    sta.b window_shape_work_55
    and.b #$1F
    adc.b #$03
    tay
    lda.b [window_shape_work_55]
    sta.b window_shape_work_55
    and.b #$03
    adc.b #$08
    sta.b window_scratch+2
.L12:
    lda.w scene_over,x
    sbc.b window_scratch+2
    bpl .L13
    bcs .L13
    tdc
.L13:
    sta.l WMDATA
    sta.w scene_over,x
    inx
    cpx.b window_scratch+4
    bne .L11
    jmp.w SystemWindowDone

; @routine C3:02DD SystemRandom
; WHAT IT DOES: Gives a random number.
; HOW: Stirs the last one together with what the caller had in its registers, the frame counter, three places
; the arithmetic uses, and the point of the screen the beam has reached, which reading the latch register
; takes down. Entered with 16-bit registers it does the same to a word, which also stirs the place after the
; kept number. A caller whose data bank is work RAM gets what lies there at the same addresses instead of the
; beam's place.
; WAITS: no.
; Entry: number and noise any numbers, carry any, the caller's data bank. Exit: the number and the last
; carry.
    %at($C302DD, $C3031E)
SystemRandom:
    rol a
    adc.w scene_random
    sta.w scene_random
    txa
    adc.w scene_random
    adc.w frame_count
    cmp.w SLHV
    adc.w OPHCT
    sbc.w OPVCT
    adc.w scene_random
    adc.w system_scene_scratch
    eor.w system_scene_scratch+2
    adc.w system_scene_scratch+4
    sbc.w OPVCT
    sta.w scene_random
    rtl
