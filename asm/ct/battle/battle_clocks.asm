; The battle's clocks: how long each fighter waits for his turn, and how long states last.

; @routine FD:B0D5 BattleClearClocks
; WHAT IT DOES: Stops all clocks of the fighters and gives them a first length.
; HOW: No clock runs; each would run for 10. For each enemy one bit of his record goes to the display the
; other way round.
; WAITS: no.
; Entry: the enemies' records. Exit: nothing.
    %at($FDB0D5, $FDB0D5)
BattleClearClocks:
    tdc
    tax
.L1:
    sta.w state_timer_marks,x
    inx
    cpx.w #$008F
    bne .L1
    tdc
    tax
    lda.b #$0A
.L2:
    sta.w state_rounds_left,x
    inx
    cpx.w #$008F
    bcc .L2
    tdc
    tax
.L3:
    stz.w enemy_kind_shown,x
    inx
    cpx.w #$0008
    bcc .L3
    stz.w enemy_life_shown
    tdc
    tax
    tay
.L4:
    lda.w who_takes_part+3,y
    cmp.b #$FF
    beq .L5
    lda.w enemy_being_marks,x
    and.b #$02
    eor.b #$02
    sta.w enemy_kind_shown,y
.L5:
    iny
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    cpy.w #$0008
    bcc .L4
    rtl

; @routine FD:B223 BattleNumberFighters
; WHAT IT DOES: Writes each fighter's own number into a list.
; HOW: 0 to 10.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB223, $FDB223)
BattleNumberFighters:
    tdc
.L1:
    tax
    sta.w fighter_stand_in,x
    inc a
    cmp.b #$0B
    bcc .L1
    rtl

; @routine FD:B4E7 BattleSetClockLengths
; WHAT IT DOES: Sets how long each state lasts, for all fighters.
; HOW: The same twelve lengths for everybody, and a full wait for the turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB4E7, $FDB4E7)
BattleSetClockLengths:
    tdc
    tax
.L1:
    lda.b #$3C
    sta.w state_lengths,x
    sta.w state_countdowns,x
    lda.b #$69
    sta.w usual_turn_waits,x
    lda.b #$96
    sta.w state_lengths+11,x
    sta.w state_countdowns+11,x
    lda.b #$5A
    sta.w state_lengths+22,x
    sta.w state_countdowns+22,x
    lda.b #$3C
    sta.w state_lengths+66,x
    sta.w state_countdowns+66,x
    lda.b #$3C
    sta.w state_lengths+77,x
    sta.w state_countdowns+77,x
    lda.b #$1E
    sta.w state_lengths+88,x
    sta.w state_countdowns+88,x
    lda.b #$5A
    sta.w state_lengths+44,x
    sta.w state_countdowns+44,x
    lda.b #$19
    sta.w state_lengths+99,x
    sta.w state_countdowns+99,x
    lda.b #$6E
    sta.w state_lengths+33,x
    sta.w state_countdowns+33,x
    lda.b #$3C
    sta.w state_lengths+55,x
    sta.w state_countdowns+55,x
    lda.b #$3C
    sta.w state_lengths+110,x
    sta.w state_countdowns+110,x
    lda.b #$78
    sta.w state_lengths+121,x
    sta.w state_countdowns+121,x
    inx
    cpx.w #$000B
    bcc .L1
    rtl

; @routine FD:B7EB BattleStartWaits
; WHAT IT DOES: Sets how long each fighter waits for his turns, and starts the first waits.
; HOW: 105 less 6 times the speed, plus a number from a table by the battle speed chosen in the settings and
; the fighter's speed, which counts only up to 16. Then all waits are shortened by the same amount, so that
; the one who is first begins with 1. The party's waits go to the display.
; WAITS: no.
; Entry: the fighters' records and lists. Exit: nothing.
    %at($FDB7EB, $FDB7EB)
BattleStartWaits:
    tdc
    tax
    stx.b battle_work_fighter
.L1:
    ldx.b battle_work_fighter
    lda.w who_stands,x
    cmp.b #$FF
    beq .L3
    rep #$20
    txa
    asl a
    tax
    lda.l fighter_record_places,x
    tax
    stx.b battle_work_record
    tdc
    sep #$20
    lda.w record_speed,x
    cmp.b #$10
    bcc .L2
    lda.b #$10
    sta.w record_speed,x
.L2:
    tdc
    lda.w game_settings
    and.b #$07
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0010
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_work_record
    lda.w record_speed,x
    dec a
    clc
    adc.b battle_product_or_quotient
    tax
    lda.l wait_added_by_speed,x
    sta.b battle_work_first
    ldx.b battle_work_record
    lda.w record_speed,x
    tax
    sta.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    lda.b #$69
    sec
    sbc.b battle_product_or_quotient
    clc
    adc.b battle_work_first
    ldx.b battle_work_fighter
    sta.w usual_turn_waits,x
    sta.w turn_waits,x
    lda.b #$01
    sta.w turn_clock_marks,x
.L3:
    inc.b battle_work_fighter
    lda.b battle_work_fighter
    cmp.b #$03
    bcc .L1
    tdc
    tax
    stx.b battle_work_fighter
.L4:
    ldx.b battle_work_fighter
    lda.w who_takes_part+3,x
    cmp.b #$FF
    beq .L7
    rep #$20
    txa
    asl a
    tax
    lda.l fighter_record_places+6,x
    tax
    stx.b battle_work_record
    tdc
    sep #$20
    lda.w record_speed,x
    cmp.b #$10
    bcc .L5
    lda.b #$10
    sta.w record_speed,x
.L5:
    tdc
    lda.w game_settings
    and.b #$07
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0010
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_work_record
    lda.w record_speed,x
    dec a
    clc
    adc.b battle_product_or_quotient
    tax
    lda.l wait_added_by_speed,x
    sta.b battle_work_first
    ldx.b battle_work_record
    lda.w battle_work_third,x
    bit.b #$01
    beq .L6
    ldy.b battle_work_fighter
    lda.w enemy_place_flags,y
    ora.b #$40
    sta.w enemy_place_flags,y
.L6:
    tdc
    lda.w record_speed,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    lda.b #$69
    sec
    sbc.b battle_product_or_quotient
    clc
    adc.b battle_work_first
    ldx.b battle_work_fighter
    sta.w usual_turn_waits+3,x
    sta.w turn_waits+3,x
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L7
    lda.b #$01
    sta.w turn_clock_marks+3,x
.L7:
    inc.b battle_work_fighter
    lda.b battle_work_fighter
    cmp.w enemies_counted
    bcs .L8
    jmp.w .L4
.L8:
    tdc
    tax
    tay
    stx.b battle_work_first
    lda.w turn_waits
.L9:
    inx
    cmp.w turn_waits,x
    bcc .L11
    lda.w turn_waits,x
    beq .L10
    lda.w who_stands,x
    cmp.b #$FF
    beq .L10
    txy
.L10:
    lda.w turn_waits,y
.L11:
    cpx.w #$000A
    bcc .L9
    lda.w turn_waits,y
    dec a
    sta.b battle_work_first
    tdc
    tax
.L12:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L13
    lda.w turn_waits,x
    beq .L13
    sec
    sbc.b battle_work_first
    sta.w turn_waits,x
.L13:
    inx
    cpx.w #$000B
    bcc .L12
    lda.w turn_waits
    sta.w gauge_wait_shown
    sta.w gauge_length_shown
    lda.w turn_waits+1
    sta.w gauge_wait_shown+1
    sta.w gauge_length_shown+1
    lda.w turn_waits+2
    sta.w gauge_wait_shown+2
    sta.w gauge_length_shown+2
    rtl
