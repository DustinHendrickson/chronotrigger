; The item screen: opening it, its steps, and sorting the bag.

; @routine C2:AA40 MenuItemsBegin
; WHAT IT DOES: Step 0 of the item screen: opens it with the cursor in the bag.
; HOW: A sound, then the opening; the step for choosing an item is noted before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AA40, $C2AA13)
MenuItemsBegin:
    jsr.w MenuCursorSound
    lda.b #$02
    sta.b menu_step
    jmp.w MenuItemsOpen

; @routine C2:AA4A MenuItemsChooseAction
; WHAT IT DOES: Step 1: the player chooses between using and sorting.
; HOW: Using goes on to the bag with the cursor where it was, sorting to its own step. Cancelling goes back
; to the first screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AA4A, $C2AA1D)
MenuItemsChooseAction:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L5
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    jsr.w MenuCursorSound
    lda.b menu_cursor
if !JP == 0
    cmp.b #$0A
else
    cmp.b #$14
endif
    beq .L3
if !JP == 0
    cmp.b #$0B
else
    cmp.b #$15
endif
    beq .L4
    rts
.L3:
    stz.w scroll_bar_off
    lda.w bag_cursor
    sta.b menu_cursor
    lda.b #$FF
    sta.w help_text_part
    lda.b #$02
    sta.b menu_step
    rts
.L4:
    lda.b #$04
    sta.b menu_step
    rts
.L5:
    jmp.w MenuBackToMain

; @routine C2:AA86 MenuItemsChooseFirst
; WHAT IT DOES: Step 2: the player goes along the bag and chooses an item.
; HOW: Confirming notes the place at $0F00 and leaves a second hand there, for the same step comes again to
; choose where to. Cancelling goes back to step 1, puts the hand away and clears the help text.
; WAITS: while the list scrolls.
; Entry: nothing. Exit: nothing.
    %at($C2AA86, $C2AA59)
MenuItemsChooseFirst:
    ldx.w #$FFFF
    stx.w screen_work
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L2
    jmp.w MenuItemListMove
.L1:
    jsr.w MenuCursorSound
    ldx.w place_in_record_or_bag
    stx.w screen_work
    inc.b menu_step
    ldx.w bag_cursor
    stx.w second_hand_row
    jmp.w MenuStartBagHand
.L2:
    jsr.w MenuCursorSound
    dec.w help_text_part
    lda.b #$01
    sta.b menu_step
    dec.w scroll_bar_off
if !JP == 0
    lda.b #$0A
else
    lda.b #$14
endif
    sta.b menu_cursor
    lda.b #$E0
    sta.w sprite_table+1
    lda.b #$00
    jmp.w MenuHelpShow

; @routine C2:AAC8 MenuItemsChooseSecond
; WHAT IT DOES: Step 3: the player chooses where the item goes, or uses it by confirming at the same place
; again.
; HOW: Another place: the two change places in the bag. The same place: an item that can be used in the menu
; is used; of a thing to wear its facts are shown, in a step of their own. Cancelling and everything else but
; that goes back to step 2, and the second hand goes away.
; WAITS: while the list scrolls, one frame before the bag is drawn again, and in what using the item does.
; Entry: nothing. Exit: nothing.
    %at($C2AAC8, $C2AA9B)
MenuItemsChooseSecond:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs .L2
    jmp.w MenuItemListMove
.L1:
    jsr.w MenuCursorSound
    ldx.w screen_work
    cpx.w place_in_record_or_bag
    beq .L3
    ldy.w place_in_record_or_bag
    lda.w bag_items,x
    pha
    lda.w bag_items,y
    sta.w bag_items,x
    pla
    sta.w bag_items,y
    lda.w bag_counts,x
    pha
    lda.w bag_counts,y
    sta.w bag_counts,x
    pla
    sta.w bag_counts,y
.L2:
    jsr.w MenuTaskPause
    jsr.w MenuItemListDraw
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    lda.b #$02
    sta.b menu_step
    lda.b #$40
    jmp.w MenuTasksStop
.L3:
    tdc
    ldx.w screen_work
    lda.w bag_items,x
    sta.w item_chosen
    tay
    lda.w item_or_tech_flags,y
    and.b #$02
    bne .L4
    lda.w item_chosen
    beq .L5
    cmp.b #$BC
    bcs .L5
    dec.w scroll_bar_off
    lda.b #$05
    sta.b menu_step
    jsr.w MenuItemFacts
    lda.b #$40
    jmp.w MenuTasksStop
.L4:
    jsr.w MenuItemUse
.L5:
    lda.b #$02
    sta.b menu_step
    lda.b #$40
    jmp.w MenuTasksStop

; @routine C2:AB4A MenuItemsSort
; WHAT IT DOES: Step 4: sorts the bag and goes back to step 1.
; HOW: The sorted bag is drawn again; the cursor goes to the word for using.
; WAITS: one frame.
; Entry: nothing. Exit: nothing.
    %at($C2AB4A, $C2AB1D)
MenuItemsSort:
    jsr.w MenuSortBag
    jsr.w MenuTaskPause
    jsr.w MenuItemListDraw
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
if !JP == 0
    lda.b #$0A
else
    lda.b #$14
endif
    sta.b menu_cursor
    lda.b #$01
    sta.b menu_step
    rts

; @routine C2:AB62 MenuSortBag
; WHAT IT DOES: Puts the bag in order.
; HOW: Everything is first laid out by its number, so that the same things come together, at most 99 of each.
; Then they are put back: the things to use, then what has the mark of the story's items, then weapons,
; armour, helmets and accessories, each kind in the order of the numbers. The rest of the bag is emptied.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AB62, $C2AB35)
MenuSortBag:
    php
    rep #$20
    stz.w menu_work_block
    ldx.w #$9890
    ldy.w #$9892
    lda.w #$01FD
    mvn $7E,$7E
    stz.w order_screen_places
    ldx.w #$0F02
    ldy.w #$0F04
    lda.w #$001D
    mvn $7E,$7E
    stz.b menu_work
    sep #$30
    ldx.b #$00
.L1:
    lda.w bag_items,x
    beq .L3
    tay
    sta.w menu_work_block,y
    clc
    lda.w bag_counts,x
    adc.w sorted_counts,y
    cmp.b #$64
    bcc .L2
    lda.b #$63
.L2:
    sta.w sorted_counts,y
    iny
.L3:
    inx
    bne .L1
    ldy.b #$00
    ldx.b #$00
    jsr.w MenuSortOneClass
    ldx.b #$00
.L4:
    lda.w menu_work_block,x
    beq .L5
    lda.w item_or_tech_flags,x
    and.b #$08
    beq .L5
    txa
    sta.w bag_items,y
    stz.w menu_work_block,x
    lda.w sorted_counts,x
    sta.w bag_counts,y
    iny
.L5:
    inx
    cpx.b #$F2
    bcc .L4
    ldx.b #$01
.L6:
    jsr.w MenuSortOneClass
    inx
    cpx.b #$05
    bcc .L6
    cpy.b #$00
    beq .L8
    lda.b #$00
.L7:
    sta.w bag_items,y
    sta.w bag_counts,y
    iny
    bne .L7
.L8:
    plp
    rts

; @routine C2:ABE9 MenuSortOneClass
; WHAT IT DOES: Puts all things of one class back into the bag.
; HOW: Two tables give the class's first item and how many it has. Items with the story's mark are passed
; over.
; WAITS: no.
; Entry: the class in the order of the sorted bag; the next free place. Exit: the next free place.
    %at($C2ABE9, $C2ABBC)
MenuSortOneClass:
    phx
    lda.l sort_item_counts,x
    sta.b menu_work
    lda.l sort_first_items,x
    tax
.L1:
    lda.w item_or_tech_flags,x
    and.b #$08
    bne .L2
    lda.w menu_work_block,x
    beq .L2
    sta.w bag_items,y
    lda.w sorted_counts,x
    sta.w bag_counts,y
    iny
.L2:
    inx
    dec.b menu_work
    bne .L1
    plx
    rts

; @routine C2:AC1D MenuItemsShowFacts
; WHAT IT DOES: Step 5: the facts about a thing to wear stay on the screen until a button is pressed.
; HOW: Confirming or cancelling switches their window off and goes back to step 2.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AC1D, $C2ABF0)
MenuItemsShowFacts:
    inc.w cursor_stays
    jsr.w MenuReadButtons
    lda.w menu_buttons
    and.b #$C0
    beq .L1
    jsr.w MenuCursorSound
    lda.b #$04
    trb.w line_table_marks
    lda.b #$02
    sta.b menu_step
    stz.w scroll_bar_off
.L1:
    rts

; @routine C2:AD50 MenuItemsShowPanel
; WHAT IT DOES: Draws the panel of the items: the beginning of the bag.
; HOW: The windows, the colours, the list unless the story keeps the party's things from them, and the
; shading.
; WAITS: two frames.
; Entry: nothing. Exit: nothing.
    %at($C2AD50, $C2AD5D)
MenuItemsShowPanel:
    php
    rep #$30
    ldx.w #ver($C05D,$BE81)
    jsr.w MenuCommandsRun
    stz.b text_tile
    lda.w #$FFFF
    sta.w help_text_shown
    ldx.w #ver($CC34,$CACE)
    ldy.w #$9520
    lda.w #$000F
    mvn $7E,$FF
    ldx.w #ver($CBB4,$CA4E)
    ldy.w #$94C0
    lda.w #$0007
    mvn $7E,$FF
    inc.w menu_tasks+25
    inc.w menu_tasks+25
    jsr.w MenuTaskPause
    stz.w text_lines_map+128
    ldx.w #$4E80
    ldy.w #$4E82
    lda.w #$01FD
    mvn $7E,$7E
    sep #$20
    lda.w bag_hidden
    bne .L1
    jsr.w MenuItemListDraw
.L1:
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    jsr.w MenuTaskPause
    jsr.w MenuBuildWindowShading
    ldx.w #$0001
    stx.w layer_3_scroll_down
    lda.b #$19
    sta.w line_table_marks
    jsr.w MenuHideSprites
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:ADC3 MenuItemsReturnToPanel
; WHAT IT DOES: Makes the panel out of the item screen when that is left.
; HOW: A bag that was hidden comes back, and the line transfers are those of the panel.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2ADC3, $C2ADD0)
MenuItemsReturnToPanel:
    php
    sep #$20
    jsr.w MenuShowBagAgain
    lda.b #$19
    sta.w line_table_marks
    plp
    rts

; @routine C2:ADD0 MenuItemsOpen
; WHAT IT DOES: Opens the item screen out of its panel.
; HOW: Hides the bag if the story wants it, draws the windows, sets the numbers of the list and its scroll
; bar and puts the cursor where it was. In the American version the bag has 242 rows, ten on the screen, and
; a common routine works the bar out; in the Japanese one two items stand side by side and the numbers are
; fixed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2ADD0, $C2ADDD)
MenuItemsOpen:
    php
    sep #$20
    jsr.w MenuHideBag
    ldx.w #ver($C0A6,$BECA)
    jsr.w MenuCommandsRun
if !JP == 0
    rep #$20
    lda.w #$50E8
    sta.w scroll_bar_column
    lda.w #$6800
    sta.l WRDIVL
    sep #$20
endif
    stz.b letter_attributes
if !JP == 0
    stz.w list_first_cursor
else
    stz.w list_first_cursor_jp
    lda.b #$12
    sta.w help_letters_or_list_last_cursor
endif
    lda.b #$0A
if !JP == 0
    sta.b menu_work
    ldy.w #$00F2
    jsr.w MenuListSize
else
    sta.w help_dots_or_list_rows
    ldx.w #$50E8
    stx.w scroll_bar_column
    lda.b #$6F
    sta.w scroll_bar_end
    sta.w help_target_or_list_last_top
endif
    lda.w bag_scroll
    sta.w scroll_bar_position
if !JP
    ldx.w #$00EF
    stx.w scroll_bar_step_fraction
endif
    jsr.w MenuStartScrollBar
    lda.w bag_cursor
    sta.b menu_cursor
    jsr.w MenuFigureColours
    lda.b #$39
    sta.w line_table_marks
    inc.w palettes_changed
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorShow
    plp
    rts
