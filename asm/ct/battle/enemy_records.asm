; The records of the enemies: made from their tables, brought back into the battle, and what is kept of
; them.

; @routine FD:A990 BattleEnemyBringsBack
; WHAT IT DOES: Lets an enemy bring back into the battle those of his side who are out of it.
; HOW: The script command first changes four fields of the enemy's own record, each given as an offset and a
; value. Every enemy who belongs to the battle but is not in it, unless he is kept back, gets a new record
; and a full wait and is put in the list of those the action is shown on. The offset of the last field is
; also used as a choice of how many hit points they begin with: 1 half, 2 a quarter, 3 a single one,
; anything else all of them.
; WAITS: no.
; Entry: the enemy, the place in his script, the action's number at $12. Exit: nothing.
    %at($FDA990, $FDA990)
BattleEnemyBringsBack:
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
    ldx.w script_place
    lda.l battle_data_bank+9,x
    tax
    stx.b battle_work_table
    ldx.w script_place
    lda.l battle_data_bank+10,x
    sta.b (battle_work_table),y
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
    rtl

; @routine FD:AA98 BattleFellAllEnemies
; WHAT IT DOES: Marks all enemies as fallen, when the party has run away.
; HOW: Sets the first row of states of all eight.
; WAITS: no.
; Entry: nothing. Exit: A only its high byte.
    %at($FDAA98, $FDAA98)
BattleFellAllEnemies:
    tdc
    tax
.L1:
    lda.b #$80
    sta.w enemy_states_fallen,x
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    cpx.w #$0400
    bcc .L1
    rtl

; @routine FD:AAB0 BattleNoteEnemyMarks
; WHAT IT DOES: Hands one mark of each enemy on to the field, as a byte with a bit for each.
; HOW: The first enemy is the lowest bit.
; WAITS: no.
; Entry: the enemies' marks. Exit: A only its high byte.
    %at($FDAAB0, $FDAAB0)
BattleNoteEnemyMarks:
    tdc
    sta.l enemies_fallen
    tax
    lda.b #$01
    sta.b battle_work_first
.L1:
    lda.w enemy_gone_marks,x
    beq .L2
    lda.l enemies_fallen
    ora.b battle_work_first
    sta.l enemies_fallen
.L2:
    asl.b battle_work_first
    inx
    cpx.w #$0008
    bcc .L1
    rtl

; @routine FD:AAD2 BattleNoteEnemyTechnique
; WHAT IT DOES: Notes of which kind and element the technique is that an enemy is about to use.
; HOW: From its record of 11 bytes. The enemies' scripts ask for these notes when they answer an attack.
; WAITS: no.
; Entry: the technique's number in its place; A only its high byte, and the carry go through the product.
; Exit: nothing.
    %at($FDAAD2, $FDAAD2)
BattleNoteEnemyTechnique:
    lda.w turn_action
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.w tech_record_offset
    ldx.w tech_record_offset
    lda.l enemy_technique_records+1,x
    sta.w attack_note
    lda.w turn_action
    sta.w attack_note+1
    lda.l enemy_technique_records+2,x
    sta.w attack_note+2
    stz.w attack_note+3
    rtl

; @routine FD:AB01 BattleNoteEnemyAttack
; WHAT IT DOES: Notes the same for an enemy's plain attack.
; HOW: From the table of plain attacks.
; WAITS: no.
; Entry: the attack's number in its place; A only its high byte, and the carry go through the product.
; Exit: nothing.
    %at($FDAB01, $FDAB01)
BattleNoteEnemyAttack:
    lda.w turn_action
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.w tech_record_offset
    ldx.w tech_record_offset
    lda.l enemy_attack_records+1,x
    sta.w attack_note
    lda.w turn_action
    sta.w attack_note+1
    lda.l enemy_attack_records+2,x
    sta.w attack_note+2
    stz.w attack_note+3
    rtl

; @routine FD:B121 BattleNoteEnemyKinds
; WHAT IT DOES: Hands two bits of each enemy's kind on to the display.
; HOW: The two lowest bits, a byte for each enemy.
; WAITS: no.
; Entry: the enemies' records. Exit: nothing.
    %at($FDB121, $FDB121)
BattleNoteEnemyKinds:
    ldx.w #$0180
    ldy.w #$0000
.L1:
    lda.w fighter_enemy_kind,x
    and.b #$03
    sta.w enemy_kind_low_marks,y
    rep #$20
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    iny
    cpy.w #$0008
    bcc .L1
    rtl

; @routine FD:B22E BattleListFighters
; WHAT IT DOES: Empties all fighters' records and lists who is in the battle.
; HOW: The three places of the party and the eight entries of the formation, 12 bytes each. An enemy who is
; kept back stands only in the list of those who belong to the battle. For each character the place he
; stands at is noted as well. The number of enemies always comes out as 8, since places without one are
; counted too.
; WAITS: no.
; Entry: party and formation. Exit: nothing.
    %at($FDB22E, $FDB22E)
BattleListFighters:
    tdc
    tax
.L1:
    sta.w fighter_record,x
    inx
    cpx.w #$0580
    bcc .L1
    lda.b #$FF
    sta.w gauge_wait_shown
    sta.w gauge_wait_shown+1
    sta.w gauge_wait_shown+2
    sta.w gauge_length_shown
    sta.w gauge_length_shown+1
    sta.w gauge_length_shown+2
    tdc
    tax
    lda.b #$FF
.L2:
    sta.w who_stands,x
    sta.w who_takes_part,x
    inx
    cpx.w #$000B
    bcc .L2
    tdc
    tax
.L3:
    sta.w enemy_place_flags,x
    inx
    cpx.w #$0008
    bcc .L3
    sta.w party_counted
    tax
.L4:
    lda.w party_members,x
    bmi .L5
    sta.w who_stands,x
    sta.w who_takes_part,x
    inc.w party_counted
.L5:
    inx
    cpx.w #$0003
    bcc .L4
    stz.b party_all_down
    tdc
    tax
    lda.b #$FF
.L6:
    sta.w member_place_of,x
    inx
    cpx.w #$0007
    bcc .L6
    tdc
    tax
.L7:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L8
    tay
    txa
    sta.w member_place_of,y
.L8:
    inx
    cpx.w #$0003
    bcc .L7
    tdc
    sta.w enemies_counted
    tax
    tay
.L9:
    lda.w battle_formation+1,x
    bmi .L10
    lda.w battle_formation,x
    sta.w who_stands+3,y
    sta.w who_takes_part+3,y
    lda.w battle_formation+2,x
    bpl .L10
    lda.b #$FF
    sta.w who_stands+3,y
    lda.w enemy_place_flags,y
    ora.b #$80
    sta.w enemy_place_flags,y
.L10:
    inc.w enemies_counted
    iny
    rep #$20
    txa
    clc
    adc.w #$000C
    tax
    tdc
    sep #$20
    cpx.w #$0060
    bcc .L9
    rtl

; @routine FD:B438 BattleMakeEnemyRecord
; WHAT IT DOES: Makes the record of one enemy from the table of enemies.
; HOW: 23 bytes for each kind: hit points (he begins with the most he can have), level, his states from the
; start and what guards him, his figures, and three more bytes. The rest of the record is 0.
; WAITS: no.
; Entry: X the place among the eight whose kind is looked up, and the same number at $02 for the record.
; Exit: A only its high byte.
    %at($FDB438, $FDB438)
BattleMakeEnemyRecord:
    tdc
    tay
    sty.b battle_work_record
    lda.w who_takes_part+3,x
    sta.b battle_work_record
    rep #$20
    asl a
    asl a
    asl a
    sta.b battle_work_first
    asl a
    clc
    adc.b battle_work_first
    sec
    sbc.b battle_work_record
    tax
    lda.b battle_work_fighter
    xba
    lsr a
    tay
    tdc
    sep #$20
    jsr.w BattleClearEnemyRecord
    lda.b battle_work_record
    sta.w enemy_kind,y
    lda.l enemy_figure_records,x
    sta.w enemy_hit_points,y
    sta.w enemy_most_hit_points,y
    inx
    lda.l enemy_figure_records,x
    sta.w enemy_hit_points+1,y
    sta.w enemy_most_hit_points+1,y
    inx
    lda.l enemy_figure_records,x
    sta.w enemy_level,y
    sta.w enemy_level,y
    phy
    tdc
    sta.b battle_work_first
    sta.w enemy_states_fallen,y
    sta.w enemy_states_ill,y
    sta.w enemy_states_third,y
.L1:
    inx
    lda.l enemy_figure_records,x
    sta.w enemy_guards,y
    iny
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$05
    bcc .L1
    ply
    lda.w enemy_lasting_haste,y
    sta.w enemy_states_haste,y
    lda.w enemy_lasting_help,y
    sta.w enemy_states_help,y
    phy
    tdc
    sta.b battle_work_first
.L2:
    inx
    lda.l enemy_figure_records,x
    sta.w enemy_figures,y
    iny
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$0C
    bcc .L2
    ply
    tdc
    sta.b battle_work_first
.L3:
    inx
    lda.l enemy_figure_records,x
    sta.w enemy_hard_to_fell,y
    iny
    inc.b battle_work_first
    lda.b battle_work_first
    cmp.b #$03
    bcc .L3
    rtl

; @routine FD:B4D6 BattleClearEnemyRecord
; WHAT IT DOES: Empties the record of one enemy.
; HOW: 128 bytes.
; WAITS: no.
; Entry: Y the record's offset from the first enemy's. Exit: nothing.
    %at($FDB4D6, $FDB4D6)
BattleClearEnemyRecord:
    phx
    phy
    tdc
    tax
.L1:
    sta.w enemy_kind,y
    inx
    iny
    cpx.w #$0080
    bcc .L1
    ply
    plx
    rts
