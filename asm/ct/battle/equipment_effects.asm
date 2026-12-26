; What equipment does for a member at the start of a battle, beyond its power: figures raised, guards,
; effects of accessories.

; @routine FD:AE99 BattleNoteAccessories
; WHAT IT DOES: Notes what accessories the party wears, and whether one of them turns experience into money.
; HOW: Three copies and a count.
; WAITS: no.
; Entry: the party's records. Exit: nothing.
    %at($FDAE99, $FDAE99)
BattleNoteAccessories:
    stz.w money_for_experience
    lda.w fighter_accessory
    sta.w member_accessories
    cmp.b #$A9
    bne .L1
    inc.w money_for_experience
.L1:
    lda.w second_member_accessory
    sta.w member_accessories+1
    cmp.b #$A9
    bne .L2
    inc.w money_for_experience
.L2:
    lda.w third_member_accessory
    sta.w member_accessories+2
    cmp.b #$A9
    bne .L3
    inc.w money_for_experience
.L3:
    rtl

; @routine FD:AEC4 BattleAccessoryGivesState
; WHAT IT DOES: Gives a lasting guard to each member who wears one kind of accessory.
; HOW: One bit in the row of guards behind the first.
; WAITS: no.
; Entry: the party's records. Exit: nothing.
    %at($FDAEC4, $FDAEC4)
BattleAccessoryGivesState:
    lda.w fighter_accessory
    cmp.b #$AB
    bne .L1
    lda.w fighter_immunities
    ora.b #$04
    sta.w fighter_immunities
.L1:
    lda.w second_member_accessory
    cmp.b #$AB
    bne .L2
    lda.w second_member_guards_ill
    ora.b #$04
    sta.w second_member_guards_ill
.L2:
    lda.w third_member_accessory
    cmp.b #$AB
    bne .L3
    lda.w third_member_guards_ill
    ora.b #$04
    sta.w third_member_guards_ill
.L3:
    rtl

; @routine FD:B033 BattleItemRecord
; WHAT IT DOES: Finds the record of an item in the ROM.
; HOW: Weapons, armour, helmets, accessories and the items to use each have a table of their own, with
; records of 5, 3, 3, 4 and 4 bytes; the number tells which. For a number behind the last item the offset
; that came in goes out.
; WAITS: no.
; Entry: A the item, X an offset. Exit: X the record's offset in its bank.
    %at($FDB033, $FDB033)
BattleItemRecord:
    cmp.b #$5A
    bcs .L1
    tax
    stx.b battle_factor_or_dividend
    lda.b #$05
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$0262
    tax
    tdc
    sep #$20
    jmp.w .L5
.L1:
    cmp.b #$7B
    bcs .L2
    sec
    sbc.b #$5A
    tax
    stx.b battle_factor_or_dividend
    lda.b #$03
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$047E
    tax
    tdc
    sep #$20
    bra .L5
.L2:
    cmp.b #$94
    bcs .L3
    sec
    sbc.b #$7B
    tax
    stx.b battle_factor_or_dividend
    lda.b #$03
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$04E1
    tax
    tdc
    sep #$20
    bra .L5
.L3:
    cmp.b #$BC
    bcs .L4
    sec
    sbc.b #$94
    tax
    stx.b battle_factor_or_dividend
    lda.b #$04
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$052C
    tax
    tdc
    sep #$20
    bra .L5
.L4:
    cmp.b #$F2
    bcs .L5
    sec
    sbc.b #$BC
    tax
    stx.b battle_factor_or_dividend
    lda.b #$04
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$05CC
    tax
    tdc
    sep #$20
.L5:
    rtl

; @routine FD:B141 BattleWeaponRaisesFigures
; WHAT IT DOES: Raises a member's figures by what his weapon gives.
; HOW: The weapon's record names an entry of the table of such gifts; 0 is none.
; WAITS: no.
; Entry: the record's offset at $08, the member's record at $00, the table at $0E. Exit: nothing.
    %at($FDB141, $FDB141)
BattleWeaponRaisesFigures:
    tdc
    ldx.b battle_work_second
    lda.l item_entry_4,x
    bne BattleRaiseFigures
    jmp.w BattleFiguresRaised

; @routine FD:B14D BattleRaiseFigures
; WHAT IT DOES: Raises some of a member's figures by the same amount.
; HOW: An entry has a byte with a bit for each figure, from the highest: strength, speed, stamina, accuracy,
; evasion, magic, magic defence; and a byte with the amount. Speed stops at 16, evasion at 255 and the others
; at 99.
; WAITS: no.
; Entry: A the entry's number, the member's record at $00, the table at $0E. Exit: the carry.
    %at($FDB14D, $FDB14D)
BattleRaiseFigures:
    rep #$20
    asl a
    clc
    adc.b battle_work_table
    tax
    tdc
    sep #$20
    stx.b battle_work_fourth
    lda.l item_entry_1,x
    sta.b battle_work_third
    lda.l battle_data_bank,x
    sta.b battle_work_record
    bpl .L2
    ldx.b battle_work_first
    lda.w record_strength,x
    clc
    adc.b battle_work_third
    cmp.b #$63
    bcc .L1
    lda.b #$63
.L1:
    sta.w record_strength,x
.L2:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L4
    ldx.b battle_work_first
    lda.w record_speed,x
    clc
    adc.b battle_work_third
    cmp.b #$10
    bcc .L3
    lda.b #$10
.L3:
    sta.w record_speed,x
.L4:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L6
    ldx.b battle_work_first
    lda.w record_stamina,x
    clc
    adc.b battle_work_third
    cmp.b #$63
    bcc .L5
    lda.b #$63
.L5:
    sta.w record_stamina,x
.L6:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L8
    ldx.b battle_work_first
    lda.w target_spread_or_accuracy,x
    clc
    adc.b battle_work_third
    cmp.b #$63
    bcc .L7
    lda.b #$63
.L7:
    sta.w target_spread_or_accuracy,x
.L8:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L10
    ldx.b battle_work_first
    lda.w area_entry_or_evasion,x
    clc
    adc.b battle_work_third
    bcc .L9
    lda.b #$FF
.L9:
    sta.w area_entry_or_evasion,x
.L10:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl .L12
    ldx.b battle_work_first
    lda.w record_magic,x
    clc
    adc.b battle_work_third
    cmp.b #$63
    bcc .L11
    lda.b #$63
.L11:
    sta.w record_magic,x
.L12:
    asl.b battle_work_record
    lda.b battle_work_record
    bpl BattleFiguresRaised
    ldx.b battle_work_first
    lda.w record_magic_defence,x
    clc
    adc.b battle_work_third
    cmp.b #$63
    bcc .L13
    lda.b #$63
.L13:
    sta.w record_magic_defence,x

; @routine FD:B200 BattleFiguresRaised
; WHAT IT DOES: Nothing: the common end of the two routines before it.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB200, $FDB200)
BattleFiguresRaised:
    rtl

; @routine FD:B363 BattleAccessoryAtStart
; WHAT IT DOES: Gives a member the state his accessory brings, and more hit points if it is one of two kinds.
; HOW: The accessory's record, copied into the member's, says in which row of states and which bits. One of
; the two kinds adds a quarter to the most hit points, the other a half, up to 999. A second mark of the
; record is tested, but nothing depends on it.
; WAITS: no.
; Entry: Y the place in the party. Exit: nothing.
    %at($FDB363, $FDB363)
BattleAccessoryAtStart:
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_fighter
    stx.b battle_work_record
    lda.w who_stands,y
    cmp.b #$FF
    beq .L7
    rep #$20
    tya
    xba
    lsr a
    tax
    sta.b battle_work_fighter
    tdc
    sep #$20
    lda.w fighter_accessory_starts,x
    bit.b #$80
    beq .L1
    tdc
    lda.w fighter_accessory_value,x
    sta.b battle_work_first
    lda.w fighter_accessory_row,x
    sta.b battle_work_record
    rep #$20
    txa
    clc
    adc.b battle_work_record
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    ora.b battle_work_first
    sta.w fighter_down_state,x
.L1:
    ldx.b battle_work_fighter
    lda.w fighter_accessory_starts,x
    bit.b #$40
    beq .L2
.L2:
    lda.w fighter_accessory,x
    cmp.b #$A0
    bne .L4
    rep #$20
    lda.w fighter_max_hp,x
    lsr a
    lsr a
    clc
    adc.w fighter_max_hp,x
    cmp.w #$03E7
    bcc .L3
    lda.w #$03E7
.L3:
    sta.w fighter_max_hp,x
    bra .L6
.L4:
    sep #$20
    lda.w fighter_accessory,x
    cmp.b #$A1
    bne .L6
    rep #$20
    lda.w fighter_max_hp,x
    lsr a
    clc
    adc.w fighter_max_hp,x
    cmp.w #$03E7
    bcc .L5
    lda.w #$03E7
.L5:
    sta.w fighter_max_hp,x
.L6:
    tdc
    sep #$20
.L7:
    rtl

; @routine FD:B3EB BattleWeaponSurerCritical
; WHAT IT DOES: Raises the chance of a critical hit to 50 in 100 for a member with one of two weapons.
; HOW: The caller has seen that he also wears the accessory it takes.
; WAITS: no.
; Entry: X the member's record. Exit: nothing.
    %at($FDB3EB, $FDB3EB)
BattleWeaponSurerCritical:
    lda.w fighter_weapon,x
    cmp.b #$3D
    beq .L1
    cmp.b #$42
    bne .L2
.L1:
    lda.b #$32
    sta.w fighter_critical_chance,x
    bra .L2
.L2:
    rtl

; @routine FD:B3FE BattleMemberElements
; WHAT IT DOES: Sets how a member takes the four elements: as usual, and his own a little better.
; HOW: The figure for an element divides 4 times the damage, so 4 is the usual one; for his own he gets 5.
; His element is a bit of the record's second byte.
; WAITS: no.
; Entry: X the place in the party, Y his record. Exit: nothing.
    %at($FDB3FE, $FDB3FE)
BattleMemberElements:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L5
    lda.b #$04
    sta.w fighter_element_figures,y
    sta.w fighter_element_figures+1,y
    sta.w fighter_element_figures+2,y
    sta.w fighter_element_figures+3,y
    lda.w fighter_element,y
    bit.b #$80
    beq .L1
    bra .L4
.L1:
    bit.b #$40
    beq .L2
    iny
    bra .L4
.L2:
    bit.b #$20
    beq .L3
    iny
    iny
    bra .L4
.L3:
    bit.b #$10
    beq .L5
    iny
    iny
    iny
.L4:
    lda.b #$05
    sta.w fighter_element_figures,y
.L5:
    rtl

; @routine FD:B555 BattleEquipmentEffects
; WHAT IT DOES: Lets the equipment's lasting effects act when the battle begins, and empties some lists.
; HOW: First the accessory that makes two weapons hit critically more often. Then for each member the effect
; of two pieces he wears: if it is of the kind that sets bits, the table of effects says in which field and
; which bits.
; WAITS: no.
; Entry: the party's records, the notes of their accessories. Exit: nothing.
    %at($FDB555, $FDB555)
BattleEquipmentEffects:
    tdc
    tax
.L1:
    sta.w attack_step,x
    inx
    cpx.w #$0011
    bcc .L1
    tdc
    tax
.L2:
    sta.w last_attack_notes+12,x
    sta.w fighter_wanted_moves+3,x
    inx
    cpx.w #$0020
    bcc .L2
    lda.w member_accessories
    cmp.b #$B3
    bne .L3
    ldx.w #$0000
    jsl BattleWeaponSurerCritical
.L3:
    lda.w member_accessories+1
    cmp.b #$B3
    bne .L4
    ldx.w #$0080
    jsl BattleWeaponSurerCritical
.L4:
    lda.w member_accessories+2
    cmp.b #$B3
    bne .L5
    ldx.w #$0100
    jsl BattleWeaponSurerCritical
.L5:
    tdc
    lda.w first_armour_effect_kind
    cmp.b #$01
    bne .L6
    lda.w first_armour_effect
    asl a
    clc
    adc.w first_armour_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w fighter_record,y
    ora.l added_effect_records+1,x
    sta.w fighter_record,y
.L6:
    lda.w second_armour_effect_kind
    cmp.b #$01
    bne .L7
    lda.w second_armour_effect
    asl a
    clc
    adc.w second_armour_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w second_member_record,y
    ora.l added_effect_records+1,x
    sta.w second_member_record,y
.L7:
    lda.w third_armour_effect_kind
    cmp.b #$01
    bne .L8
    lda.w third_armour_effect
    asl a
    clc
    adc.w third_armour_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w third_member_record,y
    ora.l added_effect_records+1,x
    sta.w third_member_record,y
.L8:
    tdc
    lda.w first_helmet_effect_kind
    cmp.b #$01
    bne .L9
    lda.w first_helmet_effect
    asl a
    clc
    adc.w first_helmet_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w fighter_record,y
    ora.l added_effect_records+1,x
    sta.w fighter_record,y
.L9:
    lda.w second_helmet_effect_kind
    cmp.b #$01
    bne .L10
    lda.w second_helmet_effect
    asl a
    clc
    adc.w second_helmet_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w second_member_record,y
    ora.l added_effect_records+1,x
    sta.w second_member_record,y
.L10:
    lda.w third_helmet_effect_kind
    cmp.b #$01
    bne .L11
    lda.w third_helmet_effect
    asl a
    clc
    adc.w third_helmet_effect
    tax
    lda.l added_effect_records,x
    tay
    lda.w third_member_record,y
    ora.l added_effect_records+1,x
    sta.w third_member_record,y
.L11:
    rtl
