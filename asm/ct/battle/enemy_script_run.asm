; The enemies' scripts: finding the part that holds this turn, and where the script starts.

; @routine C1:AFD2 BattleScriptFindPart
; WHAT IT DOES: Finds the part of an enemy's script whose conditions are true now, so that its actions
; follow.
; HOW: Each part has two conditions of 4 bytes, an end mark, the actions and an end mark. The second is
; tested only if there is one. When one fails (failure mark 1) the script goes past both lists to the next
; part and counts it; with mark 2 the conditions were already passed over. The last part, or one that holds,
; ends the search.
; WAITS: no.
; Entry: A the enemy's kind. Exit: the script's position, and the failure mark kept for the enemy.
    %at($C1AFD2, $C1AFD2)
BattleScriptFindPart:
    rep #$20
    asl a
    tax
    lda.l enemy_script_places,x
    sta.w script_place
    tax
    stx.w script_part_start
    tdc
    sta.b battle_work_third
    sep #$20
.L1:
    stz.w script_result
    lda.l item_entry_4,x
    cmp.b #$FE
    beq .L2
    lda.b #$01
    sta.w second_condition_mark
.L2:
    jsr.w BattleScriptStart
    tdc
    ldx.w script_place
    lda.l battle_data_bank,x
    sta.w script_condition_code
    asl a
    tax
    jsr.w (BattleScriptCondition,x)
    lda.w second_condition_mark
    beq .L3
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
.L3:
    tdc
    lda.w script_enemy
    tax
    lda.w script_result
    sta.w enemy_script_results,x
    cmp.b #$02
    bne .L4
    lda.b #$00
    sta.w enemy_script_ready,x
.L4:
    lda.w script_result
    beq .L8
    tdc
    lda.w script_enemy
    tax
    lda.b #$FF
    sta.w enemy_script_marks,x
    lda.w script_result
    cmp.b #$02
    beq .L6
    stz.w second_condition_mark
    ldx.w script_place
.L5:
    inx
    lda.l battle_data_bank,x
    cmp.b #$FE
    bne .L5
    stx.w script_place
.L6:
    stz.w answers_due
    ldx.w script_place
.L7:
    inx
    lda.l battle_data_bank,x
    cmp.b #$FE
    bne .L7
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    cmp.b #$FF
    beq .L8
    stx.w script_part_start
    lda.w script_enemy
    tax
    inc.w script_part_numbers,x
    ldx.w script_place
    jmp.w .L1
.L8:
    lda.w script_enemy
    tax
    stz.w script_part_numbers,x
    rts

; @routine C1:B488 BattleScriptStartOfTurnPart
; WHAT IT DOES: Finds where an enemy's script for its own turn ends and the next list begins.
; HOW: From the start of the kind's script, or the stand-in for a state, past the first 255.
; WAITS: no.
; Entry: A the enemy's kind. Exit: the script's position; A's high byte 0.
    %at($C1B488, $C1B488)
BattleScriptStartOfTurnPart:
    rep #$20
    asl a
    tax
    lda.l enemy_script_places,x
    tax
    tdc
    sep #$20
    jsr.w BattleScriptStart
    ldx.w script_place
.L1:
    lda.l battle_data_bank,x
    cmp.b #$FF
    beq .L2
    inx
    bra .L1
.L2:
    inx
    stx.w script_place
    rts

; @routine C1:B4AA BattleScriptStart
; WHAT IT DOES: Sets where the enemy's script is read: its own, or one of two common ones that a state calls
; for.
; HOW: Bit 7 of the fifth state byte, from the state or from equipment, takes the first common script.
; Confusion takes the second, unless the enemy is immune to it.
; WAITS: no.
; Entry: x the start of its own script. Exit: the script's position; A's high byte 0.
    %at($C1B4AA, $C1B4AA)
BattleScriptStart:
    tdc
    stx.w script_place
    lda.w script_enemy
    clc
    adc.b #$03
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0080
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$80
    bne .L1
    lda.w fighter_ailments,x
    eor.w fighter_immunities,x
    and.w fighter_ailments,x
    bit.b #$04
    bne .L2
    bra .L3
.L1:
    ldx.w #ver($8D08,$8C58)
    stx.w script_place
    bra .L3
.L2:
    ldx.w #ver($8D1E,$8C6E)
    stx.w script_place
.L3:
    rts

; @routine C1:CFBE BattleEnemyTurnUnused
; WHAT IT DOES: Runs an enemy's turn. Nothing is known to reach it.
; HOW: One call.
; WAITS: as long as the turn is shown.
; Entry: the enemy. Exit: nothing.
    %at($C1CFBE, $C1CFBE)
BattleEnemyTurnUnused:
    jsr.w BattleScriptRunAction
    rts
