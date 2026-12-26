; Conditions of the enemies' scripts about the last hit an enemy took: by what sort of action, from whom,
; of what element.

; @routine C1:942A BattleConditionHitByTechnique
; WHAT IT DOES: Condition 11: the enemy was last hit by a technique.
; HOW: Operands: 0 for a common technique, 1 for one that has the sort bit; the third turns the question
; round.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1942A, $C1942A)
BattleConditionHitByTechnique:
    tdc
    ldx.w script_place
    lda.l item_entry_3,x
    sta.b battle_work_fighter
    lda.l item_entry_1,x
    cmp.b #$00
    bne .L1
    lda.b #$40
    bra .L2
.L1:
    cmp.b #$01
    bne .L4
    lda.b #$50
.L2:
    sta.b battle_work_first
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.b battle_work_fighter
    bne .L3
    lda.w last_attack_notes+12,x
    and.b #$F0
    cmp.b battle_work_first
    bne .L4
    jsr.w BattleScriptConditionHolds
    bra .L5
.L3:
    lda.w last_attack_notes+12,x
    and.b #$F0
    cmp.b battle_work_first
    beq .L4
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:9474 BattleConditionHitByNumber
; WHAT IT DOES: Condition 12: the enemy was last hit by a certain technique.
; HOW: Operands: 0 or 1 for the sort of technique as in condition 11, its number, and whether the question
; is turned round. Turned round it is true only if both the sort and the number differ.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19474, $C19474)
BattleConditionHitByNumber:
    tdc
    ldx.w script_place
    lda.l item_entry_3,x
    sta.b battle_work_record
    lda.l item_entry_2,x
    sta.b battle_work_fighter
    lda.l item_entry_1,x
    cmp.b #$00
    bne .L1
    lda.b #$40
    bra .L2
.L1:
    cmp.b #$01
    bne .L4
    lda.b #$50
.L2:
    sta.b battle_work_first
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.b battle_work_record
    bne .L3
    lda.w last_attack_notes+12,x
    and.b #$F0
    cmp.b battle_work_first
    bne .L4
    lda.w last_attack_notes+13,x
    cmp.b battle_work_fighter
    bne .L4
    jsr.w BattleScriptConditionHolds
    bra .L5
.L3:
    lda.w last_attack_notes+12,x
    and.b #$F0
    cmp.b battle_work_first
    beq .L4
    lda.w last_attack_notes+13,x
    cmp.b battle_work_fighter
    beq .L4
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:94D2 BattleConditionHitBySort
; WHAT IT DOES: Condition 13: the action that last hit the enemy has the sort bit, or has not.
; HOW: Operands: 0 or 1 for the bit; the third turns the question round.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C194D2, $C194D2)
BattleConditionHitBySort:
    tdc
    ldx.w script_place
    lda.l item_entry_3,x
    sta.b battle_work_fighter
    lda.l item_entry_1,x
    and.b #$01
    asl a
    asl a
    asl a
    asl a
    sta.b battle_work_first
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.b battle_work_fighter
    bne .L1
    lda.w last_attack_notes+12,x
    and.b #$10
    eor.b battle_work_first
    bne .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L1:
    lda.w last_attack_notes+12,x
    and.b #$10
    eor.b battle_work_first
    beq .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L2:
    lda.b #$01
    sta.w script_result
.L3:
    rts

; @routine C1:9514 BattleConditionHitByKind
; WHAT IT DOES: Condition 14: the enemy was last hit by a certain character, or by one from a fixed group
; of three.
; HOW: Operands: the kind; 0 to use it, anything else for the group, attackers 1, 2 and 5; the third turns
; the question round. If the sort bit is set it is never true. Two slips: turned round, the kind of party
; member 0 is compared, whoever hit; and for the group the third operand is compared with 1, 2 and 5 in
; place of the attacker, so the question about the group is never true, and turned round always.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19514, $C19514)
BattleConditionHitByKind:
    tdc
    ldx.w script_place
    lda.l item_entry_3,x
    sta.b battle_work_record
    lda.l item_entry_2,x
    sta.b battle_work_fighter
    lda.l item_entry_1,x
    sta.b battle_work_first
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.b battle_work_fighter
    bne .L2
    lda.b battle_work_record
    bne .L1
    lda.w last_attack_notes+12,x
    bit.b #$10
    bne .L5
    and.b #$0F
    tax
    lda.w who_takes_part,x
    cmp.b battle_work_first
    bne .L5
    jsr.w BattleScriptConditionHolds
    bra .L6
.L1:
    lda.w last_attack_notes+12,x
    and.b #$10
    bne .L5
    and.b #$0F
    tax
    lda.w who_takes_part,x
    cmp.b battle_work_first
    beq .L5
    jsr.w BattleScriptConditionHolds
    bra .L6
.L2:
    lda.w last_attack_notes+12,x
    bit.b #$10
    bne .L5
    lda.b battle_work_record
    bne .L3
    and.b #$0F
    cmp.b #$01
    beq .L4
    cmp.b #$02
    beq .L4
    cmp.b #$05
    beq .L4
    bra .L5
.L3:
    and.b #$0F
    cmp.b #$01
    bne .L4
    cmp.b #$02
    bne .L4
    cmp.b #$05
    bne .L4
    bra .L5
.L4:
    jsr.w BattleScriptConditionHolds
    bra .L6
.L5:
    lda.b #$01
    sta.w script_result
.L6:
    rts

; @routine C1:959A BattleConditionHitByElement
; WHAT IT DOES: Condition 15: the last hit was of the elements asked for.
; HOW: Operands: the bits, all of which must be in the third byte of the note; the third turns the question
; round.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1959A, $C1959A)
BattleConditionHitByElement:
    tdc
    ldx.w script_place
    lda.l item_entry_3,x
    sta.b battle_work_record
    lda.l item_entry_1,x
    sta.b battle_work_fighter
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.b battle_work_record
    bne .L1
    lda.w last_attack_notes+14,x
    and.b battle_work_fighter
    cmp.b battle_work_fighter
    bne .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L1:
    lda.w last_attack_notes+14,x
    and.b battle_work_fighter
    cmp.b battle_work_fighter
    beq .L2
    jsr.w BattleScriptConditionHolds
    bra .L3
.L2:
    lda.b #$01
    sta.w script_result
.L3:
    rts
