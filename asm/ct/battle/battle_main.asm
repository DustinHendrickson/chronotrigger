; The battle itself: the start, the loop that runs a frame at a time, the ways a battle ends, and what
; follows.

; @routine C1:8000 BattleEnter
; WHAT IT DOES: The door through which the rest of the game starts a battle.
; HOW: A jump to the battle's main routine.
; WAITS: until the battle is over.
; Entry: the enemies' formation and the party are set up. Exit: the battle's result is in work RAM.
    %at($C18000, $C18000)
BattleEnter:
    jmp.w BattleMain

; @routine C1:8003 BattleGiveOutside
; WHAT IT DOES: The door through which the rest of the game gives the party things or takes them.
; HOW: A jump to the routine that does it.
; WAITS: no.
; Entry: A what to do, y with what. Exit: A as that routine left it.
    %at($C18003, $C18003)
BattleGiveOutside:
    jmp.w BattleItemMoneyService

; @routine C1:8006 BattleMain
; WHAT IT DOES: Runs a whole battle, from the setting up to the return to the field.
; HOW: The fighters' records and the display are set up, and the order in which the timers go through the
; fighters and the order of the enemies are drawn at random. Then, a frame at a time: the display's work,
; who still stands, the fighters' marks, and the timers. A countdown that reaches 0 is marked, and every
; other frame each of the 13 timers looks for a marked fighter and does what is due; the last timer is the
; one for the turns. The battle ends when the whole party is out, no enemy is left, or the party got away.
; A won battle gives money, experience and items, unless a byte the battle was started with says no. In the
; demonstration battle, bit 5 of the battle's switches, the loop goes round once only. A byte at the end of
; the ROM bank, 0 in the game as sold, would let a button of the second controller win at once. While the
; first timer of a fighter runs, each of his other countdowns takes its step off that first one instead of
; its own.
; WAITS: a frame each time round, through the display.
; Entry: the enemies' formation and the party are set up. Exit: the result in work RAM, 1 for a lost
; battle, and the party's records, money and items as the battle left them.
    %at($C18006, $C18006)
BattleMain:
    jsl BattleClearMemory
    lda.w draw_place_between_battles
    sta.b draw_place
    sta.w second_draw_place
    jsr.w BattleSetUp
    sep #$20
    rep #$10
    stz.w demonstration_kept
    lda.w battle_setup_flags
    and.b #$20
    sta.w demonstration_kept
    lda.w battle_setup_flags
    and.b #$DF
    sta.w battle_setup_flags
    tdc
    jsr.w BattleGfxServiceEntry
    tdc
    tax
    stx.w timers_run_out
    lda.b #$FF
.L1:
    sta.w fighter_order_drawn,x
    sta.w script_places,x
    inx
    cpx.w #$000B
    bne .L1
    tdc
    tax
    tay
    stx.b battle_work_first
.L2:
    ldx.b battle_work_first
    lda.w who_stands,x
    bmi .L3
    tax
    lda.w member_place_of,x
    inc a
    ldx.b battle_work_first
    sta.w script_places,y
    iny
.L3:
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$03
    bcc .L2
    tyx
    lda.w enemies_counted
    clc
    adc.b #$03
.L4:
    sta.w script_places,x
    inx
    dec a
    cmp.b #$03
    bne .L4
    tdc
    tax
    tay
.L5:
    phx
    tdc
    tax
    lda.w fighters_counted
    jsr.w BattleRandomBetween
    plx
    tay
    lda.w script_places,y
    cmp.b #$FF
    beq .L5
    dec a
    sta.w fighter_order_drawn,x
    lda.b #$FF
    sta.w script_places,y
    inx
    txa
    cmp.w fighters_counted
    bcc .L5
    tdc
    tax
.L6:
    lda.b #$FF
    sta.w enemy_search_order,x
    lda.w who_takes_part+3,x
    sta.w script_places,x
    inx
    cpx.w #$0008
    bcc .L6
    tdc
    tax
    tay
.L7:
    tdc
    tax
    lda.b #$08
    jsr.w BattleRandomBetween
    tax
    lda.w script_places,x
    cmp.b #$FF
    beq .L7
    lda.b #$FF
    sta.w script_places,x
    txa
    sta.w enemy_search_order,y
    iny
    tdc
    tax
.L8:
    lda.w script_places,x
    cmp.b #$FF
    bne .L9
    inx
    txa
    cmp.w enemies_counted
    bcc .L8
.L9:
    bcc .L7
    tdc
    tax
    lda.b #$FF
.L10:
    sta.w enemy_script_marks,x
    inx
    cpx.w #$0008
    bcc .L10
    stz.w script_enemy
    jsr.w BattleScriptPrepareAll
    lda.w battle_setup_flags
    ora.w demonstration_kept
    sta.w battle_setup_flags
    lda.w battle_setup_flags
    bit.b #$20
    beq .L11
    lda.b #$01
    sta.w turn_waits
    sta.w turn_waits+1
    sta.w turn_waits+2
    lda.b #$FF
    sta.w turn_waits+3
    sta.w turn_waits+4
    sta.w turn_waits+5
    sta.w turn_waits+6
    sta.w turn_waits+7
    sta.w turn_waits+8
    sta.w turn_waits+9
    sta.w turn_waits+10
.L11:
    tdc
    inc.w battle_frame_counter
    sta.w attack_step_number
    lda.b #$03
    jsr.w BattleGfxServiceEntry
    jsl BattleClearResults
    jsr.w BattleUpdateWhoStands
    lda.b party_all_down
    beq .L13
    jsr.w BattleEndPartyStates
    jsr.w BattleClearEnemyMarks
    lda.b #$01
    sta.l battle_result
    jsr.w BattleCloseAllMenus
    lda.b #$01
    sta.w defeat_shown
    tdc
    tax
    stx.b battle_work_first
.L12:
    lda.b #$03
    jsr.w BattleGfxServiceEntry
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$08
    bcc .L12
    stz.w defeat_shown
    lda.b #$09
    jsr.w BattleGfxServiceEntry
    jmp.w .L46
.L13:
    tdc
    tax
.L14:
    lda.w who_stands+3,x
    cmp.b #$FF
    bne .L16
.L15:
    inx
    cpx.w #$0008
    bcc .L14
    jsr.w BattleClearEnemyMarks
    tdc
    sta.l battle_result
    lda.b #$FF
    sta.w victory_mark
    jsr.w BattleEndPartyStates
    lda.b #$08
    jsr.w BattleGfxServiceEntry
    jmp.w .L42
.L16:
    lda.w enemy_place_flags,x
    bit.b #$40
    bne .L15
    tdc
    tax
    tay
    jsr.w BattleMarkNearDeath
    jsr.w BattleMarkStates
    ldx.w #$0080
    ldy.w #$0001
    jsr.w BattleMarkNearDeath
    jsr.w BattleMarkStates
    ldx.w #$0100
    ldy.w #$0002
    jsr.w BattleMarkNearDeath
    jsr.w BattleMarkStates
.L17:
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    iny
    jsr.w BattleMarkStates
    cpy.w #$000A
    bcc .L17
    lda.w battle_waits
    beq .L20
    tdc
    stz.w loot_marks_or_member_checked
.L18:
    tax
    lda.w who_takes_part,x
    cmp.b #$FF
    beq .L19
    jsr.w BattleTakeMenuFromMember
.L19:
    tdc
    inc.w loot_marks_or_member_checked
    lda.w loot_marks_or_member_checked
    cmp.b #$03
    bcc .L18
    jmp.w .L34
.L20:
    lda.w battle_setup_flags
    bit.b #$20
    bne .L21
    lda.w escape_effort
    beq .L21
    tdc
    sta.l battle_result
    jsl BattleFellAllEnemies
    lda.b #$08
    jsl BattleGfxMessageEntry
    jsr.w BattleEndPartyStates
    jsr.w BattleCloseAllMenus
    lda.b #$79
    jsr.w BattleShowMessage
    jsr.w BattleLiftTheFallen
    jsr.w BattleKeepPartyRecords
    jsr.w BattleKeepItems
    jsr.w BattleClearEnemyMarks
    jmp.w .L46
.L21:
    rep #$30
    lda.w timers_held
    beq .L22
    tdc
    sep #$20
    jsr.w BattleTimerTurn
    jmp.w .L34
.L22:
    sep #$20
    tdc
    tax
    tay
    sty.w countdown_or_order_fighter
    sty.w countdown_or_order_place
.L23:
    ldx.w countdown_or_order_place
    lda.w state_timer_marks,x
    beq .L26
    bmi .L26
    tdc
    lda.w countdown_or_order_fighter
    tax
    lda.w state_timer_marks,x
    beq .L24
    lda.w state_countdowns,x
    dec a
    sta.w state_countdowns,x
    cmp.b #$00
    bne .L26
    bra .L25
.L24:
    ldx.w countdown_or_order_place
    lda.w state_countdowns,x
    cmp.b #$00
    beq .L25
    dec a
    sta.w state_countdowns,x
    cmp.b #$00
    bne .L26
.L25:
    lda.w state_timer_marks,x
    ora.b #$80
    sta.w state_timer_marks,x
.L26:
    inc.w countdown_or_order_fighter
    lda.w countdown_or_order_fighter
    cmp.b #$0B
    bcc .L27
    stz.w countdown_or_order_fighter
.L27:
    ldx.w countdown_or_order_place
    inx
    stx.w countdown_or_order_place
    cpx.w #$008F
    bcc .L23
    lda.w turn_waits
    sta.w gauge_wait_shown
    lda.w turn_waits+1
    sta.w gauge_wait_shown+1
    lda.w turn_waits+2
    sta.w gauge_wait_shown+2
    lda.w battle_frame_counter
    bit.b #$01
    beq .L31
    tdc
    tax
    stx.b battle_work_first
    ldx.w #$1000
    stx.w timer_bit
.L28:
    tdc
    ldy.b battle_work_first
    lda.w timer_next_fighter,y
    tax
    lda.w fighter_order_drawn,x
    rep #$20
    sta.b battle_work_fighter
    lda.b battle_work_first
    asl a
    tax
    lda.l timer_mark_places,x
    clc
    adc.b battle_work_fighter
    tax
    tdc
    sep #$20
    lda.w battle_work_first,x
    bit.b #$80
    beq .L29
    rep #$20
    lda.w timers_run_out
    ora.w timer_bit
    sta.w timers_run_out
    tdc
    sep #$20
    ldy.b battle_work_first
    lda.w timer_next_fighter,y
    inc a
    sta.w timer_next_fighter,y
    bra .L30
.L29:
    ldy.b battle_work_first
    lda.w timer_next_fighter,y
    inc a
    sta.w timer_next_fighter,y
    cmp.b #$0B
    bcc .L28
    tdc
    sta.w timer_next_fighter,y
.L30:
    inc.b battle_work_first
    ldy.b battle_work_first
    rep #$20
    lsr.w timer_bit
    tdc
    sep #$20
    lda.b battle_work_first
    cmp.b #$0D
    bcc .L28
.L31:
    lda.w battle_frame_counter
    bit.b #$01
    beq .L34
    rep #$20
    lda.w #$1000
    sta.w timer_bit
    tdc
    tax
.L32:
    lda.w timer_bit
    bit.w timers_run_out
    beq .L33
    phx
    txa
    asl a
    tax
    tdc
    sep #$20
    jsr.w (BattleTimerDue,x)
    rep #$20
    plx
.L33:
    lsr.w timer_bit
    inx
    cpx.w #$000D
    bcc .L32
    tdc
    sep #$20
.L34:
    lda.l test_button_switch
    beq .L35
    lda.l JOY2H
    and.b #$20
    bne .L36
.L35:
    jmp.w .L40
.L36:
    tdc
    sta.l battle_result
    tay
.L37:
    lda.b #$80
    sta.w enemy_states_fallen,y
    rep #$20
    lda.w #$0000
    sta.w enemy_hit_points,y
    tya
    clc
    adc.w #$0080
    tay
    tdc
    sep #$20
    cpy.w #$0400
    bcc .L37
    tdc
    tax
.L38:
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L39
    lda.b #$01
    sta.w enemy_falls,x
    lda.b #$FF
    sta.w who_stands+3,x
.L39:
    inx
    cpx.w #$0008
    bcc .L38
    tdc
    sta.w turn_actor
    jsr.w BattleWeaponChangeSkipped
    inc.w turn_actor
    jsr.w BattleWeaponChangeSkipped
    inc.w turn_actor
    jsr.w BattleWeaponChangeSkipped
    jsr.w BattleClearEnemyMarks
    lda.b #$06
    jsr.w BattleGfxServiceEntry
    jmp.w .L47
.L40:
    lda.w battle_setup_flags
    bit.b #$20
    bne .L41
    jmp.w .L11
.L41:
    jsr.w BattleMarkEnemiesMet
.L42:
    rep #$20
    lda.w usual_most_hit_points
    sta.w fighter_max_hp
    lda.w usual_most_hit_points+2
    sta.w second_member_most_hit_points
    lda.w usual_most_hit_points+4
    sta.w third_member_most_hit_points
    tdc
    sep #$20
    lda.w battle_setup_flags
    bit.b #$20
    bne .L46
    lda.w battle_without_spoils
    cmp.b #$00
    bne .L43
    jsl BattleExperienceToMoney
    ldy.w spoils_money
    jsr.w BattleAddMoney
    lda.w spoils_to_tell
    ora.b #$40
    sta.w spoils_to_tell
    jsr.w BattleShareRewards
.L43:
    jsl BattleTellSpoils
    jsr.w BattleLiftTheFallen
    jsr.w BattleKeepPartyRecords
    jsr.w BattleKeepItems
    tdc
    tax
    stx.b battle_work_fifth
.L44:
    ldx.b battle_work_fifth
    lda.w spoils_items,x
    beq .L45
    tay
    jsr.w BattleAddItem
    lda.w spoils_to_tell
    ora.b #$20
    sta.w spoils_to_tell
.L45:
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$06
    bcc .L44
    bra .L47
.L46:
    rep #$20
    lda.w usual_most_hit_points
    sta.w fighter_max_hp
    lda.w usual_most_hit_points+2
    sta.w second_member_most_hit_points
    lda.w usual_most_hit_points+4
    sta.w third_member_most_hit_points
    tdc
    sep #$20
    jsr.w BattleEndPartyStates
    jsr.w BattleLiftTheFallen
    jsr.w BattleKeepPartyRecords
.L47:
    lda.b draw_place
    sta.w draw_place_between_battles
    lda.w party_equipment
    sta.w fighter_weapon
    lda.w party_equipment+5
    sta.w second_member_weapon
    lda.w party_equipment+10
    sta.w third_member_weapon
    jsl BattleNoteEnemyMarks
    jmp.w BattleGfxLeaveEntry

; The jump table of BattleMain.
    %at($C1B92D, $C1B92D)
BattleTimerDue:
    dw lo16(BattleTimerStop)
    dw lo16(BattleTimerPoison)
    dw lo16(BattleTimerSlow)
    dw lo16(BattleTimerHaste)
    dw lo16(BattleTimerRow4Bit6)
    dw lo16(BattleTimerFirstBarrier)
    dw lo16(BattleTimerUnusedFirst)
    dw lo16(BattleTimerUnusedSecond)
    dw lo16(BattleTimerLosePoint)
    dw lo16(BattleTimerGainMagicPoints)
    dw lo16(BattleTimerSecondBarrier)
    dw lo16(BattleTimerUnusedThird)
    dw lo16(BattleTimerTurn)
