; Enemy script actions that change the enemy's own figures: alone, with a tech, or with fallen friends
; returning.

; @routine C1:A188 BattleScriptChangeOwnStats
; WHAT IT DOES: Script action 14: the enemy raises or lowers four of its own figures, with a message.
; HOW: The command holds four pairs, a place in the fighter's record and a change, and the message's number
; after them. The script then goes on to its next action.
; WAITS: only as the message does.
; Entry: the script's position. Exit: A's high byte as the message left it, else 0.
    %at($C1A188, $C1A188)
BattleScriptChangeOwnStats:
    tdc
    ldx.w script_place
    lda.l battle_data_bank+9,x
    sta.w script_message
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    ldx.w script_place
    lda.l item_entry_1,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l item_entry_3,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_4,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l battle_data_bank+5,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+6,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l tech_name_last_letter,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+8,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    lda.w script_message
    cmp.b #$00
    beq .L1
    jsl BattleGfxEnemySpeechEntry
.L1:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:A20B BattleScriptTechAndChangeOwnStats
; WHAT IT DOES: Script action 15: the enemy uses a tech, and five of its own figures change with it.
; HOW: The five pairs of the command are carried out first. Then the tech's number is read, the target is the
; one kept for this enemy, and up to two partners are chosen by the next two bytes. If the choice of targets
; fails, the failure mark becomes 2 and nothing is struck; the changes stay all the same.
; WAITS: only as the message does.
; Entry: A's high byte goes into the word that keeps the message. Exit: A's high byte as the last call left
; it.
    %at($C1A20B, $C1A20B)
BattleScriptTechAndChangeOwnStats:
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
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l tech_name_last_letter,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+8,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l battle_data_bank+9,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+10,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l battle_data_bank+11,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+12,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
    ldx.w script_place
    lda.l battle_data_bank+13,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+14,x
    sta.b battle_work_fifth
    jsr.w BattleChangeStat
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

; @routine C1:A396 BattleScriptRaiseFriends
; WHAT IT DOES: Script action 16: fallen enemies come back, and four of the enemy's own figures are set.
; HOW: The command gives how much HP they come back with, the picture to show, and the message; the services
; routine does the work and leaves the list of those who came back, of which the target bits are made.
; WAITS: only as the message does.
; Entry: A's high byte goes into the word that keeps the picture. Exit: A's high byte as the last call left
; it.
    %at($C1A396, $C1A396)
BattleScriptRaiseFriends:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    tax
    stx.b battle_work_sixth
    ldx.w script_place
    lda.l battle_data_bank+11,x
    sta.w script_message
    jsr.w BattleTargetClearLists
    jsl BattleEnemyBringsBack
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    lda.w script_message
    cmp.b #$00
    beq .L1
    jsl BattleGfxEnemySpeechEntry
.L1:
    lda.b #$01
    sta.w script_next_step
    rts

; @routine C1:A3D1 BattleChangeStat
; WHAT IT DOES: Raises or lowers one byte of a fighter's record, within limits.
; HOW: With bit 7 of the change set, the rest is taken off and stops at 0; else the change is added and stops
; at 255.
; WAITS: no.
; Entry: y the record; the byte's place in it and the change stand in the scratch places. Exit: A, whose high
; byte is as it was or 0, and the carry of the sum.
    %at($C1A3D1, $C1A3D1)
BattleChangeStat:
    lda.b battle_work_fifth
    bpl .L3
    and.b #$7F
    sta.b battle_work_fifth
    lda.b (battle_work_table),y
    cmp.b battle_work_fifth
    bcs .L2
    sec
    sbc.b battle_work_fifth
    bpl .L1
    tdc
.L1:
    bra .L4
.L2:
    sec
    sbc.b battle_work_fifth
    bra .L4
.L3:
    clc
    adc.b (battle_work_table),y
    bcc .L4
    lda.b #$FF
.L4:
    sta.b (battle_work_table),y
    rts
