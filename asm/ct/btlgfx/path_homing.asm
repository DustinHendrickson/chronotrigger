; Paths that home in on a goal: each frame the mover turns a little towards it and goes on by its speed.
; 
; Scratch holds the mover's number and twice the number. An angle is a byte: 0 right, $40 down, $80 left, $C0
; up.

; @routine CF:F405 BattleGfxFigureHoming
; WHAT IT DOES: Lets a figure run at a goal, turning towards it as it goes, and turns its picture the way it
; heads.
; HOW: Within 16 points of the goal it counts as arrived. The speed is also the number of angle steps it can
; turn in a frame.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF405, $CFF405)
BattleGfxFigureHoming:
    ldx.b mover_now
    lda.w fighter_x,x
    sta.b mover_place
    sta.w heading_from
    lda.w fighter_y,x
    sta.b mover_place+1
    sta.w heading_from+1
    lda.w fighter_goal_x,x
    sta.b mover_goal
    sta.w heading_goal
    lda.w fighter_goal_y,x
    sta.b mover_goal+1
    sta.w heading_goal+1
    lda.b #$10
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L1
    inc.w fighter_motion_over,x
    rts
.L1:
    jsr.w BattleGfxHeadingTo
    ldx.b mover_now
    lda.w fighter_speed,x
    sta.b gfx_scratch_00
    tay
    lda.w fighter_homing_straight,x
    beq .L2
    lda.w heading_angle
    bra .L7
.L2:
    lda.w fighter_homing_angle,x
    cmp.w heading_angle
    beq .L7
    lda.w fighter_homing_left,x
    bne .L4
    lda.w fighter_homing_angle,x
.L3:
    clc
    adc.b #$01
    cmp.w heading_angle
    beq .L6
    dey
    bne .L3
    bra .L7
.L4:
    lda.w fighter_homing_angle,x
.L5:
    sec
    sbc.b #$01
    cmp.w heading_angle
    beq .L6
    dey
    bne .L5
    bra .L7
.L6:
    inc.w fighter_homing_straight,x
.L7:
    sta.w fighter_homing_angle,x
    tax
    lda.l facing_of_angle,x
    ldx.b mover_now
    sta.w fighter_facing,x
    lda.w fighter_homing_angle,x
    jsr.w BattleGfxPathSine
    sta.b mover_place
    ldx.b mover_now
    clc
    lda.w fighter_homing_angle,x
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place+1
    ldx.b mover_now
    clc
    lda.w fighter_y,x
    adc.b mover_place
    sta.w fighter_y,x
    clc
    lda.w fighter_x,x
    adc.b mover_place+1
    sta.w fighter_x,x
    rts

; @routine CF:F884 BattleGfxEffectHoming
; WHAT IT DOES: Lets an effect sprite fly at a goal, turning towards it as it goes, and turns its picture the
; way it heads.
; HOW: The same as for a figure, with places that are words, so that it can come in from outside the screen.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came or 0.
    %at($CFF884, $CFF884)
BattleGfxEffectHoming:
    ldx.b mover_now
    ldy.b mover_word_offset
    lda.w sprite_x+1,y
    bpl .L1
    tdc
    bra .L2
.L1:
    lda.w sprite_x,y
.L2:
    sta.b mover_place
    sta.w heading_from
    lda.w sprite_y+1,y
    bpl .L3
    tdc
    bra .L4
.L3:
    lda.w sprite_y,y
.L4:
    sta.b mover_place+1
    sta.w heading_from+1
    lda.w sprite_goal_x,x
    sta.b mover_goal
    sta.w heading_goal
    lda.w sprite_goal_y,x
    sta.b mover_goal+1
    sta.w heading_goal+1
    lda.b #$10
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L5
    inc.w sprite_motion_over,x
    rts
.L5:
    jsr.w BattleGfxHeadingTo
    ldx.b mover_now
    lda.w sprite_speed,x
    sta.b gfx_scratch_00
    tay
    lda.w sprite_homing_straight,x
    beq .L6
    lda.w heading_angle
    bra .L11
.L6:
    lda.w sprite_homing_angle,x
    cmp.w heading_angle
    beq .L11
    lda.w sprite_homing_left,x
    bne .L8
    lda.w sprite_homing_angle,x
.L7:
    clc
    adc.b #$01
    cmp.w heading_angle
    beq .L10
    dey
    bne .L7
    bra .L11
.L8:
    lda.w sprite_homing_angle,x
.L9:
    sec
    sbc.b #$01
    cmp.w heading_angle
    beq .L10
    dey
    bne .L9
    bra .L11
.L10:
    inc.w sprite_homing_straight,x
.L11:
    sta.w sprite_homing_angle,x
    tax
    lda.l facing_of_angle,x
    ldx.b mover_now
    sta.w sprite_facing,x
    stz.b mover_long_offset+1
    stz.b mover_place+1
    lda.w sprite_homing_angle,x
    jsr.w BattleGfxPathSine
    sta.b mover_long_offset
    bpl .L12
    lda.b #$FF
    sta.b mover_long_offset+1
.L12:
    ldx.b mover_now
    clc
    lda.w sprite_homing_angle,x
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place
    bpl .L13
    lda.b #$FF
    sta.b mover_place+1
.L13:
    ldx.b mover_word_offset
    rep #$21
    lda.w sprite_y,x
    adc.b mover_long_offset
    sta.w sprite_y,x
    clc
    lda.w sprite_x,x
    adc.b mover_place
    sta.w sprite_x,x
    tdc
    sep #$20
    rts
