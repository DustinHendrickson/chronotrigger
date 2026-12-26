; The figures a step of an attack works with: each routine puts two or three of them, from the step's record
; or the fighters', where the strike, the states or the healing look for them.

; @routine C1:D132 BattleFetchHealFigures
; WHAT IT DOES: Fetches the figures for giving points back by an attack's step.
; HOW: The attacker's magic power, the step's strength without its upper 3 bits, and what it gives back.
; WAITS: no.
; Entry: the step and the attacker. Exit: the three figures.
    %at($C1D132, $C1D132)
BattleFetchHealFigures:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    stx.b attack_number_3
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    sta.b attack_number_1
    lda.w attack_step+1
    and.b #$1F
    sta.b attack_number_2
    lda.w attack_step+2
    sta.b attack_number_3
    rts

; @routine C1:D14F BattleFetchStepPair
; WHAT IT DOES: Fetches the second and third byte of an attack's step, for states and other kinds.
; HOW: Two copies.
; WAITS: no.
; Entry: the step. Exit: the two figures.
    %at($C1D14F, $C1D14F)
BattleFetchStepPair:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.w attack_step+1
    sta.b attack_number_1
    lda.w attack_step+2
    sta.b attack_number_2
    rts

; @routine C1:D160 BattleFetchKindFigures
; WHAT IT DOES: Fetches the kinds of enemy a step does nothing to, and the target's kind.
; HOW: Two copies.
; WAITS: no.
; Entry: the step and the target. Exit: the two figures.
    %at($C1D160, $C1D160)
BattleFetchKindFigures:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.w attack_step+10
    sta.b attack_number_1
    ldx.w target_record
    lda.w fighter_kind_bits,x
    sta.b attack_number_2
    rts

; @routine C1:D174 BattleFetchHitFigures
; WHAT IT DOES: Fetches the attacker's accuracy and the target's evasion for a step.
; HOW: The step says which byte of each record is meant.
; WAITS: no.
; Entry: the step, the attacker and the target. Exit: the two figures; A the second, high byte 0; the carry
; of the second record's sum.
    %at($C1D174, $C1D174)
BattleFetchHitFigures:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.w attack_step+3
    rep #$20
    clc
    adc.w attacker_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    sta.b attack_number_1
    tdc
    lda.w attack_step+4
    rep #$20
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    sta.b attack_number_2
    rts

; @routine C1:D1A0 BattleFetchStepPairUnused
; WHAT IT DOES: The same as the fetch of a step's second and third byte. Nothing is known to reach it.
; HOW: One call.
; WAITS: no.
; Entry: the step. Exit: the two figures.
    %at($C1D1A0, $C1D1A0)
BattleFetchStepPairUnused:
    jsr.w BattleFetchStepPair
    rts

; @routine C1:D1A4 BattleFetchStrengthFigures
; WHAT IT DOES: Fetches the two bytes of a step that say how its strength or its chance is worked out.
; HOW: Two copies.
; WAITS: no.
; Entry: the step. Exit: the two figures.
    %at($C1D1A4, $C1D1A4)
BattleFetchStrengthFigures:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.w attack_step+5
    sta.b attack_number_1
    lda.w attack_step+6
    sta.b attack_number_2
    rts

; @routine C1:D1B5 BattleFetchMissFlags
; WHAT IT DOES: Fetches how a miss of this step is shown.
; HOW: One copy.
; WAITS: no.
; Entry: the step. Exit: the third figure.
    %at($C1D1B5, $C1D1B5)
BattleFetchMissFlags:
    lda.w attack_step+11
    sta.b attack_number_3
    rts

; @routine C1:D1BB BattleFetchGearEffect
; WHAT IT DOES: Fetches the added effect of the attacker's weapon.
; HOW: Two bytes of the attacker's record.
; WAITS: no.
; Entry: the attacker. Exit: the two figures.
    %at($C1D1BB, $C1D1BB)
BattleFetchGearEffect:
    tdc
    tax
    stx.b added_effect_value_2
    stx.b added_effect_kept
    ldx.w attacker_record
    lda.w fighter_weapon_effect,x
    sta.b added_effect_kept
    lda.w fighter_weapon_effect_value,x
    sta.b added_effect_value_2
    rts

; @routine C1:D1CF BattleFetchStepPairUnusedAgain
; WHAT IT DOES: The same as the fetch of a step's second and third byte. Nothing is known to reach it.
; HOW: One call.
; WAITS: no.
; Entry: the step. Exit: the two figures.
    %at($C1D1CF, $C1D1CF)
BattleFetchStepPairUnusedAgain:
    jsr.w BattleFetchStepPair
    rts

; @routine C1:D1D3 BattleFetchItemHealFigures
; WHAT IT DOES: Fetches the figures for giving points back by an item.
; HOW: The fourth byte of the item's record is the strength, without its upper 2 bits, the third the
; multiplier, the second what it gives back.
; WAITS: no.
; Entry: the item. Exit: the three figures.
    %at($C1D1D3, $C1D1D3)
BattleFetchItemHealFigures:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    stx.b attack_number_3
    tdc
    lda.w turn_action
    asl a
    asl a
    tax
    lda.l item_effects+3,x
    and.b #$3F
    sta.b attack_number_1
    lda.l item_effects+2,x
    and.b #$0F
    sta.b attack_number_2
    lda.l item_effects+1,x
    sta.b attack_number_3
    rts

; @routine C1:D1F9 BattleFetchItemCure
; WHAT IT DOES: Fetches what an item that takes states away does besides.
; HOW: The fourth byte of the item's record.
; WAITS: no.
; Entry: the item. Exit: the first figure.
    %at($C1D1F9, $C1D1F9)
BattleFetchItemCure:
    tdc
    tax
    stx.b attack_number_1
    lda.w turn_action
    asl a
    asl a
    tax
    lda.l item_effects+3,x
    sta.b attack_number_1
    rts

; @routine C1:D20A BattleFetchItemState
; WHAT IT DOES: Fetches the state an item gives.
; HOW: The second byte of the item's record is the row of states, the third the bits in it.
; WAITS: no.
; Entry: the item. Exit: the first two figures.
    %at($C1D20A, $C1D20A)
BattleFetchItemState:
    tdc
    tax
    stx.b attack_number_1
    lda.w turn_action
    asl a
    asl a
    tax
    lda.l item_effects+1,x
    sta.b attack_number_1
    lda.l item_effects+2,x
    sta.b attack_number_2
    rts
