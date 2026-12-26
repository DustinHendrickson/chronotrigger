; The animation scripts' commands that let a figure leap to a place in an arc.

; @routine C1:6299 BattleGfxScriptLeapPoint
; WHAT IT DOES: The script's command that lets a figure leap to a place named by its number, such as
; another fighter's.
; HOW: Sets the arc to go upwards and runs on into the next. A second command does the same with a
; leap of four times the steps.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C16299, $C1631E)
BattleGfxScriptLeapPoint:
    stz.b script_command_mode

; @routine C1:629B BattleGfxScriptLeapToPoint
; WHAT IT DOES: Reads the operands of the leaps to a numbered place.
; HOW: The first is how high, the second picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1629B, $C16320)
BattleGfxScriptLeapToPoint:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_7
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.b #$03
    sta.b gfx_work_11

; @routine C1:62AA BattleGfxScriptLeap
; WHAT IT DOES: The common part of the commands that let a figure leap to a place in an arc. The
; script stays at the command until the figure is there.
; HOW: The first time it works out the steps along the ground, as for a straight line, and the leap:
; the speed it begins to rise with, and half the way's length into it as what each step takes off. The
; frame's work does the rest. The two commands for a long leap work this out for a quarter of the way
; and then make four times the steps. For all targets the command does nothing and goes on by
; the length kept last.
; WAITS: no.
; Entry: A's high byte; height, place, direction of the arc and the command's length in the working
; places. Exit: A's high byte.
    %at($C162AA, $C1632F)
BattleGfxScriptLeap:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L15
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L14
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_moving,x
    beq .L3
    jmp.w .L12
.L3:
    stx.b gfx_work_1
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
    lda.w anim_script_command
    cmp.b #$9C
    beq .L4
    cmp.b #$9D
    bne .L5
.L4:
    jsr.w BattleGfxWayQuarter
.L5:
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWaySteps
    ldy.b gfx_work_1
    lda.b gfx_work_10
    bne .L6
    lda.b way_length_x
    sta.b dividend
    stz.b dividend+1
    bra .L7
.L6:
    lda.b way_length_y
    sta.b dividend
    stz.b dividend+1
.L7:
    lda.w fighter_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w fighter_leap_steps,y
    lda.w anim_script_command
    cmp.b #$9C
    beq .L8
    cmp.b #$9D
    bne .L9
.L8:
    lda.w fighter_leap_steps,y
    asl a
    asl a
    sta.w fighter_leap_steps,y
.L9:
    lda.b script_command_mode
    sta.w fighter_leap_downwards,y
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
    lda.b gfx_work_1
    asl a
    tax
    lda.b gfx_work_7
    sta.w fighter_leap_height,x
    stz.w fighter_leap_height+1,x
    cmp.b #$02
    bne .L10
    ldx.w #$7FFF
    bra .L11
.L10:
    ldx.w #$FFFF
.L11:
    stx.b dividend
    lda.b gfx_work_3
    sta.b division_divisor
    jsr.w BattleGfxDivide
    ldy.b gfx_work_1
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
    sta.w fighter_motion,y
    tdc
    sta.w fighter_motion_over,y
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
    lda.b division_quotient
    sta.w fighter_gravity,y
    lda.b dividend
    sta.w fighter_rise,x
    sta.w fighter_first_rise,y
    tdc
    stz.w fighter_rise+2,x
    sta.w fighter_moved_x,y
    sta.w fighter_moved_y,y
    stz.w fighter_height,x
    stz.w fighter_height+2,x
    sta.w fighter_falling,y
    sep #$20
    ply
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_move_length,x
    lda.b #$01
    sta.w fighter_moving,y
    jmp.w .L26
.L12:
    lda.w fighter_motion_over,x
    beq .L13
    stz.w fighter_moving,x
    jmp.w .L27
.L13:
    jmp.w .L26
.L14:
    jmp.w .L27
.L15:
    ldx.w script_sprite
    lda.w sprite_moving,x
    beq .L16
    jmp.w .L25
.L16:
    txa
    txy
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.b way_start_y
    sta.w sprite_from_y,y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    lda.w anim_script_command
    cmp.b #$9C
    beq .L17
    cmp.b #$9D
    bne .L18
.L17:
    jsr.w BattleGfxWayQuarter
.L18:
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWaySteps
    ldy.w script_sprite
    lda.b gfx_work_10
    bne .L19
    lda.b way_length_x
    sta.b dividend
    stz.b dividend+1
    bra .L20
.L19:
    lda.b way_length_y
    sta.b dividend
    stz.b dividend+1
.L20:
    lda.w sprite_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w sprite_leap_steps,y
    lda.w anim_script_command
    cmp.b #$9C
    beq .L21
    cmp.b #$9D
    bne .L22
.L21:
    lda.w sprite_leap_steps,y
    asl a
    asl a
    sta.w sprite_leap_steps,y
.L22:
    lda.b script_command_mode
    sta.w sprite_leap_downwards,y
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
    lda.w script_sprite
    asl a
    tax
    lda.b gfx_work_7
    sta.w sprite_leap_height,x
    stz.w sprite_leap_height+1,x
    cmp.b #$02
    bne .L23
    ldx.w #$7FFF
    bra .L24
.L23:
    ldx.w #$FFFF
.L24:
    stx.b dividend
    lda.b gfx_work_3
    sta.b division_divisor
    jsr.w BattleGfxDivide
    ldy.w script_sprite
    lda.b way_angle
    sta.w sprite_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.w script_point_x
    sta.w sprite_goal_x,y
    lda.w script_point_y
    sta.w sprite_goal_y,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    sta.w sprite_motion,y
    tdc
    sta.w sprite_motion_over,y
    phy
    tya
    asl a
    tay
    asl a
    tax
    rep #$20
    lda.w way_step_x
    sta.w sprite_step_x,y
    lda.w way_step_y
    sta.w sprite_step_y,y
    lda.b division_quotient
    sta.w sprite_gravity,y
    lda.b dividend
    sta.w sprite_rise,x
    sta.w sprite_first_rise,y
    tdc
    stz.w sprite_rise+2,x
    sta.w sprite_moved_x,y
    sta.w sprite_moved_y,y
    stz.w sprite_height,x
    stz.w sprite_height+2,x
    sta.w sprite_falling,y
    sep #$20
    ply
    ldx.w anim_script_slot
    lda.b gfx_work_11
    sta.w script_part_move_length,x
    lda.b #$01
    sta.w sprite_moving,y
    bra .L26
.L25:
    lda.w sprite_motion_over,x
    beq .L26
    stz.w sprite_moving,x
    bra .L27
.L26:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L27:
    ldx.w anim_script_slot
    lda.w script_part_move_length,x
    jmp.w BattleGfxScriptAdvance
