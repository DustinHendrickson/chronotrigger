; The party's members in the shop: who can wear a ware and what it would change, and changing a member's
; equipment without leaving the shop.

; @routine C2:DD7C ShopShowMembers
; WHAT IT DOES: Shows for the ware under the cursor who can wear it, who does, and what it would change.
; HOW: The upper line is emptied and the two numbers written: how many are in the bag and how many are
; worn. Then every member is worked out twice, as the member is and with the ware put on in the copy of the
; record; the attack and defence of both are compared. Those who can wear it have their figures move.
; WAITS: no.
; Entry: the ware at $04C9, 0 for none. Exit: nothing.
    %at($C2DD7C, $C2DE27)
ShopShowMembers:
    php
    rep #$30
    lda.w #$2000
    sta.w layer_1_map+132
    ldx.w #$2E84
    ldy.w #$2E86
    lda.w #$0035
    mvn $7E,$7E
    stz.w layer_1_map+914
    stz.w layer_1_map+916
    stz.w layer_1_map+1108
    stz.b member_row
    stz.b tile_map_place
    sep #$20
    lda.w item_chosen
    jsr.w MenuItemClass
    jsr.w MenuCountWearers
    tdc
    ldx.w item_class
    stx.w worn_place
    lda.l item_class_worn_places,x
    tax
    stx.b menu_work_22
    lda.w item_chosen
    beq .L1
    rep #$30
    ldx.w #$3192
    ldy.w #$04CA
    lda.w #$7E11
    jsr.w MenuNumberWrite
    ldx.w #$3254
    ldy.w #$0D82
    lda.w #$7E01
    jsr.w MenuNumberWrite
.L1:
    sep #$20
.L2:
    ldx.b member_row
    lda.w shop_members,x
    bmi .L4
    jsr.w MenuCopyMember
    ldx.w member_copy+61
    stx.w new_attack
    lda.w member_copy
    jsr.w MenuFigureSlot
    lda.b #$00
    sta.w figure_pose,y
    tyx
    jsr.w MenuCanWear
    ora.b #$00
    beq .L3
    lda.b #$0B
    sta.w figure_pose,x
    ldx.b menu_work_22
    lda.w item_chosen
    sta.w member_copy,x
    jsr.w MenuWorkOutValues
.L3:
    ldy.b tile_map_place
    jsr.w ShopShowValues
    inc.b member_row
    lda.b tile_map_place
    clc
    adc.b #$08
    sta.b tile_map_place
    bra .L2
.L4:
    plp
    rts

; @routine C2:DE21 ShopShowValues
; WHAT IT DOES: Writes a member's attack and defence as they would be, and a sign for one who wears the
; ware.
; HOW: Two numbers, one line apart.
; WAITS: no.
; Entry: Y is the member's place in the map's lines, the member at $71. Exit: nothing.
    %at($C2DE21, $C2DECC)
ShopShowValues:
    php
    sep #$30
    ldx.b member_row
    lda.w shop_member_wears,x
    beq .L1
    lda.b #$38
    sta.w layer_1_map+132,y
.L1:
    lda.b #$00
    sta.l WRDIVH
    lda.w member_copy+61
    sta.b menu_work+1
    lda.w new_attack
    sta.b menu_work
    jsr.w ShopWriteValue
    tya
    ora.b #$40
    tay
    lda.w member_copy+62
    sta.b menu_work+1
    lda.w new_defence
    sta.b menu_work
    jsr.w ShopWriteValue
    plp
    rts

; @routine C2:DE56 ShopWriteValue
; WHAT IT DOES: Writes a number from 0 to 255 in two tiles, in colours that say whether it is more, less or
; the same.
; HOW: There are tiles with whole numbers from 0 to 99, once with room for hundreds before them and once
; without. Two divisions run one after the other: by ten, for whether there is anything left of the last
; figure, and by a hundred, whose remainder is the second tile.
; WAITS: no.
; Entry: Y is the place, the new number at $00, the one compared with at $01. Exit: nothing.
    %at($C2DE56, $C2DF01)
ShopWriteValue:
    lda.b menu_work
    sta.l WRDIVL
    lda.b #$0A
    sta.l WRDIVB
    lda.b #$21
    ldx.b menu_work
    cpx.b menu_work+1
    beq .L1
    lda.b #$3D
    bcc .L1
    lda.b #$29
.L1:
    sta.w layer_1_map+1543,y
    sta.w layer_1_map+1545,y
    lda.l RDDIVL
    tax
    lda.b #$64
    sta.l WRDIVB
    txa
    clc
    adc.b #$6E
    sta.w layer_1_map+1542,y
    nop
    nop
    cpx.b #$01
    lda.l RDMPYL
    bcs .L2
    adc.b #$64
.L2:
    sta.w layer_1_map+1544,y
    rts

; @routine C2:E017 ShopMembersOpen
; WHAT IT DOES: Takes the cursor from the shop's commands to the party's members.
; HOW: The cursor goes to the member it was on last. All figures get their full colours.
; WAITS: no.
; Entry: the cursor at $54. Exit: the next step at $68.
    %at($C2E017, $C2E0C2)
ShopMembersOpen:
    php
    sep #$20
    lda.b menu_cursor
    sta.b order_list_scroll
    lda.b #$06
    sta.b menu_step
    lda.b save_slot
    sta.b menu_cursor
    ldx.w #$1004
    stx.b menu_work+2
    ldx.b members_shown_count
    stx.b menu_work+4
.L1:
    ldx.b menu_work+4
    lda.w shop_members,x
    bmi .L2
    sta.b menu_work
    jsl ShopFigureColours
    stx.b menu_work
    jsr.w ShopMemberLines
    inc.b menu_work+4
    lda.b menu_work+4
    cmp.w shop_members+8
    bcc .L1
.L2:
    ldx.w #ver($C2D5,$C114)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E058 ShopMemberLines
; WHAT IT DOES: Gives the two lines of a member's numbers their colours.
; HOW: Works out the member's place in the map.
; WAITS: no.
; Entry: which member at $00, the colours and the width at $02. Exit: nothing.
    %at($C2E058, $C2E103)
ShopMemberLines:
    php
    rep #$30
    lda.b menu_work
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.w #$3404
    sta.b tile_map_place
    ldx.w #$0002
    lda.b menu_work+2
    jsr.w MenuTextRowsColour
    plp
    rts

; @routine C2:E072 ShopMembersLight
; WHAT IT DOES: Shows all members alike or dark, and the one whose equipment is open bright.
; HOW: $03 says how for the others; for the one it is 0. The figures' colours are loaded to match.
; WAITS: no.
; Entry: the member at $71, the width and the way for the others at $02. Exit: nothing.
    %at($C2E072, $C2E11D)
ShopMembersLight:
    php
    sep #$20
    ldx.b menu_zero
    stx.b menu_work_22
    lda.b menu_work+3
    sta.b menu_work+5
.L1:
    lda.b menu_work_22
    cmp.b member_row
    bne .L2
    stz.b menu_work+3
.L2:
    lda.b menu_work_22
    sta.b menu_work
    jsr.w ShopMemberLines
    ldx.b menu_work_22
    lda.w shop_members,x
    sta.b menu_work
    jsl ShopFigureColours
    lda.b menu_work+5
    sta.b menu_work+3
    inc.b menu_work_22
    lda.b menu_work_22
    cmp.b members_shown_count
    bcc .L1
    plp
    rts

; @routine C2:E0A5 ShopEquipmentOpen
; WHAT IT DOES: Opens the equipment of the member under the cursor.
; HOW: The window with the four worn things, the list of what fits the first place, and the other members
; dark.
; WAITS: one frame.
; Entry: the cursor at $54. Exit: the member at $71.
    %at($C2E0A5, $C2E150)
ShopEquipmentOpen:
    php
    rep #$30
    stz.w text_values
    ldx.w #$0D4D
    ldy.w #$0D4F
    lda.w #$0004
    mvn $7E,$7E
    sep #$20
    lda.b menu_cursor
    sec
    sbc.b #$0C
    sta.b member_row
    jsr.w MenuCopyChosenMember
    ldx.w #ver($C309,$C148)
    jsr.w MenuCommandsRun
    ldx.w #ver($3664,$366A)
    jsr.w MenuDrawWorn
    jsr.w MenuTaskPause
    stz.b menu_cursor
    jsr.w ShopEquipmentList
    lda.b #$55
    sta.w line_table_marks
    stz.w layer_2_scroll_down+1
    dec.w help_text_part
    lda.b #$00
    jsr.w MenuHelpShow
    ldx.w #$1004
    stx.b menu_work+2
    jsr.w ShopMembersLight
    plp
    rts

; @routine C2:E0F1 ShopEquipmentList
; WHAT IT DOES: Shows the list of what fits the place of the equipment that the cursor is on.
; HOW: Marks the place, sets where the list's bar stands and uses the routine of the equipment screen.
; WAITS: no.
; Entry: the cursor at $54. Exit: nothing.
    %at($C2E0F1, $C2E19C)
ShopEquipmentList:
    php
    rep #$30
    jsr.w ShopEquipmentMark
    lda.w #$2A68
    sta.w scroll_bar_column
    jsr.w MenuEquipMakeList
    ldx.w #ver($FBF1,$FCD0)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E108 ShopEquipmentTurn
; WHAT IT DOES: Goes to the next or the last member with the page buttons while the equipment is open.
; HOW: Goes round at both ends.
; WAITS: one frame, if the member changes.
; Entry: only the high byte of A means anything and is handed on; the buttons at $0D1D. Exit: the member at
; $71.
    %at($C2E108, $C2E1B3)
ShopEquipmentTurn:
    php
    sep #$30
    ldx.b member_row
    lda.w menu_buttons
    and.b #$03
    beq .L3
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
    beq .L3
    stx.b member_row
    rep #$10
    jsr.w MenuCursorSound
    jsr.w MenuCopyChosenMember
    ldx.w #ver($C309,$C148)
    jsr.w MenuCommandsRun
    ldx.w #ver($3664,$366A)
    jsr.w MenuDrawWorn
    ldx.w #$1004
    stx.b menu_work+2
    jsr.w ShopMembersLight
    jsr.w ShopEquipmentMark
    jsr.w MenuTaskPause
.L3:
    plp
    rts

; @routine C2:E150 ShopEquipmentMark
; WHAT IT DOES: Marks the place of the equipment that the cursor is on.
; HOW: Notes the cursor's place and uses the routine of the equipment screen.
; WAITS: no.
; Entry: the cursor at $54. Exit: the place at $77.
    %at($C2E150, $C2E1FB)
ShopEquipmentMark:
    php
    sep #$20
    lda.b menu_cursor
    sta.w equipment_place
    rep #$30
    ldx.w #ver($3624,$362A)
    jsr.w MenuMarkPlace
    plp
    rts

; @routine C2:E162 ShopTryOn
; WHAT IT DOES: Shows what the thing under the cursor in the list would change if the member wore it.
; HOW: Loads the member's record again and puts the thing into the copy.
; WAITS: no.
; Entry: only the high byte of A means anything and is handed on; the cursor at $54, the list's first row
; at $0FC8. Exit: the thing at $04C9.
    %at($C2E162, $C2E20D)
ShopTryOn:
    php
    sep #$20
    jsr.w MenuCopyChosenMember
    tdc
    lda.w wearable_scroll
    clc
    adc.b menu_cursor
    sec
    sbc.b #$04
    tax
    lda.w screen_work,x
    sta.w item_chosen
    ldx.w place_in_record_or_bag
    sta.w member_copy,x
    jsr.w ShopShowChange
    ldx.w #ver($FBF1,$FCD0)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E18A ShopShowChange
; WHAT IT DOES: Works a member's values out with what is in the copy of the record, and shows which get
; better or worse.
; HOW: Seven values by a table; the colours of each are kept for the window list that writes them. One
; accessory doubles a value first.
; WAITS: no.
; Entry: the member at $71, the thing to be worn at $04C9. Exit: nothing.
    %at($C2E18A, $C2E235)
ShopShowChange:
    php
    sep #$30
    jsr.w MenuWorkOutValues
    lda.w member_copy+42
    cmp.b #$A8
    bne .L1
    asl.w new_abilities+5
.L1:
    ldx.b menu_zero
.L2:
    phx
    lda.l shop_compared_values,x
    tax
    lda.w member_copy,x
    sta.b menu_work
    lda.w new_values_base,x
    sta.w member_copy,x
    tax
    lda.b #$00
    cpx.b menu_work
    beq .L3
    lda.b #$08
    bcs .L3
    lda.b #$1C
.L3:
    plx
    sta.w text_values,x
    inx
    cpx.b #$07
    bcc .L2
    lda.b member_row
    asl a
    asl a
    asl a
    tay
    jsr.w ShopShowValues
    rep #$10
    ldx.w #ver($C318,$C157)
    jsr.w MenuCommandsRun
    lda.w item_chosen
    jsr.w MenuHelpShow
    plp
    rts
