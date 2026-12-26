; Giving a target a state (sleep, poison, haste and the like) and starting the countdown that ends it.

; @routine C1:DBAA BattleGiveState
; WHAT IT DOES: Gives the target the state an attack brings, unless he is guarded against it.
; HOW: The first number is the row of states, the second the bits in it; row 255 is none. The first
; three rows have guards, which are asked first; a guard against row 1 is reported to the caller, one
; against the others only makes nothing happen. In these rows, slowness and haste meet: a target who is
; now slow and has no lasting haste loses his haste, otherwise he loses the slowness. In row 3, haste
; ends slowness. Rows 3, 4 and 5 have no guards. The countdown is then started.
; WAITS: no.
; Entry: row and bits in the first two numbers, the target chosen; Y goes through. Exit: the first
; number 0, or bit 7 set at $40 when he was guarded; Y and the carry as the steps left them.
    %at($C1DBAA, $C1DBAA)
BattleGiveState:
    tdc
    lda.b attack_number_1
    cmp.b #$FF
    bne .L1
    jmp.w .L12
.L1:
    cmp.b #$00
    beq .L2
    cmp.b #$01
    beq .L2
    cmp.b #$02
    bne .L6
.L2:
    rep #$20
    lda.b attack_number_1
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_guards_fallen,x
    and.b attack_number_2
    beq .L3
    lda.b attack_number_1
    cmp.b #$01
    bne .L5
    jmp.w .L11
.L3:
    lda.w fighter_down_state,x
    ora.b attack_number_2
    sta.w fighter_down_state,x
    jsr.w BattleStartStateCountdown
    ldx.w target_record
    lda.w fighter_ailments,x
    bit.b #$20
    beq .L4
    lda.w fighter_gear_help,x
    bit.b #$80
    bne .L4
    lda.w fighter_help_states,x
    and.b #$7F
    sta.w fighter_help_states,x
    bra .L5
.L4:
    lda.w fighter_ailments,x
    and.b #$DF
    sta.w fighter_ailments,x
.L5:
    jmp.w .L10
.L6:
    cmp.b #$03
    beq .L7
    cmp.b #$04
    bne .L9
    bra .L8
.L7:
    lda.b attack_number_2
    bit.b #$80
    beq .L8
    ldx.w target_record
    lda.w fighter_ailments,x
    and.b #$DF
    sta.w fighter_ailments,x
.L8:
    rep #$20
    lda.w target_record
    clc
    adc.b attack_number_1
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    ora.b attack_number_2
    sta.w fighter_down_state,x
    jsr.w BattleStartStateCountdown
    jmp.w .L10
.L9:
    cmp.b #$05
    bne .L10
    rep #$20
    lda.w target_record
    clc
    adc.b attack_number_1
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    ora.b attack_number_2
    sta.w fighter_down_state,x
.L10:
    tdc
    sta.b attack_number_1
    bra .L12
.L11:
    lda.b #$80
    sta.b state_taken_mark
.L12:
    rts

; @routine C1:E006 BattleStartStateCountdown
; WHAT IT DOES: Starts the countdown of a state just given, for the states of the second row; the fourth
; and fifth row are passed on.
; HOW: Each fighter has a row of countdowns, one for each state that ends by itself or acts from time to
; time. The highest bit given decides. The one for poison is longer the more stamina the target has.
; The first and the third row have none.
; WAITS: no.
; Entry: row and bits in the first two numbers; A only its high byte, the high byte of the fighter's
; number. Exit: Y half of 256 times the fighter's number, and the carry.
    %at($C1E006, $C1E006)
BattleStartStateCountdown:
    lda.w struck_fighter
    tax
    rep #$20
    xba
    lsr a
    tay
    tdc
    sep #$20
    lda.b attack_number_1
    cmp.b #$01
    beq .L1
    jmp.w .L7
.L1:
    lda.b attack_number_2
    bit.b #$F0
    bne .L2
    jmp.w BattleStateCountdownDone
.L2:
    bit.b #$80
    beq .L3
    lda.w state_lengths,x
    sta.w state_countdowns,x
    lda.b #$01
    sta.w state_timer_marks,x
    jmp.w BattleStateCountdownDone
.L3:
    bit.b #$40
    beq .L4
    lda.w state_lengths+11,x
    clc
    adc.w fighter_stamina,y
    sta.w state_countdowns+11,x
    lda.b #$01
    sta.w poison_clock_marks,x
    jmp.w BattleStateCountdownDone
.L4:
    bit.b #$20
    beq .L5
    lda.w state_lengths+22,x
    sta.w state_countdowns+22,x
    lda.b #$01
    sta.w slow_clock_marks,x
    jmp.w BattleStateCountdownDone
.L5:
    bit.b #$10
    beq .L6
    lda.w state_lengths+88,x
    sta.w state_countdowns+88,x
    lda.b #$01
    sta.w second_row_10_clock_marks,x
.L6:
    jmp.w BattleStateCountdownDone
.L7:
    cmp.b #$02
    bne BattleStartHelpCountdown
    lda.b attack_number_2
    bit.b #$C0
    jmp.w BattleStateCountdownDone

; @routine C1:E07B BattleStartThirdRowCountdown
; WHAT IT DOES: Starts the countdown for two states of the third row.
; HOW: As for the second row. Nothing is known to reach it: the routine before it tests the bits and
; then jumps past it.
; WAITS: no.
; Entry: A the bits given, X the fighter. Exit: nothing.
    %at($C1E07B, $C1E07B)
BattleStartThirdRowCountdown:
    bit.b #$80
    beq .L1
    lda.w state_lengths+66,x
    sta.w state_countdowns+66,x
    lda.b #$01
    sta.w state_timer_marks+66,x
    jmp.w BattleStateCountdownDone
.L1:
    bit.b #$40
    beq .L2
    lda.w state_lengths+77,x
    sta.w state_countdowns+77,x
    lda.b #$01
    sta.w state_timer_marks+77,x
.L2:
    bra BattleStateCountdownDone

; @routine C1:E09E BattleStartHelpCountdown
; WHAT IT DOES: Starts the countdown of a state of the fourth row (haste is one) or the fifth row (the
; barriers).
; HOW: The highest bit given decides which of the countdowns it is.
; WAITS: no.
; Entry: A the row, X the fighter; the bits in the second number. Exit: the carry set for row 3 and up.
    %at($C1E09E, $C1E09E)
BattleStartHelpCountdown:
    cmp.b #$03
    bne .L3
    lda.b attack_number_2
    bit.b #$C0
    beq BattleStateCountdownDone
    bit.b #$80
    beq .L1
    lda.w state_lengths+33,x
    sta.w state_countdowns+33,x
    lda.b #$01
    sta.w haste_clock_marks,x
    bra BattleStateCountdownDone
.L1:
    bit.b #$40
    beq .L2
    lda.w state_lengths+44,x
    sta.w state_countdowns+44,x
    lda.b #$01
    sta.w fourth_row_40_clock_marks,x
.L2:
    bra BattleStateCountdownDone
.L3:
    cmp.b #$04
    bne BattleStateCountdownDone
    lda.b attack_number_2
    bit.b #$60
    beq BattleStateCountdownDone
    bit.b #$40
    beq .L4
    lda.w state_lengths+55,x
    sta.w state_countdowns+55,x
    lda.b #$01
    sta.w fifth_row_40_clock_marks,x
    bra BattleStateCountdownDone
.L4:
    bit.b #$20
    beq BattleStateCountdownDone
    lda.w state_lengths+99,x
    sta.w state_countdowns+99,x
    lda.b #$01
    sta.w fifth_row_20_clock_marks,x

; @routine C1:E0F4 BattleStateCountdownDone
; WHAT IT DOES: Nothing: the common end of the routines that start countdowns.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E0F4, $C1E0F4)
BattleStateCountdownDone:
    rts

; @routine C1:E976 BattleWeaponState
; WHAT IT DOES: Lets a blow give the state the attacker's weapon may bring, by chance.
; HOW: A random number below 100 against the first number. When it comes, the row becomes 1. What else
; the weapon brings, if anything, is noted for the target.
; WAITS: no.
; Entry: the chance and the bits in the first two numbers; Y only goes through. Exit: Y's low byte.
    %at($C1E976, $C1E976)
BattleWeaponState:
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    sta.b battle_work_table
    lda.b attack_number_1
    cmp.b battle_work_table
    bcc .L1
    lda.b #$01
    sta.b attack_number_1
    jsr.w BattleGiveState
    ldx.w attacker_record
    lda.w fighter_weapon_effect,x
    cmp.b #$FF
    beq .L1
    sta.b battle_work_third
    tdc
    lda.w struck_fighter
    tax
    lda.b battle_work_third
    sta.w states_given_marks,x
.L1:
    rts
