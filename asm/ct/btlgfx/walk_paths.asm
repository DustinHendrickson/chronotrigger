; Walking round what is in the way: the search for a path over the field's squares, and the commands
; of an action's script that send a fighter along it. The field is sixteen by sixteen squares; a
; square is a byte, its row in the high half.

; @routine C1:49FF BattleGfxAimAttacker
; WHAT IT DOES: Turns the attacker to the target and finds out whether he can walk up to it, which
; decides how the attack is shown.
; HOW: He is near enough if the target is within 40 dots. The characters who strike with what they
; hold look for a path in any case; the two who shoot do so only when near. If there is no path, or
; the target is far, the attack is shown from where he stands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C149FF, $C14A84)
BattleGfxAimAttacker:
    lda.b #$01
    sta.w attack_reach
    lda.w number_records+245
    sta.w search_fighter
    tax
    lda.w first_two_targets
    sta.w search_other
    tay
    lda.w fighter_x,x
    sta.b way_start_x
    lda.w fighter_y,x
    sta.b way_start_y
    lda.w fighter_x,y
    sta.b way_end_x
    lda.w fighter_y,y
    sta.b way_end_y
    jsr.w BattleGfxIsWithin40
    lda.w too_far_mark
    bpl .L1
    stz.w attack_reach
.L1:
    lda.w number_records+245
    tay
    jsr.w BattleGfxAngleBetween
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w party_members,y
    tax
    lda.l character_strikes_near,x
    bne .L2
    lda.w attack_reach
    beq .L4
.L2:
    lda.b way_start_x
    sta.b gfx_work_1
    lda.b way_start_y
    sta.b gfx_work_1+1
    lda.b way_end_x
    sta.b gfx_work_2
    lda.b way_end_y
    sta.b gfx_work_2+1
    jsr.w BattleGfxFindPath
    lda.b gfx_work_8
    bpl .L3
    stz.w attack_reach
    bra .L4
.L3:
    lda.b #$01
    sta.w attack_reach
.L4:
    rts

; @routine C1:4A71 BattleGfxFindPath
; WHAT IT DOES: Finds the shortest way over free squares from one place on the field to another.
; HOW: Spreads out from the start: every free square next to those reached gets the number of steps
; to it, until the goal is touched or thirty steps are not enough. Then it goes back from the goal,
; each time to a square whose number is one less, and marks these as the path. If start and goal are
; the same square the one above is the goal. Two lists of squares take turns, ended with 0, so the
; corner square never leads on.
; WAITS: no.
; Entry: the two places in the working bytes. Exit: A's high byte zero; a working byte is $80 if there
; is no way.
    %at($C14A71, $C14AF6)
BattleGfxFindPath:
    tdc
    tax
    tay
    inx
    stx.b gfx_work_9
    sep #$10
    lda.b gfx_work_1+1
    and.b #$F0
    sta.b gfx_work_8
    lda.b gfx_work_1
    jsr.w BattleGfxOver16
    ora.b gfx_work_8
    tax
    lda.b #$20
    sta.w taken_squares,x
    stx.w path_squares_reached
    stz.w path_squares_reached+1
    stx.b gfx_work_11
    stx.w path_start_square
    lda.b gfx_work_2+1
    and.b #$F0
    sta.b gfx_work_8
    lda.b gfx_work_2
    jsr.w BattleGfxOver16
    ora.b gfx_work_8
    tax
    cpx.w path_start_square
    bne .L1
    sec
    sbc.b #$10
    tax
.L1:
    lda.b #$FF
    sta.w taken_squares,x
    stx.b gfx_work_7
    stx.w path_goal_square
    stz.b gfx_work_8
.L2:
    stz.b gfx_work_3
    stz.b gfx_work_1
.L3:
    ldy.b gfx_work_1
    lda.w path_squares_reached,y
    bne .L4
    jmp.w .L13
.L4:
    sta.b gfx_work_2
    clc
    adc.b #$F0
    tax
    lda.w taken_squares,x
    beq .L5
    cmp.b #$FF
    bne .L6
    inc.b gfx_work_8
    bra .L6
.L5:
    lda.b gfx_work_9
    sta.w taken_squares,x
    txa
    ldx.b gfx_work_3
    sta.w path_squares_next,x
    inc.b gfx_work_3
.L6:
    clc
    lda.b gfx_work_2
    adc.b #$10
    tax
    lda.w taken_squares,x
    beq .L7
    cmp.b #$FF
    bne .L8
    inc.b gfx_work_8
    bra .L8
.L7:
    lda.b gfx_work_9
    sta.w taken_squares,x
    txa
    ldx.b gfx_work_3
    sta.w path_squares_next,x
    inc.b gfx_work_3
.L8:
    clc
    lda.b gfx_work_2
    adc.b #$FF
    tax
    lda.w taken_squares,x
    beq .L9
    cmp.b #$FF
    bne .L10
    inc.b gfx_work_8
    bra .L10
.L9:
    lda.b gfx_work_9
    sta.w taken_squares,x
    txa
    ldx.b gfx_work_3
    sta.w path_squares_next,x
    inc.b gfx_work_3
.L10:
    clc
    lda.b gfx_work_2
    adc.b #$01
    tax
    lda.w taken_squares,x
    beq .L11
    cmp.b #$FF
    bne .L12
    inc.b gfx_work_8
    bra .L12
.L11:
    lda.b gfx_work_9
    sta.w taken_squares,x
    txa
    ldx.b gfx_work_3
    sta.w path_squares_next,x
    inc.b gfx_work_3
.L12:
    inc.b gfx_work_1
    jmp.w .L3
.L13:
    lda.b gfx_work_8
    bne .L17
    ldx.b gfx_work_3
    stz.w path_squares_next,x
    tdc
    tax
.L14:
    lda.w path_squares_next,x
    beq .L15
    sta.w path_squares_reached,x
    inx
    bra .L14
.L15:
    stz.w path_squares_reached,x
    inc.b gfx_work_9
    lda.b gfx_work_9
    cmp.b #$1F
    beq .L16
    jmp.w .L2
.L16:
    lda.b #$80
    sta.b gfx_work_8
    bra .L20
.L17:
    ldx.b gfx_work_11
    stz.w taken_squares,x
    dec.b gfx_work_9
    ldy.b gfx_work_7
.L18:
    clc
    lda.b gfx_work_7
    adc.b #$F0
    tay
    lda.w taken_squares,y
    cmp.b gfx_work_9
    beq .L19
    clc
    lda.b gfx_work_7
    adc.b #$10
    tay
    lda.w taken_squares,y
    cmp.b gfx_work_9
    beq .L19
    clc
    lda.b gfx_work_7
    adc.b #$FF
    tay
    lda.w taken_squares,y
    cmp.b gfx_work_9
    beq .L19
    clc
    lda.b gfx_work_7
    adc.b #$01
    tay
    lda.w taken_squares,y
.L19:
    ora.b #$E0
    sta.w taken_squares,y
    sty.b gfx_work_7
    dec.b gfx_work_9
    bpl .L18
.L20:
    rep #$10
    rts

; @routine C1:5409 BattleGfxScriptWalkRoundTo
; WHAT IT DOES: The script's command that sends a fighter to a given place, round what is in the way.
; HOW: The place is the command's two operands. Runs on into the common part; the command is three
; bytes long.
; WAITS: no.
; Entry: A's high byte, the offset of the command's first byte. Exit: A's high byte.
    %at($C15409, $C1548E)
BattleGfxScriptWalkRoundTo:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_x
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_y
    lda.b #$03
    sta.b gfx_work_11
    bra BattleGfxScriptWalkRound

; @routine C1:541B BattleGfxScriptWalkRoundToMark
; WHAT IT DOES: The same, to the place the script has set aside.
; HOW: Takes the place kept for the script; the command is one byte long.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1541B, $C154A0)
BattleGfxScriptWalkRoundToMark:
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$01
    sta.b gfx_work_11
    bra BattleGfxScriptWalkRound

; @routine C1:542D BattleGfxScriptWalkRoundToPoint
; WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
; HOW: The operand picks one of the ways to find a place. The command is two bytes long.
; WAITS: no.
; Entry: A's high byte, the offset of the command's first byte. Exit: A's high byte.
    %at($C1542D, $C154B2)
BattleGfxScriptWalkRoundToPoint:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.b #$02
    sta.b gfx_work_11

; @routine C1:5437 BattleGfxScriptWalkRound
; WHAT IT DOES: The common part of the commands that send a fighter to a place round what is in the
; way. The script stays at the command until he is there.
; HOW: The first time it finds the path and keeps the marked field for this fighter. After that, each
; time he has finished a step, it takes the next square of the path, and from the squares after it
; chooses among going straight and four ways of cutting the corner, which give the next step's
; movement and the way he looks. The walk ends at the last square before the goal. For the part that
; moves all targets, and for sprites, the command does nothing; it then goes on by the length kept
; from an earlier walk.
; WAITS: no.
; Entry: A's high byte; the goal and the command's length in the working places. Exit: A's high byte.
    %at($C15437, $C154BC)
BattleGfxScriptWalkRound:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L19
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L19
.L2:
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_1
    lda.w fighter_on_path,x
    bne .L4
    lda.w fighter_x,x
    sta.b gfx_work_1
    sta.w path_step_x,x
    lda.w fighter_y,x
    sta.w path_step_y,x
    sta.b gfx_work_1+1
    lda.w script_point_x
    sta.b gfx_work_2
    lda.w script_point_y
    sta.b gfx_work_2+1
    inc.w fighter_walks_begun,x
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_walk_length,x
    jsr.w BattleGfxFindPath
    lda.w anim_script_slot
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_1
    lda.w path_start_square
    sta.w path_square,x
    lda.b gfx_work_1
    asl a
    tax
    rep #$20
    lda.l path_map_offsets,x
    tay
    tdc
    tax
    sep #$20
.L3:
    lda.w taken_squares,x
    sta.w path_maps_or_message_map,y
    iny
    inx
    cpx.w #$0100
    bne .L3
    ldy.b gfx_work_1
    tdc
    sta.w path_turn,y
    sta.w path_step_count,y
    lda.b #$FF
    sta.w path_way_back,y
    sta.w path_step_countdown,y
    lda.b #$01
    sta.w fighter_on_path,y
    jmp.w .L20
.L4:
    ldx.b gfx_work_1
    lda.w path_step_countdown,x
    bmi .L5
    jmp.w .L17
.L5:
    lda.b #$07
    sta.w path_step_countdown,x
    lda.b gfx_work_1
    asl a
    tax
    rep #$21
    lda.l path_map_offsets,x
    adc.w #$7FFD
    tax
    ldy.w #$8AFD
    lda.w #$00FF
    mvn $7E,$7E
    tdc
    sep #$20
    ldx.b gfx_work_1
    lda.w path_square,x
    sta.b gfx_work_2
    lda.w path_way_back,x
    beq .L6
    clc
    lda.b gfx_work_2
    adc.b #$F0
    tay
    sty.b gfx_work_3
    lda.w path_map,y
    and.b #$E0
    cmp.b #$E0
    bne .L6
    tdc
    bra .L9
.L6:
    lda.w path_way_back,x
    cmp.b #$01
    beq .L7
    clc
    lda.b gfx_work_2
    adc.b #$10
    tay
    sty.b gfx_work_3
    lda.w path_map,y
    and.b #$E0
    cmp.b #$E0
    bne .L7
    lda.b #$01
    bra .L9
.L7:
    lda.w path_way_back,x
    cmp.b #$02
    beq .L8
    clc
    lda.b gfx_work_2
    adc.b #$FF
    tay
    sty.b gfx_work_3
    lda.w path_map,y
    and.b #$E0
    cmp.b #$E0
    bne .L8
    lda.b #$02
    bra .L9
.L8:
    clc
    lda.b gfx_work_2
    adc.b #$01
    tay
    sty.b gfx_work_3
    lda.b #$03
.L9:
    asl a
    asl a
    asl a
    sta.b gfx_work_3+1
    tax
    lda.w path_map,y
    cmp.b #$FF
    bne .L10
    jmp.w .L18
.L10:
    clc
    lda.b gfx_work_2
    adc.l turn_squares,x
    tay
    lda.w path_map,y
    cmp.b #$FF
    bne .L11
    jmp.w .L18
.L11:
    and.b #$E0
    cmp.b #$E0
    beq .L16
    clc
    lda.b gfx_work_2
    adc.l turn_squares+1,x
    tay
    lda.w path_map,y
    cmp.b #$FF
    beq .L18
    and.b #$E0
    cmp.b #$E0
    bne .L13
    sty.b gfx_work_4
    clc
    lda.b gfx_work_2
    adc.l needle_cut_corners+1,x
    tay
    lda.w path_map,y
    and.b #$E0
    beq .L12
    ldy.b gfx_work_4
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
    bra .L15
.L12:
    ldy.b gfx_work_4
    inc.b gfx_work_3+1
    bra .L15
.L13:
    clc
    lda.b gfx_work_2
    adc.l turn_squares+2,x
    tay
    lda.w path_map,y
    cmp.b #$FF
    beq .L18
    sty.b gfx_work_4
    clc
    lda.b gfx_work_2
    adc.l needle_cut_corners+2,x
    tay
    lda.w path_map,y
    and.b #$E0
    beq .L14
    ldy.b gfx_work_4
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
    bra .L15
.L14:
    ldy.b gfx_work_4
    inc.b gfx_work_3+1
    inc.b gfx_work_3+1
.L15:
    tya
    sta.b gfx_work_3
.L16:
    lda.b gfx_work_3+1
    tax
    ldy.b gfx_work_1
    lda.b gfx_work_3+1
    sta.w path_turn,y
    lda.l turn_way,x
    sta.w path_way_back,y
    lda.l turn_facing,x
    sta.w fighter_facing,y
    lda.b gfx_work_3
    sta.w path_square,y
.L17:
    bra .L20
.L18:
    ldx.b gfx_work_1
    stz.w fighter_on_path,x
.L19:
    ldx.w anim_script_slot
    lda.w script_part_walk_length,x
    jmp.w BattleGfxScriptAdvance
.L20:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
