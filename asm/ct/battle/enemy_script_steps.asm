; The enemies' scripts, step by step: the next action of the part that holds is prepared, then carried out.

; @routine C1:8C09 BattleScriptPrepareAll
; WHAT IT DOES: Finds for every enemy the part of his script that holds now, unless his next action is
; still ready.
; HOW: Goes through the eight places. A place without an enemy is passed over, but one who is hidden is
; prepared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18C09, $C18C09)
BattleScriptPrepareAll:
    stz.w script_enemy
.L1:
    tdc
    sta.w second_condition_mark
    lda.w script_enemy
    tax
    stz.w enemy_script_results,x
    stz.w script_part_numbers,x
    lda.w enemy_place_flags,x
    bit.b #$80
    bne .L2
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L3
.L2:
    lda.w enemy_script_ready,x
    bne .L3
    lda.w who_stands+3,x
    jsr.w BattleScriptFindPart
.L3:
    inc.w script_enemy
    lda.w script_enemy
    cmp.b #$08
    bcc .L1
    rts

; @routine C1:8C3E BattleScriptConditionHolds
; WHAT IT DOES: Ends a condition that is true: goes past the conditions to the actions and prepares the
; next one.
; HOW: The condition's code is kept for the enemy. The rest of the list is passed over up to its end mark.
; With 80 as the mark of a second condition, which says that the first one has kept a fighter, nothing more
; is done yet.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18C3E, $C18C3E)
BattleScriptConditionHolds:
    tdc
    lda.w script_enemy
    tax
    lda.w script_condition_code
    sta.w enemy_script_marks,x
    lda.w second_condition_mark
    cmp.b #$80
    bne .L1
    jmp.w BattleScriptPrepared
.L1:
    ldx.w script_place
.L2:
    inx
    lda.l battle_data_bank,x
    cmp.b #$FE
    bne .L2
    inx
    stx.w script_action_found

; @routine C1:8C63 BattleScriptFindAction
; WHAT IT DOES: Decides which action of the part comes next.
; HOW: An answer to a hit always starts with the part's first action, and so does a part other than the
; last one run. Otherwise the script goes on where it stopped, but if the part starts with action 4 it
; starts over.
; WAITS: no.
; Entry: the place of the part's first action. Exit: A's high byte 0.
    %at($C18C63, $C18C63)
BattleScriptFindAction:
    tdc
    lda.w answers_due
    bne BattleScriptTakeAnswer
    lda.w script_enemy
    tax
    lda.w script_part_numbers,x
    cmp.w enemy_script_parts_begun,x
    bne BattleScriptTakeFirstAction
    lda.w script_enemy
    asl a
    tay
    ldx.w script_action_found
    lda.l battle_data_bank,x
    cmp.b #$04
    bne BattleScriptTakeNextAction
    rep #$20
    txa
    sta.w script_next_actions,y
    tdc
    sep #$20
    bra BattleScriptTakeNextAction

; @routine C1:8C90 BattleScriptGoOnAt
; WHAT IT DOES: Makes another place in the script the enemy's next action.
; HOW: Writes the place down for him and prepares it.
; WAITS: no.
; Entry: the place; A's high byte is the high byte of an index. Exit: nothing.
    %at($C18C90, $C18C90)
BattleScriptGoOnAt:
    lda.w script_enemy
    asl a
    tay
    rep #$20
    lda.w script_action_found
    sta.w script_next_actions,y

; @routine C1:8C9D BattleScriptTakeNextAction
; WHAT IT DOES: Prepares the action at the enemy's own place in the script.
; HOW: At a mark, the end of the actions, the part starts again from its first one.
; WAITS: no.
; Entry: y twice the enemy's number. Exit: A's high byte 0.
    %at($C18C9D, $C18C9D)
BattleScriptTakeNextAction:
    rep #$20
    lda.w script_next_actions,y
    sta.w script_prepared_actions,y
    sta.w script_place
    tax
    tdc
    sep #$20
    lda.l battle_data_bank,x
    bpl BattleScriptCheckAction

; @routine C1:8CB2 BattleScriptTakeFirstAction
; WHAT IT DOES: Prepares the first action of the part that holds, and remembers which part that is.
; HOW: The part's number and the place are written down for the enemy.
; WAITS: no.
; Entry: the place of the first action; A's high byte is the high byte of the indexes. Exit: A's high byte 0.
    %at($C18CB2, $C18CB2)
BattleScriptTakeFirstAction:
    lda.w script_enemy
    tax
    asl a
    tay
    lda.w script_part_numbers,x
    sta.w enemy_script_parts_begun,x
    rep #$20
    lda.w script_action_found
    sta.w script_next_actions,y
    sta.w script_prepared_actions,y
    sta.w script_place
    tax
    tdc
    sep #$20
    lda.l battle_data_bank,x
    bra BattleScriptCheckAction

; @routine C1:8CD6 BattleScriptTakeAnswer
; WHAT IT DOES: Prepares the first action of an answer to a hit.
; HOW: The place in the enemy's own script is left as it is.
; WAITS: no.
; Entry: the place of the first action. Exit: A only its high byte, as it came.
    %at($C18CD6, $C18CD6)
BattleScriptTakeAnswer:
    ldx.w script_action_found
    stx.w script_place
    lda.l battle_data_bank,x

; @routine C1:8CE0 BattleScriptCheckAction
; WHAT IT DOES: Tests whether the action can be done, and if so notes that the enemy's action is ready.
; HOW: Each action has a check of its own. One that finds the action useless goes on to another place by
; itself and does not come back here.
; WAITS: no.
; Entry: A the action's code, n set for a mark. Exit: A only its high byte.
    %at($C18CE0, $C18CE0)
BattleScriptCheckAction:
    sta.w script_action_kind
    bmi BattleScriptPrepared
    asl a
    tax
    jsr.w (BattleScriptActionCheck,x)
    tdc
    lda.w script_enemy
    cmp.b #$08
    bcs BattleScriptPrepared
    tax
    lda.b #$01
    sta.w enemy_script_ready,x

; @routine C1:8CF8 BattleScriptPrepared
; WHAT IT DOES: Nothing: the common way out of preparing an action.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18CF8, $C18CF8)
BattleScriptPrepared:
    rts

; @routine C1:8CF9 BattleScriptRunAction
; WHAT IT DOES: Carries out the prepared action of an enemy's script, shows it, and moves the script on.
; HOW: The order for the display is cleared. The action's routine says what it left: an attack or
; technique, which is aimed here, only a picture, or nothing. If the target is gone, another party member
; is drawn; if it was another enemy, the turn is lost. The enemy is not shown acting if he fell, was
; stopped or fell asleep meanwhile. A table holds the length of each action. When the target is an enemy, a
; mark asks for the enemies' answers, unless bit 3 of the technique's flags forbids it. When nobody of the
; party is left the routine stops where it is, without the tidying up at the end.
; WAITS: until the action has been shown.
; Entry: the enemy's place of 0 to 7; whether this is an answer to a hit. Exit: the mark 1 if nothing was
; done.
    %at($C18CF9, $C18CF9)
BattleScriptRunAction:
    tdc
    tay
    sta.w script_result
    lda.w acting_enemy
    sta.w script_enemy
    clc
    adc.b #$03
    sta.w turn_actor
    stz.w action_number
    stz.w action_attack_look
    stz.w action_main_target
    stz.w action_main_target+1
    stz.w action_all_targets
    stz.w action_all_targets+1
    stz.w action_look_mark
    lda.b #$FF
    sta.w action_partners
    sta.w action_partners+1
    tdc
    lda.w answers_due
    bne .L2
    lda.w acting_enemy
    tax
    stz.w enemy_stands_watching,x
    lda.w enemy_script_parts_begun,x
    cmp.b #$FF
    bne .L1
    jmp.w .L18
.L1:
    lda.w acting_enemy
    asl a
    tay
    ldx.w script_next_actions,y
    stx.w script_place
    lda.l battle_data_bank,x
    bra .L3
.L2:
    ldx.w script_action_found
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_action_kind
    bpl .L5
    jmp.w .L18
.L3:
    lda.w acting_enemy
    asl a
    tay
    rep #$20
    lda.w script_next_actions,y
    cmp.w script_prepared_actions,y
    beq .L4
    jmp.w .L17
.L4:
    tax
    tdc
    sep #$20
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_action_kind
    bpl .L5
    jmp.w .L18
.L5:
    asl a
    tax
    jsr.w (BattleScriptAction,x)
    lda.w script_result
    beq .L6
    jmp.w .L18
.L6:
    lda.w script_next_step
    cmp.b #$00
    beq .L8
    cmp.b #$01
    bne .L7
    jmp.w .L16
.L7:
    jmp.w .L17
.L8:
    jsr.w BattleOrderEnemyAction
    tdc
    lda.w turn_targets
    sta.w chosen_targets
    cmp.b #$FF
    beq .L9
    tax
    stx.b battle_work_item
    lda.w who_stands,x
    cmp.b #$FF
    bne .L12
    cpx.w #$0003
    bcc .L9
    lda.w acting_enemy
    tax
    lda.b #$04
    sta.w fighter_wanted_moves+3,x
    lda.b #$FF
    sta.w enemy_script_marks,x
    jmp.w .L18
.L9:
    tdc
    tax
.L10:
    lda.w who_stands,x
    cmp.b #$FF
    bne .L11
    inx
    cpx.w #$0003
    bcc .L10
    jmp.w .L20
.L11:
    tdc
    tax
    lda.b #$30
    jsr.w BattleRandomBetween
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L11
    txa
    sta.w turn_targets
.L12:
    txa
    sta.w chosen_targets
    jsr.w BattleOrderMainTarget
    tdc
    sta.w attack_flags
    sta.w attack_switches_more
    lda.w script_action_kind
    cmp.b #$02
    beq .L13
    jsr.w BattleEnemyAttack
    bra .L14
.L13:
    jsr.w BattleEnemyTechnique
    tdc
.L14:
    tdc
    lda.w acting_enemy
    tax
    lda.b #$FF
    sta.w enemy_script_marks,x
    lda.w chosen_count
    beq .L18
    tdc
    lda.w action_actor
    rep #$20
    xba
    lsr a
    tay
    tdc
    sep #$20
    lda.w enemy_falls,x
    bne .L15
    lda.w fighter_down_state,y
    bit.b #$80
    bne .L18
.L15:
    lda.w fighter_ailments,y
    bit.b #$82
    bne .L18
.L16:
    jsr.w BattleShowActionAndSettle
.L17:
    tdc
    sep #$20
    lda.w answers_due
    bne .L18
    lda.w script_result
    bne .L18
    tdc
    lda.w acting_enemy
    asl a
    tay
    ldx.w script_next_actions,y
    stx.w script_action_found
    lda.l battle_data_bank,x
    tax
    lda.l script_action_lengths,x
    rep #$20
    clc
    adc.w script_action_found
    sta.w script_next_actions,y
    tdc
    sep #$20
.L18:
    tdc
    lda.w acting_enemy
    tax
    stz.w enemy_script_ready,x
    lda.w answers_due
    bne .L19
    stz.w script_enemy
.L19:
    jsl BattleClearShownResults
    lda.w chosen_targets
    cmp.b #$03
    bcc .L20
    cmp.b #$FF
    beq .L20
    lda.w attack_answer_switches
    bit.b #$08
    bne .L20
    lda.b #$01
    sta.w answers_due
    stz.w attack_answer_switches
.L20:
    rts

; The jump table of BattleScriptCheckAction.
    %at($C1B85F, $C1B85F)
BattleScriptActionCheck:
    dw lo16(BattleActionCheckWalk)
    dw lo16(BattleActionCheckStrike)
    dw lo16(BattleActionCheckStrike)
    dw lo16(BattleActionCheckNothing3)
    dw lo16(BattleActionCheckRandom)
    dw lo16(BattleActionCheckNothing5)
    dw lo16(BattleActionCheckNothing6)
    dw lo16(BattleActionCheckReplace)
    dw lo16(BattleActionCheckNothing8)
    dw lo16(BattleActionCheckLeave)
    dw lo16(BattleActionCheckNothing10)
    dw lo16(BattleActionCheckSetFigure)
    dw lo16(BattleActionCheckNothing12)
    dw lo16(BattleActionCheckNothing13)
    dw lo16(BattleActionCheckNothing14)
    dw lo16(BattleActionCheckNothing15)
    dw lo16(BattleActionCheckRaise)
    dw lo16(BattleActionCheckAlways)
    dw lo16(BattleActionCheckAlways)
    dw lo16(BattleActionCheckAlways)
    dw lo16(BattleActionCheckAlways)
    dw lo16(BattleActionCheckAlways)
    dw lo16(BattleActionCheckRaise)

; The jump table of BattleScriptRunAction.
    %at($C1B88D, $C1B88D)
BattleScriptAction:
    dw lo16(BattleScriptWalkOn)
    dw lo16(BattleScriptAttack)
    dw lo16(BattleScriptTechniqueStart)
    dw lo16(BattleScriptNothing3)
    dw lo16(BattleScriptNothing4)
    dw lo16(BattleScriptRepeat)
    dw lo16(BattleScriptNothing6)
    dw lo16(BattleScriptReplace)
    dw lo16(BattleScriptNothing8)
    dw lo16(BattleScriptLeave)
    dw lo16(BattleScriptDie)
    dw lo16(BattleScriptSetOwnFigure)
    dw lo16(BattleScriptAddToOwnFigure)
    dw lo16(BattleScriptCounters)
    dw lo16(BattleScriptNothing14)
    dw lo16(BattleScriptSpeak)
    dw lo16(BattleScriptRaiseEnemies)
    dw lo16(BattleScriptSetOwnFigures)
    dw lo16(BattleScriptSetOwnFiguresAndTechnique)
    dw lo16(BattleScriptChangeWait)
    dw lo16(BattleScriptChangeOwnStats)
    dw lo16(BattleScriptTechAndChangeOwnStats)
    dw lo16(BattleScriptRaiseFriends)
