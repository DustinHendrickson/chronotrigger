; The shop's lists of wares: opening the shop, the prices, what is for sale and what of the bag can be
; sold, and writing and scrolling both lists.

; @routine C2:D995 ShopListMoveRows
; WHAT IT DOES: Moves the rows of a list of wares in the map by one, after a scroll.
; HOW: The word read starts one byte before the step, so that its top bit is the step's sign. Down: sixteen
; lines go up by two. Up: fourteen lines go down from the last one, and the new row is copied to the top
; from below the list.
; WAITS: no.
; Entry: the step at $0D22. Exit: nothing.
    %at($C2D995, $C2DA3E)
ShopListMoveRows:
    lda.w fade_frames
    bmi .L2
    lda.w #$2F9C
    sta.b menu_work
    lda.w #$2F1C
    sta.b menu_work+2
    lda.w #$0010
    sta.b menu_work+4
.L1:
    ldx.b menu_work
    ldy.b menu_work+2
    lda.w #ver($001F,$001D)
    mvn $7E,$7E
    lda.b menu_work
    clc
    adc.w #$0040
    sta.b menu_work
    lda.b menu_work+2
    adc.w #$0040
    sta.b menu_work+2
    dec.b menu_work+4
    bne .L1
    rts
.L2:
    lda.w #ver($327B,$3279)
    sta.b menu_work
    lda.w #ver($32FB,$32F9)
    sta.b menu_work+2
    lda.w #$000E
    sta.b menu_work+4
.L3:
    ldx.b menu_work
    ldy.b menu_work+2
    lda.w #ver($001F,$001D)
    mvp $7E,$7E
    lda.b menu_work
    sec
    sbc.w #$0040
    sta.b menu_work
    lda.b menu_work+2
    sec
    sbc.w #$0040
    sta.b menu_work+2
    dec.b menu_work+4
    bne .L3
    ldx.w #$3300
    ldy.w #$2F00
    lda.w #$007F
    mvn $7E,$7E
    rts

; @routine C2:DACA ShopOpen
; WHAT IT DOES: Draws the shop as it is when it opens.
; HOW: The windows, the members, the shop's wares by its number from a table of lists, the colours, the
; tiles with small numbers, the figures, and the prices.
; WAITS: only in what it calls.
; Entry: the shop's number at $71. Exit: nothing.
    %at($C2DACA, $C2DB73)
ShopOpen:
    php
    sep #$20
    lda.b #$0C
    sta.b save_slot
    lda.b #$08
    sta.b menu_cursor
    jsr.w MenuHideSprites
    ldx.w #ver($C213,$C052)
    jsr.w MenuCommandsRun
    jsr.w ShopMakeMembers
    rep #$30
    stz.w buy_cursor
    stz.w sell_cursor
    ldx.w #$9380
    ldy.w #$9990
    lda.w #$0047
    mvn $7E,$7E
    lda.b member_row
    and.w #$00FF
    asl a
    tax
    lda.l shop_wares_lists,x
    tax
    ldy.w #$1000
    lda.w #$001F
    mvn $7E,$CC
    jsr.w ShopCountWares
    stz.w help_text_shown
    jsr.w ShopNoExplanation
    ldx.w #ver($CBAC,$CA46)
    ldy.w #$94C0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #ver($CBAC,$CA46)
    ldy.w #$94C8
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$9560
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$9568
    lda.w #$0007
    mvn $7E,$FF
    ldy.w #$9500
    jsr.w MenuHalveColours
    lda.w #$61FF
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0013
    mvn $7E,$7E
    jsl ShopNumberTiles
    jsr.w ShopPlaceFigures
    jsr.w MenuFiguresTaskStart
    sep #$20
    stz.w item_chosen
    jsr.w ShopShowMembers
    stz.w item_count_shown
    inc.w palettes_changed
    jsr.w MenuBuildWindowShading
    jsr.w ShopMakePrices
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBCE,$FCAD)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    ldx.w #ver($DB98,$DC41)
    jsr.w MenuQueueTransfer
    lda.b #$2F
    sta.w line_table_marks
    plp
    rts

; @routine C2:DB9F ShopMakePrices
; WHAT IT DOES: Works out the prices of the shop's wares.
; HOW: The item's own price times the game's price number, divided by 256 and rounded up. The least price
; is 1, and what does not fit 16 bits becomes 65000.
; WAITS: no.
; Entry: the wares at $1000 with 0 after the last, the price number in the event memory. Exit: the prices
; at $6E00, a word for each item.
    %at($C2DB9F, $C2DC48)
ShopMakePrices:
    php
    rep #$30
    lda.l shop_price_factor
    sta.b menu_work+4
    lda.w #$0002
    sta.b menu_work+2
    stz.b menu_work_22
.L1:
    ldx.b menu_work_22
    lda.w shop_wares,x
    and.w #$00FF
    beq .L5
    asl a
    tay
    lda.w item_values,y
    sta.b menu_work
    phy
    jsr.w ShopMultiplyWord
    ply
    lda.b row_below_or_product_middle+1
    and.w #$00FF
    beq .L2
    lda.w #$FDE8
    bra .L4
.L2:
    lda.b shop_product
    and.w #$00FF
    beq .L3
    inc.b record_most_hit_points
.L3:
    lda.b record_most_hit_points
    bne .L4
    inc a
.L4:
    sta.w shop_prices_or_name_lines,y
    inc.b menu_work_22
    bra .L1
.L5:
    plp
    rts

; @routine C2:DBE8 ShopMakeMembers
; WHAT IT DOES: Makes the list of the party's members for the shop and has the cursor stop at the last one.
; HOW: Empty places are left out. Two entries of the cursor's table are changed so that it goes round from
; the first member to the last and back.
; WAITS: no.
; Entry: the party at $0D5F, the number of members at $85. Exit: the list at $104D with $FF after the last,
; its length at $1055.
    %at($C2DBE8, $C2DC91)
ShopMakeMembers:
    php
    sep #$30
    ldx.b #$00
    txy
.L1:
    lda.w member_list,x
    bmi .L2
    sta.w shop_members,y
    iny
.L2:
    inx
    cpx.b #$09
    bcc .L1
    lda.b #$FF
    sta.w shop_members,y
    sty.w shop_members+8
    lda.b members_shown_count
    dec a
    sta.b menu_work
    clc
    adc.b #$0C
    sta.w last_member_goes_down
    asl.b menu_work
    lda.b menu_work
    asl a
    adc.b menu_work
    tax
    lda.b #$0C
    sta.w last_member_goes_left,x
    plp
    rts

; @routine C2:DC1E ShopPlaceFigures
; WHAT IT DOES: Puts the members' figures into the shop's lower part, each with the tiles for its numbers.
; HOW: A table has how far each one is to the right. The list ends at a number with bit 7, at the latest
; after 33 members, when eight columns for each no longer fit into a byte.
; WAITS: no.
; Entry: the members at $104D. Exit: nothing.
    %at($C2DC1E, $C2DCC7)
ShopPlaceFigures:
    php
    sep #$20
    jsr.w MenuFiguresClear
    lda.b #$07
    sta.w figure_tiles_limit
    stz.b menu_work+2
    stz.b menu_work+3
    rep #$10
    ldy.b menu_zero
    stz.b member_row
.L1:
    ldx.b member_row
    lda.w shop_members,x
    bmi .L2
    jsr.w MenuCopyMember
    lda.w member_copy
    jsr.w MenuFigureSlot
    sta.w figure_slot_character,y
    ldx.b menu_work+2
    lda.l shop_figure_places,x
    sta.w figure_place+1,y
    lda.b #$C0
    sta.w figure_place,y
    tdc
    txa
    asl a
    asl a
    asl a
    tay
    lda.w member_copy
    ora.b #$20
    sta.w layer_1_map+1540,y
    lda.b #$20
    sta.w layer_1_map+1541,y
    lda.b #$2E
    sta.w layer_1_map+1604,y
    inc.b menu_work+2
    inc.b member_row
    bcc .L1
.L2:
    plp
    rts

; @routine C2:DC7B ShopBuyOpen
; WHAT IT DOES: Opens the list of wares to buy.
; HOW: The cursor comes back to where it was if the player wants cursors kept, else it goes to the top.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2DC7B, $C2DD24)
ShopBuyOpen:
    php
    sep #$20
    lda.b #$FF
    sta.w help_text_part
    stz.b menu_cursor
    ldx.w #ver($2AF0,$2AE8)
    stx.w scroll_bar_column
    ldx.w #ver($C2C1,$C100)
    jsr.w MenuCommandsRun
    lda.w setting_cursors_kept
    bne .L1
    stz.w buy_cursor
    stz.w buy_scroll
.L1:
    lda.w buy_cursor
    sta.b menu_cursor
    lda.w buy_scroll
    sta.w scroll_bar_position
    jsr.w ShopBuyWrite
    ldy.w ware_count
    jsr.w ShopBarSize
    jsr.w ShopCountOwned
    jsr.w MenuStartScrollBar
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:DCBE ShopCountWares
; WHAT IT DOES: Counts the shop's wares and empties the list behind the last one.
; HOW: The list in the ROM ends with 0; what was copied behind it belongs to the next shop.
; WAITS: no.
; Entry: the wares at $1000. Exit: their number at $104A.
    %at($C2DCBE, $C2DD67)
ShopCountWares:
    php
    sep #$30
    ldy.b #$00
.L1:
    lda.w shop_wares,y
    beq .L2
    iny
    bra .L1
.L2:
    sty.w ware_count
    lda.b #$00
.L3:
    sta.w shop_wares,y
    iny
    cpy.b #$20
    bcc .L3
    plp
    rts

; @routine C2:DCDA ShopCountOwned
; WHAT IT DOES: Finds how many of each ware are in the bag.
; HOW: Looks for the ware in the bag's 256 places. When a place has it but the count there is 0, the search
; goes on, though from there on it looks for empty places instead of the ware.
; WAITS: no.
; Entry: the wares at $1000, 0 after the last. Exit: the counts at $1020.
    %at($C2DCDA, $C2DD83)
ShopCountOwned:
    php
    sep #$30
    ldy.b #$FF
.L1:
    iny
    lda.w shop_wares,y
    beq .L5
    ldx.b #$00
.L2:
    cmp.w bag_items,x
    beq .L4
.L3:
    inx
    bne .L2
    lda.b #$00
    sta.w shop_wares_owned,y
    bra .L1
.L4:
    lda.w bag_counts,x
    beq .L3
    sta.w shop_wares_owned,y
    bra .L1
.L5:
    plp
    rts

; @routine C2:DD02 ShopBuyWrite
; WHAT IT DOES: Writes the eight rows of the list of wares to buy that are shown.
; HOW: One after the other, two lines apart.
; WAITS: no.
; Entry: the first row at $1041. Exit: nothing.
    %at($C2DD02, $C2DDAB)
ShopBuyWrite:
    php
    rep #$30
    lda.w #$2F5C
    sta.b tile_map_place
    stz.b menu_work_22
.L1:
    jsr.w ShopBuyWriteRow
    inc.b menu_work_22
    lda.b tile_map_place
    clc
    adc.w #$0080
    sta.b tile_map_place
    cmp.w #$335C
    bcc .L1
    plp
    rts

; @routine C2:DD20 ShopBuyWriteRow
; WHAT IT DOES: Writes one row of the list of wares to buy.
; HOW: Looks the ware and its price up and goes to the routine both lists use.
; WAITS: no.
; Entry: the row at $22, the place in the map at $61. Exit: nothing.
    %at($C2DD20, $C2DDC9)
ShopBuyWriteRow:
    php
    sep #$20
    tdc
    lda.w buy_scroll
    clc
    adc.b menu_work_22
    tay
    lda.w shop_wares,y
    sta.w item_chosen
    rep #$30
    asl a
    tay
    lda.w shop_prices_or_name_lines,y
    sta.w trade_sum
    jsr.w ShopWriteWare
    plp
    rts

; @routine C2:DD40 ShopBarSize
; WHAT IT DOES: Sets the size of the bar beside a list of wares.
; HOW: Eight rows are shown and the cursor's first place is 0; a division gives how far a row moves the
; bar.
; WAITS: no.
; Entry: Y is the number of things in the list. Exit: nothing.
    %at($C2DD40, $C2DDE9)
ShopBarSize:
    php
    lda.b #$08
    sta.b menu_work
if !JP == 0
    stz.w list_first_cursor
else
    stz.w list_first_cursor_jp
endif
    rep #$20
    lda.w #$5400
    sta.l WRDIVL
    jsr.w MenuListSize
    plp
    rts

; @routine C2:DD56 ShopWriteWare
; WHAT IT DOES: Writes the name and the price of a ware, or blanks.
; HOW: Blanks come from a text of them.
; WAITS: no.
; Entry: the item at $04C9, the price at $1044, the place in the map at $61. Exit: nothing.
    %at($C2DD56, $C2DDFF)
ShopWriteWare:
    php
    rep #$30
    ldx.b tile_map_place
    lda.w item_chosen
    and.w #$00FF
    beq .L1
    jsr.w MenuItemNameWrite
if !JP
    inx
    inx
endif
    ldy.w #$1044
    lda.w #$7E42
    jsr.w MenuNumberWrite
    plp
    rts
.L1:
    ldy.w #$9B76
    lda.w #ver($7E10,$7E0F)
    jsr.w MenuTextWrite
    plp
    rts

; @routine C2:DE98 ShopSellOpen
; WHAT IT DOES: Opens the list of what can be sold.
; HOW: The cursor comes back to where it was if the player wants cursors kept, else it goes to the top.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2DE98, $C2DF43)
ShopSellOpen:
    php
    sep #$20
    ldx.w #ver($2AF0,$2AE8)
    stx.w scroll_bar_column
    ldx.w #ver($C2CB,$C10A)
    jsr.w MenuCommandsRun
    lda.w setting_cursors_kept
    bne .L1
    stz.w sell_cursor
    stz.w sell_scroll
.L1:
    lda.w sell_cursor
    sta.b menu_cursor
    jsr.w ShopMakeSellList
    lda.b #$FF
    sta.w help_text_part
    jsr.w ShopSellWrite
    jsr.w MenuStartScrollBar
    plp
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:DECC ShopMakeSellList
; WHAT IT DOES: Makes the list of the things in the bag that the shop buys.
; HOW: Empty places, the numbers from $F2 on and things with a mark against selling are left out. The
; cursor and the first row are moved back if the list has become shorter than they are.
; WAITS: no.
; Entry: nothing. Exit: the things at $5600, how many of each at $5700, the list's length at $1049.
    %at($C2DECC, $C2DF77)
ShopMakeSellList:
    php
    rep #$20
    stz.w sell_items
    ldx.w #$5600
    ldy.w #$5602
    lda.w #$0005
    mvn $7E,$7E
    sep #$30
    lda.b #$07
if !JP == 0
    sta.w list_last_cursor
else
    sta.w help_letters_or_list_last_cursor
endif
    ldx.b #$00
    txy
.L1:
    phx
    lda.w bag_counts,x
    sta.w sell_item_counts,y
    lda.w bag_items,x
    beq .L2
    cmp.b #$F2
    bcs .L2
    sta.w sell_items,y
    tax
    lda.w item_or_tech_flags,x
    and.b #$04
    bne .L2
    iny
.L2:
    plx
    inx
    bne .L1
    sty.w sell_count
    lda.b #$00
    sta.w sell_items,y
    jsr.w ShopBarSize
if !JP == 0
    lda.w list_last_cursor
else
    lda.w help_letters_or_list_last_cursor
endif
    cmp.b menu_cursor
    bcs .L3
    sta.b menu_cursor
.L3:
    lda.b list_can_scroll
    cmp.w sell_scroll
    bcs .L4
    sta.w sell_scroll
.L4:
    lda.w sell_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    sta.w scroll_bar_position
    plp
    rts

; @routine C2:DF31 ShopSellWrite
; WHAT IT DOES: Writes the eight rows of the list of things to sell that are shown.
; HOW: One after the other, two lines apart.
; WAITS: no.
; Entry: the first row at $1043. Exit: nothing.
    %at($C2DF31, $C2DFDC)
ShopSellWrite:
    php
    rep #$30
    lda.w #$2F5C
    sta.b tile_map_place
    stz.b menu_work_22
.L1:
    jsr.w ShopSellWriteRow
    lda.b tile_map_place
    clc
    adc.w #$0080
    sta.b tile_map_place
    inc.b menu_work_22
    lda.b menu_work_22
    cmp.w #$0008
    bcc .L1
    plp
    rts

; @routine C2:DF51 ShopSellWriteRow
; WHAT IT DOES: Writes one row of the list of things to sell.
; HOW: The shop pays half of the item's own price, rounded up.
; WAITS: no.
; Entry: the row at $22, the place in the map at $61. Exit: nothing.
    %at($C2DF51, $C2DFFC)
ShopSellWriteRow:
    php
    rep #$31
    lda.w sell_scroll
    adc.b menu_work_22
    and.w #$00FF
    tay
    lda.w sell_items,y
    and.w #$00FF
    sta.w item_chosen
    asl a
    tax
    lda.w item_values,x
    lsr a
    adc.b menu_zero
    sta.w trade_sum
    jsr.w ShopWriteWare
    plp
    rts
