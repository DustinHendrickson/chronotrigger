; The equipment screen, second half: the four places, the list of what can be worn there, and what
; it would change.

; @routine C2:A321 MenuEquipOpenPlaces
; WHAT IT DOES: Opens the part of the equipment screen with the four places of one character.
; HOW: His window is drawn at the first place, the columns under it are levelled, and the cursor goes to the
; weapon.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A321, $C2A2F2)
MenuEquipOpenPlaces:
    php
    rep #$30
    ldx.w #ver($BE6D,$BC91)
    jsr.w MenuCommandsRun
    lda.w member_cursor
    clc
    adc.w member_scroll
    and.w #$00FF
    sta.b member_row
    jsr.w MenuCopyChosenMember
    lda.w #$2E00
    sta.b tile_map_place
    jsr.w MenuDrawMemberWindow
    lda.w #$40FF
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    lda.w #$969A
    sta.w line_table_source
    lda.w #$9300
    sta.w line_table_target
    lda.w #$0025
    sta.w line_table_bytes
    sep #$20
    stz.b menu_cursor
    jsr.w MenuEquipPlaceName
    inc.w palettes_changed
    dec.w scroll_bar_off
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    lda.b #$C5
    sta.w line_table_marks
    plp
    rts

; @routine C2:A38B MenuEquipPlaceName
; WHAT IT DOES: Writes the name of the place the cursor is at.
; HOW: The place is noted at $77. The names stand one behind the other, ten letters each, eight in the
; Japanese version. The finished line is copied into the other half of the layer's map as well.
; WAITS: no.
; Entry: the cursor at $54. Exit: nothing.
    %at($C2A38B, $C2A35C)
MenuEquipPlaceName:
    php
    sep #$20
    tdc
    lda.b menu_cursor
    sta.w equipment_place
    rep #$30
    asl a
if !JP == 0
    sta.b menu_work
endif
    asl a
    asl a
if !JP == 0
    adc.b menu_work
    adc.w #$A3BA
else
    adc.w #$A387
endif
    tay
    stz.b text_tile
    ldx.w #$3086
    lda.w #$C20A
    jsr.w MenuTextWrite
    ldx.w #$3040
    ldy.w #$3840
    lda.w #$007F
    mvn $7E,$7E
    plp
    rts

; @routine C2:A3E2 MenuEquipMarkPlace
; WHAT IT DOES: Shows the place the cursor is at bright and the other three dull.
; HOW: Hands over where the four lines begin on this screen.
; WAITS: no.
; Entry: the place at $77. Exit: nothing.
    %at($C2A3E2, $C2A3A9)
MenuEquipMarkPlace:
    php
    rep #$30
    ldx.w #ver($3062,$3068)
    jsr.w MenuMarkPlace
    plp
    rts

; @routine C2:A3ED MenuMarkPlace
; WHAT IT DOES: Gives the four lines of equipment their palettes, the one at $77 its own.
; HOW: One line after the other, two rows of the tile map apart.
; WAITS: no.
; Entry: where the first line lies in the tile map. Exit: nothing.
    %at($C2A3ED, $C2A3B4)
MenuMarkPlace:
    stx.b tile_map_place
    lda.w equipment_place
    and.w #$00FF
    sta.b menu_work
    stz.b menu_work+2
.L1:
    lda.w #ver($1C0B,$1C09)
    ldx.b menu_work
    cpx.b menu_work+2
    bne .L2
    lda.w #ver($000B,$0009)
.L2:
    jsr.w MenuTextLineAttributes
    inc.b menu_work+2
    lda.b tile_map_place
    clc
    adc.w #$0080
    sta.b tile_map_place
    lda.b menu_work+2
    cmp.w #$0004
    bcc .L1
    rts

; @routine C2:A41A MenuEquipOpenList
; WHAT IT DOES: Opens the list of things to wear and puts the cursor on the first.
; HOW: The window opens, then the list is made and drawn. The help text at the bottom should be that of the
; first thing; the index is left over from the lines before, so it is made for the thing 37 places further
; on. The next step of the screen puts it right.
; WAITS: for the frames in which the window opens.
; Entry: nothing. Exit: nothing.
    %at($C2A41A, $C2A3E1)
MenuEquipOpenList:
    php
    sep #$20
    jsr.w MenuEquipListIn
    ldx.w #ver($BEEC,$BD10)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #$4268
    stx.w scroll_bar_column
    jsr.w MenuEquipMakeList
    ldx.w #$969A
    stx.w line_table_source
    ldx.w #$9300
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    lda.w screen_work,x
    jsr.w MenuHelpShow
if !JP == 0
    inc.w menu_tasks+17
endif
    lda.b #$DF
    sta.w line_table_marks
    lda.b #$04
    sta.b menu_cursor
    plp
    jmp.w MenuCursorSound

; @routine C2:A45D MenuEquipPreviewList
; WHAT IT DOES: Shows the list of things to wear beside the four places while the cursor is still on those.
; HOW: Sets where the scroll bar stands and makes the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A45D, $C2A421)
MenuEquipPreviewList:
    ldx.w #$6268
    stx.w scroll_bar_column

; @routine C2:A463 MenuEquipMakeList
; WHAT IT DOES: Makes and draws the list of what can be worn in the chosen place, from its beginning.
; HOW: Where the place lies in a character's record is kept at $0D26. Eight rows are shown, the cursor's rows
; begin at 4; the scroll bar has four steps for each row.
; WAITS: no.
; Entry: the place at $77. Exit: only the high byte counts, and only for calls it is handed on to.
    %at($C2A463, $C2A427)
MenuEquipMakeList:
    php
    rep #$30
    jsr.w MenuListEquipment
    lda.w #$1500
    sta.l WRDIVL
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    sep #$30
    stz.w wearable_scroll
    stz.w place_in_record_high
    ldx.w equipment_place
    lda.l equipment_record_places,x
    sta.w place_in_record_or_bag
    lda.b #$04
if !JP == 0
    sta.w list_first_cursor
else
    sta.w list_first_cursor_jp
endif
    lda.b #$08
    sta.b menu_work
    ldy.w wearable_count
    jsr.w MenuListSize
    lda.w scroll_bar_end
    jsr.w MenuTimesFour
    sta.w scroll_bar_end
    stz.w scroll_bar_position
    jsr.w MenuStartScrollBar
    jsr.w MenuEquipDrawList
    plp
    rts

; @routine C2:A569 MenuEquipDrawList
; WHAT IT DOES: Draws the eight rows of the list that are on the screen.
; HOW: From the first row shown. After the end of the list the rows stay empty. The Japanese version has the
; counts too.
; WAITS: no.
; Entry: nothing. Exit: only the high byte counts, and only for calls it is handed on to.
    %at($C2A569, $C2A52D)
MenuEquipDrawList:
    php
    rep #$30
    ldy.w #$0008
    sty.b menu_work_22
    ldx.w #$4FC6
    lda.w wearable_scroll
    and.w #$00FF
    tay
.L1:
    sep #$20
if !JP
    lda.w wearable_counts,y
    sta.w item_count_shown
endif
    lda.w screen_work,y
    sta.w item_chosen
    beq .L2
    iny
.L2:
    rep #$30
    phx
    phy
    jsr.w MenuEquipDrawRow
    ply
    pla
    clc
    adc.w #$0080
    tax
    dec.b menu_work_22
    bne .L1
    plp
    rts

; @routine C2:A59A MenuEquipDrawRow
; WHAT IT DOES: Writes one row of the list.
; HOW: The item's name without its first letter, the picture of its kind; the Japanese version writes the
; count behind it. For no item blanks are written.
; WAITS: no.
; Entry: where in the tile map; the item at $04C9, the count at $04CA. Exit: nothing.
    %at($C2A59A, $C2A564)
MenuEquipDrawRow:
    php
    rep #$30
    lda.w #$2000
    sta.b text_tile
    lda.w item_chosen
    and.w #$00FF
    beq .L1
    jsr.w MenuItemNameFind
    dec a
    iny
    jsr.w MenuTextWrite
if !JP
    ldy.w #$04CA
    lda.w #$7E11
    jsr.w MenuNumberWrite
endif
    stz.b text_tile
    plp
    rts
.L1:
    ldy.w #$9B76
    lda.w #$7E0A
    jsr.w MenuTextWrite
    stz.b text_tile
    plp
    rts

; @routine C2:A5C3 MenuEquipTryItem
; WHAT IT DOES: Shows what the thing under the cursor would change, and what it is.
; HOW: The thing is put on in the copy of the character's record.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A5C3, $C2A596)
MenuEquipTryItem:
    php
    sep #$21
    tdc
    lda.w wearable_scroll
    sbc.b #$04
    clc
    adc.b menu_cursor
    tax
    lda.w screen_work,x
    sta.w item_chosen
    ldx.w place_in_record_or_bag
    sta.w member_copy,x
    jsr.w MenuEquipCompare
    lda.w item_chosen
    jsr.w MenuHelpShow
    plp
    rts

; @routine C2:A5E7 MenuEquipCompare
; WHAT IT DOES: Works out the values with the thing that is tried on and draws them, better ones and worse
; ones each in a colour of their own.
; HOW: Nine values of one byte are compared with those in the record, then the most hit points; for each the
; look of the number is noted. As when a thing is really put on, accessory $A8 doubles one ability.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A5E7, $C2A5BA)
MenuEquipCompare:
    php
    sep #$30
    jsr.w MenuWorkOutValues
    lda.w member_copy+42
    cmp.b #$A8
    bne .L1
    asl.w new_abilities+5
.L1:
    ldy.b menu_zero
    tyx
.L2:
    phx
    lda.l equip_compared_values,x
    tax
    lda.w member_copy,x
    sta.b menu_work
    lda.w new_values_base,x
    tax
    lda.b #$00
    cpx.b menu_work
    beq .L3
    lda.b #$08
    bcs .L3
    lda.b #$1C
.L3:
    sta.w text_values,y
    iny
    plx
    inx
    cpx.b #$09
    bcc .L2
    rep #$10
    lda.b #$00
    ldx.w new_most_hit_points
    cpx.w member_copy+63
    beq .L4
    lda.b #$08
    bcs .L4
    lda.b #$1C
.L4:
    sta.w hit_points_look
    ldx.w #ver($BEE2,$BD06)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:A6F0 MenuDrawWorn
; WHAT IT DOES: Writes the names of the four things the character wears.
; HOW: They are first put in the order of the screen: weapon, helmet, armour, accessory. The reads and writes
; are of words, so each one's second byte is written over by the next.
; WAITS: no.
; Entry: where the first name goes in the tile map. Exit: only the high byte counts, and only for calls it is
; handed on to.
    %at($C2A6F0, $C2A6C3)
MenuDrawWorn:
    php
    rep #$30
    lda.w member_copy+41
    sta.w menu_work_block
    lda.w member_copy+39
    sta.w menu_work_block+1
    lda.w member_copy+42
    sta.w menu_work_block+3
    ldy.b menu_zero
.L1:
    phx
    lda.w menu_work_block,y
    iny
    phy
    jsr.w MenuItemNameWrite
    ply
    pla
    clc
    adc.w #$0080
    tax
    cpy.w #$0004
    bcc .L1
    plp
    rts
