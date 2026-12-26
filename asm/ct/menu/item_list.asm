; The bag's list on the item screen: moving the cursor in it, scrolling it, and writing its rows.

; @routine C2:AC3A MenuItemListMove
; WHAT IT DOES: Moves the cursor in the bag's list: by pages, by rows, and scrolling at the edges.
; HOW: After a page the whole list is drawn again. In the Japanese version, with two items to a row, the
; cursor's column is kept while paging, and whether the scrolling is to be quick is found out here.
; WAITS: while the list scrolls.
; Entry: nothing. Exit: nothing.
    %at($C2AC3A, $C2AC0D)
MenuItemListMove:
    sep #$20
    lda.w bag_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
    lda.b menu_cursor
    and.b #$01
    sta.b menu_work
endif
    jsr.w MenuPageList
if !JP == 0
    cmp.b #$00
else
    pha
    lda.b menu_work
    tsb.b menu_cursor
    pla
endif
if !JP == 0
    beq .L1
else
    beq .J1
endif
if !JP == 0
    lda.w list_top
else
    lda.w list_top_jp
endif
    sta.w bag_scroll
    jsr.w MenuItemListDraw
    bra MenuItemListKeepCursor
if !JP == 0
.L1:
    jsr.w MenuListEdge
else
.J1:
    stz.w repeat_afresh
    lda.b pad_held
    bit.b #$01
    beq .J2
    dec.w repeat_afresh
.J2:
    lda.b pressed_directions
endif
    bmi MenuItemListScroll

; @routine C2:AC59 MenuItemListShow
; WHAT IT DOES: Shows what the item under the cursor is, and keeps the cursor's place.
; HOW: The help text first, then the rest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AC59, $C2AC41)
MenuItemListShow:
    jsr.w MenuItemListHelp

; @routine C2:AC5C MenuItemListKeepCursor
; WHAT IT DOES: Keeps the cursor's place in the list for the next time and sends the list.
; HOW: A sound if the cursor has moved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AC5C, $C2AC44)
MenuItemListKeepCursor:
    lda.b menu_cursor
    sta.w bag_cursor
    cmp.b cursor_before
    beq .L1
    jsr.w MenuCursorSound
.L1:
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:AC6E MenuItemListScroll
; WHAT IT DOES: Scrolls the bag's list by a row when the cursor wants to leave the screen.
; HOW: Nothing scrolls at the ends of the bag. The row that comes in is written behind the last one and the
; list glides, unless the scrolling is to be quick; then the rows in work RAM are moved to match. In the
; Japanese version going sideways over the edge changes the column too.
; WAITS: for the frames of the glide.
; Entry: nothing. Exit: nothing.
    %at($C2AC6E, $C2AC56)
MenuItemListScroll:
    lda.b menu_cursor
if !JP
    lsr a
endif
    clc
    adc.w bag_scroll
    dec a
if !JP == 0
    cmp.b #$F0
else
    cmp.b #$77
endif
    bcs MenuItemListShow
if !JP
    lda.b pressed_directions
    and.b #$03
    beq .L1
    lda.b menu_cursor
    eor.b #$01
    sta.b menu_cursor
    sta.b cursor_before
endif
.L1:
    ldx.w #$9186
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    lda.b #$0B
    sta.w slide_rows
    jsr.w MenuListSlideStart
if !JP == 0
    lda.b pressed_directions
    bit.b #$04
else
    lda.b menu_cursor
    and.b #$FE
endif
    bne .L2
    dec.w bag_scroll
if !JP
    stz.w slide_first_entry
endif
    ldx.w #$FFF4
    stx.w second_hand_shift
if !JP
    ldx.w #$FFFD
    stx.w slide_step
endif
    bra .L3
.L2:
    inc.w bag_scroll
if !JP
    lda.b #$03
    sta.w slide_first_entry
endif
    ldx.w #$000C
    stx.w second_hand_shift
if !JP
    ldx.w #$0003
    stx.w slide_step
endif
.L3:
    lda.w bag_scroll
    sta.w scroll_bar_position
    ldx.w #ver($344A,$3446)
    jsr.w MenuItemListDrawRow
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
    lda.w repeat_afresh
    rep #$30
    bmi .L5
    stz.w slide_distance
.L4:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    lda.w second_hand_shift
    sec
    sbc.w slide_step
    sta.w second_hand_shift
    dec.w slide_frames
    beq .L5
    jsr.w MenuListSlideStep
    bra .L4
.L5:
    sep #$20
    stz.w second_hand_shift
    stz.w transfer_queue_bytes
    jsr.w MenuItemListShow
    ldx.w #$9710
    stx.w line_table_source
    lda.b #$80
    tsb.w line_table_marks
    jsr.w MenuItemListShiftRows
    stz.w slide_step
    rts

; @routine C2:AD01 MenuItemListShiftRows
; WHAT IT DOES: Moves the rows of the list in work RAM by one, after it has glided.
; HOW: Going down all rows move up by one. Going up they move down, and the row that came in is copied to the
; top.
; WAITS: no.
; Entry: the glide's step, whose sign says which way. Exit: nothing.
    %at($C2AD01, $C2AD0C)
MenuItemListShiftRows:
    rep #$20
    lda.w fade_frames
    bmi .L1
    ldx.w #$2F80
    ldy.w #$2F00
    lda.w #$04FF
    mvn $7E,$7E
    rts
.L1:
    ldx.w #$337F
    ldy.w #$33FF
    lda.w #$047F
    mvp $7E,$7E
    ldx.w #$3400
    ldy.w #$2F00
    lda.w #$007F
    mvn $7E,$7E
    rts

; @routine C2:AD2E MenuItemListHelp
; WHAT IT DOES: Starts the help text for the item under the cursor.
; HOW: The place in the bag is kept at $0D26, item and count at $04C9 and $04CA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AD2E, $C2AD39)
MenuItemListHelp:
    php
if !JP == 0
    rep #$21
else
    rep #$20
endif
    lda.w bag_scroll
if !JP
    asl a
    clc
endif
    adc.b menu_cursor
    and.w #$00FF
    sta.w place_in_record_or_bag
    tax
    sep #$20
    lda.w bag_counts,x
    sta.w item_count_shown
    lda.w bag_items,x
    sta.w item_chosen
    jsr.w MenuHelpShow
    plp
    rts

; @routine C2:AE20 MenuItemListRedrawRow
; WHAT IT DOES: Writes the row with the cursor's place again, after its count has changed.
; HOW: The cursor's word is put by, for on the screen for using an item it stands elsewhere; the row
; comes from the place kept for the list.
; WAITS: no.
; Entry: nothing. Exit: the cursor's word; only its high byte counts, and only for a call it is handed on to.
    %at($C2AE20, $C2AE30)
MenuItemListRedrawRow:
    php
    sep #$20
    pei.b (menu_cursor)
    lda.w bag_cursor
    sta.b menu_cursor
    xba
    rep #$30
if !JP
    lsr a
else
    and.w #$0F00
endif
if !JP
    and.w #$7F00
endif
    lsr a
    adc.w #ver($2F4A,$2F46)
    tax
    jsr.w MenuItemListDrawRow
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    pla
    sta.b menu_cursor
    plp
    rts

; @routine C2:AE43 MenuItemListDraw
; WHAT IT DOES: Writes the ten rows of the bag that are on the screen.
; HOW: The cursor's word is used to count and gets its value back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AE43, $C2AE54)
MenuItemListDraw:
    php
    rep #$30
    pei.b (menu_cursor)
    stz.b menu_cursor
    ldx.w #ver($2F4A,$2F46)
.L1:
    phx
    jsr.w MenuItemListDrawRow
    pla
    clc
    adc.w #$0080
    tax
    inc.b menu_cursor
if !JP
    inc.b menu_cursor
endif
    lda.b menu_cursor
    cmp.w #ver($000A,$0014)
    bcc .L1
    pla
    sta.b menu_cursor
    plp
    rts

; @routine C2:AE65 MenuItemListDrawRow
; WHAT IT DOES: Writes one row of the list: one item, in the Japanese version two side by side.
; HOW: The place in the bag is the first row shown and the row at $54. The second item stands two tiles
; behind the first.
; WAITS: no.
; Entry: where in the tile map. Exit: nothing.
    %at($C2AE65, $C2AE78)
MenuItemListDrawRow:
    php
    sep #$20
    tdc
    lda.w bag_scroll
if !JP
    asl a
endif
    clc
    adc.b menu_cursor
if !JP
    and.b #$FE
endif
    tay
if !JP
    phy
    jsr.w MenuItemListDrawPlace
    inx
    inx
    inx
    inx
    ply
    iny
endif
    jsr.w MenuItemListDrawPlace
    plp
    rts

; @routine C2:AE75 MenuItemListDrawPlace
; WHAT IT DOES: Writes the item at one place of the bag.
; HOW: Item and count are laid out for the text. What can be used in the menu is written in another palette.
; WAITS: no.
; Entry: where in the tile map; the place in the bag. Exit: the place in the tile map behind it.
    %at($C2AE75, $C2AE95)
MenuItemListDrawPlace:
    tdc
    lda.w bag_counts,y
    sta.w text_values+1
    lda.w bag_items,y
    sta.w text_values
    tay
    lda.w item_or_tech_flags,y
    and.b #$02
    beq .L1
    lda.b #$08
    tsb.b letter_attributes
.L1:
    jmp.w MenuItemListWrite

; @routine C2:B04B MenuItemListWrite
; WHAT IT DOES: Writes an item's name and its count, and in the American version what kind of thing it is.
; HOW: The name lies in bank $CC, a sign and the count follow. The American version clears nine tiles behind
; them and writes the kind's word there, from a table of texts in bank $FF. An empty place gets blanks.
; WAITS: no.
; Entry: where in the tile map; the item at $0D4D, the count at $0D4E. Exit: the place behind it.
    %at($C2B04B, $C2B071)
MenuItemListWrite:
    php
    sep #$20
    lda.w text_values
    beq .L1
    rep #$20
    and.w #$00FF
    asl a
    tay
    lda.w item_names,y
    tay
    lda.w #ver($CC0B,$CC09)
    jsr.w MenuTextWrite
    lda.b text_tile
    and.w #$FF00
    ora.w #$002D
    sta.w menu_work,x
    inx
    inx
    ldy.w #$0D4E
    lda.w #$7E11
    jsr.w MenuNumberWrite
if !JP == 0
    inx
    inx
    phx
    stz.w menu_work,x
    txy
    iny
    iny
    lda.w #$000F
    mvn $7E,$7E
    lda.w text_values
    and.w #$00FF
    asl a
    tax
    lda.l item_kind_words,x
    tay
    plx
    lda.w #$FF09
    jsr.w MenuTextWrite
endif
    plp
    rts
.L1:
    ldy.w #$9B76
    lda.b #$7E
    xba
if !JP == 0
    lda.b #$18
else
    lda.b #$0C
endif
    plp
    jmp.w MenuTextWrite
