; The party's records in the battle: copied from the saved ones, or from fixed ones for a battle that is only
; a show.

; @routine FD:AE52 BattleCopyMemberRecord
; WHAT IT DOES: Copies a party member's saved record into the battle.
; HOW: 80 bytes, and the other 48 of the battle's record are emptied. Nothing is done for an empty place.
; WAITS: no.
; Entry: Y the place in the party. Exit: nothing.
    %at($FDAE52, $FDAE52)
BattleCopyMemberRecord:
    tdc
    lda.w who_stands,y
    bmi .L3
    tax
    stx.b battle_work_fighter
    tya
    asl a
    tax
    stx.b battle_work_first
    rep #$20
    ldx.b battle_work_first
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    sta.b battle_work_first
    ldx.b battle_work_fighter
    stx.b battle_factor_or_divisor
    ldx.w #$0050
    stx.b battle_factor_or_dividend
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
.L1:
    lda.w member_records,x
    sta.w battle_work_first,y
    iny
    inx
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$50
    bcc .L1
.L2:
    tdc
    sta.w battle_work_first,y
    iny
    inc.b battle_work_first
    lda.b battle_work_first
    bpl .L2
.L3:
    rtl

; @routine FD:B2DE BattleMakeShowParty
; WHAT IT DOES: Makes a party for a battle that is only a show.
; HOW: Only when the battle is marked as one. All characters get the same first equipment, then each gets
; four words of his own, from one of several lists that the show's number picks.
; WAITS: no.
; Entry: the marks and the number of the show. Exit: nothing.
    %at($FDB2DE, $FDB2DE)
BattleMakeShowParty:
    lda.w battle_setup_flags
    bit.b #$20
    bne .L1
    jmp.w .L3
.L1:
    jsr.w BattleShowRecordsAndItems
    tdc
    lda.w fixed_orders_number
    asl a
    tax
    rep #$20
    lda.l show_party_lists,x
    tax
    tdc
    sep #$20
    tdc
    tay
.L2:
    lda.b #$23
    sta.w member_records+11,y
    sta.w member_records+14,y
    lda.b #$80
    sta.w member_records+12,y
    rep #$20
    lda.l extra_layer_3_tiles,x
    sta.w member_records+3,y
    inx
    inx
    lda.l extra_layer_3_tiles,x
    sta.w member_records+5,y
    inx
    inx
    lda.l extra_layer_3_tiles,x
    sta.w member_records+7,y
    inx
    inx
    lda.l extra_layer_3_tiles,x
    sta.w member_records+9,y
    tya
    clc
    adc.w #$0050
    tay
    tdc
    inx
    inx
    sep #$20
    cpy.w #$0280
    bcc .L2
.L3:
    rtl

; @routine FD:B33F BattleShowRecordsAndItems
; WHAT IT DOES: Sets the saved records and the store of items to what a show begins with.
; HOW: Seven records from a table. The store gets one kind after the other, 256 of them; the loop goes on
; over the counts behind it and gives each kind as many as its number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB33F, $FDB33F)
BattleShowRecordsAndItems:
    stz.w show_spare_mark
    lda.b #$03
    sta.w party_counted
    tdc
    tax
.L1:
    lda.l battle_data_bank,x
    sta.w member_records,x
    inx
    cpx.w #$0230
    bcc .L1
    tdc
    tax
.L2:
    txa
    sta.w bag_items,x
    inx
    cpx.w #$0200
    bne .L2
    rts
