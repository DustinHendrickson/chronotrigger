; What an enemy's technique or attack does: its record is looked up and its parts are carried out one by
; one.

; @routine C1:D7C4 BattleEnemyTechnique
; WHAT IT DOES: Carries out the technique an enemy has chosen: who it hits, for how much and with what
; added effect goes into the lists of results.
; HOW: The technique's record of 11 bytes gives the attack. That attack's 12 bytes are copied to the
; place of the attack in hand and its kind picks the routine that works it out. If the record has the
; bit for it, the attack cannot miss. When the attack missed and the record says that a miss ends it, the
; parts that would follow are left out; otherwise the results are added together. The number of targets
; is copied away and straight back, which changes nothing.
; WAITS: no.
; Entry: the technique's number, the fighter acting and the list of targets are in their places.
; Exit: nothing.
    %at($C1D7C4, $C1D7C4)
BattleEnemyTechnique:
    jsl BattleClearResults
    tdc
    tax
    stx.w action_whole_damage
    lda.w turn_action
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w tech_record_offset
    stz.w attack_step_number
    stz.w attack_step_count
    stz.w tech_wide_flags
    stz.w shown_page
    ldx.w tech_record_offset
    lda.l enemy_technique_records,x
    and.b #$40
    beq .L1
    lda.b #$40
    sta.w tech_wide_flags
.L1:
    lda.w targets_left
    sta.w kept_target_count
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
    lda.l enemy_technique_records+4,x
    sta.w attack_step_record
    cmp.b #$FF
    bne .L2
    jmp.w .L6
.L2:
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
.L3:
    lda.l enemy_technique_attacks,x
    sta.w attack_step,y
    inx
    iny
    cpy.w #$000C
    bcc .L3
    lda.w attack_step_number
    rep #$20
    clc
    adc.w tech_record_offset
    tax
    tdc
    sep #$20
    lda.l enemy_technique_records+7,x
    sta.w step_effect
    jsr.w BattleFetchAttackFlags
    lda.w tech_wide_flags
    bit.b #$C0
    beq .L4
    lda.w attack_flags
    ora.b #$20
    sta.w attack_flags
    lda.w tech_wide_flags
    and.b #$7F
    sta.w tech_wide_flags
.L4:
    lda.l enemy_technique_records+2,x
    sta.w attack_answer_switches
    tdc
    tay
    sta.w attack_cleared_byte
.L5:
    sta.w states_given_marks,y
    iny
    cpy.w #$000B
    bcc .L5
    lda.w attack_step
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    jsr.w (BattleStepKind,x)
    lda.w step_missed
    bit.b #$80
    beq .L6
    ldx.w tech_record_offset
    lda.l enemy_technique_records,x
    bit.b #$80
    beq .L6
    bra .L8
.L6:
    inc.w attack_step_number
    inc.w attack_step_count
    tdc
    ldx.w tech_record_offset
    lda.l enemy_technique_records,x
    and.b #$07
    sta.b attack_number_3
    bne .L7
    jmp.w .L8
.L7:
    jsr.w BattleAddUpResults
.L8:
    stz.w attack_note
    stz.w attack_note+1
    stz.w attack_note+2
    stz.w attack_note+3
    rts

; @routine C1:D8D1 BattleEnemyAttack
; WHAT IT DOES: Carries out an enemy's plain attack, as the techniques are carried out but from the
; tables of plain attacks.
; HOW: The same steps with other tables. One field of the record, which a technique's turn notes, is
; not looked at here.
; WAITS: no.
; Entry: the attack's number, the fighter acting and the list of targets are in their places.
; Exit: nothing.
    %at($C1D8D1, $C1D8D1)
BattleEnemyAttack:
    jsl BattleClearResults
    tdc
    tax
    stx.w action_whole_damage
    lda.w turn_action
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w tech_record_offset
    stz.w attack_step_number
    stz.w attack_step_count
    stz.w tech_wide_flags
    stz.w shown_page
    ldx.w tech_record_offset
    lda.l enemy_attack_records,x
    and.b #$40
    beq .L1
    lda.b #$40
    sta.w tech_wide_flags
.L1:
    lda.w targets_left
    sta.w kept_target_count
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
    lda.l enemy_attack_records+4,x
    sta.w attack_step_record
    cmp.b #$FF
    bne .L2
    jmp.w .L6
.L2:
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
.L3:
    lda.l enemy_plain_attacks,x
    sta.w attack_step,y
    inx
    iny
    cpy.w #$000C
    bcc .L3
    lda.w attack_step_number
    rep #$20
    clc
    adc.w tech_record_offset
    tax
    tdc
    sep #$20
    lda.l enemy_attack_records+7,x
    sta.w step_effect
    jsr.w BattleFetchAttackFlags
    lda.w tech_wide_flags
    bit.b #$C0
    beq .L4
    lda.w attack_flags
    ora.b #$20
    sta.w attack_flags
    lda.w tech_wide_flags
    and.b #$7F
    sta.w tech_wide_flags
.L4:
    tdc
    tay
    sta.w attack_cleared_byte
.L5:
    sta.w states_given_marks,y
    iny
    cpy.w #$000B
    bcc .L5
    lda.w attack_step
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    jsr.w (BattleStepKind,x)
    lda.w step_missed
    bit.b #$80
    beq .L6
    ldx.w tech_record_offset
    lda.l enemy_attack_records,x
    bit.b #$80
    beq .L6
    bra .L8
.L6:
    inc.w attack_step_number
    inc.w attack_step_count
    tdc
    ldx.w tech_record_offset
    lda.l enemy_attack_records,x
    and.b #$07
    sta.b attack_number_3
    bne .L7
    jmp.w .L8
.L7:
    jsr.w BattleAddUpResults
.L8:
    stz.w attack_note
    stz.w attack_note+1
    stz.w attack_note+2
    stz.w attack_note+3
    rts
