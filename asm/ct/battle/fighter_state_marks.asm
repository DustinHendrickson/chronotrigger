; What the battle's timers and the display need to know of each fighter's states, taken from the fighter's
; record.

; @routine C1:B093 BattleMarkNearDeath
; WHAT IT DOES: Marks a fighter who has an eighth of the full HP left or less.
; HOW: Bit 0 of the third byte of the record.
; WAITS: no.
; Entry: x the fighter's number times 128. Exit: nothing.
    %at($C1B093, $C1B093)
BattleMarkNearDeath:
    lda.w fighter_marks,x
    and.b #$FE
    sta.w fighter_marks,x
    rep #$20
    lda.w fighter_max_hp,x
    lsr a
    lsr a
    lsr a
    cmp.w fighter_hp,x
    bcc .L1
    sep #$20
    lda.w fighter_marks,x
    ora.b #$01
    sta.w fighter_marks,x
.L1:
    tdc
    sep #$20
    rts

; @routine C1:B0B6 BattleMarkStates
; WHAT IT DOES: Tells the battle's timers which of their states a fighter has now.
; HOW: Ten timers have a mark for each fighter whose bit 0 says that the state holds. One who sleeps does not
; fill his gauge, and a sleeping enemy also stands still. A fighter who is down is passed over. For party
; members a lock on techs is noted for the menu, and ends the routine there. When confusion starts or ends,
; the enemy's running action is broken off; one who is stopped gets the still picture 4.
; WAITS: no.
; Entry: x the fighter's number times 128, y the number. Exit: nothing.
    %at($C1B0B6, $C1B0B6)
BattleMarkStates:
    lda.w fighter_down_state,x
    bit.b #$80
    beq .L1
    jmp.w .L12
.L1:
    lda.w fighter_ailments,x
    bit.b #$02
    beq .L2
    lda.b #$00
    sta.w turn_clock_marks,y
    cpy.w #$0003
    bcc .L2
    tdc
    sta.w fighter_wanted_moves,y
.L2:
    lda.w fifth_row_04_clock_marks,y
    and.b #$FE
    sta.w fifth_row_04_clock_marks,y
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$04
    beq .L3
    lda.w fifth_row_04_clock_marks,y
    ora.b #$01
    sta.w fifth_row_04_clock_marks,y
.L3:
    lda.w poison_clock_marks,y
    and.b #$FE
    sta.w poison_clock_marks,y
    lda.w fighter_ailments,x
    bit.b #$40
    beq .L4
    lda.w poison_clock_marks,y
    ora.b #$01
    sta.w poison_clock_marks,y
.L4:
    lda.w second_row_10_clock_marks,y
    and.b #$FE
    sta.w second_row_10_clock_marks,y
    lda.w fighter_ailments,x
    bit.b #$10
    beq .L5
    lda.w second_row_10_clock_marks,y
    ora.b #$01
    sta.w second_row_10_clock_marks,y
.L5:
    lda.w fifth_row_20_clock_marks,y
    and.b #$FE
    sta.w fifth_row_20_clock_marks,y
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$20
    beq .L6
    lda.w fifth_row_20_clock_marks,y
    ora.b #$01
    sta.w fifth_row_20_clock_marks,y
.L6:
    lda.w fourth_row_02_clock_marks,y
    and.b #$FE
    sta.w fourth_row_02_clock_marks,y
    lda.w fighter_help_states,x
    ora.w fighter_gear_help,x
    bit.b #$02
    beq .L7
    lda.w fourth_row_02_clock_marks,y
    ora.b #$01
    sta.w fourth_row_02_clock_marks,y
.L7:
    lda.w slow_clock_marks,y
    and.b #$FE
    sta.w slow_clock_marks,y
    lda.w fighter_ailments,x
    bit.b #$20
    beq .L8
    lda.w slow_clock_marks,y
    ora.b #$01
    sta.w slow_clock_marks,y
.L8:
    lda.w fifth_row_40_clock_marks,y
    and.b #$FE
    sta.w fifth_row_40_clock_marks,y
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$40
    beq .L9
    lda.w fifth_row_40_clock_marks,y
    ora.b #$01
    sta.w fifth_row_40_clock_marks,y
.L9:
    lda.w haste_clock_marks,y
    and.b #$FE
    sta.w haste_clock_marks,y
    lda.w fighter_help_states,x
    ora.w fighter_gear_help,x
    bit.b #$80
    beq .L10
    lda.w haste_clock_marks,y
    ora.b #$01
    sta.w haste_clock_marks,y
.L10:
    lda.w fourth_row_40_clock_marks,y
    and.b #$FE
    sta.w fourth_row_40_clock_marks,y
    lda.w fighter_help_states,x
    ora.w fighter_gear_help,x
    bit.b #$40
    beq .L11
    lda.w fourth_row_40_clock_marks,y
    ora.b #$01
    sta.w fourth_row_40_clock_marks,y
.L11:
    lda.w state_timer_marks,y
    and.b #$FE
    sta.w state_timer_marks,y
    lda.w fighter_ailments,x
    bit.b #$80
    beq .L12
    lda.w state_timer_marks,y
    ora.b #$01
    sta.w state_timer_marks,y
.L12:
    cpy.w #$0003
    bcs .L13
    lda.b #$00
    sta.w member_techs_locked,y
    lda.w fighter_down_state,x
    bit.b #$80
    bne .L13
    lda.w fighter_ailments,x
    bit.b #$08
    beq .L13
    lda.b #$01
    sta.w member_techs_locked,y
    bra .L17
.L13:
    lda.w fighter_ailments,x
    and.b #$04
    beq .L15
    cmp.w confusion_seen_by_fighter,y
    beq .L14
    sta.w confusion_seen_by_fighter,y
    lda.b #$FF
    sta.w confusion_target_by_fighter,y
.L14:
    bra .L16
.L15:
    lda.w fighter_ailments,x
    eor.w confusion_seen_by_fighter,y
    and.b #$04
    beq .L16
    lda.b #$FF
    sta.w confusion_target_by_fighter,y
    lda.b #$00
    sta.w confusion_seen_by_fighter,y
.L16:
    lda.w fighter_ailments,x
    and.b #$80
    beq .L17
    lda.b #$04
    sta.w fighter_wanted_moves,y
.L17:
    rts
