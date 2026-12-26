; The battle's product and quotient, bit by bit in work RAM.

; @routine C1:C90B BattleMultiply
; WHAT IT DOES: Multiplies two words to a double word.
; HOW: Sixteen steps: a bit out of one factor decides whether the other is added to the product's upper half,
; and the product moves down a bit. The carry at the start ends up as the lowest bit of the used up factor.
; WAITS: no.
; Entry: the factors in their places. Exit: the product; A 0, carry false.
    %at($C1C90B, $C1C90B)
BattleMultiply:
    rep #$20
    ldx.w #$0010
    stz.b battle_product_or_quotient
    stz.b battle_product_high
.L1:
    ror.b battle_factor_or_divisor
    bcc .L2
    clc
    lda.b battle_factor_or_dividend
    adc.b battle_product_high
    sta.b battle_product_high
.L2:
    ror.b battle_product_high
    ror.b battle_product_or_quotient
    dex
    bne .L1
    tdc
    sep #$20
    rts

; @routine C1:C92A BattleDivide
; WHAT IT DOES: Divides a number by a word.
; HOW: Thirty-two steps: the dividend moves up into the rest, and the divisor is taken off when it fits. The
; dividend has a second word above the one the callers set. It is the upper half of the last product, or
; whatever the last division left there, and nobody clears it. A 0 in the lower word or the divisor gives 0
; and rest 0.
; WAITS: no.
; Entry: the dividend and divisor in their places; the carry comes into the dividend's lowest bit. Exit: the
; quotient and the rest; A 0; the caller's carry and register widths are kept.
    %at($C1C92A, $C1C92A)
BattleDivide:
    php
    rep #$30
    stz.b battle_product_or_quotient
    stz.b battle_division_rest
    lda.b battle_factor_or_dividend
    beq .L3
    lda.b battle_factor_or_divisor
    beq .L3
    ldx.w #$0020
.L1:
    rol.b battle_factor_or_dividend
    rol.b battle_product_high
    rol.b battle_division_rest
    sec
    lda.b battle_division_rest
    sbc.b battle_factor_or_divisor
    sta.b battle_division_rest
    bcs .L2
    lda.b battle_division_rest
    adc.b battle_factor_or_divisor
    sta.b battle_division_rest
    clc
.L2:
    rol.b battle_product_or_quotient
    dex
    bne .L1
.L3:
    tdc
    sep #$20
    plp
    rts
