; Ending the states of fighters: by an item or technique, and for the whole party when the battle is over.

; @routine C1:DB5E BattleClearStates
; WHAT IT DOES: Ends the harmful states of a target, and brings him up again if the item or technique
; does that.
; HOW: Bit 7 of the first number lifts the fall. All of the second row of states goes; of the first and
; the third the bits that are not harm stay. For a party member the countdowns of the ended states stop
; too, and one more mark of his is cleared while it is below 3.
; WAITS: no.
; Entry: the first number as said, the target chosen. Exit: nothing.
    %at($C1DB5E, $C1DB5E)
BattleClearStates:
    tdc
    ldx.w target_record
    lda.b attack_number_1
    bit.b #$80
    beq .L1
    lda.w fighter_down_state,x
    and.b #$7F
    sta.w fighter_down_state,x
.L1:
    lda.w fighter_down_state,x
    and.b #$C0
    sta.w fighter_down_state,x
    lda.w fighter_ailments,x
    and.b #$00
    sta.w fighter_ailments,x
    lda.w fighter_third_states,x
    and.b #$C2
    sta.w fighter_third_states,x
    lda.w struck_fighter
    cmp.b #$03
    bcs .L2
    tax
    stz.w state_timer_marks,x
    stz.w fourth_row_02_clock_marks,x
    stz.w poison_clock_marks,x
    stz.w slow_clock_marks,x
    stz.w second_row_10_clock_marks,x
    lda.w member_state_spare,x
    cmp.b #$03
    bcs .L2
    stz.w member_state_spare,x
.L2:
    rts

; @routine C1:EA9D BattleEndPartyStates
; WHAT IT DOES: Ends all states of the three party members at the end of a battle, all but having fallen.
; HOW: Nine rows of the record are emptied, of the first only the bit for the fallen stays. The mark for few
; hit points goes too, and one more mark of each member.
; WAITS: no.
; Entry: the carry goes through the first product. Exit: A only its high byte; the carry set.
    %at($C1EA9D, $C1EA9D)
BattleEndPartyStates:
    tdc
    tax
    stx.b attack_number_1
.L1:
    lda.b attack_number_1
    sta.w turn_actor
    jsr.w BattleFindAttacker
    ldx.w attacker_record
    tdc
    sta.w fighter_ailments,x
    sta.w fighter_third_states,x
    sta.w fighter_help_states,x
    sta.w fighter_barrier_states,x
    sta.w fighter_guards_fallen,x
    sta.w fighter_immunities,x
    sta.w fighter_guards_third,x
    sta.w fighter_gear_help,x
    sta.w fighter_gear_barriers,x
    lda.w fighter_down_state,x
    and.b #$80
    sta.w fighter_down_state,x
    lda.w fighter_marks,x
    and.b #$FE
    sta.w fighter_marks,x
    lda.b attack_number_1
    tax
    tdc
    sta.w member_state_spare,x
    inc.b attack_number_1
    lda.b attack_number_1
    cmp.b #$03
    bcc .L1
    rts

; @routine C1:EAE8 BattleLiftTheFallen
; WHAT IT DOES: Takes the last mark, that of having fallen, from the three party members after a battle.
; HOW: The mark is tested before it is cleared, but both ways lead to the same place.
; WAITS: no.
; Entry: the carry goes through the first product. Exit: nothing.
    %at($C1EAE8, $C1EAE8)
BattleLiftTheFallen:
    tdc
    tax
    stx.b attack_number_1
.L1:
    lda.b attack_number_1
    sta.w turn_actor
    jsr.w BattleWeaponChangeSkipped
    jsr.w BattleFindAttacker
    ldx.w attacker_record
    lda.w fighter_down_state,x
    and.b #$80
    beq .L2
.L2:
    tdc
    sta.w fighter_down_state,x
    inc.b attack_number_1
    lda.b attack_number_1
    cmp.b #$03
    bcc .L1
    rts
