; The beginning of a battle: everything the battle keeps is set to its first values, and the party's figures
; are worked out from what they wear.

; @routine C1:FA8B BattleSetUp
; WHAT IT DOES: Prepares a battle: the enemies' and the party's records, who stands where, the lists of
; commands and items, the clocks, and everything the battle counts.
; HOW: Calls the parts one after the other. The party's equipment is copied into the records from its
; tables, and defence is the sum of stamina, armour and helmet, at most 255. For the strength of a
; weapon's blow, accuracy (for the two who shoot) or strength should be added to the weapon's power; the
; place of the weapon's record is worked out, but then the member's own address is used to look it up, so the
; byte added is one from another table. The sum is cut to 8 bits without a limit, because the test asks for a
; carry out of 16.
; WAITS: no.
; Entry: the formation and the party's saved records. Exit: nothing.
    %at($C1FA8B, $C1FA8B)
BattleSetUp:
    sep #$20
    rep #$10
    jsl BattleMakeShowParty
    jsl BattleListFighters
    tdc
    tax
    tay
.L1:
    sta.w enemy_kind,y
    iny
    cpy.w #$0400
    bcc .L1
    tdc
    tax
    tay
    stx.b battle_work_fighter
    stx.b battle_work_record
.L2:
    ldx.b battle_work_fighter
    jsl BattleMakeEnemyRecord
    inc.b battle_work_fighter
    lda.w enemies_counted
    cmp.b battle_work_fighter
    bne .L2
    jsl BattleNoteEnemyKinds
    tdc
    ldy.w #$0000
    jsl BattleCopyMemberRecord
    lda.w fighter_record
    cmp.b #$05
    bne .L3
    tdc
    lda.w fighter_level
    jsr.w BattleBareHandsWeapon
    sta.w fighter_weapon
.L3:
    ldy.w #$0001
    jsl BattleCopyMemberRecord
    lda.w second_member_record
    cmp.b #$05
    bne .L4
    tdc
    lda.w second_member_level
    jsr.w BattleBareHandsWeapon
    sta.w second_member_weapon
.L4:
    ldy.w #$0002
    jsl BattleCopyMemberRecord
    lda.w third_member_record
    cmp.b #$05
    bne .L5
    tdc
    lda.w third_member_level
    jsr.w BattleBareHandsWeapon
    sta.w third_member_weapon
.L5:
    tdc
    sta.w party_counted
    tax
.L6:
    lda.b #$FF
    sta.w who_stands,x
    sta.w who_takes_part,x
    lda.w member_sits_out,x
    bne .L7
    lda.w party_members,x
    bmi .L7
    sta.w who_stands,x
    sta.w who_takes_part,x
    inc.w party_counted
.L7:
    inx
    cpx.w #$0003
    bcc .L6
    lda.w party_counted
    clc
    adc.w enemies_counted
    sta.w fighters_counted
    tdc
    ldx.w #$0000
    ldy.w #$0000
    jsl BattleMemberElements
    ldx.w #$0001
    ldy.w #$0080
    jsl BattleMemberElements
    ldx.w #$0002
    ldy.w #$0100
    jsl BattleMemberElements
    jsl BattleNoteAccessories
    jsl BattleClearCommandLists
    ldx.w #$0000
    stx.b battle_work_item
    jsr.w BattleListSingleTechs
    jsr.w BattleListDoubleTechs
    jsr.w BattleListTripleTechs
    inc.b battle_work_item
    jsr.w BattleListSingleTechs
    jsr.w BattleListDoubleTechs
    jsr.w BattleListTripleTechs
    inc.b battle_work_item
    jsr.w BattleListSingleTechs
    jsr.w BattleListDoubleTechs
    jsr.w BattleListTripleTechs
    jsr.w BattleListItems
    jsl BattleListWeapons
    tdc
    tax
.L8:
    sta.w member_menu_entries,x
    inx
    cpx.w #$0012
    bcc .L8
    stz.w member_ready
    stz.w member_ready+1
    stz.w member_ready+2
    tdc
    tax
    sta.w targets_left
    lda.b #$FF
.L9:
    sta.w turn_targets,x
    inx
    cpx.w #$000C
    bne .L9
    jsl BattleClearShownResults
    tdc
    tax
    sta.w script_place_kept
    stx.w turn_spare_1
    stx.w turn_spare_2
    stx.w turn_spare_3
    stx.w timer_bit
    stx.w timers_run_out
.L10:
    sta.w state_countdowns,x
    inx
    cpx.w #$011E
    bne .L10
    tdc
    tax
    lda.b #$FF
.L11:
    sta.w fighter_order_drawn,x
    sta.w script_places,x
    stz.w timer_next_fighter,x
    sta.w usual_turn_waits,x
    sta.w turn_waits,x
    inx
    cpx.w #$000B
    bne .L11
.L12:
    stz.w timer_next_fighter,x
    inx
    cpx.w #$000D
    bne .L12
    tdc
    tax
    stx.b battle_work_fighter
    jsr.w BattleSetUpMemberFigures
    inc.b battle_work_fighter
    jsr.w BattleSetUpMemberFigures
    inc.b battle_work_fighter
    jsr.w BattleSetUpMemberFigures
    tdc
    tax
    stx.b battle_work_item
    stx.b battle_work_second
    stx.b battle_work_third
    lda.b #$29
    sta.b battle_work_item
    lda.b #$43
    sta.b battle_work_second
    lda.b #$06
    sta.b battle_work_third
    jsr.w BattleCopyPieceData
    lda.b #$27
    sta.b battle_work_item
    lda.b #$70
    sta.b battle_work_second
    lda.b #$03
    sta.b battle_work_third
    jsr.w BattleCopyPieceData
    lda.b #$28
    sta.b battle_work_item
    lda.b #$48
    sta.b battle_work_second
    lda.b #$03
    sta.b battle_work_third
    jsr.w BattleCopyPieceData
    lda.b #$2A
    sta.b battle_work_item
    lda.b #$4B
    sta.b battle_work_second
    lda.b #$04
    sta.b battle_work_third
    jsr.w BattleCopyPieceData
    tdc
    tax
    stx.b battle_work_fifth
    sta.w strength_loop_spare
.L13:
    rep #$20
    lda.l fighter_record_places,x
    sta.b battle_work_sixth
    tay
    tdc
    sta.b battle_factor_or_dividend
    sta.b battle_factor_or_divisor
    sta.b battle_product_or_quotient
    sep #$20
    lda.w record_stamina,y
    sta.b battle_factor_or_dividend
    lda.w record_armour_defence,y
    sta.b battle_factor_or_divisor
    lda.w record_helmet_defence,y
    rep #$20
    clc
    adc.b battle_factor_or_dividend
    adc.b battle_factor_or_divisor
    cmp.w #$00FF
    bcc .L14
    lda.w #$00FF
.L14:
    sep #$20
    sta.w record_defence,y
    tdc
    lda.w record_accessory_switches,y
    bit.b #$40
    beq .L15
    lda.w record_accessory_effect,y
    beq .L15
    sty.b battle_work_first
    ldy.w #ver($29D7,$2694)
    sty.b battle_work_table
    jsl BattleRaiseFigures
    ldy.b battle_work_first
.L15:
    tdc
    ldx.b battle_work_sixth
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
    adc.w #$0262
    tax
    lda.b battle_work_fifth
    lsr a
    tay
    tdc
    sta.b battle_factor_or_dividend
    sta.b battle_factor_or_divisor
    sep #$20
    lda.w who_stands,y
    cmp.b #$01
    beq .L16
    cmp.b #$02
    beq .L16
    ldx.b battle_work_sixth
    lda.w record_strength,x
    sta.b battle_factor_or_dividend
    bra .L17
.L16:
    ldx.b battle_work_sixth
    lda.w target_spread_or_accuracy,x
    sta.b battle_factor_or_dividend
.L17:
    lda.l battle_data_bank,x
    sta.b battle_factor_or_divisor
    rep #$20
    lda.b battle_factor_or_dividend
    clc
    adc.b battle_factor_or_divisor
    bcc .L18
    lda.w #$00FF
.L18:
    sep #$20
    sta.w area_shape_or_attack,x
    tdc
    ldx.b battle_work_fifth
    inx
    inx
    stx.b battle_work_fifth
    cpx.w #$0006
    bcs .L19
    jmp.w .L13
.L19:
    jsl BattleClearClocks
    jsl BattleSetClockLengths
    jsl BattleStartWaits
    jsl BattleEquipmentEffects
    jsl BattleClearCounters
    jsl BattleClearResults
    tdc
    tax
    jsr.w BattleMarkNearDeath
    ldx.w #$0080
    jsr.w BattleMarkNearDeath
    ldx.w #$0100
    jsr.w BattleMarkNearDeath
    rep #$20
    lda.w fighter_max_hp
    sta.w usual_most_hit_points
    lda.w second_member_most_hit_points
    sta.w usual_most_hit_points+2
    lda.w third_member_most_hit_points
    sta.w usual_most_hit_points+4
    tdc
    sep #$20
    ldy.w #$0000
    jsl BattleAccessoryAtStart
    ldy.w #$0001
    jsl BattleAccessoryAtStart
    ldy.w #$0002
    jsl BattleAccessoryAtStart
    tdc
    tax
    stx.w countdown_or_order_fighter
    stx.w wait_order_spare
    stx.w countdown_or_order_place
    stx.b battle_work_first
.L20:
    tdc
    ldx.b battle_work_first
    sta.w loot_marks_or_member_checked+3,x
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L22
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_fighter
    ldx.b battle_work_fighter
    lda.l enemy_loot_records+5,x
    beq .L21
    ldx.b battle_work_first
    lda.b #$80
    sta.w loot_marks_or_member_checked+3,x
.L21:
    ldx.b battle_work_fighter
    lda.l enemy_loot_records+4,x
    beq .L22
    ldx.b battle_work_first
    lda.w loot_marks_or_member_checked+3,x
    ora.b #$40
    sta.w loot_marks_or_member_checked+3,x
.L22:
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$08
    bcc .L20
    jsl BattleNumberFighters
    jsl BattleAccessoryGivesState
    rts

; @routine C1:FDAE BattleBareHandsWeapon
; WHAT IT DOES: Finds the weapon number that stands for bare hands at a level.
; HOW: One step for every 24 levels, from a fixed first number.
; WAITS: no.
; Entry: A the level; the carry goes through the division. Exit: A's low byte the weapon's number.
    %at($C1FDAE, $C1FDAE)
BattleBareHandsWeapon:
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0018
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.b #$44
    rts
