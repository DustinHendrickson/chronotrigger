; The animation scripts' commands that move a figure in a straight line to a place.

; @routine C1:4FBF BattleGfxScriptGoTo
; WHAT IT DOES: The script's command that moves a figure in a straight line to a given place.
; HOW: The place is the two operands. Runs on into the common part.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14FBF, $C15044)
BattleGfxScriptGoTo:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_x
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_y
    lda.b #$03
    sta.b gfx_work_11
    bra BattleGfxScriptGo

; @routine C1:4FD1 BattleGfxScriptGoToMark
; WHAT IT DOES: The same, to the place the script has set aside.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C14FD1, $C15056)
BattleGfxScriptGoToMark:
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$01
    sta.b gfx_work_11
    bra BattleGfxScriptGo

; @routine C1:4FE3 BattleGfxScriptGoToPoint
; WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
; HOW: The operand picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14FE3, $C15068)
BattleGfxScriptGoToPoint:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.b #$02
    sta.b gfx_work_11

; @routine C1:4FED BattleGfxScriptGo
; WHAT IT DOES: The common part of the commands that move a figure in a straight line. The script
; stays at the command until the figure is there.
; HOW: The first time it sets the motion going, which the frame's work then carries on; after that it
; looks whether the motion is over. For all targets it only sets them going and moves on at once.
; WAITS: no.
; Entry: A's high byte; the place and the command's length in the working places. Exit: A's high byte.
    %at($C14FED, $C15072)
BattleGfxScriptGo:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L8
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L5
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_moving,x
    bne .L3
    jsr.w BattleGfxStartFighterLine
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_move_length,x
    jmp.w .L13
.L3:
    lda.w fighter_motion_over,x
    beq .L4
    stz.w fighter_moving,x
    jmp.w .L14
.L4:
    jmp.w .L13
.L5:
    tdc
    tax
    stx.b gfx_work_1
.L6:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L7
    tax
    jsr.w BattleGfxStartFighterLine
    inc.b gfx_work_1
    bra .L6
.L7:
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_move_length,x
    jmp.w .L14
.L8:
    ldx.w script_sprite
    lda.w sprite_moving,x
    beq .L9
    jmp.w .L12
.L9:
    txa
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    lda.w sprite_y,x
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWaySteps
    ldy.w script_sprite
    lda.b gfx_work_10
    bne .L10
    lda.b way_length_x
    sta.b dividend
    stz.b dividend+1
    bra .L11
.L10:
    lda.b way_length_y
    sta.b dividend
    stz.b dividend+1
.L11:
    lda.w sprite_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w sprite_line_steps,y
    lda.w way_step_x
    sta.b product_factor_word
    lda.w way_step_x+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_x
    lda.w way_step_y
    sta.b product_factor_word
    lda.w way_step_y+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_y
    ldy.w script_sprite
    lda.b way_angle
    sta.w sprite_walk_heading,y
    sta.w sprite_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.w script_point_x
    sta.w sprite_goal_x,y
    lda.w script_point_y
    sta.w sprite_goal_y,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    tdc
    sta.w sprite_motion,y
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.w sprite_from_y,y
    rep #$20
    lda.w way_step_x
    sta.w sprite_step_x,x
    lda.w way_step_y
    sta.w sprite_step_y,x
    tdc
    sta.w sprite_moved_x,x
    sta.w sprite_moved_y,x
    sep #$20
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_move_length,x
    lda.b #$01
    sta.w sprite_moving,y
    bra .L13
.L12:
    lda.w sprite_motion_over,x
    beq .L13
    stz.w sprite_moving,x
    bra .L14
.L13:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L14:
    ldx.w anim_script_slot
    lda.w script_part_move_length,x
    jmp.w BattleGfxScriptAdvance

; @routine C1:5135 BattleGfxStartFighterLine
; WHAT IT DOES: Sets a fighter going in a straight line to the place a command named, and turns him
; that way.
; HOW: The longer side of the way, divided by his speed, is the number of steps; the step across and
; the step down are kept with 8 bits after the point.
; WAITS: no.
; Entry: the fighter. Exit: A's high byte zero.
    %at($C15135, $C151BA)
BattleGfxStartFighterLine:
    stx.b gfx_work_4
    lda.w fighter_x,x
    sta.b way_start_x
    sta.w fighter_from_x,x
    lda.w fighter_y,x
    sta.b way_start_y
    sta.w fighter_from_y,x
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWaySteps
    ldy.b gfx_work_4
    lda.b gfx_work_10
    bne .L1
    lda.b way_length_x
    sta.b dividend
    stz.b dividend+1
    bra .L2
.L1:
    lda.b way_length_y
    sta.b dividend
    stz.b dividend+1
.L2:
    lda.w fighter_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w fighter_line_steps,y
    lda.w way_step_x
    sta.b product_factor_word
    lda.w way_step_x+1
    sta.b product_factor_word+1
    lda.w fighter_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_x
    lda.w way_step_y
    sta.b product_factor_word
    lda.w way_step_y+1
    sta.b product_factor_word+1
    lda.w fighter_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_y
    ldy.b gfx_work_4
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w script_point_x
    sta.w fighter_goal_x,y
    lda.w script_point_y
    sta.w fighter_goal_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    tdc
    sta.w fighter_motion_over,y
    sta.w fighter_motion,y
    phy
    tya
    asl a
    tay
    asl a
    tax
    rep #$20
    lda.w way_step_x
    sta.w fighter_step_x,y
    lda.w way_step_y
    sta.w fighter_step_y,y
    tdc
    sta.w fighter_moved_x,y
    sta.w fighter_moved_y,y
    sep #$20
    ply
    lda.b #$01
    sta.w fighter_moving,y
    rts
