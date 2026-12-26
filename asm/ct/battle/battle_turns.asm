; The timer of the turns: whose turn it is, his action, and how the enemies who were hit answer it.

; @routine C1:8461 BattleTimerTurn
; WHAT IT DOES: Timer 12, the last: gives the next fighter his turn and lets those he hit answer it.
; HOW: Every other frame a fighter is looked at. An enemy with a full gauge who is not busy runs his
; script. A member with a full gauge gets his menu, or acts by himself when a state makes him. Members who
; have chosen act in the order of their choices. The timer's bit is taken back when no member is ready any
; more. Then the targets are kept, and every enemy among the first eight of them, or an enemy just struck
; down, has the parts of his script for being hit tested; the first that holds is carried out. If no enemy
; was hit, the party's answers follow. In the demonstration battle the members' orders are given by the
; game and nobody answers. A slip of the original: what is kept of the script during an answer is indexed
; with the place among those hit instead of the enemy's number.
; WAITS: as long as the actions are shown.
; Entry: the timers' order. Exit: nothing.
    %at($C18461, $C18461)
BattleTimerTurn:
    tdc
    sta.w answers_due
    sta.w party_may_answer
    lda.w battle_frame_counter
    bit.b #$01
    bne .L1
    jmp.w .L23
.L1:
    tdc
    tax
.L2:
    sta.w any_enemy_falls,x
    inx
    cpx.w #$0009
    bcc .L2
    tdc
    ldx.w #$000C
    lda.w timer_next_fighter,x
    bne .L3
    lda.w fighters_counted
.L3:
    dec a
    tax
    lda.w fighter_order_drawn,x
    tax
    stx.b attacker_to_answer
    cmp.b #$03
    bcc .L9
    ldx.b attacker_to_answer
    lda.w who_stands,x
    cmp.b #$FF
    beq .L6
    lda.w turn_waits,x
    bne .L6
    lda.w fighter_wanted_moves,x
    beq .L5
    cmp.b #$04
    beq .L5
    cmp.b #$06
    beq .L5
    cmp.b #$0A
    bcc .L4
    cmp.b #$11
    bcc .L5
.L4:
    lda.w fighter_stands_watching,x
    beq .L6
.L5:
    stz.w fighter_stands_watching,x
    lda.w enemy_script_marks+5,x
    bne .L6
    ldx.b attacker_to_answer
    lda.w who_stands,x
    cmp.b #$FF
    beq .L6
    lda.b attacker_to_answer
    sec
    sbc.b #$03
    sta.w acting_enemy
    jsr.w BattleScriptRunAction
    ldx.b attacker_to_answer
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
    lda.b #$01
    sta.w turn_clock_marks,x
    jmp.w .L21
.L6:
    tdc
    lda.w member_ready
    ora.w member_ready+1
    ora.w member_ready+2
    bpl .L8
    dec.w next_menu_member
    lda.w next_menu_member
    bpl .L7
    lda.b #$02
    sta.w next_menu_member
.L7:
    lda.w next_menu_member
    tax
    stx.b partner_in_hand
    jmp.w .L13
.L8:
    jmp.w .L43
.L9:
    ldx.b attacker_to_answer
    lda.w turn_clock_marks,x
    bmi .L10
    jmp.w .L21
.L10:
    lda.b attacker_to_answer
    tay
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    jsl BattleActOnItsOwn
    lda.w action_failed
    beq .L11
    lda.b attacker_to_answer
    sta.w last_member_to_act
    sta.b partner_in_hand
    stz.b saved_experience_high
    jsr.w BattleDropOrdersWithoutPartner
    jsr.w BattleEndMemberTurn
    jmp.w .L21
.L11:
    tdc
    ldx.b attacker_to_answer
    stx.b partner_in_hand
    lda.b partner_in_hand
    asl a
    asl a
    asl a
    sec
    sbc.b partner_in_hand
    tax
    lda.w member_menu_entries,x
    bne .L13
    tdc
    lda.w battle_setup_flags
    bit.b #$20
    beq .L12
    jsr.w BattleGiveAllMenus
    jmp.w .L16
.L12:
    lda.b #$01
    sta.w member_menu_entries,x
    lda.b partner_in_hand
    sta.b menu_member
    lda.b #$01
    jsr.w BattleGfxServiceEntry
.L13:
    lda.w member_menu_entries
    bpl .L14
    sta.w member_ready
.L14:
    lda.w member_menu_entries+7
    bpl .L15
    sta.w member_ready+1
.L15:
    lda.w member_menu_entries+14
    bpl .L16
    sta.w member_ready+2
.L16:
    lda.w battle_setup_flags
    bit.b #$20
    beq .L17
    jsr.w BattleSetUpFixedOrders
.L17:
    lda.w command_queue
    bmi .L21
    lda.w command_queue
    sta.w turn_actor
    lda.w command_queue+1
    sta.w command_queue
    lda.w command_queue+2
    sta.w command_queue+1
    lda.b #$FF
    sta.w command_queue+2
    dec.w command_queue_length
    lda.w turn_actor
    cmp.b #$00
    beq .L18
    cmp.b #$01
    beq .L19
    cmp.b #$02
    beq .L20
    bra .L21
.L18:
    lda.w member_menu_entries
    eor.w member_ready
    bpl .L22
    tdc
    sta.w turn_actor
    jsr.w BattleMemberTurn
    tdc
    sta.w member_ready
    sta.w member_menu_entries
    bra .L22
.L19:
    lda.w member_menu_entries+7
    eor.w member_ready+1
    bpl .L22
    lda.b #$01
    sta.w turn_actor
    jsr.w BattleMemberTurn
    tdc
    sta.w member_ready+1
    sta.w member_menu_entries+7
    bra .L22
.L20:
    lda.w member_menu_entries+14
    eor.w member_ready+2
    bpl .L22
    lda.b #$02
    sta.w turn_actor
    jsr.w BattleMemberTurn
    tdc
    sta.w member_ready+2
    sta.w member_menu_entries+14
.L21:
    jsr.w BattleCloseMenusOfUnable
.L22:
    lda.w member_ready
    ora.w member_ready+1
    ora.w member_ready+2
    bne .L23
    rep #$20
    lda.w timers_run_out
    and.w #$FFFE
    sta.w timers_run_out
    tdc
    sep #$20
.L23:
    jsr.w BattleUpdateWhoStands
    tdc
    tax
.L24:
    lda.w turn_targets,x
    sta.w fighters_struck,x
    inx
    cpx.w #$000B
    bcc .L24
    lda.w turn_actor
    sta.w turn_attacker
    jsr.w BattleClearFallenEnemies
    lda.w battle_setup_flags
    bit.b #$20
    beq .L25
    jmp.w .L43
.L25:
    nop
    lda.w answers_due
    bne .L26
    jsl BattleAnswerAttack
    jmp.w .L43
.L26:
    tdc
    lda.w turn_attacker
    cmp.b #$03
    bcc .L27
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_ailments,x
    bit.b #$04
    beq .L27
    jmp.w .L43
.L27:
    tdc
    sta.w script_enemy
    sta.w struck_place
    sta.w second_condition_mark
    sta.w script_result
.L28:
    lda.w struck_place
    tax
    lda.w fighters_struck,x
    cmp.b #$03
    bcs .L29
    jmp.w .L42
.L29:
    cmp.b #$FF
    bne .L30
    jmp.w .L42
.L30:
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L32
    txa
    sec
    sbc.b #$03
    sta.w script_enemy
    sta.w acting_enemy
    lda.w who_takes_part,x
    jsr.w BattleScriptStartOfTurnPart
    ldx.w script_place
    stx.w script_action_found
    stx.w script_part_start
    lda.l battle_data_bank,x
    cmp.b #$20
    bne .L31
    lda.w acting_enemy
    tax
    lda.w who_takes_part+3,x
    sta.w who_stands+3,x
    bra .L33
.L31:
    jmp.w .L42
.L32:
    txa
    sec
    sbc.b #$03
    sta.w script_enemy
    sta.w acting_enemy
    lda.w who_stands,x
    jsr.w BattleScriptStartOfTurnPart
    ldx.w script_place
    stx.w script_action_found
    stx.w script_part_start
.L33:
    tdc
    lda.w acting_enemy
    tax
    lda.w fighter_wanted_moves+3,x
    sta.w walk_kept_for_answer
    tdc
    lda.w acting_enemy
    rep #$20
    xba
    lsr a
    clc
    adc.w #$0180
    tax
    tdc
    sep #$20
    lda.w fighter_ailments,x
    bit.b #$8F
    bne .L31
.L34:
    tdc
    sta.w second_condition_mark
    sta.w script_result
    lda.w script_enemy
    tax
    lda.w script_places,x
    sta.w script_place_kept
    lda.w turn_attacker
    sta.w script_places,x
    tdc
    ldx.w script_place
    lda.l battle_data_bank,x
    sta.w script_condition_code
    stz.w script_result
    lda.l item_entry_4,x
    cmp.b #$FE
    beq .L35
    lda.b #$01
    sta.w second_condition_mark
.L35:
    tdc
    lda.w struck_place
    asl a
    tax
    rep #$20
    lda.w script_next_actions,x
    sta.w action_place_kept
    tdc
    sep #$20
    lda.w script_condition_code
    asl a
    tax
    jsr.w (BattleScriptCondition,x)
    lda.w second_condition_mark
    beq .L36
    ldx.w script_part_start
    inx
    inx
    inx
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_condition_code
    asl a
    tax
    jsr.w (BattleScriptCondition,x)
.L36:
    lda.w script_result
    bne .L37
    tdc
    lda.w script_enemy
    tax
    lda.w turn_attacker
    sta.w script_places,x
    lda.w acting_enemy
    pha
    jsr.w BattleScriptRunAction
    pla
    sta.w acting_enemy
    jsr.w BattleUpdateWhoStands
    tdc
    lda.w struck_place
    asl a
    tax
    rep #$20
    lda.w action_place_kept
    sta.w script_next_actions,x
    sep #$20
    tdc
    lda.w struck_place
    tax
    lda.w script_result
    sta.w enemy_script_results,x
    cmp.b #$02
    bne .L37
    lda.b #$00
    sta.w enemy_script_ready,x
.L37:
    lda.w script_result
    beq .L41
    lda.w script_result
    cmp.b #$02
    beq .L39
    stz.w second_condition_mark
    ldx.w script_place
.L38:
    inx
    lda.l battle_data_bank,x
    cmp.b #$FE
    bne .L38
    stx.w script_place
.L39:
    ldx.w script_place
.L40:
    inx
    lda.l battle_data_bank,x
    cmp.b #$FE
    bne .L40
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    cmp.b #$FF
    beq .L41
    stx.w script_part_start
    lda.w struck_place
    tax
    inc.w script_part_numbers,x
    ldx.w script_place
    lda.w script_enemy
    tax
    lda.w script_place_kept
    sta.w script_places,x
    jmp.w .L34
.L41:
    tdc
    lda.w acting_enemy
    tax
    lda.w walk_kept_for_answer
    sta.w fighter_wanted_moves+3,x
.L42:
    jsr.w BattleDropOrdersWithoutPartner
    inc.w struck_place
    lda.w struck_place
    cmp.b #$08
    bcs .L43
    jsr.w BattleForgetWhoStruck
    jmp.w .L28
.L43:
    jsr.w BattleShowEnemiesFall
    stz.w answers_due
    lda.b party_all_down
    bne .L44
    jsr.w BattleScriptPrepareAll
.L44:
    lda.w turn_attacker
    sta.w turn_actor
    jsr.w BattleForgetWhoStruck
    jsr.w BattleTargetClearLists
    jsl BattleClearShownResults
    stz.w answers_due
    rts

; @routine C1:883D BattleCloseMenusOfUnable
; WHAT IT DOES: Goes through the party members after a turn and closes the menu of each who can no longer
; act.
; HOW: For each member in the battle, orders for shared techniques that lost a partner are dropped, then
; his state is looked at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1883D, $C1883D)
BattleCloseMenusOfUnable:
    tdc
    stz.w loot_marks_or_member_checked
.L1:
    tax
    lda.w who_takes_part,x
    cmp.b #$FF
    beq .L2
    stx.b partner_in_hand
    jsr.w BattleDropOrdersWithoutPartner
    tdc
    lda.w loot_marks_or_member_checked
    tax
    jsr.w BattleTakeMenuFromMember
.L2:
    tdc
    inc.w loot_marks_or_member_checked
    lda.w loot_marks_or_member_checked
    cmp.b #$03
    bcc .L1
    rts

; @routine C1:8862 BattleForgetWhoStruck
; WHAT IT DOES: Wipes the note of who last struck the fighter now acting, and with what.
; HOW: Four bytes for each fighter are set to 0.
; WAITS: no.
; Entry: the acting fighter. Exit: A 0.
    %at($C18862, $C18862)
BattleForgetWhoStruck:
    tdc
    tay
    lda.w turn_actor
    asl a
    asl a
    tax
    tdc
.L1:
    sta.w last_attack_notes,x
    inx
    iny
    cpy.w #$0004
    bcc .L1
    rts

; The jump table of BattleTimerTurn.
    %at($C1B80D, $C1B80D)
BattleScriptCondition:
    dw lo16(BattleConditionAlways)
    dw lo16(BattleConditionHalfLife)
    dw lo16(BattleConditionInState)
    dw lo16(BattleConditionIsKind)
    dw lo16(BattleConditionEnemyPresent)
    dw lo16(BattleConditionFewEnemies)
    dw lo16(BattleConditionTime)
    dw lo16(BattleConditionCounter)
    dw lo16(BattleConditionPointsAtMost)
    dw lo16(BattleConditionByteAtLeast)
    dw lo16(BattleConditionByteHasBit)
    dw lo16(BattleConditionByteAtMost)
    dw lo16(BattleConditionWithin32)
    dw lo16(BattleConditionSameHeight)
    dw lo16(BattleConditionDirection)
    dw lo16(BattleConditionWayFree)
    dw lo16(BattleConditionOwnPlace)
    dw lo16(BattleConditionHitByTechnique)
    dw lo16(BattleConditionHitByNumber)
    dw lo16(BattleConditionHitBySort)
    dw lo16(BattleConditionHitByKind)
    dw lo16(BattleConditionHitByElement)
    dw lo16(BattleConditionAlwaysAgain)
    dw lo16(BattleConditionChance)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionAlwaysThird)
    dw lo16(BattleConditionOnlyKindLeft)
    dw lo16(BattleConditionFewMembers)
    dw lo16(BattleConditionMemberNeverHolds)
    dw lo16(BattleConditionPlaceEmpty)
    dw lo16(BattleConditionNever)
    dw lo16(BattleConditionWithin48)
    dw lo16(BattleConditionStruckDown)
    dw lo16(BattleConditionMarked)
    dw lo16(BattleConditionWaitLength)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionByteIs)
    dw lo16(BattleConditionByteIs)
