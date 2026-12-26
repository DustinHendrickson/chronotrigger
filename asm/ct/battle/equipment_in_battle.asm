; The battle's list of items, and what equipment does to the party's figures.

; @routine C1:CDFF BattleListItems
; WHAT IT DOES: Makes the battle's item list out of the bag.
; HOW: The list, 256 entries of 5 bytes, is emptied; then each place of the bag goes to the routine for an
; item or to the one for an empty place. Both move the places on and say when the end is reached.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CDFF, $C1CDFF)
BattleListItems:
    tdc
    tax
.L1:
    sta.w battle_item_list,x
    inx
    cpx.w #$0500
    bne .L1
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_record
    stx.b battle_work_second
    stx.b battle_work_third
.L2:
    tdc
    ldx.b battle_work_first
    lda.w bag_items,x
    bne .L3
    jsl BattleListNextPlace
    bra .L4
.L3:
    lda.w bag_counts,x
    sta.b battle_work_table
    lda.w bag_items,x
    jsl BattleListItem
.L4:
    lda.b battle_work_second
    beq .L5
    jmp.w .L2
.L5:
    rts

; @routine C1:CE36 BattleListWeaponsAndSetUpFigures
; WHAT IT DOES: Makes the short list of weapons in hand, then works out a member's figures. Nothing is known
; to reach it.
; HOW: One call, then the routine below.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1CE36, $C1CE36)
BattleListWeaponsAndSetUpFigures:
    jsl BattleListWeapons

; @routine C1:CE3A BattleSetUpMemberFigures
; WHAT IT DOES: Works out a party member's seven figures for the battle: his own, then what weapon, armour
; and helmet change.
; HOW: The plain figures are copied to the ones the battle uses; the three pieces' records, from three
; tables, then act on them.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1CE3A, $C1CE3A)
BattleSetUpMemberFigures:
    tdc
    tax
    stx.b battle_work_third
    ldx.b battle_work_fighter
    lda.w who_stands,x
    cmp.b #$FF
    bne .L1
    jmp.w .L2
.L1:
    rep #$20
    txa
    asl a
    tax
    lda.l fighter_record_places,x
    sta.b battle_work_first
    tax
    tdc
    sep #$20
    lda.w saved_strength,x
    sta.w record_strength,x
    lda.w saved_speed,x
    sta.w record_speed,x
    lda.w battle_work_fourth,x
    sta.w record_stamina,x
    lda.w saved_accuracy,x
    sta.w target_spread_or_accuracy,x
    lda.w battle_work_fifth,x
    sta.w area_entry_or_evasion,x
    lda.w battle_work_table,x
    sta.w record_magic,x
    lda.w saved_magic_defence,x
    sta.w record_magic_defence,x
    tdc
    lda.w record_weapon,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$06A4
    sta.b battle_work_second
    tdc
    sep #$20
    ldx.w #ver($29D7,$2694)
    stx.b battle_work_table
    jsl BattleWeaponRaisesFigures
    ldx.w #ver($2A03,$275C)
    stx.b battle_work_table
    jsr.w BattleAddPieceBonus
    tdc
    ldx.b battle_work_first
    lda.w battle_factor_or_dividend,x
    sec
    sbc.b #$5A
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$08C0
    sta.b battle_work_second
    tdc
    sep #$20
    ldx.w #ver($29D7,$2694)
    stx.b battle_work_table
    jsl BattleWeaponRaisesFigures
    ldx.w #ver($2A03,$275C)
    stx.b battle_work_table
    jsr.w BattleAddPieceBonus
    tdc
    ldx.b battle_work_first
    lda.w battle_frame_counter,x
    sec
    sbc.b #$7B
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$0986
    sta.b battle_work_second
    tdc
    sep #$20
    ldx.w #ver($29D7,$2694)
    stx.b battle_work_table
    jsl BattleWeaponRaisesFigures
    ldx.w #ver($2A03,$275C)
    stx.b battle_work_table
    jsr.w BattleAddPieceBonus
.L2:
    rts

; @routine C1:CF15 BattleCopyPieceData
; WHAT IT DOES: Copies the figures of one piece of equipment into the records of all three members.
; HOW: The caller says where in the record the piece's number stands, where its figures go, and how many
; bytes.
; WAITS: no.
; Entry: those three in the scratch places. Exit: nothing.
    %at($C1CF15, $C1CF15)
BattleCopyPieceData:
    tdc
    tax
    stx.b battle_work_fighter
    stx.b battle_work_record
.L1:
    ldx.b battle_work_fighter
    rep #$20
    txa
    asl a
    tax
    lda.l fighter_record_places,x
    sta.b battle_work_first
    tdc
    sep #$20
    ldy.b battle_work_first
    lda.b (battle_work_item),y
    jsl BattleItemRecord
    ldy.b battle_work_first
.L2:
    lda.l battle_data_bank,x
    sta.b (battle_work_second),y
    inx
    iny
    inc.b battle_work_record
    lda.b battle_work_record
    cmp.b battle_work_third
    bcc .L2
    tdc
    sta.b battle_work_record
    inc.b battle_work_fighter
    lda.b battle_work_fighter
    cmp.b #$03
    bcc .L1
    rts

; @routine C1:CF51 BattlePieceNothing
; WHAT IT DOES: Nothing. Nothing is known to reach it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CF51, $C1CF51)
BattlePieceNothing:
    rts

; @routine C1:CF52 BattlePieceIndexUnused
; WHAT IT DOES: Works out four times a number and throws it away. Nothing is known to reach it.
; HOW: Two branches that do the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1CF52, $C1CF52)
BattlePieceIndexUnused:
    lda.b battle_work_item
    cmp.b #$29
    bne .L1
    rep #$20
    asl a
    asl a
    clc
    bra .L2
.L1:
    rep #$20
    asl a
    asl a
    clc
.L2:
    sep #$20
    tax
    tdc
    rts

; @routine C1:CF69 BattleAddPieceBonus
; WHAT IT DOES: Adds a piece of equipment's bonus to those of four figures it is meant for.
; HOW: The last byte of its record: the low half is the bonus, bits 7 to 4 choose among the four, which stand
; one after the other. The sums wrap.
; WAITS: no.
; Entry: the piece's record and the member's in the scratch places. Exit: nothing.
    %at($C1CF69, $C1CF69)
BattleAddPieceBonus:
    tdc
    ldx.b battle_work_second
    lda.l battle_data_bank+5,x
    bne .L1
    jmp.w .L5
.L1:
    sta.b battle_work_record
    and.b #$0F
    sta.b battle_work_third
    lda.b battle_work_record
    bpl .L2
    ldx.b battle_work_first
    lda.w member_gear_bonus,x
    clc
    adc.b battle_work_third
    sta.w member_gear_bonus,x
.L2:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L3
    ldx.b battle_work_first
    lda.w state_taken_mark,x
    clc
    adc.b battle_work_third
    sta.w state_taken_mark,x
.L3:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L4
    ldx.b battle_work_first
    lda.w member_gear_bonus+2,x
    clc
    adc.b battle_work_third
    sta.w member_gear_bonus+2,x
.L4:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L5
    ldx.b battle_work_first
    lda.w member_gear_bonus+3,x
    clc
    adc.b battle_work_third
    sta.w member_gear_bonus+3,x
.L5:
    rts
