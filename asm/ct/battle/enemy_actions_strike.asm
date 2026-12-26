; The actions of the enemies' scripts that strike: attacks, techniques, and the ones with nothing of their
; own.

; @routine C1:99B8 BattleScriptWalkOn
; WHAT IT DOES: Script action 00, a walk: the turn itself has nothing to do, the walk is already going on.
; HOW: The script goes on to its next action.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C199B8, $C199B8)
BattleScriptWalkOn:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:99BE BattleScriptAttack
; WHAT IT DOES: Script action 01: a plain attack on the fighter the enemy has walked to.
; HOW: Operands: the attack, how far it reaches. For attack 1 the number of the attack comes from the
; enemy's own record. What was done is written down for the target's scripts.
; WAITS: no.
; Entry: the script's position stands at the target choice. Exit: A's high byte 0.
    %at($C199BE, $C199BE)
BattleScriptAttack:
    tdc
    sta.w turn_action
    lda.w attack_marks
    ora.b #$02
    sta.w attack_marks
    lda.w acting_enemy
    tax
    lda.w enemy_aims,x
    sta.w turn_targets
    sta.w chosen_targets
    lda.b #$01
    sta.w targets_left
    sta.w chosen_count
    lda.w turn_targets
    cmp.b #$03
    bcs .L1
    lda.b #$01
    sta.w party_may_answer
.L1:
    jsr.w BattleOrderMainTarget
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_table
    sta.w script_action_number
    cmp.b #$01
    bne .L2
    tdc
    lda.w acting_enemy
    clc
    adc.b #$03
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_own_attack,x
    sta.w turn_action
.L2:
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_action_reach
    jsl BattleNoteEnemyAttack
    clc
    lda.w acting_enemy
    jsr.w BattleNoteEnemyAction
    jsr.w BattleActionReachCode
    lda.b #$00
    sta.w script_next_step
    rts

; @routine C1:9A39 BattleScriptTechniqueStart
; WHAT IT DOES: Script action 02: a technique.
; HOW: Calls the routine that does it.
; WAITS: only for a line of speech.
; Entry: the script's position. Exit: A's high byte as that routine left it.
    %at($C19A39, $C19A39)
BattleScriptTechniqueStart:
    jsr.w BattleScriptTechnique
    rts

; @routine C1:9A3D BattleScriptTechnique
; WHAT IT DOES: Carries out a technique from an enemy's script, alone or with one or two others.
; HOW: Operands: the technique, the target choice of before, two choices of partners, a line of speech. The
; target is the one kept when the action was prepared. The technique's own choice of targets then makes the
; full list. If that fails, the failure mark becomes 2 and nothing is struck.
; WAITS: only for a line of speech.
; Entry: the script's position. Exit: A's high byte as the last call left it.
    %at($C19A3D, $C19A3D)
BattleScriptTechnique:
    lda.w attack_marks
    and.b #$FD
    sta.w attack_marks
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_table
    sta.w script_action_number
    sta.w turn_action
    ldx.w script_place
    inx
    stx.w script_place
    tdc
    lda.w acting_enemy
    tax
    lda.w script_places,x
    sta.w chosen_targets
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    sta.w chosen_count
    lda.b #$FF
    sta.w action_partners
    sta.w action_partners+1
    ldx.w script_place
    inx
    lda.l battle_data_bank,x
    beq .L1
    lda.w chosen_targets
    sta.b battle_work_fifth
    jsr.w BattleTargetFromScript
    lda.w chosen_targets
    sta.w action_partners
    lda.b battle_work_fifth
    sta.w chosen_targets
    bra .L2
.L1:
    ldx.w script_place
    inx
    stx.w script_place
.L2:
    ldx.w script_place
    inx
    lda.l battle_data_bank,x
    beq .L3
    lda.w chosen_targets
    sta.b battle_work_fifth
    jsr.w BattleTargetFromScript
    lda.w chosen_targets
    sta.w action_partners+1
    lda.b battle_work_fifth
    sta.w chosen_targets
    bra .L4
.L3:
    ldx.w script_place
    inx
    stx.w script_place
.L4:
    lda.w action_partners
    cmp.b #$FF
    beq .L5
    tax
    lda.w who_stands,x
.L5:
    sta.w tech_characters+1
    lda.w action_partners+1
    cmp.b #$FF
    beq .L6
    tax
    lda.w who_stands,x
.L6:
    sta.w tech_characters+2
    lda.w chosen_targets
    sta.w chosen_target
    jsr.w BattleChooseActionTargets
    lda.w action_failed
    beq .L7
    jmp.w .L10
.L7:
    tdc
    tax
.L8:
    lda.w turn_targets,x
    sta.w chosen_targets,x
    inx
    cpx.w #$000B
    bcc .L8
    lda.w targets_left
    sta.w chosen_count
    lda.w turn_targets
    cmp.b #$03
    bcs .L9
    lda.b #$01
    sta.w party_may_answer
.L9:
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    jsl BattleNoteEnemyTechnique
    clc
    lda.w acting_enemy
    jsr.w BattleNoteEnemyAction
    jsr.w BattleActionReachCode
    ldx.w script_place
    lda.l item_entry_1,x
    cmp.b #$00
    beq .L11
    jsl BattleGfxEnemySpeechEntry
    bra .L11
.L10:
    lda.b #$02
    sta.w script_result
.L11:
    lda.b #$00
    sta.w script_next_step
    rts

; @routine C1:9B46 BattleScriptNothing3
; WHAT IT DOES: Script action 03: nothing.
; HOW: A bare return; how the turn goes on is left as the action before said.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19B46, $C19B46)
BattleScriptNothing3:
    rts

; @routine C1:9B47 BattleScriptNothing4
; WHAT IT DOES: Script action 04: nothing. The drawing of one action out of four is done when it is prepared.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19B47, $C19B47)
BattleScriptNothing4:
    rts

; @routine C1:9B48 BattleScriptRepeat
; WHAT IT DOES: Script action 05: prepares the action after it again and again.
; HOW: The operand is the number of times less one. Each time the common search for the next action is run
; and the position put 4 bytes past the place it found. How the turn goes on is not said, so what the
; action before left counts, and the table of lengths has no length for this action.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19B48, $C19B48)
BattleScriptRepeat:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_sixth
    ldx.w script_place
    inx
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    jsr.w BattleActionReachCode
    lda.w attack_step+2
    and.b #$F0
    ora.b battle_work_table
    sta.w attack_step+2
.L1:
    ldx.w script_place
    jsr.w BattleScriptFindAction
    lda.w script_enemy
    asl a
    tax
    rep #$20
    lda.w script_next_actions,x
    tax
    tdc
    sep #$20
    inx
    inx
    inx
    inx
    stx.w script_place
    dec.b battle_work_sixth
    lda.b battle_work_sixth
    bpl .L1
    rts

; @routine C1:9B8C BattleScriptNothing6
; WHAT IT DOES: Script action 06: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19B8C, $C19B8C)
BattleScriptNothing6:
    rts

; @routine C1:9C6E BattleScriptNothing8
; WHAT IT DOES: Script action 08: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19C6E, $C19C6E)
BattleScriptNothing8:
    rts

; @routine C1:9E62 BattleScriptNothing14
; WHAT IT DOES: Script action 0E: nothing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19E62, $C19E62)
BattleScriptNothing14:
    rts

; @routine C1:9FD2 BattleScriptSetOwnFiguresAndTechnique
; WHAT IT DOES: Script action 12: five bytes of the enemy's own record are set, then he uses a technique.
; HOW: Operands: the four of a technique, five pairs of a place in the record and a value, a line of
; speech. The kinds of the partners are looked up without testing whether there are any, so without one a
; byte beyond the list is taken. If the technique's own choice of targets fails, the failure mark becomes 2
; and the bytes stay set.
; WAITS: only for a line of speech.
; Entry: A's high byte goes into the word that keeps the line. Exit: A's high byte as the last call left
; it.
    %at($C19FD2, $C19FD2)
BattleScriptSetOwnFiguresAndTechnique:
    ldx.w script_place
    lda.l battle_data_bank+15,x
    tax
    stx.w script_message
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    ldx.w script_place
    lda.l battle_data_bank+5,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+6,x
    sta.b (battle_work_table),y
    ldx.w script_place
    lda.l tech_name_last_letter,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+8,x
    sta.b (battle_work_table),y
    ldx.w script_place
    lda.l battle_data_bank+9,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+10,x
    sta.b (battle_work_table),y
    ldx.w script_place
    lda.l battle_data_bank+11,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+12,x
    sta.b (battle_work_table),y
    ldx.w script_place
    lda.l battle_data_bank+13,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+14,x
    sta.b (battle_work_table),y
    lda.w attack_marks
    and.b #$FD
    sta.w attack_marks
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_table
    sta.w script_action_number
    sta.w turn_action
    ldx.w script_place
    inx
    stx.w script_place
    tdc
    lda.w acting_enemy
    tax
    lda.w script_places,x
    sta.w chosen_targets
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    sta.w chosen_count
    lda.b #$FF
    sta.w action_partners
    sta.w action_partners+1
    ldx.w script_place
    inx
    lda.l battle_data_bank,x
    beq .L1
    lda.w chosen_targets
    sta.b battle_work_fifth
    jsr.w BattleTargetFromScript
    lda.w chosen_targets
    sta.w action_partners
    lda.b battle_work_fifth
    sta.w chosen_targets
    bra .L2
.L1:
    ldx.w script_place
    inx
    stx.w script_place
.L2:
    ldx.w script_place
    inx
    lda.l battle_data_bank,x
    beq .L3
    lda.w chosen_targets
    sta.b battle_work_fifth
    jsr.w BattleTargetFromScript
    lda.w chosen_targets
    sta.w action_partners+1
    lda.b battle_work_fifth
    sta.w chosen_targets
    bra .L4
.L3:
    ldx.w script_place
    inx
    stx.w script_place
.L4:
    lda.w action_partners
    tax
    lda.w who_stands,x
    sta.w tech_characters+1
    lda.w action_partners+1
    tax
    lda.w who_stands,x
    sta.w tech_characters+2
    lda.w chosen_targets
    sta.w chosen_target
    jsr.w BattleChooseActionTargets
    lda.w action_failed
    beq .L5
    jmp.w .L8
.L5:
    lda.b #$02
    sta.w script_action_kind
    tdc
    tax
.L6:
    lda.w turn_targets,x
    sta.w chosen_targets,x
    inx
    cpx.w #$000B
    bcc .L6
    lda.w targets_left
    sta.w chosen_count
    lda.w turn_targets
    cmp.b #$03
    bcs .L7
    lda.b #$01
    sta.w party_may_answer
.L7:
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    jsl BattleNoteEnemyTechnique
    clc
    lda.w acting_enemy
    jsr.w BattleNoteEnemyAction
    jsr.w BattleActionReachCode
    lda.w script_message
    cmp.b #$00
    beq .L9
    jsl BattleGfxEnemySpeechEntry
    bra .L9
.L8:
    lda.b #$02
    sta.w script_result
.L9:
    lda.b #$00
    sta.w script_next_step
    rts
