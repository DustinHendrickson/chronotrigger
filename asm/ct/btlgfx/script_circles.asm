; Battle animation scripts: the commands that send a figure round a point, on a circle or on
; an ellipse half as high as it is wide.

; @routine C1:6CF3 BattleGfxScriptCirclePoint
; WHAT IT DOES: Animation command: the figure goes round a point on a circle. Operands: which
; point, distance and way round, first angle, how many quarter turns.
; HOW: Reads the operands, has the point worked out and goes on with what the circle commands
; share.
; WAITS: no; the script stays on the command until the figure has been round.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16CF3, $C16D78)
BattleGfxScriptCirclePoint:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_4
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_3
    lda.b gfx_work_4
    jsr.w BattleGfxScriptPoint
    lda.b #$05
    sta.b gfx_work_11

; @routine C1:6D10 BattleGfxScriptCircleMotion
; WHAT IT DOES: The circle commands: the motion is a true circle.
; HOW: Notes the kind of motion and goes on with what the circle and ellipse commands share.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C16D10, $C16D95)
BattleGfxScriptCircleMotion:
    lda.b #$03
    sta.b script_command_mode

; @routine C1:6D14 BattleGfxScriptGoRound
; WHAT IT DOES: The circle and ellipse commands: starts the figure off, and after that waits
; until it has been round.
; HOW: The first angle, the step (the figure's speed, taken as an angle) and the number of
; steps are worked out; the frame work does the rest and says when it is over. For the
; targets together it is counted, the frame after the start, how many have finished, and the
; script goes on when that is none: so in practice it goes on in the second frame, while they
; are still going round. The count is the wrong way about in the original.
; WAITS: no; the script itself stays on the command until the figure has been round.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16D14, $C16D99)
BattleGfxScriptGoRound:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L23
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L9
.L2:
    tax
    lda.w action_fighters,x
    tay
    lda.w fighter_moving,y
    beq .L3
    jmp.w .L7
.L3:
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L4
    lda.w fighter_heading,y
    sta.b gfx_work_2
.L4:
    lda.w script_point_x
    sta.w fighter_circle_x,y
    sta.w fighter_x,y
    lda.w script_point_y
    sta.w fighter_circle_y,y
    sta.w fighter_y,y
    lda.b gfx_work_1
    bmi .L5
    sec
    lda.b gfx_work_2
    sbc.w fighter_speed,y
    sta.w fighter_circle_angle,y
    lda.w fighter_speed,y
    sta.w fighter_circle_turn,y
    bra .L6
.L5:
    clc
    lda.b gfx_work_2
    adc.w fighter_speed,y
    sta.w fighter_circle_angle,y
    lda.w fighter_speed,y
    eor.b #$FF
    inc a
    sta.w fighter_circle_turn,y
.L6:
    lda.b gfx_work_1
    and.b #$7F
    sta.w fighter_circle_radius,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    lda.b script_command_mode
    sta.w fighter_motion,y
    tdc
    sta.w fighter_motion_over,y
    phy
    lda.b gfx_work_3
    sta.b byte_factor_2
    lda.b #$40
    sta.b byte_factor_1
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b dividend
    lda.w fighter_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    tya
    asl a
    tay
    lda.b division_quotient
    sta.w fighter_circle_steps,y
    lda.b division_quotient+1
    sta.w fighter_circle_steps+1,y
    ply
    lda.b #$01
    sta.w fighter_moving,y
    bra .L8
.L7:
    lda.w fighter_motion_over,y
    beq .L8
    tdc
    sta.w fighter_moving,y
    jmp.w .L30
.L8:
    jmp.w .L29
.L9:
    tdc
    tax
    stx.b gfx_work_4
.L10:
    ldx.b gfx_work_4
    lda.w action_targets,x
    bpl .L11
    jmp.w .L16
.L11:
    tay
    lda.w fighter_moving,y
    beq .L12
    jmp.w .L17
.L12:
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L13
    lda.w fighter_heading,y
    sta.b gfx_work_2
.L13:
    lda.w script_point_x
    sta.w fighter_circle_x,y
    sta.w fighter_x,y
    lda.w script_point_y
    sta.w fighter_circle_y,y
    sta.w fighter_y,y
    lda.b gfx_work_1
    bmi .L14
    sec
    lda.b gfx_work_2
    sbc.w fighter_speed,y
    sta.w fighter_circle_angle,y
    lda.w fighter_speed,y
    sta.w fighter_circle_turn,y
    bra .L15
.L14:
    clc
    lda.b gfx_work_2
    adc.w fighter_speed,y
    sta.w fighter_circle_angle,y
    lda.w fighter_speed,y
    eor.b #$FF
    inc a
    sta.w fighter_circle_turn,y
.L15:
    lda.b gfx_work_1
    and.b #$7F
    sta.w fighter_circle_radius,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    lda.b script_command_mode
    sta.w fighter_motion,y
    tdc
    sta.w fighter_motion_over,y
    phy
    lda.b gfx_work_3
    sta.b byte_factor_2
    lda.b #$40
    sta.b byte_factor_1
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b dividend
    lda.w fighter_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    tya
    asl a
    tay
    lda.b division_quotient
    sta.w fighter_circle_steps,y
    lda.b division_quotient+1
    sta.w fighter_circle_steps+1,y
    ply
    lda.b #$01
    sta.w fighter_moving,y
    inc.b gfx_work_4
    jmp.w .L10
.L16:
    bra .L21
.L17:
    tdc
    tax
    stx.b gfx_work_4
    stz.b gfx_work_3
.L18:
    ldx.b gfx_work_4
    lda.w action_targets,x
    bmi .L20
    tax
    lda.w fighter_motion_over,x
    beq .L19
    stz.w fighter_moving,x
    inc.b gfx_work_3
.L19:
    inc.b gfx_work_4
    bra .L18
.L20:
    lda.b gfx_work_3
    beq .L22
.L21:
    jmp.w .L29
.L22:
    jmp.w .L30
.L23:
    ldy.w script_sprite
    lda.w sprite_moving,y
    beq .L24
    jmp.w .L28
.L24:
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L25
    lda.w sprite_heading,y
    sta.b gfx_work_2
.L25:
    lda.w script_point_x
    sta.w sprite_circle_x,y
    lda.w script_point_y
    sta.w sprite_circle_y,y
    lda.b gfx_work_1
    bmi .L26
    sec
    lda.b gfx_work_2
    sbc.w sprite_speed,y
    sta.w sprite_circle_angle,y
    lda.w sprite_speed,y
    sta.w sprite_circle_turn,y
    bra .L27
.L26:
    clc
    lda.b gfx_work_2
    adc.w sprite_speed,y
    sta.w sprite_circle_angle,y
    lda.w sprite_speed,y
    eor.b #$FF
    inc a
    sta.w sprite_circle_turn,y
.L27:
    lda.b gfx_work_1
    and.b #$7F
    sta.w sprite_circle_radius,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    lda.b script_command_mode
    sta.w sprite_motion,y
    tdc
    sta.w sprite_motion_over,y
    phy
    lda.b gfx_work_3
    sta.b byte_factor_2
    lda.b #$40
    sta.b byte_factor_1
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b dividend
    lda.w sprite_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    tya
    asl a
    tay
    lda.b division_quotient
    sta.w sprite_circle_steps,y
    lda.b division_quotient+1
    sta.w sprite_circle_steps+1,y
    ply
    lda.b #$01
    sta.w sprite_moving,y
    bra .L29
.L28:
    ldx.w script_sprite
    lda.w sprite_motion_over,x
    beq .L29
    stz.w sprite_moving,x
    bra .L30
.L29:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L30:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:6F31 BattleGfxScriptCircleMemory
; WHAT IT DOES: Animation command: the figure goes round the remembered point on a circle.
; Operands: distance and way round, first angle, how many quarter turns.
; HOW: Reads the operands and goes on with what the circle commands share.
; WAITS: no; the script stays on the command until the figure has been round.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16F31, $C16FB6)
BattleGfxScriptCircleMemory:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_3
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$04
    sta.b gfx_work_11
    jmp.w BattleGfxScriptCircleMotion

; @routine C1:6F53 BattleGfxScriptEllipsePoint
; WHAT IT DOES: Animation command: the figure goes round a point on an ellipse. Operands:
; which point, distance and way round, first angle, how many quarter turns.
; HOW: Reads the operands, has the point worked out and goes on with what the circle and
; ellipse commands share.
; WAITS: no; the script stays on the command until the figure has been round.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16F53, $C16FD8)
BattleGfxScriptEllipsePoint:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_4
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_3
    lda.b gfx_work_4
    jsr.w BattleGfxScriptPoint
    lda.b #$05
    sta.b gfx_work_11
    sta.b script_command_mode
    jmp.w BattleGfxScriptGoRound

; @routine C1:6F75 BattleGfxScriptEllipseMemory
; WHAT IT DOES: Animation command: the figure goes round the remembered point on an ellipse.
; Operands: distance and way round, first angle, how many quarter turns.
; HOW: Reads the operands and goes on with what the circle and ellipse commands share.
; WAITS: no; the script stays on the command until the figure has been round.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16F75, $C16FFA)
BattleGfxScriptEllipseMemory:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_3
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$04
    sta.b gfx_work_11
    inc a
    sta.b script_command_mode
    jmp.w BattleGfxScriptGoRound
