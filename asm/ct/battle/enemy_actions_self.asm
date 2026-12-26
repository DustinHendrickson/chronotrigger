; The actions of the enemies' scripts that change who is in the battle, the enemy's own figures, or only
; speak.

; @routine C1:9B8D BattleScriptReplace
; WHAT IT DOES: Script action 07: the enemy gives up his place to another one who was kept back, as when he
; changes his shape.
; HOW: Operands: the kind of the other one, the picture to show, and whether he comes with a fresh record
; or takes over the HP the first one has left. Only one who is paired with this enemy, or with himself,
; comes. If there is none the failure mark becomes 2.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0, or as the making of the record left it.
    %at($C19B8D, $C19B8D)
BattleScriptReplace:
    tdc
    ldx.w script_place
    lda.l item_entry_1,x
    sta.w chosen_targets
    lda.l item_entry_2,x
    sta.w script_action_number
    lda.l item_entry_3,x
    sta.b battle_work_sixth
    lda.b #$02
    sta.w script_action_kind
    jsr.w BattleOrderEnemyAction
    tdc
    ldx.w #$0003
.L1:
    lda.w chosen_targets
    cmp.w who_takes_part,x
    beq .L2
    inx
    cpx.w #$000B
    bcc .L1
    jmp.w .L8
.L2:
    cmp.w who_stands,x
    beq .L4
    stx.b battle_work_table
    lda.w fighter_stand_in,x
    cmp.b battle_work_table
    beq .L3
    cmp.w turn_actor
    bne .L4
.L3:
    lda.w fighter_place_flags,x
    bmi .L5
.L4:
    inx
    cpx.w #$000B
    bcc .L1
    jmp.w .L8
.L5:
    lda.w fighter_place_flags,x
    and.b #$7F
    sta.w fighter_place_flags,x
    lda.w chosen_targets
    sta.w who_stands,x
    txa
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    jsr.w BattleOrderMainTarget
    lda.w turn_actor
    tax
    lda.b #$FF
    sta.w who_stands,x
    lda.w chosen_targets
    tay
    lda.w fighter_stand_in,y
    sta.b battle_work_table
    lda.w fighter_stand_in,x
    sta.w fighter_stand_in,y
    lda.b battle_work_table
    sta.w fighter_stand_in,x
    lda.w fighter_place_flags,x
    ora.b #$80
    sta.w fighter_place_flags,x
    lda.b battle_work_sixth
    beq .L6
    tdc
    lda.w chosen_targets
    sec
    sbc.b #$03
    tax
    stx.b battle_work_fighter
    jsl BattleMakeEnemyRecord
    bra .L7
.L6:
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    ldy.w battle_work_fighter+1,x
    tdc
    sep #$20
    lda.w chosen_targets
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    tya
    sta.w battle_work_fighter+1,x
    tdc
    sep #$20
.L7:
    bra .L9
.L8:
    lda.b #$02
    sta.w script_result
.L9:
    lda.b #$05
    sta.w script_action_kind
    lda.b #$01
    sta.w script_next_step
    rts

; @routine C1:9C6F BattleScriptLeave
; WHAT IT DOES: Script action 09: the enemy leaves the battle.
; HOW: The operand is the number of the picture. He gets the mark of the fallen and is taken off the list;
; his HP and his place in the start list stay. The enemy's number is also fetched at the start, for
; nothing.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19C6F, $C19C6F)
BattleScriptLeave:
    ldx.w script_place
    lda.w script_enemy
    asl a
    asl a
    tay
    lda.l item_entry_1,x
    sta.w script_action_number
    lda.b #$02
    sta.w script_action_kind
    jsr.w BattleOrderEnemyAction
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    tdc
    sep #$20
    lda.w saved_states,x
    ora.b #$80
    sta.w saved_states,x
    lda.w turn_actor
    tax
    lda.b #$FF
    sta.w who_stands,x
    lda.b #$07
    sta.w script_action_kind
    lda.b #$01
    sta.w script_next_step
    rts

; @routine C1:9CB3 BattleScriptDie
; WHAT IT DOES: Script action 0A: the enemy makes an end of himself, with a picture and perhaps a last
; word.
; HOW: Operands: the number of the picture, the line of speech. His HP become 0, he gets the mark of the
; fallen, and he is taken off both lists, so nobody can bring him back. The enemy's number is also fetched,
; for nothing.
; WAITS: only for the line of speech.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C19CB3, $C19CB3)
BattleScriptDie:
    jsr.w BattleTargetClearLists
    lda.w script_enemy
    asl a
    asl a
    tay
    ldx.w script_place
    lda.l item_entry_1,x
    sta.w script_action_number
    lda.l item_entry_2,x
    sta.w script_message
    lda.b #$02
    sta.w script_action_kind
    jsr.w BattleOrderEnemyAction
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    tdc
    sta.w battle_work_fighter+1,x
    sep #$20
    lda.w saved_states,x
    ora.b #$80
    sta.w saved_states,x
    lda.w turn_actor
    tax
    lda.b #$FF
    sta.w who_stands,x
    sta.w who_takes_part,x
    lda.w turn_actor
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    lda.w script_message
    cmp.b #$00
    beq .L1
    jsl BattleGfxEnemySpeechEntry
.L1:
    jsr.w BattleOrderMainTarget
    lda.b #$01
    sta.w script_next_step
    rts

; @routine C1:9D1B BattleScriptSetOwnFigure
; WHAT IT DOES: Script action 0B: a byte of the enemy's own record is set, or gets bits added.
; HOW: Operands: which byte, the value, 0 to set it or anything else to add its bits, a line of speech.
; WAITS: only for the line of speech.
; Entry: A's high byte goes into the words that keep the operands. Exit: A's high byte as the speech left
; it, else 0.
    %at($C19D1B, $C19D1B)
BattleScriptSetOwnFigure:
    ldx.w script_place
    lda.l item_entry_1,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    tax
    stx.b battle_work_fifth
    ldx.w script_place
    lda.l item_entry_3,x
    tax
    stx.b battle_work_sixth
    ldx.w script_place
    lda.l item_entry_4,x
    sta.w script_message
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tay
    tdc
    sep #$20
    lda.b battle_work_sixth
    beq .L1
    lda.b (battle_work_table),y
    ora.b battle_work_fifth
    bra .L2
.L1:
    lda.b battle_work_fifth
.L2:
    sta.b (battle_work_table),y
    lda.w script_message
    cmp.b #$00
    beq .L3
    jsl BattleGfxEnemySpeechEntry
.L3:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:9D72 BattleScriptAddToOwnFigure
; WHAT IT DOES: Script action 0C: a byte of the enemy's own record goes up or down.
; HOW: Operands: which byte, the change, with bit 7 set for down, a line of speech. Up stops at 255. Going
; down the top bit of the result is taken for a sign, so anything of 128 or more that is left becomes 0
; too.
; WAITS: only for the line of speech.
; Entry: the script's position. Exit: A's high byte as the speech left it, else 0.
    %at($C19D72, $C19D72)
BattleScriptAddToOwnFigure:
    tdc
    ldx.w script_place
    lda.l item_entry_1,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    tax
    stx.b battle_work_fifth
    ldx.w script_place
    lda.l item_entry_3,x
    sta.w script_message
    lda.w turn_actor
    xba
    rep #$20
    lsr a
    clc
    adc.b battle_work_table
    tax
    tdc
    sep #$20
    lda.b battle_work_fifth
    bpl .L2
    and.b #$7F
    sta.b battle_work_fifth
    lda.w fighter_record,x
    sec
    sbc.b battle_work_fifth
    bpl .L1
    tdc
.L1:
    bra .L3
.L2:
    clc
    adc.w fighter_record,x
    bcc .L3
    lda.b #$FF
.L3:
    sta.w fighter_record,x
    lda.w script_message
    cmp.b #$00
    beq .L4
    jsl BattleGfxEnemySpeechEntry
.L4:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:9DCE BattleScriptCounters
; WHAT IT DOES: Script action 0D: one of several small changes: the enemy's counter, the battle's clock, a
; mark.
; HOW: The operand's highest set bit picks it: 40 sets the enemy's own counter to 0, 20 takes bit 1 of his
; first state byte off, 08 starts the clock over, 04 counts the counter up, 02 sets bit 1 of the first
; state byte. 80, 10 and 01 do nothing. The second operand is a line of speech.
; WAITS: only for the line of speech.
; Entry: A only its high byte. Exit: A's high byte as the speech left it, else as it came or 0.
    %at($C19DCE, $C19DCE)
BattleScriptCounters:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_table
    bit.b #$80
    beq .L1
    jmp.w .L8
.L1:
    bit.b #$40
    beq .L2
    tdc
    lda.w acting_enemy
    tax
    lda.b #$00
    sta.w script_counters,x
    bra .L8
.L2:
    bit.b #$20
    beq .L3
    tdc
    lda.w acting_enemy
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    and.b #$FD
    sta.w fighter_down_state,x
    bra .L8
.L3:
    bit.b #$10
    beq .L4
    bra .L8
.L4:
    bit.b #$08
    beq .L5
    stz.w battle_frames
    stz.w battle_frames+1
    stz.w battle_frames+2
    bra .L8
.L5:
    bit.b #$04
    beq .L6
    tdc
    lda.w acting_enemy
    tax
    lda.w script_counters,x
    inc a
    sta.w script_counters,x
    bra .L8
.L6:
    bit.b #$02
    beq .L7
    tdc
    lda.w acting_enemy
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    ora.b #$02
    sta.w fighter_down_state,x
    bra .L8
.L7:
    bit.b #$01
    beq .L8
.L8:
    ldx.w script_place
    lda.l item_entry_2,x
    cmp.b #$00
    beq .L9
    jsl BattleGfxEnemySpeechEntry
.L9:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:9E63 BattleScriptSpeak
; WHAT IT DOES: Script action 0F: the enemy says something.
; HOW: The operand is the line; 0 is none.
; WAITS: only for the line of speech.
; Entry: A only its high byte. Exit: A's high byte as the speech left it, else as it came.
    %at($C19E63, $C19E63)
BattleScriptSpeak:
    ldx.w script_place
    lda.l item_entry_1,x
    cmp.b #$00
    beq .L1
    jsl BattleGfxEnemySpeechEntry
.L1:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:9E78 BattleScriptRaiseEnemies
; WHAT IT DOES: Script action 10: all fallen enemies come back.
; HOW: Operands: how much HP they come back with (1 half, 2 a quarter, 3 a single point, else all), the
; picture to show, a line of speech. Those who were kept back stay so. Each one gets a new record and
; starts his script anew.
; WAITS: only for the line of speech.
; Entry: A's high byte goes into the word that keeps the picture. Exit: A's high byte as the last call left
; it.
    %at($C19E78, $C19E78)
BattleScriptRaiseEnemies:
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    tax
    stx.b battle_work_sixth
    ldx.w script_place
    lda.l item_entry_3,x
    sta.w script_message
    jsr.w BattleTargetClearLists
    tdc
    tax
    stx.b battle_work_fifth
    stx.b battle_work_fourth
.L1:
    ldx.b battle_work_fifth
    lda.w who_takes_part+3,x
    cmp.b #$FF
    beq .L4
    lda.w who_stands+3,x
    cmp.b #$FF
    bne .L4
    lda.w enemy_place_flags,x
    bit.b #$80
    bne .L4
    ldy.b battle_work_fourth
    txa
    clc
    adc.b #$03
    sta.w chosen_targets,y
    inc.b battle_work_fourth
    lda.w who_takes_part+3,x
    sta.w who_stands+3,x
    lda.w usual_turn_waits+3,x
    sta.w turn_waits+3,x
    lda.b #$FF
    sta.w enemy_script_parts_begun,x
    txa
    sta.w fighter_stand_in,x
    stz.w enemy_gone_marks,x
    stx.b battle_work_fighter
    jsl BattleMakeEnemyRecord
    rep #$20
    lda.b battle_work_fifth
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.b battle_work_table
    cmp.b #$01
    bne .L2
    rep #$20
    lda.w enemy_most_hit_points,x
    lsr a
    sta.w enemy_hit_points,x
    tdc
    sep #$20
    bra .L4
.L2:
    cmp.b #$02
    bne .L3
    rep #$20
    lda.w enemy_most_hit_points,x
    lsr a
    lsr a
    sta.w enemy_hit_points,x
    tdc
    sep #$20
    bra .L4
.L3:
    cmp.b #$03
    bne .L4
    rep #$20
    lda.w #$0001
    sta.w enemy_hit_points,x
    tdc
    sep #$20
    bra .L4
.L4:
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$08
    bcs .L5
    jmp.w .L1
.L5:
    lda.b battle_work_fourth
    sta.w chosen_count
    lda.w turn_actor
    sta.w action_actor
    lda.b #$02
    sta.w action_kind
    lda.b battle_work_sixth
    sta.w action_number
    stz.w action_attack_look
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    lda.w script_message
    cmp.b #$00
    beq .L6
    jsl BattleGfxEnemySpeechEntry
.L6:
    lda.b #$01
    sta.w script_next_step
    rts

; @routine C1:9F5A BattleScriptSetOwnFigures
; WHAT IT DOES: Script action 11: four bytes of the enemy's own record are set, and he may say something.
; HOW: Operands: four pairs of a place in the record and a value, then a line of speech.
; WAITS: only for the line of speech.
; Entry: A's high byte goes into the word that keeps the line. Exit: A's high byte as the speech left it,
; else 0.
    %at($C19F5A, $C19F5A)
BattleScriptSetOwnFigures:
    ldx.w script_place
    lda.l battle_data_bank+9,x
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
    lda.l item_entry_1,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_2,x
    sta.b (battle_work_table),y
    ldx.w script_place
    lda.l item_entry_3,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l item_entry_4,x
    sta.b (battle_work_table),y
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
    lda.w script_message
    cmp.b #$00
    beq .L1
    jsl BattleGfxEnemySpeechEntry
.L1:
    lda.b #$02
    sta.w script_next_step
    rts

; @routine C1:A14E BattleScriptChangeWait
; WHAT IT DOES: Script action 13: the time a chosen fighter waits between his turns gets longer or shorter.
; HOW: Operands: the target choice; the change, with bit 7 set for shorter. Longer stops at 255. Going down
; the top bit of the result is taken for a sign, so anything of 128 or more that is left becomes 1 too.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0.
    %at($C1A14E, $C1A14E)
BattleScriptChangeWait:
    jsr.w BattleTargetFromScript
    tdc
    ldx.w script_place
    lda.l item_entry_1,x
    sta.b battle_work_table
    and.b #$7F
    tax
    stx.b battle_product_or_quotient
    tdc
    lda.w chosen_targets
    tax
    lda.b battle_work_table
    bpl .L1
    lda.w usual_turn_waits,x
    sec
    sbc.b battle_product_or_quotient
    bpl .L2
    lda.b #$01
    bra .L2
.L1:
    lda.b battle_product_or_quotient
    clc
    adc.w usual_turn_waits,x
    bcc .L2
    lda.b #$FF
.L2:
    sta.w usual_turn_waits,x
    lda.b #$02
    sta.w script_next_step
    rts
