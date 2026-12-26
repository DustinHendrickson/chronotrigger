; A party member's attack or tech, step by step: up to three, one for each of those who take part.

; @routine C1:D523 BattleMemberTechnique
; WHAT IT DOES: Carries out a party member's attack or tech: what each step does to each target goes into the
; lists of results.
; HOW: The tech's record names the characters and up to three steps, one after the other, with the figures of
; each. A plain attack whose target is gone takes the stand-in or draws another enemy. Two flags of the
; record go to every step. A step that missed should end the tech if the record says so, but that flag is
; read from work RAM at the record's offset, not from the record. At the end the steps' results are added up
; if the record asks for it. If somebody has not the MP or has his techs locked, nothing is done, except in a
; plain attack.
; WAITS: no.
; Entry: the tech and its targets. Exit: the lists; A's high byte and the carry as the last call left them.
    %at($C1D523, $C1D523)
BattleMemberTechnique:
    jsl BattleClearResults
    tdc
    tax
    stx.w action_whole_damage
    stz.w theft_outcome
    lda.w turn_action
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w tech_record_offset
    tdc
    ldx.w tech_record_offset
    lda.l tech_data_records,x
    and.b #$7F
    tax
    stx.b battle_work_first
    rep #$20
    asl a
    clc
    adc.b battle_work_first
    sta.w tech_group_offset
    tdc
    sep #$20
    ldx.w tech_group_offset
    lda.l tech_groups,x
    sta.w tech_characters
    lda.l tech_groups+1,x
    sta.w tech_characters+1
    lda.l tech_groups+2,x
    sta.w tech_characters+2
    jsr.w BattleCannotUseTech
    cmp.b #$00
    beq .L1
    lda.w member_order_kind
    bit.b #$80
    bne .L1
    jmp.w .L21
.L1:
    stz.w attack_step_number
    stz.w attack_step_count
    stz.w tech_wide_flags
    stz.w shown_page
    ldx.w tech_record_offset
    lda.l tech_data_records+1,x
    and.b #$40
    beq .L2
    lda.w tech_wide_flags
    ora.b #$20
    sta.w tech_wide_flags
.L2:
    lda.l tech_data_records+1,x
    and.b #$20
    beq .L3
    lda.w tech_wide_flags
    ora.b #$10
    sta.w tech_wide_flags
.L3:
    lda.w targets_left
    sta.w kept_target_count
.L4:
    tdc
    lda.w kept_target_count
    sta.w targets_left
    lda.w attack_step_number
    rep #$20
    clc
    adc.w tech_record_offset
    tax
    tdc
    sep #$20
    lda.l tech_data_records+5,x
    sta.w attack_step_record
    bit.b #$80
    beq .L5
    jmp.w .L18
.L5:
    tax
    stx.w battle_factor_or_dividend
    lda.b #$0C
    tax
    stx.w battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w step_record_offset
    tdc
    tay
.L6:
    lda.l attack_step_records,x
    sta.w attack_step,y
    inx
    iny
    cpy.w #$000C
    bcc .L6
    lda.w attack_step_number
    tax
    lda.w tech_characters,x
    tax
    lda.w member_place_of,x
    cmp.b #$FF
    bne .L7
    jmp.w .L21
.L7:
    sta.w step_actor
    lda.w attack_step_number
    rep #$20
    clc
    adc.w tech_record_offset
    tax
    tdc
    sep #$20
    lda.l tech_data_records+8,x
    sta.w step_effect
    jsr.w BattleFetchAttackFlags
    lda.w attack_flags
    ora.w tech_wide_flags
    sta.w attack_flags
    lda.w step_actor
    sta.w turn_actor
    cmp.b #$03
    bcc .L8
    jmp.w .L15
.L8:
    lda.w action_kind
    cmp.b #$02
    beq .L13
    ldx.w #$0003
.L9:
    lda.w who_stands,x
    cmp.b #$FF
    bne .L10
    inx
    cpx.w #$000B
    bcc .L9
    inc.w action_failed
    jmp.w .L21
.L10:
    txy
    lda.w chosen_targets
    cmp.b #$FF
    beq .L11
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L12
    lda.w fighter_stand_in,x
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L12
.L11:
    ldx.w #$0003
    lda.b #$0B
    jsr.w BattleRandomBetween
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L11
.L12:
    txa
    sta.w chosen_targets
    sta.w turn_targets
    jsr.w BattleOrderMainTarget
.L13:
    ldx.w tech_record_offset
    lda.l tech_data_records+2,x
    ora.w turn_actor
    sta.w attack_note
    lda.w turn_action
    sta.w attack_note+1
    lda.l tech_data_records+3,x
    sta.w attack_note+2
    stz.w attack_note+3
    lda.w action_kind
    cmp.b #$02
    beq .L14
    stz.w attack_note+1
    lda.w attack_step+5
    dec a
    sta.w action_number
.L14:
    tdc
    lda.w tech_characters+1
    sta.w action_partners
    cmp.b #$FF
    beq .L15
    tax
    lda.w member_place_of,x
    sta.w action_partners
    lda.w tech_characters+2
    sta.w action_partners+1
    cmp.b #$FF
    beq .L15
    tax
    lda.w member_place_of,x
    sta.w action_partners+1
.L15:
    tdc
    tay
    sta.w attack_cleared_byte
.L16:
    sta.w states_given_marks,y
    iny
    cpy.w #$000B
    bcc .L16
    tax
.L17:
    sta.w any_enemy_falls,x
    inx
    cpx.w #$0009
    bcc .L17
    lda.w attack_step
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    jsr.w (BattleStepKind,x)
    inc.w shown_page
    ldx.w tech_record_offset
    lda.l attacker_record+1,x
    bit.b #$80
    beq .L18
    lda.w step_missed
    bit.b #$80
    beq .L18
    bra .L21
.L18:
    inc.w attack_step_number
    inc.w attack_step_count
    lda.w attack_step_number
    cmp.b #$03
    bcs .L19
    jmp.w .L4
.L19:
    tdc
    ldx.w tech_record_offset
    lda.l tech_data_records+1,x
    and.b #$07
    sta.b attack_number_3
    bne .L20
    jmp.w .L21
.L20:
    jsr.w BattleAddUpResults
.L21:
    stz.w attack_note
    stz.w attack_note+1
    stz.w attack_note+2
    stz.w attack_note+3
    rts

; @routine C1:D74F BattleCannotUseTech
; WHAT IT DOES: Tells whether somebody who takes part in a tech has too little MP for it, or his techs
; locked.
; HOW: Each one's cost, lowered by what he wears, against his MP. The menu's mark for a lock is looked at
; first, then the state itself if the MP are more than the cost; with just enough MP the state is not looked
; at.
; WAITS: no.
; Entry: the tech and who takes part. Exit: A 255 if it cannot be used, else 0, also in its place.
    %at($C1D74F, $C1D74F)
BattleCannotUseTech:
    tdc
    sta.w battle_count_in_hand
.L1:
    tdc
    lda.w battle_count_in_hand
    tax
    lda.w tech_characters,x
    cmp.b #$FF
    beq .L2
    tax
    lda.w member_place_of,x
    tax
    lda.w member_techs_locked,x
    bne .L3
    stx.b battle_factor_or_divisor
    stx.b battle_division_rest
    ldx.w #$0080
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w payer_record_or_mp
    tdc
    lda.w battle_count_in_hand
    asl a
    tax
    lda.w turn_action
    jsr.w (BattleTechCostOf,x)
    tay
    ldx.b battle_division_rest
    lda.w member_accessories,x
    jsr.w BattleSaveMp
    rep #$20
    ldx.w payer_record_or_mp
    lda.w fighter_mp,x
    sta.w payer_record_or_mp
    tdc
    sep #$20
    cpy.w payer_record_or_mp
    beq .L2
    bcs .L3
    lda.w fighter_ailments,x
    bit.b #$08
    bne .L3
.L2:
    tdc
    inc.w battle_count_in_hand
    lda.w battle_count_in_hand
    cmp.b #$03
    bcc .L1
    bra .L4
.L3:
    lda.b #$FF
    sta.w tech_cannot_be_used
    bra .L5
.L4:
    tdc
    sta.w tech_cannot_be_used
.L5:
    rts

; The jump table of BattleMemberTechnique.
    %at($C1D9D7, $C1D9D7)
BattleStepKind:
    dw lo16(BattleKindHeal)
    dw lo16(BattleKindCure)
    dw lo16(BattleKindGiveState)
    dw lo16(BattleKindStrike)
    dw lo16(BattleKindNothing)
    dw lo16(BattleKindDrain)
    dw lo16(BattleKindSteal)
    dw lo16(BattleKindHealForLife)
    dw lo16(BattleKindStrikeAgain)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleKindUnused)
    dw lo16(BattleItemHeal)
    dw lo16(BattleItemCure)
    dw lo16(BattleItemState)
    dw lo16(BattleKindClearStateBit6)

; The jump table of BattleCannotUseTech.
    %at($C1DA31, $C1DA31)
BattleTechCostOf:
    dw lo16(BattleTechCostFirst)
    dw lo16(BattleTechCostSecond)
    dw lo16(BattleTechCostThird)
