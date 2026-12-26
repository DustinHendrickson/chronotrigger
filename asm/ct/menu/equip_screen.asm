; The steps of the equipment screen: choosing a character, a place to wear something, and the thing
; to wear.

; @routine C2:93BF MenuPageList
; WHAT IT DOES: Goes a whole page up or down in a list when one of the two page buttons is pressed.
; HOW: The first row shown changes by the number of rows on the screen. Beyond the beginning or the end it
; stops there and the cursor goes to the first or the last row.
; WAITS: no.
; Entry: nothing. Exit: $FF if the list has moved, with the new first row at $0D95 too; else 0.
    %at($C293BF, $C293BC)
MenuPageList:
    php
    sep #$20
    lda.w menu_buttons
    and.b #$03
    beq .L4
    bit.b #$02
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
    sec
if !JP == 0
    sbc.w list_rows_shown
    cmp.w list_last_top
else
    sbc.w help_dots_or_list_rows
    cmp.w help_target_or_list_last_top
endif
if !JP == 0
    bcc .L3
else
    bcc .J3
endif
if !JP == 0
    lda.w list_first_cursor
else
    lda.w list_first_cursor_jp
endif
    sta.b menu_cursor
    lda.b #$00
if !JP == 0
    bra .L3
else
    bra .J3
endif
if !JP == 0
.L1:
    lda.w list_top
else
.J1:
    lda.w list_top_jp
endif
    clc
if !JP == 0
    adc.w list_rows_shown
else
    adc.w help_dots_or_list_rows
endif
if !JP == 0
    bcs .L2
else
    bcs .J2
endif
if !JP == 0
    cmp.w list_last_top
else
    cmp.w help_target_or_list_last_top
endif
if !JP == 0
    bcc .L3
else
    bcc .J3
endif
if !JP == 0
.L2:
    lda.w list_last_cursor
else
.J2:
    lda.w help_letters_or_list_last_cursor
endif
    sta.b menu_cursor
if !JP == 0
    lda.w list_last_top
.L3:
    cmp.w list_top
else
    lda.w help_target_or_list_last_top
.J3:
    cmp.w list_top_jp
endif
    beq .L5
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    sta.w scroll_bar_position
    lda.b #$FF
    sta.b cursor_before
.L4:
    plp
    rts
.L5:
    lda.b #$00
    plp
    rts

; @routine C2:9C31 MenuEquipBegin
; WHAT IT DOES: Step 0 of the equipment screen: opens it.
; HOW: A sound, then the opening; the next step is noted before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29C31, $C29C22)
MenuEquipBegin:
    jsr.w MenuCursorSound
    inc.b menu_step
    jmp.w MenuEquipOpen

; @routine C2:9C39 MenuEquipChooseMember
; WHAT IT DOES: Step 1: the player goes along the characters.
; HOW: Confirming, or going right, opens the chosen one's four places and the list of what he can wear.
; Cancelling goes back to the first screen. Anything else moves the cursor or the list.
; WAITS: one frame when a character is chosen.
; Entry: nothing. Exit: nothing.
    %at($C29C39, $C29C2A)
MenuEquipChooseMember:
    jsr.w MenuReadButtons
    lda.b pressed_directions
    and.b #$01
    bne .L1
    bit.w menu_buttons
    bmi .L1
    bvs .L2
    jmp.w MenuEquipMoveMember
.L1:
    lda.b #$FF
    sta.b place_and_member_before
    inc.b menu_step
    jsr.w MenuCursorSound
    jsr.w MenuEquipMemberUp
    jsr.w MenuEquipOpenPlaces
    jsr.w MenuTaskPause
    jsr.w MenuCursorSound
    jsr.w MenuListEquipment
    jsr.w MenuEquipDrawList
    ldx.w #ver($FC1B,$FCFA)
    jmp.w MenuQueueTransfer
.L2:
    jmp.w MenuBackToMain

; @routine C2:9C70 MenuEquipChoosePlace
; WHAT IT DOES: Step 2: the player goes along the four places where something can be worn.
; HOW: Confirming goes into the list of things, or makes the sound of refusal if it is empty. Cancelling, or
; going left, goes back to the characters.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29C70, $C29C61)
MenuEquipChoosePlace:
    jsr.w MenuReadButtons
    lda.b pressed_directions
    and.b #$02
    bne .L3
    bit.w menu_buttons
    bmi .L1
    bvs .L3
    jmp.w MenuEquipMovePlace
.L1:
    lda.w equipment_place
    sta.b menu_cursor
    lda.w wearable_count
    bne .L2
    jmp.w MenuSoundOne
.L2:
    jsr.w MenuCursorSound
    inc.b menu_step
    jmp.w MenuEquipOpenList
.L3:
    lda.b #$01
    sta.b menu_step
    jsr.w MenuCursorSound
    jsr.w MenuEquipMemberDown
    jmp.w MenuEquipBackToMembers

; @routine C2:9CA5 MenuEquipChooseItem
; WHAT IT DOES: Step 3: the player goes along the things that can be worn in the chosen place, and puts one
; on.
; HOW: What the thing would change is shown from a copy of the record. Confirming puts what is worn into the
; bag and takes the new thing out of it. Then, as after cancelling, step 2 comes again.
; WAITS: while the list scrolls.
; Entry: nothing. Exit: nothing.
    %at($C29CA5, $C29C96)
MenuEquipChooseItem:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L3
    jsr.w MenuEquipScrollItems
    jsr.w MenuEquipTryItem
    sep #$20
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
    jsr.w MenuWeaponChanged
.L3:
    jsr.w MenuCursorSound
    lda.w equipment_place_before
    sta.b menu_cursor
    jsr.w MenuEquipCloseList
    lda.b #$FF
    sta.b place_and_member_before
    lda.b #$02
    sta.b menu_step
    lda.b #$10
    jmp.w MenuTasksStop

; @routine C2:9CFC MenuWeaponChanged
; WHAT IT DOES: Notes in the event memory that a character has another weapon now.
; HOW: Only for the weapon's place, and for the first six characters: a byte for each from $7F:00B4 becomes
; 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29CFC, $C29CED)
MenuWeaponChanged:
    php
    sep #$30
    lda.w equipment_place
    bne .L1
    ldx.w member_cursor
    lda.w member_list,x
    cmp.b #$06
    bcs .L1
    tax
    lda.b #$00
    sta.l weapon_change_marks,x
.L1:
    plp
    rts

; @routine C2:9D17 MenuEquipMoveMember
; WHAT IT DOES: Moves the cursor along the characters and shows the one it comes to.
; HOW: With more than three characters the list scrolls when the cursor would leave the screen; with three or
; fewer it goes round. The sound is made when the character is another one than before.
; WAITS: while the list scrolls.
; Entry: nothing. Exit: nothing.
    %at($C29D17, $C29D08)
MenuEquipMoveMember:
    php
    sep #$30
    lda.w member_last_scroll
    beq .L1
    lda.b pressed_directions
    bpl .L3
    jsr.w MenuEquipScrollMembers
    bra .L3
.L1:
    ldx.b #$00
    lda.b menu_cursor
    cmp.b members_shown_count
    bcs .L2
    lda.b pressed_directions
    bpl .L3
    lda.b menu_cursor
    bne .L2
    ldx.b members_shown_count
    dex
.L2:
    stx.b menu_cursor
.L3:
    stz.w slide_step
    jsr.w MenuMarkMember
    lda.b menu_cursor
    sta.w member_cursor
    clc
    adc.w member_scroll
    sta.b member_row
    cmp.b member_before
    sta.b member_before
    beq .L4
    jsr.w MenuCursorSound
.L4:
    plp
    jmp.w MenuShowMemberValues

; @routine C2:9D5B MenuEquipScrollMembers
; WHAT IT DOES: Scrolls the characters by one, up or down, if there is one more that way.
; HOW: Sets the numbers for the direction and lets them glide.
; WAITS: eleven frames if it scrolls.
; Entry: nothing. Exit: nothing.
    %at($C29D5B, $C29D4C)
MenuEquipScrollMembers:
    lda.b pressed_directions
    and.b #$04
    bne .L2
    lda.w member_scroll
    dec a
    bmi .L1
    sta.w member_scroll
    php
    rep #$30
    lda.w #$2602
    sta.b menu_work_26
    lda.w #$3580
    sta.b tile_map_place
    lda.w #$FFFC
    sta.w slide_step
    lda.w #$611F
    sta.b menu_work_22
    jsr.w MenuEquipGlideMembers
    plp
.L1:
    rts
.L2:
    lda.w member_scroll
    cmp.w member_last_scroll
    bcs .L3
    inc.w member_scroll
    php
    rep #$30
    lda.w #$2002
    sta.b menu_work_26
    lda.w #$3A00
    sta.b tile_map_place
    lda.w #$0004
    sta.w slide_step
    lda.w #$60EF
    sta.b menu_work_22
    jsr.w MenuEquipGlideMembers
    plp
.L3:
    rts

; @routine C2:9DAF MenuEquipGlideMembers
; WHAT IT DOES: Lets the characters' windows glide by one place.
; HOW: The character who comes in is drawn above or below the three, and all are moved in the tile maps to
; where the glide begins. Then in twelve steps of four lines the twelve columns with the windows are shifted,
; each with a word of its own, and the scroll bar's place goes along by one. At the end the tile map gets the
; new order and the columns stand still again.
; WAITS: a frame after each step but the last.
; Entry: only the high byte of A counts, and it only goes on to the copying of the record; the numbers for
; the direction at $0D22, $22, $26 and $61. Exit: nothing.
    %at($C29DAF, $C29DA0)
MenuEquipGlideMembers:
    sep #$20
    lda.b menu_cursor
    clc
    adc.w member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    rep #$30
    jsr.w MenuDrawMemberWindow
    lda.b tile_map_place
    clc
    adc.w #$0084
    sta.b menu_work+4
    ldy.w #$100C
    jsr.w MenuColourWindow
    lda.w #$2E00
    sta.b tile_map_place
    lda.w #$0202
    sta.b window_command
    lda.b menu_work_26
    sta.b window_command+2
    lda.w #$120C
    sta.b window_command+4
    jsr.w MenuCommandCopy
    lda.w #$3E00
    sta.b tile_map_place
    lda.b menu_work_26
    sta.b window_command+2
    jsr.w MenuCommandCopy
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC06,$FCE5)
    jsr.w MenuQueueTransfer
    stz.w slide_distance
    lda.w #$000C
    sta.w slide_frames
.L1:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    lda.b menu_work_22
    clc
    adc.w slide_step
    sta.b menu_work_22
    bcs .L2
    inc.w scroll_bar_position
    inc.w scroll_bar_position
.L2:
    dec.w scroll_bar_position
    ldx.b menu_zero
.L3:
    lda.b menu_work_22
    sta.w column_shifts_down,x
    inx
    inx
    cpx.w #$0018
    bcc .L3
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    dec.w slide_frames
    beq .L4
    jsr.w MenuTaskPause
    bra .L1
.L4:
    lda.b menu_work_26
    eor.w #$0600
    sta.b window_command
    jsr.w MenuCommandCopy
    lda.w #$2E00
    sta.b tile_map_place
    lda.w #$0202
    sta.b window_command+2
    jsr.w MenuCommandCopy
    lda.w #$61FF
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    sep #$20
    dec.w repeat_afresh
    rts

; @routine C2:9E76 MenuMarkMember
; WHAT IT DOES: Shows the chosen one of the three windows bright and the others dull.
; HOW: Each window gets a palette, the chosen one the first. The second layer is sent.
; WAITS: no.
; Entry: the row at $0412. Exit: nothing.
    %at($C29E76, $C29E67)
MenuMarkMember:
    php
    rep #$30
    lda.w #$2E84
    sta.b menu_work+4
    lda.w member_cursor
    and.w #$00FF
    sta.b menu_work+2
    stz.b menu_work
.L1:
    ldy.w #$100C
    lda.b menu_work
    cmp.b menu_work+2
    bne .L2
    ldy.w #$000C
.L2:
    jsr.w MenuColourWindow
    inc.b menu_work
    lda.b menu_work+4
    clc
    adc.w #$0180
    sta.b menu_work+4
    lda.b menu_work
    cmp.w #$0003
    bcc .L1
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:9EB0 MenuColourWindow
; WHAT IT DOES: Gives a character's window another palette in both layers.
; HOW: The tiles from the place at $04, and those $1000 bytes further on, where the second layer's map lies.
; WAITS: no.
; Entry: the palette in the high byte and the width in the low one. Exit: nothing.
    %at($C29EB0, $C29EA1)
MenuColourWindow:
    sty.b menu_work+6
    lda.b menu_work+4
    sta.b tile_map_place
    tya
    ldx.w #$0006
    jsr.w MenuTextRowsColour
    lda.b menu_work+4
    clc
    adc.w #$1000
    sta.b tile_map_place
    ldx.w #$0006
    lda.b menu_work+6
    jmp.w MenuTextRowsColour

; @routine C2:9ECD MenuEquipMovePlace
; WHAT IT DOES: Moves the cursor along the four places, and shows what could be worn there.
; HOW: The page buttons go on to the next character. The list of things is made again only when the sum of
; the place and the character's row has changed.
; WAITS: one frame before the list is made again.
; Entry: nothing. Exit: nothing.
    %at($C29ECD, $C29EBE)
MenuEquipMovePlace:
    php
    sep #$20
    jsr.w MenuEquipPlaceName
    jsr.w MenuEquipNextMember
    lda.b menu_cursor
    cmp.w equipment_place_before
    sta.w equipment_place_before
    beq .L1
    jsr.w MenuCursorSound
.L1:
    jsr.w MenuEquipMarkPlace
    lda.b #$4D
    sta.w line_table_marks
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    lda.w equipment_place
    clc
    adc.b member_row
    cmp.b place_and_member_before
    sta.b place_and_member_before
    beq .L2
    jsr.w MenuTaskPause
    jsr.w MenuEquipPreviewList
.L2:
    plp
    rts

; @routine C2:9F05 MenuEquipScrollItems
; WHAT IT DOES: Pages and scrolls the list of things to wear.
; HOW: A page button draws the whole list again. When the cursor wants to leave the screen and there is more
; that way, the next thing is written into the row behind the edge and the list glides, unless the scrolling
; is to be quick. The rows in work RAM are then moved to match.
; WAITS: for the frames of the glide.
; Entry: only the high byte of A counts and only goes on. Exit: again only the high byte, of the last thing
; sent or as it came.
    %at($C29F05, $C29EF6)
MenuEquipScrollItems:
    sep #$20
    lda.w wearable_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    jsr.w MenuPageList
    cmp.b #$00
    beq .L1
    lda.w scroll_bar_position
    jsr.w MenuTimesFour
    sta.w scroll_bar_position
if !JP == 0
    lda.w list_top
else
    lda.w list_top_jp
endif
    sta.w wearable_scroll
    jsr.w MenuEquipDrawList
    jsr.w MenuCursorSound
    ldx.w #ver($FC1B,$FCFA)
    jmp.w MenuQueueTransfer
.L1:
    jsr.w MenuListEdge
    bmi .L2
    rts
.L2:
    lda.b menu_cursor
    sec
    sbc.b #$04
    sta.w item_chosen
    clc
    adc.w wearable_scroll
    beq .L3
    inc a
    cmp.w wearable_count
    bcc .L4
.L3:
    rts
.L4:
    ldx.w #$9303
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    lda.b #$09
    sta.w slide_rows
    jsr.w MenuListSlideStart
    lda.b pressed_directions
    bit.b #$04
    bne .L5
    dec.w wearable_scroll
    bra .L6
.L5:
    inc.w wearable_scroll
.L6:
    tdc
    lda.w item_chosen
    clc
    adc.w wearable_scroll
    tay
    lda.w wearable_counts,y
    sta.w item_count_shown
    lda.w screen_work,y
    sta.w item_chosen
    ldx.w #$53C6
    jsr.w MenuEquipDrawRow
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
    lda.w repeat_afresh
    rep #$30
    bmi .L9
    stz.w slide_distance
.L7:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    bmi .L8
    inc.w scroll_bar_position
    inc.w scroll_bar_position
.L8:
    dec.w scroll_bar_position
    dec.w slide_frames
    beq .L9
    jsr.w MenuListSlideStep
    bra .L7
.L9:
    sep #$20
    lda.w wearable_scroll
    jsr.w MenuTimesFour
    sta.w scroll_bar_position
    stz.w transfer_queue_bytes
    ldx.w #$9710
    stx.w line_table_source
    lda.b #$80
    tsb.w line_table_marks
    jsr.w MenuShiftItemRows
    stz.w slide_step
    ldx.w #ver($FC1B,$FCFA)
    jmp.w MenuQueueTransfer

; @routine C2:9FDE MenuShiftItemRows
; WHAT IT DOES: Moves the rows of the list in work RAM by one, after it has glided.
; HOW: Going down all rows move up by one. Going up they move down, and the row that came in is copied to the
; top.
; WAITS: no.
; Entry: the glide's step, whose sign says which way. Exit: nothing.
    %at($C29FDE, $C29FCF)
MenuShiftItemRows:
    rep #$20
    lda.w fade_frames
    bmi .L1
    ldx.w #$5000
    ldy.w #$4F80
    lda.w #$03FF
    mvn $7E,$7E
    rts
.L1:
    ldx.w #$52FF
    ldy.w #$537F
    lda.w #$037F
    mvp $7E,$7E
    ldx.w #$5380
    ldy.w #$4F80
    lda.w #$007F
    mvn $7E,$7E
    rts

; @routine C2:A00B MenuEquipNextMember
; WHAT IT DOES: Goes to the next or the previous character with the page buttons.
; HOW: Round from the last to the first and back. The cursor's row and the list's scroll are set to fit, and
; the character's window, values and equipment are drawn.
; WAITS: one frame if it is another character.
; Entry: nothing. Exit: nothing.
    %at($C2A00B, $C29FFC)
MenuEquipNextMember:
    php
    sep #$30
    ldx.b member_row
    lda.w menu_buttons
    and.b #$03
    beq .L4
    bit.b #$02
    bne .L1
    dex
    bpl .L2
    ldx.b members_shown_count
    dex
    dex
.L1:
    inx
    cpx.b members_shown_count
    bcc .L2
    ldx.b #$00
.L2:
    cpx.b member_row
    stx.b member_row
    stx.w member_cursor
    beq .L4
    stz.w member_scroll
    txa
    sec
    sbc.b #$02
    bmi .L3
    sta.w member_scroll
    lda.b #$02
    sta.w member_cursor
.L3:
    jsr.w MenuCursorSound
    jsr.w MenuShowMember
    jsr.w MenuEquipMarkPlace
    jsr.w MenuTaskPause
.L4:
    plp
    rts

; @routine C2:A2CD MenuEquipBackToMembers
; WHAT IT DOES: Goes back from the four places to choosing a character.
; HOW: The values are drawn as they are now, the windows for step 1 and the scroll bar come back, the columns
; stand still and the first layer is sent.
; WAITS: no.
; Entry: only the high byte of A counts, and it only goes on to the copying of the record. Exit: nothing.
    %at($C2A2CD, $C2A29E)
MenuEquipBackToMembers:
    php
    sep #$20
    stz.w slide_step
    lda.w member_cursor
    sta.b menu_cursor
    clc
    adc.w member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    ldx.w #ver($30A2,$30A8)
    jsr.w MenuDrawWorn
    ldx.w #ver($BDEF,$BC13)
    jsr.w MenuCommandsRun
    jsr.w MenuMemberScrollBar
    rep #$30
    lda.w #$969A
    sta.w line_table_source
    lda.w #$9300
    sta.w line_table_target
    lda.w #$0013
    sta.w line_table_bytes
    lda.w #$61FF
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    jsr.w MenuMarkMember
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts
