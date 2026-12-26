; Giving hit points and magic points back, and draining them from one fighter into another.

; @routine C1:DA37 BattleGiveBackPoints
; WHAT IT DOES: Gives one target hit points, magic points or both.
; HOW: Bit 7 of the third number asks for hit points, bit 6 for magic points. A strength of 15 gives as
; many as the target can have. Otherwise it is the attacker's figure times the strength over 50 for hit
; points, or 10 times the strength over 10 for magic points; if the division leaves a rest, a random
; extra below the attacker's figure is added. A party member is given at most 999 hit points. The
; magic points go on the second page of the results.
; WAITS: no.
; Entry: the figure, the strength and what to give in the attack's three numbers; attacker and target
; chosen. Exit: nothing.
    %at($C1DA37, $C1DA37)
BattleGiveBackPoints:
    lda.b attack_number_3
    and.b #$80
    bne .L1
    jmp.w .L6
.L1:
    lda.b attack_number_2
    cmp.b #$0F
    beq .L2
    ldx.b attack_number_1
    stx.b battle_factor_or_dividend
    ldx.b attack_number_2
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_first
    bra .L3
.L2:
    ldx.w target_record
    rep #$20
    lda.w fighter_max_hp,x
    sta.b battle_work_first
    tdc
    sep #$20
    bra .L4
.L3:
    ldx.b battle_work_first
    stx.b battle_factor_or_dividend
    ldx.w #$0032
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_division_rest
    cmp.b #$00
    beq .L4
    tdc
    tax
    lda.b attack_number_1
    jsr.w BattleRandomBetween
    rep #$20
    clc
    adc.b battle_work_first
    sta.b battle_work_first
    tdc
    sep #$20
.L4:
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    tax
    lda.b #$01
    sta.b battle_work_record
    lda.w struck_fighter
    cmp.b #$03
    bcs .L5
    ldy.b battle_work_first
    cpy.w #$03E7
    bcc .L5
    ldy.w #$03E7
    sty.b battle_work_first
.L5:
    txy
    ldx.b battle_work_first
    stx.w points_in_hand
    lda.b #$80
    sta.w points_kind
    jsr.w BattleEnterResult
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.b battle_work_first
    sta.w shown_points,x
    lda.b figure_page_byte
    sta.w shown_points+1,x
    lda.b battle_work_record
    sta.w shown_points+2,x
    lda.b #$01
    sta.w shown_page
.L6:
    inc.w attack_step_number
    lda.b attack_number_3
    and.b #$40
    bne .L7
    jmp.w .L11
.L7:
    lda.b attack_number_2
    cmp.b #$0F
    beq .L8
    ldx.w #$000A
    stx.b battle_factor_or_dividend
    ldx.b attack_number_2
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_first
    bra .L9
.L8:
    ldx.w target_record
    rep #$20
    lda.w fighter_most_magic_points,x
    sta.b battle_work_first
    tdc
    sep #$20
    bra .L10
.L9:
    ldx.b battle_work_first
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_division_rest
    cmp.b #$00
    beq .L10
    tdc
    tax
    lda.b attack_number_1
    jsr.w BattleRandomBetween
    rep #$20
    clc
    adc.b battle_work_first
    sta.b battle_work_first
    tdc
    sep #$20
.L10:
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    tax
    lda.b #$02
    sta.b battle_work_record
    txy
    ldx.b battle_work_first
    stx.w points_in_hand
    lda.b #$C0
    sta.w points_kind
    jsr.w BattleEnterResult
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.b battle_work_first
    sta.w shown_points,x
    lda.b figure_page_byte
    sta.w shown_points+1,x
    lda.b battle_work_record
    sta.w shown_points+2,x
.L11:
    stz.w shown_page
    dec.w attack_step_number
    rts

; @routine C1:E77B BattleDrain
; WHAT IT DOES: Takes hit points or magic points from the target and gives them to the attacker.
; HOW: The amount is the target's points times the strength over 20, plus a random extra below a tenth
; of that and 3, at least 1 and at most what the target has. The third number says which points: 3 hit
; points, 7 magic points. It is entered as a gain for the attacker and as a loss for the target, once
; for the battle and once for the numbers shown. The target also wakes and comes to his senses.
; WAITS: no.
; Entry: strength and kind in the second and third number; attacker and target chosen. Exit: nothing.
    %at($C1E77B, $C1E77B)
BattleDrain:
    tdc
    rep #$20
    clc
    lda.w target_record
    adc.b attack_number_3
    tax
    lda.w fighter_marks,x
    sta.b battle_factor_or_dividend
    tdc
    sep #$20
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.b #$14
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_kept_number
    tdc
    tax
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.b #$03
    ldx.w #$0000
    jsr.w BattleRandomBetween
    rep #$20
    clc
    adc.b battle_kept_number
    cmp.w #$0000
    bne .L1
    inc a
.L1:
    sta.b battle_work_first
    tdc
    sep #$20
    lda.b attack_number_3
    cmp.b #$07
    bne .L3
    lda.b #$C0
    sta.w points_kind
    rep #$20
    ldy.w target_record
    lda.w fighter_mp,y
    cmp.b battle_work_first
    bcs .L2
    sta.b battle_work_first
.L2:
    tdc
    sep #$20
    bra .L5
.L3:
    cmp.b #$03
    bne .L5
    lda.b #$80
    sta.w points_kind
    rep #$20
    ldy.w target_record
    lda.w fighter_hp,y
    cmp.b battle_work_first
    bcs .L4
    sta.b battle_work_first
.L4:
    tdc
    sep #$20
.L5:
    jsr.w BattleAttackerSlot
    tdc
    rep #$20
    lda.b battle_work_first
    ldx.b battle_work_fifth
    sta.w shown_points,x
    tdc
    sep #$20
    lda.w turn_actor
    tay
    ldx.b battle_work_first
    stx.w points_in_hand
    jsr.w BattleEnterResult
    jsr.w BattleTargetSlot
    tdc
    rep #$20
    lda.b battle_work_first
    ldx.b battle_work_table
    sta.w shown_points,x
    tdc
    sep #$20
    lda.w struck_fighter
    tay
    lda.b #$40
    sta.w points_kind
    lda.b attack_number_3
    cmp.b #$03
    bne .L6
    lda.b #$00
    sta.w points_kind
.L6:
    ldx.b battle_work_first
    stx.w points_in_hand
    jsr.w BattleEnterResult
    lda.w attack_number_3
    cmp.b #$03
    bne .L7
    lda.b #$03
    rep #$20
    ldx.b battle_work_table
    sta.w shown_points+2,x
    tdc
    sep #$20
    bra .L8
.L7:
    lda.b #$04
    rep #$20
    ldx.b battle_work_table
    sta.w shown_points+2,x
    tdc
    sep #$20
.L8:
    lda.w attack_number_3
    cmp.b #$03
    bne .L9
    lda.b #$01
    rep #$20
    ldx.b battle_work_fifth
    sta.w shown_points+2,x
    tdc
    sep #$20
    bra .L10
.L9:
    lda.b #$02
    rep #$20
    ldx.b battle_work_fifth
    sta.w shown_points+2,x
    tdc
    sep #$20
.L10:
    jsr.w BattleWakeTarget
    bra BattleDrainDone
