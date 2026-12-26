; Conditions of the enemies' scripts about the battle as a whole: who is still there, the clock, counters,
; chance.

; @routine C1:8FDA BattleConditionEnemyPresent
; WHAT IT DOES: Condition 04: an enemy of a given kind is in the battle, or none is.
; HOW: Operands: one that is not read, the kind, and 0 to ask whether one is there or anything else whether
; not.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18FDA, $C18FDA)
BattleConditionEnemyPresent:
    ldx.w script_place
    inx
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    lda.l item_entry_1,x
    sta.b battle_work_third
    tdc
    tax
.L1:
    lda.w who_stands+3,x
    cmp.b battle_work_second
    beq .L2
    inx
    txa
    cmp.w enemies_counted
    bne .L1
    lda.b battle_work_third
    bne .L3
    bra .L4
.L2:
    lda.b battle_work_third
    bne .L4
.L3:
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:9013 BattleConditionFewEnemies
; WHAT IT DOES: Condition 05: no more than a given number of enemies is left.
; HOW: Enemies with any mark, such as those kept back, are not counted.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19013, $C19013)
BattleConditionFewEnemies:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_second
    tdc
    tax
    stx.b battle_work_third
.L1:
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L2
    lda.w enemy_place_flags,x
    bne .L2
    inc.b battle_work_third
.L2:
    inx
    cpx.w #$0008
    bcc .L1
    lda.b battle_work_second
    cmp.b battle_work_third
    bcc .L3
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:9045 BattleConditionTime
; WHAT IT DOES: Condition 06: the battle's clock shows a given time or later.
; HOW: The operands are the clock's three bytes, the lowest first; they are compared from the highest down.
; WAITS: no.
; Entry: the script's position. Exit: A only its high byte, as it came or 0.
    %at($C19045, $C19045)
BattleConditionTime:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_second
    lda.l item_entry_2,x
    sta.b saved_most_magic_points
    lda.l item_entry_3,x
    sta.b battle_work_third
    lda.w battle_frames+2
    cmp.b battle_work_third
    bcc .L4
    beq .L1
    bra .L3
.L1:
    lda.w battle_frames+1
    cmp.b saved_most_magic_points
    bcc .L4
    beq .L2
    bra .L3
.L2:
    lda.w battle_frames
    cmp.b battle_work_second
    bcc .L4
.L3:
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:9082 BattleConditionCounter
; WHAT IT DOES: Condition 07: the enemy's own counter has reached a number, or has not gone past it.
; HOW: Operands: the number; 1 to ask for no more than it, anything else for no less. The script's actions
; count.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19082, $C19082)
BattleConditionCounter:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_second
    lda.l item_entry_2,x
    sta.b battle_work_third
    cmp.b #$01
    beq .L1
    tdc
    lda.w script_enemy
    tax
    lda.w script_counters,x
    cmp.b battle_work_second
    bcs .L2
    bra .L3
.L1:
    tdc
    lda.w script_enemy
    tax
    lda.w script_counters,x
    cmp.b battle_work_second
    beq .L2
    bcc .L2
    bra .L3
.L2:
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:95D6 BattleConditionAlwaysAgain
; WHAT IT DOES: Condition 16: always true.
; HOW: Goes on to the actions at once.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C195D6, $C195D6)
BattleConditionAlwaysAgain:
    jsr.w BattleScriptConditionHolds
    rts

; @routine C1:95DA BattleConditionChance
; WHAT IT DOES: Condition 17: true with a given chance in a hundred.
; HOW: A random number below 100 must be below the operand.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C195DA, $C195DA)
BattleConditionChance:
    tdc
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_first
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b battle_work_first
    bcs .L1
    jsr.w BattleScriptConditionHolds
    bra .L2
.L1:
    lda.b #$01
    sta.w script_result
.L2:
    rts

; @routine C1:9652 BattleConditionAlwaysThird
; WHAT IT DOES: Condition 19: always true.
; HOW: Goes on to the actions at once.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19652, $C19652)
BattleConditionAlwaysThird:
    jsr.w BattleScriptConditionHolds
    rts

; @routine C1:9656 BattleConditionOnlyKindLeft
; WHAT IT DOES: Condition 1A: only enemies of a given kind are left, or there is another one too.
; HOW: Operands: the kind; whether the enemy himself does not count as another one; what the answer is to
; be when another one is found, anything but 0 for true. When there is none it is true only if the second
; operand is 0. The enemy's number is also read at the start for nothing.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19656, $C19656)
BattleConditionOnlyKindLeft:
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    lda.l item_entry_1,x
    sta.b battle_work_third
    lda.l item_entry_2,x
    sta.b battle_work_fourth
    lda.w script_enemy
    tdc
    tax
.L1:
    lda.w who_stands+3,x
    cmp.b #$FF
    beq .L2
    cmp.b battle_work_second
    bne .L3
.L2:
    inx
    txa
    cmp.w enemies_counted
    bne .L1
    lda.b battle_work_third
    beq .L5
    bra .L6
.L3:
    lda.b battle_work_third
    beq .L4
    txa
    cmp.w script_enemy
    beq .L2
.L4:
    lda.b battle_work_fourth
    beq .L6
.L5:
    jsr.w BattleScriptConditionHolds
    bra .L7
.L6:
    lda.b #$01
    sta.w script_result
.L7:
    rts

; @routine C1:96A5 BattleConditionFewMembers
; WHAT IT DOES: Condition 1B: no more than a given number of party members still stand.
; HOW: Counts the three places and compares with one more than the operand.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C196A5, $C196A5)
BattleConditionFewMembers:
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    inc a
    sta.b battle_work_second
    tdc
    tax
    tay
.L1:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L2
    iny
.L2:
    inx
    cpx.w #$0003
    bcc .L1
    tya
    cmp.b battle_work_second
    bcs .L3
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:96D4 BattleConditionMemberNeverHolds
; WHAT IT DOES: Condition 1C: looks whether a fighter is one of the party and still stands, but always
; fails.
; HOW: The candidate's number is looked for among the kinds of the three members. Two operands say whether
; being there or being absent is asked, and whether he must stand. When the answer is true the actions are
; prepared, but the routine then sets the failure mark all the same.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C196D4, $C196D4)
BattleConditionMemberNeverHolds:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L6
    tdc
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    lda.l item_entry_1,x
    sta.b battle_work_third
    tdc
    tax
    lda.w chosen_targets
.L1:
    cmp.w who_takes_part,x
    beq .L2
    inx
    cpx.w #$0003
    bcc .L1
    bra .L4
.L2:
    lda.b battle_work_third
    cmp.b #$01
    beq .L6
    lda.b battle_work_second
    cmp.b #$01
    beq .L5
    lda.w who_stands,x
    cmp.b #$FF
    beq .L3
    bra .L5
.L3:
    bra .L6
.L4:
    lda.b battle_work_third
    cmp.b #$00
    beq .L6
.L5:
    jsr.w BattleScriptConditionHolds
.L6:
    lda.b #$01
    sta.w script_result
    rts

; @routine C1:9728 BattleConditionPlaceEmpty
; WHAT IT DOES: Condition 1D: the place of a chosen fighter in the list of enemies is taken, or is empty.
; HOW: Operands: the target choice, one that is not read, and 0 to ask whether it is taken or anything else
; whether it is empty. The candidate's number counts from the first party member but is used on the list of
; the enemies as it is, so the place looked at is three further on than his own.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19728, $C19728)
BattleConditionPlaceEmpty:
    jsr.w BattleTargetFromScript
    ldx.w script_place
    inx
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_third
    tdc
    tax
    tdc
    lda.w chosen_targets
    tax
    lda.w who_stands+3,x
    cmp.b #$FF
    bne .L1
    lda.b battle_work_third
    bne .L2
    bra .L3
.L1:
    lda.b battle_work_third
    bne .L3
.L2:
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:975C BattleConditionNever
; WHAT IT DOES: Condition 1E: prepares the actions and then fails all the same.
; HOW: The failure mark is set after the actions have been looked at.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1975C, $C1975C)
BattleConditionNever:
    jsr.w BattleScriptConditionHolds
    lda.b #$01
    sta.w script_result
    rts

; @routine C1:97AB BattleConditionStruckDown
; WHAT IT DOES: Condition 20: the enemy himself has just been struck down. It starts the part for his last
; action.
; HOW: Looks at the mark that his picture is to go.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C197AB, $C197AB)
BattleConditionStruckDown:
    tdc
    lda.w script_enemy
    tax
    lda.w enemy_falls,x
    beq .L1
    jsr.w BattleScriptConditionHolds
    bra .L2
.L1:
    lda.b #$01
    sta.w script_result
.L2:
    rts

; @routine C1:97C0 BattleConditionMarked
; WHAT IT DOES: Condition 21: the enemy himself has a mark, such as being kept back.
; HOW: Any bit of his marks will do.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C197C0, $C197C0)
BattleConditionMarked:
    tdc
    lda.w script_enemy
    tax
    lda.w enemy_place_flags,x
    beq .L1
    jsr.w BattleScriptConditionHolds
    bra .L2
.L1:
    lda.b #$01
    sta.w script_result
.L2:
    rts

; @routine C1:97D5 BattleConditionWaitLength
; WHAT IT DOES: Condition 22: the time a fighter waits between turns is as long as a number says, or
; shorter.
; HOW: Operands: the target choice; the number; 0 to ask for less than it, anything else for no less.
; Whether the choice found anybody is not looked at.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C197D5, $C197D5)
BattleConditionWaitLength:
    jsr.w BattleTargetFromScript
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_second
    lda.l item_entry_2,x
    sta.b saved_most_magic_points
    bne .L1
    tdc
    lda.w chosen_targets
    tax
    lda.w usual_turn_waits,x
    cmp.b battle_work_second
    bcc .L2
    bra .L3
.L1:
    tdc
    lda.w chosen_targets
    tax
    lda.w usual_turn_waits,x
    cmp.b battle_work_second
    bcc .L3
.L2:
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    stz.b saved_most_magic_points
    rts
