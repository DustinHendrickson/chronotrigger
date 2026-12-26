; Conditions of the enemies' scripts about where the fighters stand: the battle display answers them.

; @routine C1:925D BattleConditionWithin32
; WHAT IT DOES: Condition 0C: the enemy and the first candidate are no more than 32 dots apart, or are
; further apart.
; HOW: Operands: the target choice; 0 to ask whether they are near, anything else whether they are not.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1925D, $C1925D)
BattleConditionWithin32:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$04
    sta.w distance_question
    lda.w chosen_targets
    sta.w distance_other
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    ldx.w script_place
    lda.l item_entry_1,x
    beq .L1
    lda.w distance_answer
    beq .L3
    bra .L2
.L1:
    lda.w distance_answer
    bne .L3
.L2:
    lda.b #$01
    sta.w chosen_count
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:92A3 BattleConditionSameHeight
; WHAT IT DOES: Condition 0D: somebody stands at the enemy's own height on the field, give or take 32 dots.
; HOW: Every candidate but the enemy himself is looked at. Those for whom it is so are marked and one of
; them is taken. Then the answer about the last one looked at is held alone against the operand. When that
; does not fit, or when there are no candidates, the routine leaves without setting the failure mark, and
; nothing is prepared.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C192A3, $C192A3)
BattleConditionSameHeight:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L5
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    sta.b battle_work_table
    stz.b saved_accuracy
    lda.b #$05
    sta.w distance_question
    tdc
    tax
    stx.b battle_work_third
    stx.b battle_work_fourth
.L1:
    ldx.b battle_work_third
    lda.w chosen_targets,x
    cmp.b battle_work_table
    beq .L2
    sta.w distance_other
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w distance_answer
    bne .L2
    ldx.b battle_work_third
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
    inc.b battle_work_fourth
.L2:
    inc.b battle_work_third
    lda.b battle_work_third
    cmp.w chosen_count
    bcc .L1
    lda.b battle_work_fourth
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L5
    ldx.w script_place
    lda.l item_entry_1,x
    beq .L3
    lda.w distance_answer
    beq .L5
    bra .L4
.L3:
    lda.w distance_answer
    bne .L5
.L4:
    jsr.w BattleScriptConditionHolds
.L5:
    rts

; @routine C1:9314 BattleConditionDirection
; WHAT IT DOES: Condition 0E: somebody stands below the enemy, or to the right of him.
; HOW: The third operand picks which: 0 for below, 1 for the right. The rest is as in condition 0D, with
; the same gaps in the failure mark.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19314, $C19314)
BattleConditionDirection:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L5
    ldx.w script_place
    lda.l item_entry_2,x
    clc
    adc.b #$06
    sta.w distance_question
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    sta.b battle_work_table
    stz.b saved_accuracy
    tdc
    tax
    stx.b battle_work_third
    stx.b battle_work_fourth
.L1:
    ldx.b battle_work_third
    lda.w chosen_targets,x
    cmp.b battle_work_table
    beq .L2
    sta.w distance_other
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w distance_answer
    bne .L2
    ldx.b battle_work_third
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
    inc.b battle_work_fourth
.L2:
    inc.b battle_work_third
    lda.b battle_work_third
    cmp.w chosen_count
    bcc .L1
    lda.b battle_work_fourth
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L5
    ldx.w script_place
    lda.l item_entry_1,x
    beq .L3
    lda.w distance_answer
    beq .L5
    bra .L4
.L3:
    lda.w distance_answer
    bne .L5
.L4:
    jsr.w BattleScriptConditionHolds
.L5:
    rts

; @routine C1:938D BattleConditionWayFree
; WHAT IT DOES: Condition 0F: the straight way from the enemy to the first candidate is free, or is not.
; HOW: Operands: the target choice; 0 to ask for a free way; a number that is passed on four times and with
; bit 0 set, which makes the display look out for other fighters too.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1938D, $C1938D)
BattleConditionWayFree:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L2
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.w chosen_targets
    sta.w distance_other
    lda.b #$08
    sta.w distance_question
    lda.b #$01
    sta.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    asl a
    asl a
    ora.b battle_work_table
    sta.w distance_way_switches
    lda.b #$05
    sta.w distance_answer
    jsr.w BattleGfxServiceEntry
    ldx.w script_place
    lda.l item_entry_1,x
    beq .L1
    lda.w distance_answer
    beq .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L1:
    lda.w distance_answer
    bne .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L2:
    lda.b #$01
    sta.w script_result
.L3:
    rts

; @routine C1:93E6 BattleConditionOwnPlace
; WHAT IT DOES: Condition 10: the enemy himself stands in a certain part of the field.
; HOW: The third operand picks up and down or left and right, the second the side. Each question is asked
; for the opposite side and must be answered with 0: with 0 and 0 he stands in the lower half, with 1 and 0
; in the upper half, with 1 and 1 in the right third, with 0 and 1 in the left third.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C193E6, $C193E6)
BattleConditionOwnPlace:
    ldx.w script_place
    lda.l item_entry_3,x
    beq .L2
    lda.l item_entry_2,x
    beq .L1
    lda.b #$0B
    bra .L4
.L1:
    lda.b #$0C
    bra .L4
.L2:
    lda.l item_entry_2,x
    beq .L3
    lda.b #$0A
    bra .L4
.L3:
    lda.b #$09
.L4:
    sta.w distance_question
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w distance_answer
    bne .L5
    jsr.w BattleScriptConditionHolds
    bra .L6
.L5:
    lda.b #$01
    sta.w script_result
.L6:
    rts

; @routine C1:9765 BattleConditionWithin48
; WHAT IT DOES: Condition 1F: the enemy and the first candidate are no more than 48 dots apart, or are
; further apart.
; HOW: Operands: the target choice; 0 to ask whether they are near, anything else whether they are not.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19765, $C19765)
BattleConditionWithin48:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$0E
    sta.w distance_question
    lda.w chosen_targets
    sta.w distance_other
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    ldx.w script_place
    lda.l item_entry_1,x
    beq .L1
    lda.w distance_answer
    beq .L3
    bra .L2
.L1:
    lda.w distance_answer
    bne .L3
.L2:
    lda.b #$01
    sta.w chosen_count
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts
