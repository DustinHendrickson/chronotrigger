; Whether an attack reaches its target: accuracy against evasion, with the states of both.

; @routine C1:DC64 BattleHitRoll
; WHAT IT DOES: Decides whether a blow hits.
; HOW: The accuracy against the evasion in hundredths, against a random number. An accuracy as high as
; the evasion counts as 99 of 100. One more byte, which nothing reads, is cleared too.
; WAITS: no.
; Entry: accuracy and evasion in the first two numbers. Exit: the first number 1 for a hit, 0 for a
; miss; Y only its high byte.
    %at($C1DC64, $C1DC64)
BattleHitRoll:
    lda.b attack_number_1
    cmp.b attack_number_2
    bcc .L1
    lda.b #$63
    sta.b attack_number_1
    lda.b #$64
    sta.b attack_number_2
.L1:
    tdc
    lda.b attack_number_1
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b attack_number_1
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    sta.b attack_number_2
    lda.b attack_number_1
    cmp.b attack_number_2
    bcc .L2
    lda.b #$01
    sta.b attack_number_1
    bra .L3
.L2:
    tdc
    sta.b attack_number_1
.L3:
    tdc
    sta.w attack_cleared_byte
    rts

; @routine C1:DE87 BattleEnemyShrugsOff
; WHAT IT DOES: Tells whether an enemy is of a kind this attack does nothing to.
; HOW: The bits of the two numbers are compared; a bit in both means yes. Party members are never meant.
; WAITS: no.
; Entry: the bits in the first two numbers, the target chosen. Exit: the first number 1 for yes, 0 for no.
    %at($C1DE87, $C1DE87)
BattleEnemyShrugsOff:
    lda.w struck_fighter
    cmp.b #$03
    bcc .L1
    lda.b attack_number_1
    and.b attack_number_2
    beq .L1
    lda.b #$01
    sta.b attack_number_1
    bra .L2
.L1:
    tdc
    sta.b attack_number_1
.L2:
    rts

; @routine C1:DE9E BattleAttackerAccuracy
; WHAT IT DOES: Lowers the attacker's accuracy for the states he is in.
; HOW: Blind or confused he keeps 5 twentieths and 1, poisoned 15 twentieths and 1. Only the first that
; fits counts.
; WAITS: no.
; Entry: the accuracy in the first number; A only its high byte, and the carry, go through. Exit: the
; accuracy in its place; A only its high byte; the carry.
    %at($C1DE9E, $C1DE9E)
BattleAttackerAccuracy:
    ldx.w attacker_record
    lda.w fighter_ailments,x
    bit.b #$05
    beq .L1
    tdc
    lda.b attack_number_1
    tax
    stx.b battle_factor_or_dividend
    lda.b #$05
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_1
    bra .L2
.L1:
    lda.w fighter_ailments,x
    bit.b #$40
    beq .L2
    tdc
    lda.b attack_number_1
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0F
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_1
.L2:
    rts

; @routine C1:DEF0 BattleTargetEvasion
; WHAT IT DOES: Changes the target's evasion for the states he is in and for the difference in level.
; HOW: Two states that help him raise it to two and a half times (at most 255) or to double; then the
; harmful ones do not count. Otherwise asleep or stopped leaves 4 twentieths, blind or confused 10, slow
; 15, and poison takes half as well; each adds 1. If the attacker's level is not below the target's, the
; difference over 20 is divided once more: this was meant to be by 2, but the number is never stored, so
; it is by 20 again. The sum with the evasion is only used when it goes over 255: then the evasion is
; 255, otherwise it is thrown away.
; WAITS: no.
; Entry: the evasion in the second number; attacker and target chosen; A only its high byte, and the
; carry. Exit: the evasion in its place.
    %at($C1DEF0, $C1DEF0)
BattleTargetEvasion:
    ldx.w target_record
    lda.w fighter_help_states,x
    ora.w fighter_gear_help,x
    bit.b #$40
    beq .L2
    ldx.b attack_number_2
    stx.b battle_factor_or_dividend
    lda.b #$05
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    lsr a
    cmp.w #$00FF
    bcc .L1
    lda.w #$00FF
.L1:
    sta.b attack_number_2
    tdc
    sep #$20
    jmp.w .L7
.L2:
    bit.b #$01
    beq .L3
    ldx.b attack_number_2
    stx.b battle_factor_or_dividend
    lda.b #$02
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b attack_number_2
    jmp.w .L7
.L3:
    ldx.w target_record
    lda.w fighter_ailments,x
    sta.b battle_work_table
    bit.b #$82
    beq .L4
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    lda.b #$04
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_2
    bra .L7
.L4:
    lda.b battle_work_table
    bit.b #$05
    beq .L5
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0A
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_2
    bra .L7
.L5:
    lda.b battle_work_table
    bit.b #$20
    beq .L6
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0F
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_2
.L6:
    lda.b battle_work_table
    bit.b #$40
    beq .L7
    tdc
    lda.b attack_number_2
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0A
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    inx
    stx.b attack_number_2
.L7:
    ldx.w attacker_record
    lda.w fighter_level,x
    ldx.w target_record
    cmp.w fighter_level,x
    bcc .L8
    sec
    sbc.w fighter_level,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0002
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.b attack_number_2
    bcc .L8
    lda.b #$FF
    sta.b attack_number_2
.L8:
    rts

; @routine C1:E76E BattleRandomUpTo
; WHAT IT DOES: Puts a random number from 0 to the third number in its place.
; HOW: Asks for a random number up to one more than the limit.
; WAITS: no.
; Entry: the limit in the third number. Exit: the random number in its place; Y only its high byte.
    %at($C1E76E, $C1E76E)
BattleRandomUpTo:
    phx
    tdc
    tax
    lda.b attack_number_3
    inc a
    jsr.w BattleRandomBetween
    sta.b attack_number_3
    plx
    rts
