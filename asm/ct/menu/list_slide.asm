; A list that slides up or down by a row: the table of lines and scroll values that shows it on the way.

; @routine C2:EB1F MenuListSlideStep
; WHAT IT DOES: Shows a sliding list at its present distance and lets a frame go by.
; HOW: Makes the shown line table from the one kept beside it. The first entry is cut short by the lines that
; have gone past; the entries after it are copied with the distance added to their scroll values, and the
; last one is lengthened by what the first lost. When the first entry is used up the table is begun at
; the next one, or at the one before when the list goes the other way; then the distance starts again at 0.
; WAITS: one frame.
; Entry: the distance (signed), the entry to begin with and the number of rows, in work RAM.
; Exit: the table is made and marked as changed.
    %at($C2EB1F, $C2EC51)
MenuListSlideStep:
    php
    sep #$30
    lda.w slide_rows
    sta.b menu_work
    ldy.b #$00
    stz.b menu_work+1
    ldx.w slide_first_entry
    lda.w slide_distance+1
    bpl .L1
    lda.w slide_distance
    eor.b #$FF
    cmp.w slide_table_kept,x
    bcc .L2
    stz.w slide_distance
    stz.w slide_distance+1
    sec
    sbc.w slide_table_kept
    dex
    dex
    dex
    stx.w slide_first_entry
    bra .L2
.L1:
    lda.w slide_table_kept,x
    dec a
    sec
    sbc.w slide_distance
    cmp.w slide_table_kept,x
    bcc .L2
    inx
    inx
    inx
    stx.w slide_first_entry
    lda.w slide_table_kept,x
    dec a
.L2:
    inc a
    sta.w slide_table
    bra .L4
.L3:
    lda.w slide_table_kept,x
    sta.w slide_table,y
.L4:
    rep #$31
    lda.w slide_table_kept+1,x
    adc.w slide_distance
    sta.w slide_table+1,y
    inx
    inx
    inx
    iny
    iny
    iny
    dec.b menu_work
    bne .L3
    sep #$21
    lda.w slide_table_kept-3,x
    sbc.w slide_table
    sta.w line_table_target+1,y
    lda.b #$80
    tsb.w line_table_marks
    plp
    jmp.w MenuTaskPause

; @routine C2:EB9B MenuListSlideStart
; WHAT IT DOES: Gets a list ready to slide by one row, up or down as the pad was pressed.
; HOW: Copies the entries of the rows from the table the screen uses to the kept table, leaving room for one
; more entry in front, and the whole table aside. The table the steps make is from now on what the vertical
; blank copies over the screen's; what follows the rows is put into it here. The two new entries, one at each
; end, are for the rows that come in: the first shows the row past the last, the last goes on 4 lines after
; the one before. The speed is 3 lines a frame for 4 frames, downwards when bit 2 of the pressed directions
; is set, else upwards. The wait before a held direction counts again is cut from 5 frames to 4.
; WAITS: no.
; Entry: where the screen's table lies, its length, the number of rows. Exit: all is set for the steps.
    %at($C2EB9B, $C2ECCD)
MenuListSlideStart:
    php
    rep #$30
    ldx.w #$969A
    stx.w line_table_source
    ldx.w line_table_target
    ldy.w #$9793
    lda.w slide_rows
    and.w #$00FF
    pha
    asl a
    adc.b 1,s
    sta.b menu_work
    dec a
    mvn $7E,$7E
    pla
    ldx.w line_table_target
    ldy.w #$9710
    lda.w line_table_bytes
    mvn $7E,$7E
    lda.b menu_work
    clc
    adc.w line_table_target
    sec
    sbc.w #$0003
    tax
    lda.b menu_work
    clc
    adc.w #$969A
    tay
    lda.w line_table_bytes
    sec
    sbc.b menu_work
    mvn $7E,$7E
    ldx.b menu_work
    lda.w slide_table_kept-2,x
    clc
    adc.w #$0004
    sta.w slide_table_kept+1,x
    lda.w slide_rows
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    adc.w slide_table_kept+4
    sec
    sbc.w #$0004
    sta.w slide_table_kept+1
    sep #$20
    lda.b #$0C
    sta.w slide_table_kept
    sta.w slide_table_kept,x
    ldx.w #$0003
    lda.b pressed_directions
    and.b #$04
    cmp.b #$01
    lda.b #$03
    bcs .L1
    ldx.w #$FFFD
    lda.b #$00
.L1:
    stx.w slide_step
    sta.w slide_first_entry
    ldx.w #$0004
    stx.w slide_frames
    lda.w button_repeat_wait
    cmp.b #$05
    bne .L2
    lda.b #$04
    sta.w button_repeat_wait
.L2:
    plp
    rts
