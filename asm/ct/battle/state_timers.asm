; What happens when a countdown runs out: states that wear off, and those that act on HP or MP again and
; again.

; @routine C1:8876 BattleTimerStop
; WHAT IT DOES: Timer 0: a fighter who is stopped gets a round nearer to moving again.
; HOW: The countdown starts over; at the tenth time the state is taken off and the timer's mark cleared.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18876, $C18876)
BattleTimerStop:
    tdc
    ldx.w #$0000
    lda.w timer_next_fighter,x
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w state_timer_marks,y
    lda.w state_lengths,y
    sta.w state_countdowns,y
    rep #$20
    lda.w timers_run_out
    and.w #$0FFF
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left,y
    dec a
    sta.w state_rounds_left,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_ailments,x
    and.b #$7F
    sta.w fighter_ailments,x
    tdc
    sta.w state_timer_marks,y
.L2:
    rts

; @routine C1:88C5 BattleTimerPoison
; WHAT IT DOES: Timer 1: poison takes HP from a fighter who still stands, and shows it.
; HOW: The loss is the most HP divided by 8 more than half his stamina. The next countdown is longer the more
; stamina he has. Only the low byte of the divisor is set; the high byte is what was there.
; WAITS: until the loss has been shown.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C188C5, $C188C5)
BattleTimerPoison:
    tdc
    ldx.w #$0001
    lda.w timer_next_fighter,x
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    rep #$20
    xba
    lsr a
    tax
    sta.b battle_work_fifth
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    beq .L2
    jmp.w .L4
.L2:
    lda.w fighter_ailments,x
    bit.b #$40
    bne .L3
    jmp.w .L4
.L3:
    lda.b #$01
    sta.w poison_clock_marks,y
    lda.w state_lengths+11,y
    clc
    adc.w fighter_stamina,x
    sta.w state_countdowns+11,y
    tdc
    lda.w fighter_stamina,x
    lsr a
    clc
    adc.b #$08
    sta.b battle_factor_or_divisor
    lda.w fighter_max_hp,x
    sta.b battle_factor_or_dividend
    lda.w fighter_max_hp+1,x
    sta.b record_weapon
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    tya
    sta.w struck_fighter
    jsr.w BattleTargetSlot
    rep #$20
    lda.w points_in_hand
    ldx.b battle_work_table
    sta.w shown_points,x
    tdc
    sep #$20
    lda.b #$03
    ldx.b battle_work_table
    sta.w shown_points+2,x
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult
    lda.b #$7F
    jsr.w BattleShowMessage
    jsl BattleClearShownResults
.L4:
    rep #$20
    lda.w timers_run_out
    and.w #$17FF
    sta.w timers_run_out
    tdc
    sep #$20
    rts

; @routine C1:895B BattleShowMessage
; WHAT IT DOES: Shows one of the battle's messages or, with number 7F, only the changes of points that are
; waiting.
; HOW: An order of the message kind, with the first party member for its target, goes to the display; then
; the waiting changes go into the fighters' HP and MP.
; WAITS: until the display is done.
; Entry: A the number. Exit: the carry as the settling of the damage left it.
    %at($C1895B, $C1895B)
BattleShowMessage:
    sta.w action_number
    stz.w action_actor
    lda.b #$02
    sta.w action_kind
    stz.w action_attack_look
    stz.w action_main_target
    lda.b #$80
    sta.w action_main_target+1
    jsr.w BattleShowActionAndSettle
    rts

; @routine C1:8975 BattleTimerSlow
; WHAT IT DOES: Timer 2: counts the rounds of a fighter who is slow.
; HOW: At the tenth time only the timer's mark is cleared. The state itself is not taken off, unlike the
; others, so the mark is set again in the next frame and slowness never wears off by itself.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18975, $C18975)
BattleTimerSlow:
    tdc
    lda.w timer_next_fighter+2
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w slow_clock_marks,y
    lda.w state_lengths+22,y
    sta.w state_countdowns+22,y
    rep #$20
    lda.w timers_run_out
    and.w #$1BFF
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+22,y
    dec a
    sta.w state_rounds_left+22,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left+22,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    tdc
    sta.w slow_clock_marks,y
.L2:
    rts

; @routine C1:89B9 BattleTimerHaste
; WHAT IT DOES: Timer 3: haste gets a round nearer to its end.
; HOW: The countdown starts over; at the tenth time bit 7 of the fourth state byte is taken off.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C189B9, $C189B9)
BattleTimerHaste:
    tdc
    lda.w timer_next_fighter+3
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w haste_clock_marks,y
    lda.w state_lengths+33,y
    sta.w state_countdowns+33,y
    rep #$20
    lda.w timers_run_out
    and.w #$1DFF
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+33,y
    dec a
    sta.w state_rounds_left+33,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left+33,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_help_states,x
    and.b #$7F
    sta.w fighter_help_states,x
    tdc
    sta.w haste_clock_marks,y
.L2:
    rts

; @routine C1:8A05 BattleTimerRow4Bit6
; WHAT IT DOES: Timer 4: the state in bit 6 of the fourth state byte gets a round nearer to its end.
; HOW: The countdown starts over; at the tenth time the bit is taken off.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18A05, $C18A05)
BattleTimerRow4Bit6:
    tdc
    lda.w timer_next_fighter+4
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w fourth_row_40_clock_marks,y
    lda.w state_lengths+44,y
    sta.w state_countdowns+44,y
    rep #$20
    lda.w timers_run_out
    and.w #$1EFF
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+44,y
    dec a
    sta.w state_rounds_left+44,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left+44,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_help_states,x
    and.b #$BF
    sta.w fighter_help_states,x
    tdc
    sta.w fourth_row_40_clock_marks,y
.L2:
    rts

; @routine C1:8A51 BattleTimerFirstBarrier
; WHAT IT DOES: Timer 5: the barrier in bit 6 of the fifth state byte gets a round nearer to its end.
; HOW: The countdown starts over; at the tenth time the bit is taken off.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18A51, $C18A51)
BattleTimerFirstBarrier:
    tdc
    lda.w timer_next_fighter+5
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w fifth_row_40_clock_marks,y
    lda.w state_lengths+55,y
    sta.w state_countdowns+55,y
    rep #$20
    lda.w timers_run_out
    and.w #$1F7F
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+55,y
    dec a
    sta.w state_rounds_left+55,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left+55,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_barrier_states,x
    and.b #$BF
    sta.w fighter_barrier_states,x
    tdc
    sta.w fifth_row_40_clock_marks,y
.L2:
    rts

; @routine C1:8A9D BattleTimerUnusedFirst
; WHAT IT DOES: Nothing: timer 6 has no work.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18A9D, $C18A9D)
BattleTimerUnusedFirst:
    rts

; @routine C1:8A9E BattleTimerUnusedSecond
; WHAT IT DOES: Nothing: timer 7 has no work.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18A9E, $C18A9E)
BattleTimerUnusedSecond:
    rts

; @routine C1:8A9F BattleTimerLosePoint
; WHAT IT DOES: Timer 8: while bit 4 of the second state byte is set, the fighter loses 1 HP each round.
; HOW: The next countdown is half as long with haste and twice as long when slow; slowness is looked at
; last and wins. The point is taken without a picture of its own.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18A9F, $C18A9F)
BattleTimerLosePoint:
    tdc
    ldx.w #$0008
    lda.w timer_next_fighter,x
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    rep #$20
    xba
    lsr a
    tax
    sta.b battle_work_fifth
    tdc
    sep #$20
    lda.b #$01
    sta.w second_row_10_clock_marks,y
    lda.w state_lengths+88,y
    sta.w state_countdowns+88,y
    lda.w fighter_help_states,x
    ora.w fighter_gear_help,x
    bit.b #$80
    beq .L2
    lda.w state_lengths+88,y
    lsr a
    sta.w state_countdowns+88,y
.L2:
    lda.w fighter_ailments,x
    bit.b #$20
    beq .L3
    lda.w state_lengths+88,y
    asl a
    sta.w state_countdowns+88,y
.L3:
    rep #$20
    lda.w timers_run_out
    and.w #$1FEF
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w fighter_ailments,x
    bit.b #$10
    beq .L4
    ldx.w #$0001
    stx.w points_in_hand
    tya
    sta.w struck_fighter
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult
    jsr.w BattleEnterPoints
.L4:
    rts

; @routine C1:8B10 BattleTimerGainMagicPoints
; WHAT IT DOES: Timer 9: every tenth round a fighter with bit 5 of the fifth state byte gets 5 MP, and it
; is shown.
; HOW: The next countdown is half as long with haste and twice as long when slow. Only haste from equipment
; counts: the haste state is read too, but the second read replaces the first instead of joining it.
; WAITS: until the gain has been shown.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18B10, $C18B10)
BattleTimerGainMagicPoints:
    tdc
    ldx.w #$0009
    lda.w timer_next_fighter,x
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    rep #$20
    xba
    lsr a
    tax
    sta.b battle_work_fifth
    tdc
    sep #$20
    lda.b #$01
    sta.w fifth_row_20_clock_marks,y
    lda.w state_lengths+99,y
    sta.w state_countdowns+99,y
    lda.w fighter_help_states,x
    lda.w fighter_gear_help,x
    bit.b #$80
    beq .L2
    lda.w state_lengths+99,y
    lsr a
    sta.w state_countdowns+99,y
.L2:
    lda.w fighter_ailments,x
    bit.b #$20
    beq .L3
    lda.w state_lengths+99,y
    asl a
    sta.w state_countdowns+99,y
.L3:
    rep #$20
    lda.w timers_run_out
    and.w #$1FF7
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+99,y
    dec a
    sta.w state_rounds_left+99,y
    bne .L5
    lda.b #$0A
    sta.w state_rounds_left+99,y
    lda.w fighter_down_state,x
    bit.b #$80
    beq .L4
    jmp.w .L5
.L4:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$20
    beq .L5
    ldx.w #$0005
    stx.w points_in_hand
    tya
    sta.w struck_fighter
    jsr.w BattleTargetSlot
    rep #$20
    lda.w points_in_hand
    ldx.b battle_work_table
    sta.w shown_points,x
    tdc
    sep #$20
    lda.b #$02
    ldx.b battle_work_table
    sta.w shown_points+2,x
    lda.b #$C0
    sta.w points_kind
    jsr.w BattleEnterResult
    lda.b #$7F
    jsr.w BattleShowMessage
    jsl BattleClearShownResults
.L5:
    rts

; @routine C1:8BB9 BattleTimerSecondBarrier
; WHAT IT DOES: Timer 10: the barrier in bit 2 of the fifth state byte gets a round nearer to its end.
; HOW: The countdown starts over; at the tenth time the bit is taken off.
; WAITS: no.
; Entry: the timer stands one past the fighter. Exit: nothing.
    %at($C18BB9, $C18BB9)
BattleTimerSecondBarrier:
    tdc
    ldx.w #$000A
    lda.w timer_next_fighter,x
    bne .L1
    lda.w fighters_counted
.L1:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tay
    lda.b #$01
    sta.w fifth_row_04_clock_marks,y
    lda.w state_lengths+110,y
    sta.w state_countdowns+110,y
    rep #$20
    lda.w timers_run_out
    and.w #$1FFB
    sta.w timers_run_out
    tdc
    sep #$20
    lda.w state_rounds_left+110,y
    dec a
    sta.w state_rounds_left+110,y
    bne .L2
    lda.b #$0A
    sta.w state_rounds_left+110,y
    tya
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_barrier_states,x
    and.b #$FB
    sta.w fighter_barrier_states,x
    tdc
    sta.w fifth_row_04_clock_marks,y
.L2:
    rts

; @routine C1:8C08 BattleTimerUnusedThird
; WHAT IT DOES: Nothing: timer 11 has no work.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18C08, $C18C08)
BattleTimerUnusedThird:
    rts
