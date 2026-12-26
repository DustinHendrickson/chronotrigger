; The shop from step to step: choosing between buying and selling, the lists of wares and their scrolling,
; how many, and putting on what was bought.

; @routine C2:D52B ShopStart
; WHAT IT DOES: First step of the shop: draws it and lights the screen up.
; HOW: Starts the second cursor's task and gives that cursor a place, a look and a blinking of its own.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2D52B, $C2D5D4)
ShopStart:
    jsr.w ShopOpen
    lda.b #$0B
    sta.w second_hand_row
    jsr.w MenuStartShopHand
    lda.b #$F8
    sta.w second_hand_speed
    ldx.w #$B022
    stx.w second_hand_look
    inc.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:D546 ShopCommandStep
; WHAT IT DOES: Second step of the shop: buying, selling, or going to the party's members.
; HOW: Confirm opens one of the two lists, up and down go to the members, cancel leaves the shop.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D546, $C2D5EF)
ShopCommandStep:
    lda.b #$01
    sta.w figure_tiles_limit
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L3
    bvs .L5
    lda.b pressed_directions
    and.b #$0C
    beq .L1
    stz.b menu_tasks+48
    jsr.w ShopMembersOpen
.L1:
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L2
    jsr.w MenuCursorSound
.L2:
    rts
.L3:
    stz.b menu_tasks+48
    lda.b #$FF
    sta.b member_before
    jsr.w MenuCursorSound
    lda.b menu_cursor
    sec
    sbc.b #$08
    bne .L4
    lda.b #$02
    sta.b menu_step
    jmp.w ShopBuyOpen
.L4:
    lda.b #$03
    sta.b menu_step
    jmp.w ShopSellOpen
.L5:
    jmp.w MenuLeave

; @routine C2:D58B ShopBuyStep
; WHAT IT DOES: The step in which a ware is chosen to buy.
; HOW: Confirm goes on to how many: no more than make 99 with those that are owned and worn, and no more
; than the money reaches for. With none it is the sound for no. Cancel goes back to the commands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D58B, $C2D634)
ShopBuyStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L4
    jmp.w ShopBuyMove
.L1:
    lda.w buy_cursor
    sta.b menu_cursor
    lda.w item_count_shown
    clc
    adc.w wearers_count
    sta.b menu_work
    lda.b #$62
    sec
    sbc.b menu_work
    bcc .L3
    inc a
    sta.w item_count_shown
    jsr.w ShopBuyMost
    lda.b shop_quotient+1
    ora.b shop_quotient+2
    bne .L2
    lda.b shop_quotient
    beq .L3
    cmp.w item_count_shown
    bcs .L2
    sta.w item_count_shown
.L2:
    jsr.w MenuCursorSound
    inc.w item_count_shown
    dec.w scroll_bar_off
    lda.b #$05
    sta.b menu_step
    jmp.w ShopCountOpen
.L3:
    jmp.w MenuSoundOne
.L4:
    lda.b #$08
    sta.b menu_cursor

; @routine C2:D5DD ShopBackToCommands
; WHAT IT DOES: Goes back from one of the lists to the choice between buying and selling.
; HOW: With no ware chosen the members' panels are drawn plain, and their figures too. The task in the slot
; at $C0 is stopped.
; WAITS: no.
; Entry: the cursor's place at $54. Exit: nothing.
    %at($C2D5DD, $C2D686)
ShopBackToCommands:
    stz.w item_chosen
    jsr.w ShopShowMembers
    jsr.w MenuCursorSound
    jsr.w ShopFiguresPlain
    ldx.w #ver($C2B0,$C0EF)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    lda.b #$10
    jsr.w MenuTasksStop
    lda.b #$02
    sta.b menu_tasks+48
    lda.b #$01
    sta.b menu_step
    jmp.w ShopNoExplanation

; @routine C2:D605 ShopFiguresPlain
; WHAT IT DOES: Has the figures of all seven characters shown the plain way.
; HOW: Each one's slot is looked up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D605, $C2D6AE)
ShopFiguresPlain:
    lda.b #$06
    sta.b menu_work
.L1:
    lda.b menu_work
    jsr.w MenuFigureSlot
    lda.b #$00
    sta.w figure_pose,y
    dec.b menu_work
    bpl .L1
    rts

; @routine C2:D618 ShopBuyCountStep
; WHAT IT DOES: The step in which it is chosen how many of a ware to buy.
; HOW: Confirm puts them into the bag and takes the money; the wares' numbers are counted again. It and
; cancel go back to the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D618, $C2D6C1)
ShopBuyCountStep:
    lda.b #$FF
    sta.w cursor_stays
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L2
    jmp.w ShopCountMove
.L1:
    jsr.w MenuBagAdd
    jsr.w ShopMoneyTake
    jsr.w ShopCountOwned
    lda.b #$55
    jsr.w MenuSound
.L2:
    jsr.w MenuCursorSound
    stz.w scroll_bar_off
    lda.b #$02
    sta.b menu_step
    jmp.w ShopCountClose

; @routine C2:D645 ShopSellStep
; WHAT IT DOES: The step in which something of the bag is chosen to sell.
; HOW: Confirm goes on to how many: no more than there are, and no more than the purse can take money for.
; Cancel goes back to the commands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D645, $C2D6EE)
ShopSellStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L4
    jmp.w ShopSellMove
.L1:
    lda.w sell_cursor
    sta.b menu_cursor
    lda.w item_chosen
    beq .L3
    lda.w item_count_shown
    beq .L3
    jsr.w ShopSellMost
    lda.b shop_quotient+1
    ora.b shop_quotient+2
    bne .L2
    lda.b shop_quotient
    beq .L3
    cmp.w item_count_shown
    bcs .L2
    sta.w item_count_shown
.L2:
    jsr.w MenuCursorSound
    inc.w item_count_shown
    dec.w scroll_bar_off
    lda.b #$04
    sta.b menu_step
    jmp.w ShopCountOpen
.L3:
    jmp.w MenuSoundOne
.L4:
    lda.b #$09
    sta.b menu_cursor
    jmp.w ShopBackToCommands

; @routine C2:D690 ShopSellCountStep
; WHAT IT DOES: The step in which it is chosen how many to sell.
; HOW: Confirm takes them out of the bag and pays for them. It and cancel go back to the list, which is
; made and written again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D690, $C2D739)
ShopSellCountStep:
    lda.b #$FF
    sta.w cursor_stays
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L2
    jmp.w ShopCountMove
.L1:
    jsr.w MenuBagTake
    jsr.w ShopMoneyAdd
    lda.b #$55
    jsr.w MenuSound
.L2:
    stz.w scroll_bar_shown
    jsr.w MenuCursorSound
    lda.b #$03
    sta.b menu_step
    stz.w scroll_bar_off
    jsr.w ShopCountClose
    jsr.w ShopMakeSellList
    jmp.w ShopSellWrite

; @routine C2:D6C3 ShopMemberStep
; WHAT IT DOES: The step in which the cursor is on the party's members, to change what one wears.
; HOW: Confirm opens the member's equipment. Up, down and cancel go back to the commands; the place among
; the members is kept.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D6C3, $C2D76C)
ShopMemberStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L3
    lda.b pressed_directions
    and.b #$0C
    bne .L3
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    jsr.w MenuCursorSound
    jsr.w ShopEquipmentOpen
    inc.b menu_step
    rts
.L3:
    jsr.w MenuCursorSound
    jsr.w MenuFigureColours
    stz.b menu_work
    ldx.w #$001C
    stx.b menu_work+2
    jsr.w ShopMemberLines
    inc.w palettes_changed
    lda.b menu_cursor
    sta.b save_slot
    lda.b order_list_scroll
    sta.b menu_cursor
    lda.b #$02
    sta.b menu_tasks+48
    lda.b #$01
    sta.b menu_step
    ldx.w #ver($C2B0,$C0EF)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:D715 ShopWornStep
; WHAT IT DOES: The step in which one of the four places of a member's equipment is chosen.
; HOW: Confirm goes to the list of what fits there, if there is anything. The page buttons change the
; member. Cancel takes the equipment's window away.
; WAITS: only in what it calls.
; Entry: only the high byte of A means anything and is handed on. Exit: nothing.
    %at($C2D715, $C2D7BE)
ShopWornStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L4
    jsr.w ShopEquipmentTurn
    jsr.w ShopEquipmentList
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.b cursor_before
    sta.b menu_cursor
    lda.w wearable_count
    bne .L3
    jmp.w MenuSoundOne
.L3:
    jsr.w MenuCursorSound
    lda.b #$04
    sta.b menu_cursor
    inc.b menu_step
    rts
.L4:
    jsr.w MenuCursorSound
    tdc
    ldx.w #$9990
    ldy.w #$9380
    lda.b #$47
    mvn $7E,$7E
    ldx.w #$0004
    stx.b menu_work+2
    jsr.w ShopMembersLight
    lda.b member_row
    clc
    adc.b #$0C
    sta.b menu_cursor
    dec.b menu_step
    lda.b #$2F
    sta.w line_table_marks
    inc.w layer_2_scroll_down+1
    lda.b #$50
    jsr.w MenuTasksStop
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:D778 ShopPutOnStep
; WHAT IT DOES: The step in which something is chosen from the bag for a member to wear.
; HOW: While the cursor moves, the member's numbers are shown as they would be. Confirm puts what was worn
; into the bag and takes the new one out. It and cancel load the member again and go back to the four
; places. A bug: in the frame in which the list slides A stays 16 bits wide, and the cursor's sound
; depends on two more bytes.
; WAITS: no.
; Entry: only the high byte of A means anything and is handed on. Exit: nothing.
    %at($C2D778, $C2D821)
ShopPutOnStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L3
    jsr.w MenuEquipScrollItems
    jsr.w ShopTryOn
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.b #$01
    sta.w pieces_chosen
    ldy.w place_in_record_or_bag
    lda.b (member_record_place),y
    sta.w item_chosen
    jsr.w MenuBagAdd
    lda.w member_copy,y
    sta.w item_chosen
    sta.b (member_record_place),y
    jsr.w MenuBagTake
    lda.b #$B5
    jsr.w MenuSound
    jsr.w MenuUpdateMemberValues
    ldx.w #ver($3664,$366A)
    jsr.w MenuDrawWorn
.L3:
    jsr.w MenuCursorSound
    jsr.w MenuCopyChosenMember
    stz.w item_chosen
    jsr.w ShopShowChange
    dec.b menu_step
    lda.w equipment_place
    sta.b menu_cursor
    rts

; @routine C2:D7CF ShopBuyMove
; WHAT IT DOES: Moves through the list of wares to buy and shows the one under the cursor.
; HOW: The page buttons move the list by a page, its edge by a row. For the ware: its explanation, how many
; are owned, and the members it is good for. The list that is sold from has a routine just like it.
; WAITS: for a frame after a page, and for the frames of the scrolling.
; Entry: the cursor's place kept at $1040, the first row at $1041. Exit: the ware at $04C9, how many are
; owned at $04CA.
    %at($C2D7CF, $C2D878)
ShopBuyMove:
    sep #$20
    lda.w buy_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    jsr.w MenuPageList
    cmp.b #$00
    beq .L1
if !JP == 0
    lda.w list_top
else
    lda.w list_top_jp
endif
    sta.w buy_scroll
    jsr.w ShopBuyWrite
    jsr.w MenuTaskPause
    bra .L2
.L1:
    jsr.w MenuListEdge
    bmi .L5
.L2:
    sep #$20
    tdc
    lda.b menu_cursor
    sta.w buy_cursor
    clc
    adc.w buy_scroll
    tax
    stx.w place_in_record_or_bag
    lda.w shop_wares_owned,x
    sta.w item_count_shown
    lda.w shop_wares,x
    sta.w item_chosen
    jsr.w MenuHelpShow
    lda.w place_in_record_or_bag
    cmp.b member_before
    sta.b member_before
    beq .L3
    jsr.w ShopShowMembers
.L3:
    lda.b menu_cursor
    cmp.b cursor_before
    beq .L4
    jsr.w MenuCursorSound
.L4:
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer
.L5:
    lda.w ware_count
    sec
    sbc.b #$02
    sta.b menu_work
    lda.b menu_cursor
    clc
    adc.w buy_scroll
    dec a
    cmp.b menu_work
    bcs .L2
    ldx.w #$9083
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    lda.b #$09
    sta.w slide_rows
    jsr.w MenuListSlideStart
    lda.b pressed_directions
    and.b #$04
    bne .L6
    dec.w buy_scroll
    bra .L7
.L6:
    inc.w buy_scroll
.L7:
    lda.w buy_scroll
    sta.w scroll_bar_position
    lda.b menu_cursor
    sta.b menu_work_22
    ldx.w #$335C
    stx.b tile_map_place
    jsr.w ShopBuyWriteRow
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
    lda.w repeat_afresh
    rep #$30
    bmi .L9
    stz.w slide_distance
.L8:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    dec.w slide_frames
    beq .L9
    jsr.w MenuListSlideStep
    bra .L8
.L9:
    jsr.w ShopListMoveRows
    stz.w slide_step
    sep #$20
    stz.w transfer_queue_bytes
    ldx.w #$9710
    stx.w line_table_source
    lda.b #$80
    tsb.w line_table_marks
    jmp.w .L2

; @routine C2:D8B2 ShopSellMove
; WHAT IT DOES: Moves through the list of what can be sold and shows the thing under the cursor.
; HOW: The same as for the wares to buy, with the places of the other list.
; WAITS: for a frame after a page, and for the frames of the scrolling.
; Entry: the cursor's place kept at $1042, the first row at $1043. Exit: the thing at $04C9, how many there
; are at $04CA.
    %at($C2D8B2, $C2D95B)
ShopSellMove:
    sep #$20
    lda.w sell_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    jsr.w MenuPageList
    cmp.b #$00
    beq .L1
if !JP == 0
    lda.w list_top
else
    lda.w list_top_jp
endif
    sta.w sell_scroll
    jsr.w ShopSellWrite
    jsr.w MenuTaskPause
    bra .L2
.L1:
    jsr.w MenuListEdge
    bmi .L5
.L2:
    sep #$20
    tdc
    lda.b menu_cursor
    sta.w sell_cursor
    clc
    adc.w sell_scroll
    tax
    stx.w place_in_record_or_bag
    lda.w sell_item_counts,x
    sta.w item_count_shown
    lda.w sell_items,x
    sta.w item_chosen
    jsr.w MenuHelpShow
    lda.w place_in_record_or_bag
    cmp.b member_before
    sta.b member_before
    beq .L3
    jsr.w ShopShowMembers
.L3:
    lda.b menu_cursor
    cmp.b cursor_before
    beq .L4
    jsr.w MenuCursorSound
.L4:
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer
.L5:
    lda.w sell_count
    sec
    sbc.b #$02
    sta.b menu_work
    lda.b menu_cursor
    clc
    adc.w sell_scroll
    dec a
    cmp.b menu_work
    bcs .L2
    ldx.w #$9083
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    lda.b #$09
    sta.w slide_rows
    jsr.w MenuListSlideStart
    lda.b pressed_directions
    and.b #$04
    bne .L6
    dec.w sell_scroll
    bra .L7
.L6:
    inc.w sell_scroll
.L7:
    lda.w sell_scroll
    sta.w scroll_bar_position
    lda.b menu_cursor
    sta.b menu_work_22
    ldx.w #$335C
    stx.b tile_map_place
    jsr.w ShopSellWriteRow
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
    lda.w repeat_afresh
    rep #$30
    bmi .L9
    stz.w slide_distance
.L8:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    dec.w slide_frames
    beq .L9
    jsr.w MenuListSlideStep
    bra .L8
.L9:
    jsr.w ShopListMoveRows
    stz.w slide_step
    sep #$20
    stz.w transfer_queue_bytes
    ldx.w #$9710
    stx.w line_table_source
    lda.b #$80
    tsb.w line_table_marks
    jmp.w .L2
