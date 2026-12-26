; How hard a blow is before the target's side is looked at: the strength from the attacker's figures, and the
; target's defence.

; @routine C1:E0F5 BattleAttackStrength
; WHAT IT DOES: Works out how hard an attack is from the attacker's figures, before the target's defence.
; HOW: The attack says which kind it is. Kind 1 is strength and weapon, 2 accuracy and weapon, 3 level
; and magic, 4 an enemy's attack figure, 5 strength and the square of the level, 6 the hit points the
; attacker has lost, 7 twice the strength. Each is multiplied by the attack's own power and divided, and
; each sets a random extra. All but magic wake the target. A berserk attacker hits half as hard
; again and nothing else counts; otherwise the two states that raise power give a half or a quarter more,
; poison and slowness take a fifth each, and a confused attacker is down to a quarter.
; The tests for kinds 8, 9 and 10 are the wrong way round: only 8 gets to the code for 9 and 10, so that
; code never runs, 8 leaves the product of the last sum in place, and all other numbers are worked out from
; the attacker's own element as if that were an index, which cannot have been meant.
; WAITS: no.
; Entry: the kind in the first number; attacker, target and attack in place; Y goes through. Exit: the
; strength in the first number, Y as the steps left it.
    %at($C1E0F5, $C1E0F5)
BattleAttackStrength:
    tdc
    lda.b attack_number_1
    cmp.b #$01
    beq .L1
    jmp.w .L2
.L1:
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    tdc
    lda.w fighter_strength,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0C
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    ldx.w attacker_record
    lda.w fighter_weapon_power,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$05
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_third
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_kept_number
    tdc
    ldx.w attacker_record
    lda.w fighter_strength,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0003
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    tdc
    tax
    lda.b battle_product_or_quotient
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    ldx.b battle_kept_number
    stx.b battle_product_or_quotient
    jmp.w .L18
.L2:
    cmp.b #$02
    bne .L3
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    tdc
    lda.w fighter_accuracy,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$08
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    ldx.w attacker_record
    lda.w fighter_weapon_power,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$08
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_third
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w attacker_record
    lda.w fighter_accuracy,x
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L3:
    cmp.b #$03
    beq .L4
    jmp.w .L5
.L4:
    tdc
    ldx.w attacker_record
    lda.w fighter_level,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0C
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    tdc
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0C
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_third
    sta.b battle_work_third
    tdc
    sep #$20
    lda.b #$01
    tax
    stx.b battle_factor_or_dividend
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_work_third
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000F
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    tdc
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L5:
    cmp.b #$04
    bne .L6
    jsr.w BattleWakeTarget
    tdc
    ldx.w attacker_record
    lda.w fighter_attack,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$02
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    tdc
    ldx.b battle_work_third
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    tdc
    ldx.w attacker_record
    lda.w fighter_attack,x
    jsr.w BattleFifthOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$02
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L6:
    cmp.b #$05
    beq .L7
    jmp.w .L8
.L7:
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    tdc
    lda.w fighter_strength,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$10
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    ldx.w attacker_record
    tdc
    lda.w fighter_level,x
    tax
    stx.b battle_factor_or_dividend
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0005
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_third
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_kept_number
    tdc
    ldx.w attacker_record
    lda.w fighter_level,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0003
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    tdc
    tax
    lda.b battle_product_or_quotient
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    ldx.b battle_kept_number
    stx.b battle_product_or_quotient
    jmp.w .L18
.L8:
    cmp.b #$06
    bne .L9
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    lda.w fighter_stamina,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0001
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_divisor
    ldx.w attacker_record
    rep #$20
    lda.w fighter_max_hp,x
    sec
    sbc.w fighter_hp,x
    sta.b battle_factor_or_dividend
    sta.b battle_work_third
    tdc
    sep #$20
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$008C
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    rep #$20
    lda.b battle_work_third
    sep #$20
    jsr.w BattleTenthOfWord
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L9:
    cmp.b #$07
    bne .L10
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    tdc
    lda.w fighter_strength,x
    rep #$20
    asl a
    ldx.w other_record
    clc
    adc.w fighter_weapon_power,x
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w attacker_record
    lda.w fighter_strength,x
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L10:
    cmp.b #$08
    bne .L11
    jmp.w .L16
.L11:
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    tdc
    lda.w fighter_strength,x
    rep #$20
    asl a
    tdc
    ldx.w attacker_record
    lda.w fighter_element,x
    bit.w #$0080
    beq .L12
    lda.w fighter_element_figures,x
    bra .L15
.L12:
    bit.w #$0040
    beq .L13
    lda.w fighter_element_figures+1,x
    bra .L15
.L13:
    bit.w #$0020
    beq .L14
    lda.w fighter_element_figures+2,x
    bra .L15
.L14:
    lda.w fighter_element_figures+3,x
.L15:
    rep #$20
    clc
    adc.w other_record
    tax
    stx.b battle_kept_number
    tdc
    sep #$20
    clc
    adc.w fighter_weapon_power,x
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w attacker_record
    lda.w fighter_strength,x
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L16:
    cmp.b #$09
    bne .L17
    jsr.w BattleWakeTarget
    ldx.w attacker_record
    lda.w fighter_strength,x
    rep #$20
    asl a
    ldx.w attacker_record
    clc
    adc.w fighter_weapon_power,x
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w attacker_record
    lda.w fighter_strength,x
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
    jmp.w .L18
.L17:
    cmp.b #$0A
    bne .L18
    tdc
    lda.w attack_step+6
    rep #$20
    clc
    adc.w attacker_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    sta.b battle_work_third
    lsr a
    clc
    adc.b battle_work_third
    sta.b battle_kept_number
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    rep #$20
    clc
    adc.b battle_kept_number
    sta.b battle_kept_number
    tdc
    sep #$20
    lda.w attack_step+9
    tax
    stx.b battle_factor_or_dividend
    lda.b #$01
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.b battle_kept_number
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000F
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_work_third
    jsr.w BattleThreeTenthsOf
    tdc
    tax
    lda.b battle_kept_number
    clc
    adc.b #$01
    jsr.w BattleRandomBetween
    sta.w random_spread
.L18:
    ldx.w attacker_record
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$80
    beq .L19
    rep #$20
    lda.b battle_product_or_quotient
    lsr a
    clc
    adc.b battle_product_or_quotient
    sta.b battle_product_or_quotient
    tdc
    sep #$20
    jmp.w .L24
.L19:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$08
    beq .L20
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0002
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0003
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    bra .L21
.L20:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$02
    beq .L21
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0004
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0005
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
.L21:
    ldx.w attacker_record
    lda.w fighter_ailments,x
    bit.b #$40
    beq .L22
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0008
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
.L22:
    ldx.w attacker_record
    lda.w fighter_ailments,x
    bit.b #$20
    beq .L23
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0008
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
.L23:
    ldx.w attacker_record
    lda.w fighter_ailments,x
    bit.b #$04
    beq .L24
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0004
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
.L24:
    ldx.b battle_product_or_quotient
    stx.b attack_number_1
    tdc
    tax
    stx.b battle_work_third
    rts

; @routine C1:E63B BattleWakeTarget
; WHAT IT DOES: Ends the target's sleep and confusion when he is struck.
; HOW: Only if he has one of the two. His turn's clock then starts again from its full length.
; WAITS: no.
; Entry: the target chosen; Y and the carry go through. Exit: A only its high byte, Y, the carry.
    %at($C1E63B, $C1E63B)
BattleWakeTarget:
    tdc
    ldx.w target_record
    lda.w fighter_ailments,x
    bit.b #$06
    beq .L1
    and.b #$F9
    sta.w fighter_ailments,x
    tdc
    lda.w struck_fighter
    tax
    lda.b #$01
    sta.w turn_clock_marks,x
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
.L1:
    rts

; @routine C1:E65F BattleTargetDefence
; WHAT IT DOES: Fetches the target's defence for this attack and lowers it for the states he is in.
; HOW: The attack's second number names the field: the one against blows as it is, the one against magic
; taken two and a half times. Asleep or stopped he keeps 16 twentieths; otherwise poison, then blindness
; or confusion, then slowness leave 18 twentieths each. The attack may take a number of quarters of it.
; Never more than 255.
; WAITS: no.
; Entry: the field in the second number, the target chosen. Exit: the defence in the second number.
    %at($C1E65F, $C1E65F)
BattleTargetDefence:
    lda.b attack_number_2
    cmp.b #$3E
    bne .L1
    rep #$20
    lda.b attack_number_2
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    sta.b attack_number_2
    bra .L2
.L1:
    cmp.b #$3C
    bne .L2
    rep #$20
    clc
    lda.b attack_number_2
    adc.w target_record
    tax
    tdc
    sta.b battle_factor_or_dividend
    sta.b battle_factor_or_divisor
    sep #$20
    lda.w fighter_record,x
    sta.b battle_factor_or_dividend
    ldx.w #$0005
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0002
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
.L2:
    ldx.w target_record
    lda.w fighter_ailments,x
    sta.b battle_work_table
    and.b #$82
    beq .L3
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0010
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
    bra .L6
.L3:
    lda.b battle_work_table
    and.b #$40
    beq .L4
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
.L4:
    lda.b battle_work_table
    and.b #$05
    beq .L5
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
.L5:
    lda.b battle_work_table
    and.b #$20
    beq .L6
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0012
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
.L6:
    lda.w attack_switches_more
    bit.b #$03
    beq .L7
    and.b #$03
    tax
    sta.b battle_factor_or_divisor
    lda.b attack_number_2
    sta.b battle_factor_or_dividend
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    lsr a
    lsr a
    sta.b attack_number_2
    tdc
    sep #$20
.L7:
    ldx.b attack_number_2
    bmi .L8
    cpx.w #$00FF
    bcc .L9
.L8:
    ldx.w #$00FF
    stx.b attack_number_2
.L9:
    rts
