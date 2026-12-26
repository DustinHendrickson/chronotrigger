; The item window of the battle menu: the rows of the list and moving through them.

; @routine C1:095D BattleGfxDrawItemList
; WHAT IT DOES: Draws the three visible lines of the item window.
; HOW: The window's text is cleared, then a line for every item from the one at the top on. A
; line is two rows, for the marks above the letters. The Japanese version has two items a line.
; WAITS: no.
; Entry: the high byte of A; the item at the top has a place of its own. Exit: 0, and the carry,
; always true.
    %at($C1095D, $C10957)
BattleGfxDrawItemList:
    lda.w active_menu_member
    tax
    stx.b members_magic_points
    ldx.w #$0180
    rep #$20
    tdc
    tay
    sep #$20
.L1:
    sta.w command_window_map+448,y
    iny
    dex
    bne .L1
    stz.b gfx_work_1+1
    rep #$20
    tdc
    sta.b gfx_work_2
    lda.b gfx_work_1
    sta.b gfx_work_3
    asl a
    asl a
    clc
    adc.b gfx_work_3
    sta.b gfx_work_1
    tax
    tdc
    sta.b gfx_work_4
    sep #$20
.L2:
    jsr.w BattleGfxDrawItemLine
if !JP
    rep #$21
    lda.b gfx_work_2
    adc.w #$001C
    sta.b gfx_work_2
    clc
    lda.b gfx_work_1
    adc.w #$0005
    sta.b gfx_work_1
    tdc
    sep #$20
    jsr.w BattleGfxDrawItemLine
endif
    rep #$20
    lda.b gfx_work_4
    inc a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b gfx_work_2
    clc
    lda.b gfx_work_1
    adc.w #$0005
    sta.b gfx_work_1
    tdc
    sep #$20
    inc.b gfx_work_4
    lda.b gfx_work_4
    cmp.b #$03
    bne .L2
    rts

; @routine C1:09B0 BattleGfxDrawItemLine
; WHAT IT DOES: Draws one item of the battle's item list: its name and how many there are.
; HOW: Nothing for an empty place. The name comes from the table of item names (11 letters; 9 in
; the Japanese version) and is split into letters and marks. It is grey if the item goes to
; chosen members only and the active one is not among them, else white. The US version leaves out
; the picture letter a name begins with, and writes the word "Item" at the line's right end.
; WAITS: no.
; Entry: the high byte of A; the item's record and the place on the screen have places of their
; own. Exit: nothing.
    %at($C109B0, $C109C1)
BattleGfxDrawItemLine:
    ldx.b gfx_work_1
    lda.w held_items+3,x
    beq .L1
    lda.w held_items,x
    bne .L2
.L1:
    jmp.w .L7
.L2:
    rep #$20
    sta.b gfx_work_3
    asl a
    asl a
if !JP == 0
    sta.b gfx_work_11
endif
    asl a
    clc
if !JP == 0
    adc.b gfx_work_11
    sec
    sbc.b gfx_work_3
else
    adc.b gfx_work_3
endif
    adc.w #$0B5E
    tax
    tdc
    ldy.w #$94A0
    lda.w #ver($000A,$0008)
    mvn $7E,$CC
    tdc
    sep #$20
    sta.w gfx_scratch_00,y
    jsr.w BattleGfxSplitMarks
    ldx.b gfx_work_1
    lda.w held_items+2,x
    bpl .L3
    lda.w held_items+4,x
    ldx.b members_magic_points
    and.l member_bits,x
    bne .L3
    lda.b #$2D
    bra .L4
.L3:
    lda.b #$29
.L4:
    sta.b members_magic_points+2
    tdc
    tay
    ldx.b gfx_work_2
.L5:
    lda.w text_letters,y
    sta.w command_window_map+518,x
    inx
    lda.b members_magic_points+2
    sta.w command_window_map+518,x
    inx
    iny
    cpy.w #ver($000A,$0009)
    bne .L5
    lda.b #$5F
if !JP == 0
    sta.w command_window_map+520,x
else
    sta.w command_window_map+518,x
endif
    lda.b members_magic_points+2
if !JP == 0
    sta.w command_window_map+521,x
else
    sta.w command_window_map+519,x
endif
    tdc
    tay
    ldx.b gfx_work_2
.L6:
    lda.w text_marks,y
    sta.w command_window_map+454,x
    inx
    lda.b members_magic_points+2
    sta.w command_window_map+454,x
    inx
    iny
    cpy.w #ver($000B,$0009)
    bne .L6
    ldx.b gfx_work_1
    lda.w held_items+3,x
    rep #$20
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    jsr.w BattleGfxBlankZeros
    ldx.b gfx_work_2
    lda.w printed_digits+2
if !JP == 0
    sta.w command_window_map+542,x
else
    sta.w command_window_map+538,x
endif
    lda.b members_magic_points+2
if !JP == 0
    sta.w command_window_map+543,x
else
    sta.w command_window_map+539,x
endif
    lda.w printed_digits+3
if !JP == 0
    sta.w command_window_map+544,x
else
    sta.w command_window_map+540,x
endif
    lda.b members_magic_points+2
if !JP == 0
    sta.w command_window_map+545,x
    lda.b #$A8
    sta.w command_window_map+556,x
    lda.b members_magic_points+2
    sta.w command_window_map+557,x
    lda.b #$CD
    sta.w command_window_map+558,x
    lda.b members_magic_points+2
    sta.w command_window_map+559,x
    lda.b #$BE
    sta.w command_window_map+560,x
    lda.b members_magic_points+2
    sta.w command_window_map+561,x
    lda.b #$C6
    sta.w command_window_map+562,x
    lda.b members_magic_points+2
    sta.w command_window_map+563,x
else
    sta.w command_window_map+541,x
endif
.L7:
    rts

; @routine C1:17A1 BattleGfxItemListUp
; WHAT IT DOES: Moves the item list one line up.
; HOW: Not when the first item is at the top; the list is drawn again all the same. The second
; branch on zero there can never be taken. The Japanese version moves by two items.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the high byte and the carry of the drawing.
    %at($C117A1, $C11826)
BattleGfxItemListUp:
    lda.w item_list_top
    beq .L1
    beq BattleGfxItemListForgetUp
    sec
    lda.w item_list_top
if !JP == 0
    sbc.b #$01
else
    sbc.b #$02
endif
    sta.w item_list_top
.L1:
    sta.b gfx_work_1

; @routine C1:17B3 BattleGfxItemListRedrawUp
; WHAT IT DOES: Draws the item list anew after a move up.
; HOW: Draws it, and runs on into the routine that asks for the hand and the frame anew.
; WAITS: no.
; Entry: the high byte of A; the item at the top has a place of its own. Exit: the high byte and
; the carry of the drawing.
    %at($C117B3, $C11838)
BattleGfxItemListRedrawUp:
    jsr.w BattleGfxDrawItemList

; @routine C1:17B6 BattleGfxItemListForgetUp
; WHAT IT DOES: Has the item window's hand and arrows drawn anew.
; HOW: Sets the line and the scroll that were drawn last to $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C117B6, $C1183B)
BattleGfxItemListForgetUp:
    lda.b #$FF
    sta.w drawn_item_hand
    sta.w drawn_item_row
    rts

; @routine C1:17BF BattleGfxItemListDown
; WHAT IT DOES: Moves the item list one line down.
; HOW: Not when item 250 or a later one is at the top. The Japanese version moves by two items.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte and the carry of the drawing, or, if there was
; nothing to do, the high byte as it came and true.
    %at($C117BF, $C11844)
BattleGfxItemListDown:
    lda.w item_list_top
    cmp.b #$FA
    bcs BattleGfxItemListForgetDown
    clc
    lda.w item_list_top
if !JP == 0
    adc.b #$01
else
    adc.b #$02
endif
    sta.w item_list_top
    sta.b gfx_work_1

; @routine C1:17D1 BattleGfxItemListRedrawDown
; WHAT IT DOES: Draws the item list anew after a move down.
; HOW: Draws it, and runs on into the routine that asks for the hand and the frame anew.
; WAITS: no.
; Entry: the high byte of A; the item at the top has a place of its own. Exit: the high byte and
; the carry of the drawing.
    %at($C117D1, $C11856)
BattleGfxItemListRedrawDown:
    jsr.w BattleGfxDrawItemList

; @routine C1:17D4 BattleGfxItemListForgetDown
; WHAT IT DOES: Has the item window's hand and arrows drawn anew. The same as for a move up.
; HOW: Sets the line and the scroll that were drawn last to $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C117D4, $C11859)
BattleGfxItemListForgetDown:
    lda.b #$FF
    sta.w drawn_item_hand
    sta.w drawn_item_row
    rts
