; The battle's numbers by chance.

; @routine C1:AF22 BattleRandomBetween
; WHAT IT DOES: Draws a number from the least one given up to one below the end.
; HOW: The next byte of a table of 256 mixed bytes is divided by the width; the rest is added to the least
; number. If the end is 0 or the same as the least number, that is the answer, and 255 as the least number
; gives the end back. While bit 5 of the battle's switches is set the answer is always the least number. A
; width of 255 takes the byte as it stands, adds nothing and leaves the counter where it is.
; WAITS: no.
; Entry: A the end, x the least number. Exit: A the number; x the quotient word, which is kept; y's high byte
; 0; the carry of the last sum or compare.
    %at($C1AF22, $C1AF22)
BattleRandomBetween:
    sep #$10
    stx.b draw_lowest
    rep #$10
    ldx.b battle_product_or_quotient
    phx
    sep #$10
    ldx.b draw_lowest
    cpx.b #$FF
    bne .L1
    bra .L4
.L1:
    sta.w draw_highest
    lda.w battle_setup_flags
    bit.b #$20
    beq .L2
    txa
    bra .L4
.L2:
    lda.w draw_highest
    cmp.b #$00
    beq .L4
    cmp.b draw_lowest
    beq .L4
    ldx.b draw_place
    sec
    sbc.b draw_lowest
    cmp.b #$FF
    bne .L3
    lda.l battle_random_numbers,x
    bra .L4
.L3:
    sta.b battle_factor_or_divisor
    stz.b record_experience_wanted
    lda.l battle_random_numbers,x
    tax
    stx.b battle_factor_or_dividend
    stz.b record_weapon
    jsr.w BattleDivide
    lda.b battle_division_rest
    clc
    adc.b draw_lowest
    inc.b draw_place
.L4:
    rep #$10
    plx
    stx.b battle_product_or_quotient
    rts

; @routine C1:AF79 BattleRandomBetweenAside
; WHAT IT DOES: The same as the other draw, with a counter of its own, so that the common one is not moved
; on.
; HOW: The counter is the only difference.
; WAITS: no.
; Entry: A the end, x the least number. Exit: A the number; y's high byte 0.
    %at($C1AF79, $C1AF79)
BattleRandomBetweenAside:
    sep #$10
    stx.b draw_lowest
    rep #$10
    ldx.b battle_product_or_quotient
    phx
    sep #$10
    ldx.b draw_lowest
    cpx.b #$FF
    bne .L1
    bra .L4
.L1:
    sta.w draw_highest
    lda.w battle_setup_flags
    bit.b #$20
    beq .L2
    txa
    bra .L4
.L2:
    lda.w draw_highest
    cmp.b #$00
    beq .L4
    cmp.b draw_lowest
    beq .L4
    ldx.w second_draw_place
    sec
    sbc.b draw_lowest
    cmp.b #$FF
    bne .L3
    lda.l battle_random_numbers,x
    bra .L4
.L3:
    sta.b battle_factor_or_divisor
    stz.b record_experience_wanted
    lda.l battle_random_numbers,x
    tax
    stx.b battle_factor_or_dividend
    stz.b record_weapon
    jsr.w BattleDivide
    lda.b battle_division_rest
    clc
    adc.b draw_lowest
    inc.w second_draw_place
.L4:
    rep #$10
    plx
    stx.b battle_product_or_quotient
    rts
