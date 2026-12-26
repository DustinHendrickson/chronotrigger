; What a battle hands back to the game: the party's records and the items found, taken back or left over.

; @routine C1:B442 BattleKeepPartyRecords
; WHAT IT DOES: Copies the party members' records back to the characters' sheets after the battle.
; HOW: 80 bytes each, to the sheet of the character who stands in that place of the party; empty places are
; left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B442, $C1B442)
BattleKeepPartyRecords:
    tdc
    tax
    stx.b battle_work_first
.L1:
    lda.w party_members,x
    cmp.b #$FF
    beq .L3
    tax
    stx.b battle_factor_or_divisor
    ldx.w #$0050
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_fighter
    rep #$20
    lda.b battle_work_first
    xba
    lsr a
    sta.b battle_work_record
    tdc
    sep #$20
    tay
.L2:
    ldx.b battle_work_record
    lda.w fighter_record,x
    inx
    stx.b battle_work_record
    ldx.b battle_work_fighter
    sta.w member_records,x
    inx
    stx.b battle_work_fighter
    iny
    cpy.w #$0050
    bcc .L2
.L3:
    inc.b battle_work_first
    ldx.b battle_work_first
    cpx.w #$0003
    bcc .L1
    rts

; @routine C1:B4E9 BattleKeepItems
; WHAT IT DOES: Puts the battle's list of items back into the bag, with the numbers that are left.
; HOW: Items already chosen in a menu but not used go back first. An item the bag holds gets the new number
; there, and its place is emptied if that is 0; another goes into the first empty place. With the bag full
; the rest is dropped.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B4E9, $C1B4E9)
BattleKeepItems:
    lda.b #$00
    sta.b partner_in_hand
    jsr.w BattleGiveBackChosenItem
    lda.b #$01
    sta.b partner_in_hand
    jsr.w BattleGiveBackChosenItem
    lda.b #$02
    sta.b partner_in_hand
    jsr.w BattleGiveBackChosenItem
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_fighter
.L1:
    ldx.b battle_work_fighter
    lda.w battle_item_list,x
    bne .L2
    jmp.w .L9
.L2:
    ldx.w #$0000
.L3:
    cmp.w bag_items,x
    beq .L4
    inx
    cpx.w #$0100
    bcc .L3
    bra .L6
.L4:
    stx.b battle_work_first
    ldx.b battle_work_fighter
    lda.w battle_item_list+3,x
    bne .L5
    ldx.b battle_work_first
    sta.w bag_items,x
.L5:
    ldx.b battle_work_first
    sta.w bag_counts,x
    bra .L9
.L6:
    tdc
    tax
.L7:
    lda.w bag_items,x
    cmp.b #$00
    beq .L8
    inx
    cpx.w #$0100
    bne .L7
    bra .L10
.L8:
    stx.b battle_work_record
    ldx.b battle_work_fighter
    lda.w battle_item_list,x
    ldx.b battle_work_record
    sta.w bag_items,x
    ldx.b battle_work_fighter
    lda.w battle_item_list+3,x
    ldx.b battle_work_record
    sta.w bag_counts,x
.L9:
    rep #$20
    lda.b battle_work_fighter
    clc
    adc.w #$0005
    sta.b battle_work_fighter
    tdc
    sep #$20
    ldx.b battle_work_fighter
    cpx.w #$0500
    beq .L10
    bra .L1
.L10:
    stz.b battle_work_fighter+1
    stz.b saved_most_hit_points
    rts

; @routine C1:B6D1 BattleGiveBackChosenItem
; WHAT IT DOES: Puts an item back that a member had chosen in the menu but will not use.
; HOW: Bit 6 of the second byte of his menu entry says that one was taken; the number of that item in the
; battle's list goes up by one.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1B6D1, $C1B6D1)
BattleGiveBackChosenItem:
    phx
    tdc
    lda.b partner_in_hand
    asl a
    asl a
    asl a
    sec
    sbc.b partner_in_hand
    tax
    lda.w member_menu_entries+1,x
    bit.b #$40
    beq .L3
    and.b #$BF
    sta.w member_menu_entries+1,x
    lda.w member_menu_entries+6,x
    sta.b battle_work_table
    tdc
    tax
    tay
.L1:
    lda.w battle_item_list,x
    cmp.b battle_work_table
    beq .L2
    inx
    inx
    inx
    inx
    inx
    iny
    cpy.w #$0100
    bcc .L1
    bra .L3
.L2:
    lda.w battle_item_list+3,x
    inc a
    sta.w battle_item_list+3,x
.L3:
    plx
    rts
