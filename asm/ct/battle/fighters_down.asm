; Who still stands in a battle, who has just fallen, and what the display hears of it.

; @routine C1:B223 BattleUpdateWhoStands
; WHAT IT DOES: Goes through all fighters, takes those out of the battle who are down, and sees whether the
; whole party is.
; HOW: An enemy whose follower number points at one who is gone has its running script and its delay broken
; off. If no party member is left, the mark for a lost battle is set.
; WAITS: only if a member comes back by himself, for the display.
; Entry: nothing. Exit: the carry of the last compare: false if the second or third member is the first who
; stands.
    %at($C1B223, $C1B223)
BattleUpdateWhoStands:
    tdc
    sta.w fighter_checked_or_character_bits
.L1:
    tdc
    lda.w fighter_checked_or_character_bits
    tay
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    jsr.w BattleUpdateFighterStands
    tdc
    lda.w fighter_checked_or_character_bits
    tay
    lda.w who_stands,y
    cmp.b #$FF
    bne .L2
    cpy.w #$0003
    bcc .L2
    lda.w enemy_leader_by_fighter,y
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L2
    lda.b #$FF
    sta.w enemy_script_break_by_fighter,y
    lda.b #$00
    sta.w member_tech_news,y
.L2:
    inc.w fighter_checked_or_character_bits
    lda.w fighter_checked_or_character_bits
    cmp.b #$0B
    bcc .L1
    tdc
    tax
.L3:
    lda.w who_stands,x
    bpl .L4
    inx
    cpx.w #$0003
    bcc .L3
    lda.b #$01
    sta.b party_all_down
.L4:
    rts

; @routine C1:B279 BattleUpdateFighterStands
; WHAT IT DOES: Settles whether one fighter stands, and clears away one who has no HP left.
; HOW: One who falls loses all states and the near death mark, leaves the list, and the gauge stops. A
; member's waiting order is given up; with bit 7 of the first equipment state he comes back at once, for that
; once, else the wait starts anew. An enemy is marked for its fall to be shown, unless that was done or its
; place is empty.
; WAITS: when a member comes back, until the display has shown it.
; Entry: x the fighter's number times 128, y the number. Exit: nothing.
    %at($C1B279, $C1B279)
BattleUpdateFighterStands:
    lda.w who_takes_part,y
    cmp.b #$FF
    bne .L1
    jmp.w .L9
.L1:
    lda.w fighter_down_state,x
    and.b #$7F
    sta.w fighter_down_state,x
    lda.w who_takes_part,y
    sta.w who_stands,y
    stz.b party_all_down
    lda.w turn_clock_marks,y
    ora.b #$01
    sta.w turn_clock_marks,y
    cpy.w #$0003
    bcc .L2
    lda.w fighter_place_flags,y
    bit.b #$80
    bne .L4
.L2:
    rep #$20
    lda.w fighter_hp,x
    beq .L3
    jmp.w .L9
.L3:
    tdc
    sep #$20
    lda.b #$80
    sta.w fighter_down_state,x
.L4:
    lda.b #$00
    sta.w turn_clock_marks,y
    lda.b #$FF
    sta.w who_stands,y
    lda.b #$00
    sta.w fighter_ailments,x
    sta.w fighter_third_states,x
    sta.w fighter_help_states,x
    sta.w fighter_barrier_states,x
    lda.w fighter_marks,x
    and.b #$FE
    sta.w fighter_marks,x
    cpy.w #$0003
    bcc .L5
    jmp.w .L8
.L5:
    phx
    phy
    tdc
    tya
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    sta.b battle_work_item
    tdc
    sep #$20
    ldx.b battle_work_item
    lda.w figure_page_byte,x
    bit.b #$10
    beq .L6
    tya
    sta.w turn_actor
    jsr.w BattleWeaponChangeSkipped
    ldx.b battle_work_item
    lda.w figure_page_byte,x
    and.b #$EF
    sta.w figure_page_byte,x
.L6:
    ply
    plx
    lda.w fighter_guards_fallen,x
    bit.b #$80
    beq .L7
    and.b #$7F
    sta.w fighter_guards_fallen,x
    tdc
    lda.w fighter_magic_power,x
    sta.b battle_factor_or_dividend
    stz.b record_weapon
    lda.b #$05
    sta.b battle_factor_or_divisor
    stz.b record_experience_wanted
    jsr.w BattleMultiply
    lda.b battle_product_or_quotient
    sta.w points_in_hand
    lda.b battle_product_or_quotient+1
    sta.w points_in_hand+1
    tdc
    tya
    sta.w struck_fighter
    jsr.w BattleTargetSlot
    rep #$20
    lda.w points_in_hand
    ldx.b battle_work_table
    sta.w shown_points,x
    tdc
    sep #$20
    lda.b #$01
    ldx.b battle_work_table
    sta.w shown_points+2,x
    stz.w attack_step_number
    lda.b #$80
    sta.w points_kind
    jsr.w BattleEnterResult
    stz.w action_actor
    lda.b #$02
    sta.w action_kind
    lda.b #$7A
    sta.w action_number
    stz.w action_attack_look
    lda.w struck_fighter
    sta.w chosen_targets
    jsr.w BattleOrderMainTarget
    jsr.w BattleShowActionAndSettle
    tdc
    lda.w struck_fighter
    tay
    lda.w who_takes_part,y
    sta.w message_number
    lda.b #$09
    jsl BattleGfxMessageEntry
    jsl BattleClearShownResults
    stz.b party_all_down
    bra .L9
.L7:
    lda.w usual_turn_waits,y
    sta.w gauge_length_shown,y
    sta.w gauge_wait_shown,y
    sta.w turn_waits,y
    bra .L9
.L8:
    tdc
    sep #$20
    lda.w enemy_gone_by_fighter,y
    bne .L9
    lda.w fighter_place_flags,y
    bit.b #$80
    bne .L9
    lda.b #$01
    sta.w enemy_falls_by_fighter,y
    sta.w any_enemy_falls
.L9:
    tdc
    sep #$20
    rts

; @routine C1:B3BB BattleClearEnemyMarks
; WHAT IT DOES: Takes all marks but one off the eight enemies' display entries at the battle's end.
; HOW: Keeps bit 6 of the first of each entry's 12 bytes.
; WAITS: no.
; Entry: nothing. Exit: A's high byte 0, carry set.
    %at($C1B3BB, $C1B3BB)
BattleClearEnemyMarks:
    tdc
    tax
    tay
.L1:
    lda.w battle_formation+2,y
    and.b #$40
    sta.w battle_formation+2,y
    tya
    clc
    adc.b #$0C
    tay
    inx
    cpx.w #$0008
    bcc .L1
    rts

; @routine C1:B3D2 BattleMarkEnemiesMet
; WHAT IT DOES: Sets the mark of every enemy place that was filled in this battle.
; HOW: Bit 6 of the first of each entry's 12 bytes, and nothing else; places with bit 7 of their flags are
; left.
; WAITS: no.
; Entry: nothing. Exit: the carry set.
    %at($C1B3D2, $C1B3D2)
BattleMarkEnemiesMet:
    tdc
    tax
    tay
.L1:
    lda.w who_takes_part+3,x
    cmp.b #$FF
    beq .L2
    lda.w enemy_place_flags,x
    bit.b #$80
    bne .L2
    lda.w battle_formation+2,y
    and.b #$40
    ora.b #$40
    sta.w battle_formation+2,y
.L2:
    tya
    clc
    adc.b #$0C
    tay
    inx
    cpx.w #$0008
    bcc .L1
    rts

; @routine C1:B762 BattleClearFallenEnemies
; WHAT IT DOES: Shows those enemies fall who were struck down, except the kinds whose script has its own way
; to go.
; HOW: The marks for falls are put aside. Of the fighters struck, an enemy who is gone but whose fall was not
; shown is marked, unless its script for being struck starts with action 20. When all are looked at the
; display's service shows them, and the marks put aside come back.
; WAITS: as long as the display's service does.
; Entry: the list of fighters struck. Exit: nothing.
    %at($C1B762, $C1B762)
BattleClearFallenEnemies:
    tdc
    tax
.L1:
    lda.w enemy_falls,x
    sta.w kept_enemy_fall_marks,x
    stz.w enemy_falls,x
    inx
    cpx.w #$0008
    bcc .L1
    stz.w any_enemy_falls
    stz.w struck_place
.L2:
    lda.w struck_place
    tax
    lda.w fighters_struck,x
    cmp.b #$03
    bcc .L3
    cmp.b #$FF
    beq .L3
    tax
    stx.b battle_work_fifth
    lda.w enemy_gone_by_fighter,x
    bne .L3
    lda.w who_stands,x
    cmp.b #$FF
    bne .L3
    lda.w fighter_place_flags,x
    bit.b #$80
    bne .L3
    lda.w who_takes_part,x
    jsr.w BattleScriptStartOfTurnPart
    ldx.w script_place
    lda.l battle_data_bank,x
    cmp.b #$20
    beq .L3
    ldx.b battle_work_fifth
    lda.b #$01
    sta.w enemy_falls_by_fighter,x
    sta.w enemy_gone_by_fighter,x
    sta.w any_enemy_falls
    stz.w kept_fall_mark_by_fighter,x
.L3:
    inc.w struck_place
    lda.w struck_place
    cmp.b #$08
    bcc .L2
    lda.w any_enemy_falls
    beq .L4
    lda.w battle_setup_flags
    bit.b #$20
    bne .L4
    lda.b #$06
    jsr.w BattleGfxServiceEntry
.L4:
    tdc
    tax
    stz.w any_enemy_falls
.L5:
    lda.w kept_enemy_fall_marks,x
    sta.w enemy_falls,x
    ora.w any_enemy_falls
    sta.w any_enemy_falls
    inx
    cpx.w #$0008
    bcc .L5
    rts
