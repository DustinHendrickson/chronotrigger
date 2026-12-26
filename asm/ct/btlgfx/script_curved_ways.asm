; The animation scripts' commands that send a figure to a place in a curve: it sets out in a direction
; of its own and turns a little with every step until it heads for the place.

; @routine C1:51EE BattleGfxScriptCurveTo
; WHAT IT DOES: The script's command that sends a figure to a given place in a curve.
; HOW: The first operand is the direction to set out in, the other two are the place. Runs on into the
; common part.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C151EE, $C15273)
BattleGfxScriptCurveTo:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_x
    iny
    lda.b [anim_script_pointer],y
    sta.w script_point_y
    lda.b #$04
    sta.b gfx_work_11
    bra BattleGfxScriptCurve

; @routine C1:5205 BattleGfxScriptCurveToMark
; WHAT IT DOES: The same, to the place the script has set aside.
; HOW: The operand is the direction to set out in.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15205, $C1528A)
BattleGfxScriptCurveToMark:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$02
    sta.b gfx_work_11
    bra BattleGfxScriptCurve

; @routine C1:521C BattleGfxScriptCurveToPoint
; WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
; HOW: The first operand is the direction, the second picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1521C, $C152A1)
BattleGfxScriptCurveToPoint:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.b #$03
    sta.b gfx_work_11

; @routine C1:522B BattleGfxScriptCurve
; WHAT IT DOES: The common part of the commands that send a figure somewhere in a curve. The script
; stays at the command until the figure is there.
; HOW: The first time it sets the motion going; the frame's work carries it on and says when it is
; over. Of all targets, those behind the first use the first one's direction when the command leaves
; it to the figures. When some of them have arrived before others, they are set going again, since
; their mark is taken back at once.
; WAITS: no.
; Entry: A's high byte; direction, place and the command's length in the working places.
; Exit: A's high byte.
    %at($C1522B, $C152B0)
BattleGfxScriptCurve:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L17
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L6
.L2:
    tax
    lda.w action_fighters,x
    tay
    lda.w fighter_moving,y
    bne .L4
    lda.w fighter_x,y
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L3
    lda.w fighter_heading,y
.L3:
    sta.w fighter_homing_angle,y
    sta.b gfx_work_2
    jsr.w BattleGfxShorterTurn
    sta.w fighter_homing_left,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    lda.b #$07
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    sta.w fighter_homing_straight,y
    lda.w script_point_x
    sta.w fighter_goal_x,y
    lda.w script_point_y
    sta.w fighter_goal_y,y
    lda.b #$01
    sta.w fighter_moving,y
    bra .L5
.L4:
    lda.w fighter_motion_over,y
    beq .L5
    tdc
    sta.w fighter_moving,y
    jmp.w .L22
.L5:
    jmp.w .L21
.L6:
    tdc
    tax
    stx.b gfx_work_1
.L7:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L9
    tay
    lda.w fighter_moving,y
    bne .L10
    lda.w fighter_x,y
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L8
    lda.w fighter_heading,y
.L8:
    sta.w fighter_homing_angle,y
    sta.b gfx_work_2
    jsr.w BattleGfxShorterTurn
    sta.w fighter_homing_left,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    lda.b #$07
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    sta.w fighter_homing_straight,y
    lda.w script_point_x
    sta.w fighter_goal_x,y
    lda.w script_point_y
    sta.w fighter_goal_y,y
    lda.b #$01
    sta.w fighter_moving,y
    inc.b gfx_work_1
    bra .L7
.L9:
    bra .L15
.L10:
    stz.b gfx_work_3
.L11:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L14
    tay
    lda.w fighter_motion_over,y
    beq .L12
    tdc
    sta.w fighter_moving,y
    bra .L13
.L12:
    inc.b gfx_work_3
.L13:
    inc.b gfx_work_1
    bra .L11
.L14:
    lda.b gfx_work_3
    beq .L16
.L15:
    jmp.w .L21
.L16:
    jmp.w .L22
.L17:
    ldy.w script_sprite
    lda.w sprite_moving,y
    beq .L18
    jmp.w .L20
.L18:
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    lda.w sprite_y,x
    sta.b way_start_y
    stz.w sprite_x+1,x
    stz.w sprite_y+1,x
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_2
    cmp.b #$FF
    bne .L19
    lda.w sprite_heading,y
.L19:
    sta.w sprite_homing_angle,y
    sta.b gfx_work_2
    jsr.w BattleGfxShorterTurn
    sta.w sprite_homing_left,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    lda.b #$07
    sta.w sprite_motion,y
    tdc
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    sta.w sprite_homing_straight,y
    lda.w script_point_x
    sta.w sprite_goal_x,y
    lda.w script_point_y
    sta.w sprite_goal_y,y
    lda.b #$01
    sta.w sprite_moving,y
    bra .L21
.L20:
    ldx.w script_sprite
    lda.w sprite_motion_over,x
    beq .L21
    stz.w sprite_moving,x
    bra .L22
.L21:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L22:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:53B0 BattleGfxShorterTurn
; WHAT IT DOES: Tells which way round is shorter from the direction a figure sets out in to the
; direction of its goal.
; HOW: Compares the quarters of the circle both are in: next to each other, the answer is clear;
; opposite, the exact angles decide.
; WAITS: no.
; Entry: the two angles in the working places. Exit: 0 to let the angle grow, 1 to let it shrink.
    %at($C153B0, $C15435)
BattleGfxShorterTurn:
    lda.b way_angle
    jsr.w BattleGfxOver64
    sta.b gfx_work_4
    lda.b gfx_work_2
    jsr.w BattleGfxOver64
    sta.b gfx_work_4+1
    cmp.b gfx_work_4
    bne .L1
    lda.b gfx_work_2
    cmp.b way_angle
    bcs .L7
    bra .L6
.L1:
    lda.b gfx_work_4+1
    bne .L2
    lda.b gfx_work_4
    dec a
    beq .L6
    dec a
    bne .L7
    bra .L5
.L2:
    dec a
    bne .L3
    lda.b gfx_work_4
    beq .L7
    dec a
    dec a
    beq .L6
    bra .L5
.L3:
    dec a
    bne .L4
    lda.b gfx_work_4
    beq .L5
    dec a
    beq .L7
    bra .L6
.L4:
    lda.b gfx_work_4
    beq .L6
    dec a
    beq .L5
    bra .L7
.L5:
    clc
    lda.b gfx_work_2
    adc.b #$80
    cmp.b way_angle
    bcc .L7
.L6:
    tdc
    bra .L8
.L7:
    lda.b #$01
.L8:
    rts
