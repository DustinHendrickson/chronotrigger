; What a step of an attack can do: heal, take states away, give one, strike, drain, steal and so on. Each
; routine goes through the targets from the last to the first and enters the outcome for each.

; @routine C1:D221 BattleKindHeal
; WHAT IT DOES: Attack kind 0: gives points back to each target.
; HOW: The figures come from the step and the attacker's magic power.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D221, $C1D221)
BattleKindHeal:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchHealFigures
    jsr.w BattleGiveBackPoints
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D23E BattleKindCure
; WHAT IT DOES: Attack kind 1: takes harmful states away, and gives points back if the step says so.
; HOW: Bit 6 of the step's second byte asks for the points.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D23E, $C1D23E)
BattleKindCure:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchStepPair
    jsr.w BattleClearStates
    lda.b attack_number_1
    bit.b #$40
    beq .L2
    jsr.w BattleFetchHealFigures
    jsr.w BattleGiveBackPoints
.L2:
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D267 BattleKindGiveState
; WHAT IT DOES: Attack kind 2: gives each target a state, by chance.
; HOW: The chance is the attacker's magic power divided by one number of the step, plus another. A target who
; is guarded against the state counts as missed. An attack that never misses skips the draw.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D267, $C1D267)
BattleKindGiveState:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    lda.w attack_flags
    bit.b #$20
    bne .L2
    jsr.w BattleFetchStrengthFigures
    ldx.b attack_number_1
    stx.b attack_number_3
    ldx.b attack_number_2
    stx.b added_effect_value_1
    tdc
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    tax
    stx.w battle_factor_or_dividend
    lda.b added_effect_value_1
    tax
    sta.w battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.b attack_number_3
    sta.b attack_number_1
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b attack_number_1
    beq .L2
    bcc .L2
    jsr.w BattleFetchMissFlags
    jsr.w BattleEnterMiss
    lda.b #$80
    sta.w step_missed
    bra .L4
.L2:
    jsr.w BattleFetchStepPair
    jsr.w BattleGiveState
    lda.b attack_number_1
    cmp.b #$80
    bne .L3
    jsr.w BattleFetchMissFlags
    jsr.w BattleEnterMiss
    lda.b #$80
    sta.w step_missed
    bra .L4
.L3:
    lda.b #$00
    sta.w step_missed
.L4:
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    rts

; @routine C1:D2DE BattleKindStrike
; WHAT IT DOES: Attack kind 3: strikes each target for damage.
; HOW: The attack's flags skip parts: bit 4 the look whether this kind of enemy shrugs it off, bit 5 the draw
; whether it hits. Bits 2 and 1 add the weapon's state and the theft of an item. A plain attack by a member
; stops after one target.
; WAITS: no.
; Entry: the targets; y goes through; the carry goes into a product's leftover. Exit: A's high byte, y and
; the carry of the last note.
    %at($C1D2DE, $C1D2DE)
BattleKindStrike:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    lda.w attack_flags
    and.b #$10
    bne .L2
    jsr.w BattleFetchKindFigures
    jsr.w BattleEnemyShrugsOff
    lda.b attack_number_1
    beq .L2
    jsr.w BattleFetchMissFlags
    lda.b #$01
    sta.b added_effect_value_1
    jsr.w BattleEnterMiss
    lda.b #$80
    sta.w step_missed
    bra .L6
.L2:
    lda.w attack_flags
    and.b #$20
    bne .L3
    jsr.w BattleFetchHitFigures
    jsr.w BattleAttackerAccuracy
    jsr.w BattleTargetEvasion
    jsr.w BattleHitRoll
    lda.b attack_number_1
    bne .L3
    jsr.w BattleFetchMissFlags
    stz.b added_effect_value_1
    jsr.w BattleEnterMiss
    lda.b #$80
    sta.w step_missed
    bra .L6
.L3:
    jsr.w BattleFetchStrengthFigures
    jsr.w BattleAttackStrength
    jsr.w BattleTargetDefence
    jsr.w BattleDamageTarget
    lda.w attack_flags
    and.b #$04
    beq .L4
    jsr.w BattleFetchStepPair
    jsr.w BattleWeaponState
.L4:
    lda.w attack_flags
    and.b #$02
    beq .L5
    jsr.w BattleStealItem
.L5:
    lda.b #$00
    sta.w step_missed
.L6:
    jsr.w BattleNoteLastAttack
    tdc
    lda.w attack_marks
    bit.b #$02
    bne .L8
    dec.w targets_left
    lda.w targets_left
    beq .L8
    bmi .L7
    jmp.w .L1
.L7:
    stz.w targets_left
.L8:
    rts

; @routine C1:D370 BattleKindNothing
; WHAT IT DOES: Attack kind 4: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D370, $C1D370)
BattleKindNothing:
    rts

; @routine C1:D371 BattleKindDrain
; WHAT IT DOES: Attack kind 5: takes HP, MP or both from each target for the attacker.
; HOW: Bit 7 of the step's second byte asks for HP, bit 6 for MP; its third byte is the strength of both.
; Before the MP the first figure is set to 20, which the draining does not look at.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D371, $C1D371)
BattleKindDrain:
    jsr.w BattleFetchStepPair
    lda.b attack_number_1
    sta.b added_effect_kept
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchStepPair
    lda.b attack_number_1
    sta.b added_effect_value_2
    tdc
    sta.w shown_page
    lda.b added_effect_value_2
    and.b #$80
    beq .L2
    lda.b #$03
    sta.b attack_number_3
    jsr.w BattleDrain
    lda.w shown_page
    inc a
    sta.w shown_page
.L2:
    lda.b added_effect_value_2
    and.b #$40
    beq .L3
    lda.b #$07
    sta.b attack_number_3
    lda.b #$14
    sta.b attack_number_1
    jsr.w BattleDrain
.L3:
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D3BF BattleKindSteal
; WHAT IT DOES: Attack kind 6: tries to take an item from the target.
; HOW: The answer 254 is entered as a miss, 255 only noted as one; both notes are written over at the end.
; WAITS: no.
; Entry: the target; y goes through; the carry goes into a product's leftover. Exit: A's high byte and the
; carry of the last note.
    %at($C1D3BF, $C1D3BF)
BattleKindSteal:
    jsr.w BattleFindAttacker
    jsr.w BattleFindTarget
    jsr.w BattleFetchStepPair
    jsr.w BattleStealItem
    lda.b attack_number_1
    cmp.b #$FE
    bne .L1
    jsr.w BattleFetchMissFlags
    stz.b added_effect_value_1
    jsr.w BattleEnterMiss
    lda.b #$80
    sta.w step_missed
    bra .L2
.L1:
    cmp.b #$FF
    bne .L2
    lda.b #$80
    sta.w step_missed
    bra .L2
.L2:
    jsr.w BattleNoteLastAttack
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D3F4 BattleKindHealForLife
; WHAT IT DOES: Attack kind 7: gives points back to each target, and costs the attacker all the HP he has.
; HOW: The healing of kind 0; then the attacker's HP are entered as his loss. The place it is shown at is
; that of the last target, not his own.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the
; place's sum.
    %at($C1D3F4, $C1D3F4)
BattleKindHealForLife:
    jsr.w BattleKindHeal
    ldx.w attacker_record
    rep #$20
    lda.w fighter_hp,x
    sta.w points_in_hand
    tdc
    sep #$20
    lda.w turn_actor
    tay
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult
    stz.w shown_page
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.w points_in_hand
    sta.w shown_points,x
    lda.w points_in_hand+1
    sta.w shown_points+1,x
    lda.b #$01
    sta.w shown_points+2,x
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D431 BattleKindStrikeAgain
; WHAT IT DOES: Attack kind 8: strikes all targets again and again, as many times as the step says.
; HOW: Each round is a strike of kind 3 and goes on a page of its own in the list shown. After a round that
; hit, the next ones cannot miss. At the end the whole damage is entered for the last target in the battle's
; own list.
; WAITS: no.
; Entry: the targets; y goes through. Exit: A's high byte and the carry of the last note.
    %at($C1D431, $C1D431)
BattleKindStrikeAgain:
    jsr.w BattleFetchStepPair
    lda.b attack_number_1
    sta.w battle_count_in_hand
    stz.w shown_page
    stz.w attack_step_number
    lda.b #$80
    sta.w step_missed
    lda.w targets_left
    sta.w kept_target_count
.L1:
    lda.w step_missed
    cmp.b #$00
    bne .L2
    lda.b #$20
    sta.w attack_flags
.L2:
    lda.w kept_target_count
    sta.w targets_left
    lda.w step_effect
    sta.w kept_step_effect
    jsr.w BattleKindStrike
    lda.w kept_step_effect
    sta.w step_effect
    inc.w shown_page
    dec.w battle_count_in_hand
    lda.w battle_count_in_hand
    cmp.b #$00
    bne .L1
    ldx.w action_whole_damage
    stx.w points_in_hand
    tdc
    lda.w struck_fighter
    tay
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult
    jsr.w BattleNoteLastAttack
    rts

; @routine C1:D48F BattleKindUnused
; WHAT IT DOES: Nothing: the entry for all attack kinds without a routine of their own.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D48F, $C1D48F)
BattleKindUnused:
    rts

; @routine C1:D490 BattleItemHeal
; WHAT IT DOES: An item that gives points back to each target.
; HOW: The healing of kind 0 with the item's figures.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D490, $C1D490)
BattleItemHeal:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchItemHealFigures
    jsr.w BattleGiveBackPoints
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D4AD BattleItemCure
; WHAT IT DOES: An item that takes harmful states away, and gives points back if its record says so.
; HOW: As kind 1 with the item's figures.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D4AD, $C1D4AD)
BattleItemCure:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchItemCure
    jsr.w BattleClearStates
    lda.b attack_number_1
    and.b #$40
    beq .L2
    jsr.w BattleFetchItemHealFigures
    jsr.w BattleGiveBackPoints
.L2:
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D4D6 BattleItemState
; WHAT IT DOES: An item that gives each target a state.
; HOW: The state comes from the item's record; there is no draw.
; WAITS: no.
; Entry: the targets; the carry goes into a product's leftover. Exit: A's high byte and the carry of the last
; note.
    %at($C1D4D6, $C1D4D6)
BattleItemState:
    jsr.w BattleFindAttacker
.L1:
    jsr.w BattleFindTarget
    jsr.w BattleFetchItemState
    jsr.w BattleGiveState
    lda.b #$00
    sta.w step_missed
    jsr.w BattleNoteLastAttack
    dec.w targets_left
    lda.w targets_left
    bne .L1
    rts

; @routine C1:D4F3 BattleKindClearStateBit6
; WHAT IT DOES: The last attack kind: takes bit 6 of the first state byte away from the target.
; HOW: The last target only.
; WAITS: no.
; Entry: the target; the carry goes into a product's leftover. Exit: A's high byte and the carry of finding
; him.
    %at($C1D4F3, $C1D4F3)
BattleKindClearStateBit6:
    jsr.w BattleFindTarget
    ldx.w target_record
    lda.w fighter_down_state,x
    and.b #$BF
    sta.w fighter_down_state,x
    lda.b #$00
    sta.w step_missed
    rts

; @routine C1:D507 BattleKindUnusedReturn
; WHAT IT DOES: Nothing. Nothing is known to reach it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1D507, $C1D507)
BattleKindUnusedReturn:
    rts

; @routine C1:D508 BattleNoteLastAttack
; WHAT IT DOES: Notes for the target what was done to him and by whom, so that his script can ask for it.
; HOW: Copies the four bytes to his own four.
; WAITS: no.
; Entry: the targets. Exit: A's high byte 0, y 4, carry set.
    %at($C1D508, $C1D508)
BattleNoteLastAttack:
    tdc
    tay
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    asl a
    asl a
    tax
.L1:
    lda.w attack_note,y
    sta.w last_attack_notes,x
    iny
    inx
    cpy.w #$0004
    bcc .L1
    rts
