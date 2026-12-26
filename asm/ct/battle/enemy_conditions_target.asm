; Conditions of the enemies' scripts that look for a fighter: low HP, a state, a kind, a value in his
; record.

; @routine C1:8EA7 BattleConditionAlways
; WHAT IT DOES: Condition 00: always true.
; HOW: Goes on to the actions at once.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18EA7, $C18EA7)
BattleConditionAlways:
    jsr.w BattleScriptConditionHolds
    rts

; @routine C1:8EAB BattleConditionHalfLife
; WHAT IT DOES: Condition 01: one of the candidates has half of his most HP left, or less.
; HOW: The candidates come from the script's target choice. Those for whom it is true are marked and one of
; them is kept. A word is read where the byte with the mark of the fallen lies, so the test meets the next
; byte's bit 7: fighters who are stopped are passed over, not those who are down. With no candidates at all
; the routine leaves without setting the failure mark, and nothing is prepared.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18EAB, $C18EAB)
BattleConditionHalfLife:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    bne .L1
    jmp.w .L4
.L1:
    tdc
    tax
    stx.w enemy_tested
    stx.b battle_work_third
.L2:
    tdc
    ldx.w enemy_tested
    lda.w chosen_targets,x
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    lda.w saved_states,x
    bmi .L3
    lda.w battle_work_fighter+1,x
    sta.b battle_work_second
    lda.w saved_most_hit_points,x
    lsr a
    cmp.b battle_work_second
    bcc .L3
    tdc
    sep #$20
    ldx.w enemy_tested
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
    inc.b battle_work_third
.L3:
    tdc
    sep #$20
    inc.w enemy_tested
    lda.w enemy_tested
    cmp.w chosen_count
    bcc .L2
    lda.b battle_work_third
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L4
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
.L4:
    rts

; @routine C1:8F11 BattleConditionInState
; WHAT IT DOES: Condition 02: one of the party's members, or one of the enemies, is in the states asked
; for.
; HOW: Operands: 0 for target choice 1, anything else for target choice 16; which of the state bytes; the
; bits, all of which must be set. Those for whom it is true are marked and one of them is kept.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18F11, $C18F11)
BattleConditionInState:
    tdc
    tax
    stx.b battle_work_record
    stx.b battle_work_item
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_second
    lda.l item_entry_3,x
    sta.b battle_work_fighter
    lda.l item_entry_2,x
    tax
    stx.b battle_work_first
    jsr.w BattleTargetClearLists
    lda.b battle_work_second
    inc a
    cmp.b #$01
    beq .L1
    lda.b #$16
.L1:
    jsr.w BattleTargetByNumber
.L2:
    ldx.b battle_work_record
    lda.w chosen_targets,x
    rep #$20
    clc
    xba
    lsr a
    adc.b battle_work_first
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    and.b battle_work_fighter
    cmp.b battle_work_fighter
    bne .L3
    inc.b battle_work_item
    ldx.b battle_work_record
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
.L3:
    inc.b battle_work_record
    lda.b battle_work_record
    cmp.w chosen_count
    bcc .L2
    lda.b battle_work_item
    beq .L4
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L4
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:8F87 BattleConditionIsKind
; WHAT IT DOES: Condition 03: one of the candidates is of a given kind: a certain character or sort of enemy.
; HOW: Operands: the target choice, the kind. Those for whom it is true are marked and one of them is kept.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C18F87, $C18F87)
BattleConditionIsKind:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    tdc
    tax
    tay
    stx.b battle_work_item
.L1:
    lda.w chosen_targets,x
    tay
    lda.w who_stands,y
    cmp.b battle_work_second
    bne .L2
    inc.b battle_work_item
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
.L2:
    inx
    txa
    cmp.w chosen_count
    bne .L1
    lda.b battle_work_item
    beq .L3
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L3
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:90BE BattleConditionPointsAtMost
; WHAT IT DOES: Condition 08: one of the candidates has no more than a given number of HP left.
; HOW: Operands: the target choice, the number as a word. Those for whom it is true are marked, and one is
; kept.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C190BE, $C190BE)
BattleConditionPointsAtMost:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L4
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    lda.l item_entry_1,x
    sta.b saved_most_magic_points
    tdc
    tax
    stx.b battle_work_third
    stx.b battle_work_fourth
.L1:
    tdc
    ldx.b battle_work_third
    lda.w chosen_targets,x
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    tax
    lda.w battle_work_fighter+1,x
    cmp.b battle_work_second
    beq .L2
    bcs .L3
.L2:
    sep #$20
    ldx.b battle_work_third
    lda.w chosen_targets,x
    ora.b #$80
    sta.w chosen_targets,x
    inc.b battle_work_fourth
.L3:
    sep #$20
    tdc
    inc.b battle_work_third
    lda.b battle_work_third
    cmp.w chosen_count
    bcc .L1
    stz.b saved_most_magic_points
    lda.b battle_work_fourth
    beq .L4
    sta.w chosen_count
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L4
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:9130 BattleConditionByteAtLeast
; WHAT IT DOES: Condition 09: a byte in the record of one of the candidates is not below a number.
; HOW: Operands: the target choice, which byte, the number. The first candidate for whom it is true ends
; the search, but he is not marked as the other conditions do. So the choice that follows finds nobody
; among several candidates and the condition fails; with a single one it takes party member 1.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19130, $C19130)
BattleConditionByteAtLeast:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    tdc
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_third
    stz.b saved_strength
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    tdc
    tax
    stx.b battle_work_table
.L1:
    lda.w chosen_targets,x
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    lda.b (battle_work_third),y
    cmp.b battle_work_second
    bcs .L2
    inc.b battle_work_table
    ldx.b battle_work_table
    lda.b battle_work_table
    cmp.w chosen_count
    bcc .L1
    bra .L3
.L2:
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L3
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:918E BattleConditionByteHasBit
; WHAT IT DOES: Condition 0A: a byte in the record of a candidate has one of the given bits set.
; HOW: Operands: the target choice, which byte, the bits. Of several candidates one is drawn with the
; shuffled order of the enemies. That order holds the numbers 0 to 7 of the enemies while the candidates
; are numbered with the party in front, so the last three enemies are never drawn.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1918E, $C1918E)
BattleConditionByteHasBit:
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L4
    cmp.b #$01
    beq .L3
    tdc
    tax
    tay
.L1:
    lda.w enemy_search_order,x
    cmp.w chosen_targets,y
    beq .L2
    iny
    tya
    cmp.w chosen_count
    bcc .L1
    tdc
    tay
    inx
    txa
    cmp.b #$08
    bcc .L1
    bra .L4
.L2:
    lda.w chosen_targets,y
    sta.w chosen_targets
.L3:
    tdc
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_third
    stz.b saved_strength
    lda.w chosen_targets
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    lda.b (battle_work_third),y
    sta.b battle_work_second
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    bit.b battle_work_second
    beq .L4
    jsr.w BattleScriptConditionHolds
    bra .L5
.L4:
    lda.b #$01
    sta.w script_result
.L5:
    rts

; @routine C1:91F9 BattleConditionByteAtMost
; WHAT IT DOES: Condition 0B: a byte in the record of one of the candidates is not above a number.
; HOW: As condition 09 with the comparison turned round, and with the same slip: the candidate found is not
; marked.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C191F9, $C191F9)
BattleConditionByteAtMost:
    stz.b battle_work_third
    stz.b saved_strength
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    tdc
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_third
    stz.b saved_strength
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    tdc
    tax
    stx.b battle_work_table
.L1:
    lda.w chosen_targets,x
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    lda.b (battle_work_third),y
    cmp.b battle_work_second
    beq .L2
    bcc .L2
    inc.b battle_work_table
    ldx.b battle_work_table
    lda.b battle_work_table
    cmp.w chosen_count
    bcc .L1
    bra .L3
.L2:
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L3
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts

; @routine C1:95FA BattleConditionByteIs
; WHAT IT DOES: Conditions 18 and 23 to 28: a byte in the record of one of the candidates is a given
; number.
; HOW: Operands: the number, the target choice, which byte. The candidate found is not marked, as in
; condition 09. After the first candidate the list is read with twice the last one's number instead of the
; next place. The high byte of the place in the record is not set and is what was there.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C195FA, $C195FA)
BattleConditionByteIs:
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.b battle_work_second
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L3
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_third
    tdc
    tax
    stx.b battle_work_table
.L1:
    lda.w chosen_targets,x
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    lda.b (battle_work_third),y
    cmp.b battle_work_second
    beq .L2
    inc.b battle_work_table
    lda.b battle_work_table
    cmp.w chosen_count
    bcc .L1
    bra .L3
.L2:
    jsr.w BattleTargetTakeMarked
    lda.w script_result
    bne .L3
    jsr.w BattleRememberScriptTarget
    jsr.w BattleScriptConditionHolds
    bra .L4
.L3:
    lda.b #$01
    sta.w script_result
.L4:
    rts
