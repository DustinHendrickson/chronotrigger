; Paths round a middle, along an angle, and the shaking on the spot, for figures and for effect sprites.
; 
; An angle is a byte: 0 right, $40 down, $80 left, $C0 up. The way down is its sine times a size, the way
; across the sine a quarter turn further on. Scratch holds the mover's number and twice the number, and the
; size for the sums.

; @routine CF:F194 BattleGfxFigureFlyOut
; WHAT IT DOES: Moves a figure along an angle away from where it began, until it comes to the screen's edge
; or its frames are used up.
; HOW: The distance grows each frame by the figure's speed. The edge is the first and last sixteenth of the
; screen, the last but one downwards.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF194, $CFF194)
BattleGfxFigureFlyOut:
    ldx.b mover_now
    lda.w fighter_motion_over,x
    bne .L2
    lda.w fighter_y,x
    jsr.w BattleGfxScreenTile
    beq .L1
    cmp.b #$0E
    beq .L1
    lda.w fighter_x,x
    jsr.w BattleGfxScreenTile
    beq .L1
    cmp.b #$0F
    beq .L1
    dec.w fighter_steps_left,x
    beq .L1
    clc
    lda.w fighter_walked,x
    adc.w fighter_speed,x
    sta.w fighter_walked,x
    sta.b gfx_scratch_00
    lda.w fighter_walk_heading,x
    sta.w fighter_heading,x
    jsr.w BattleGfxPathSine
    sta.b mover_place
    ldx.b mover_now
    clc
    lda.w fighter_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place+1
    ldx.b mover_now
    clc
    lda.w fighter_from_y,x
    adc.b mover_place
    sta.w fighter_y,x
    clc
    lda.w fighter_from_x,x
    adc.b mover_place+1
    sta.w fighter_x,x
    bra .L2
.L1:
    lda.b #$01
    sta.w fighter_motion_over,x
.L2:
    rts

; @routine CF:F1F8 BattleGfxFigureCircle
; WHAT IT DOES: Moves a figure round a circle about its own place.
; HOW: The circle goes into the figure's offsets, so its place and its shadow stay. When the frames are used
; up it counts as arrived.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF1F8, $CFF1F8)
BattleGfxFigureCircle:
    ldy.b mover_now
    lda.w fighter_motion_over,y
    bne .L1
    lda.w fighter_circle_radius,y
    sta.b gfx_scratch_00
    clc
    lda.w fighter_circle_angle,y
    adc.w fighter_circle_turn,y
    sta.w fighter_circle_angle,y
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_y,y
    clc
    lda.w fighter_circle_angle,y
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_x,y
    ldx.b mover_word_offset
    sec
    lda.w fighter_circle_steps,x
    sbc.b #$01
    sta.w fighter_circle_steps,x
    lda.w fighter_circle_steps+1,x
    sbc.b #$00
    sta.w fighter_circle_steps+1,x
    ora.w fighter_circle_steps,x
    bne .L1
    tyx
    inc.w fighter_motion_over,x
.L1:
    rts

; @routine CF:F354 BattleGfxFigureOval
; WHAT IT DOES: Moves a figure round a flat circle about its own place, half as high as it is wide.
; HOW: As for the circle, with half the size for the way down.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF354, $CFF354)
BattleGfxFigureOval:
    ldy.b mover_now
    lda.w fighter_motion_over,y
    bne .L1
    lda.w fighter_circle_radius,y
    lsr a
    sta.b gfx_scratch_00
    clc
    lda.w fighter_circle_angle,y
    adc.w fighter_circle_turn,y
    sta.w fighter_circle_angle,y
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_y,y
    lda.w fighter_circle_radius,y
    sta.b gfx_scratch_00
    clc
    lda.w fighter_circle_angle,y
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_x,y
    ldx.b mover_word_offset
    sec
    lda.w fighter_circle_steps,x
    sbc.b #$01
    sta.w fighter_circle_steps,x
    lda.w fighter_circle_steps+1,x
    sbc.b #$00
    sta.w fighter_circle_steps+1,x
    ora.w fighter_circle_steps,x
    bne .L1
    tyx
    inc.w fighter_motion_over,x
.L1:
    rts

; @routine CF:F39F BattleGfxShake
; WHAT IT DOES: Shakes a figure on the spot, and with it the second part of an enemy that is made of two.
; HOW: The shake itself is the next routine's. When the first enemy shakes and is one of those pairs, its
; offsets are copied to the seventh enemy. The effects' table of paths names this routine too, but it always
; works on the figures' tables.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 when it moved out, else as
; it came.
    %at($CFF39F, $CFF39F)
BattleGfxShake:
    jsr.w BattleGfxShakeFigure
    lda.b mover_now
    cmp.b #$03
    bne .L1
    lda.w joined_enemy_mark
    beq .L1
    lda.w fighter_shift_x+3
    sta.w fighter_shift_x+9
    lda.w fighter_shift_y+3
    sta.w fighter_shift_y+9
.L1:
    rts

; @routine CF:F3BA BattleGfxShakeFigure
; WHAT IT DOES: Shakes one figure: out along an angle and back, over and over, until its time is up.
; HOW: One countdown is for the whole shake, another for the frames of each half. A flag turns over at each
; half. At the end the offsets are 0 and the figure is off its path.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 when it moved out, else as
; it came.
    %at($CFF3BA, $CFF3BA)
BattleGfxShakeFigure:
    ldx.b mover_now
    dec.w fighter_shake_frames,x
    bne .L1
    stz.w fighter_shift_x,x
    stz.w fighter_shift_y,x
    stz.w fighter_moving,x
    rts
.L1:
    dec.w fighter_shake_countdown,x
    beq .L2
    rts
.L2:
    lda.w fighter_shake_delay,x
    sta.w fighter_shake_countdown,x
    lda.w fighter_shake_width,x
    sta.b gfx_scratch_00
    lda.w fighter_shake_side,x
    eor.b #$01
    sta.w fighter_shake_side,x
    beq .L3
    stz.w fighter_shift_x,x
    stz.w fighter_shift_y,x
    rts
.L3:
    ldy.b mover_now
    lda.w fighter_heading,y
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_y,y
    clc
    lda.w fighter_heading,y
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.w fighter_shift_x,y
    rts

; @routine CF:F61F BattleGfxEffectFlyOut
; WHAT IT DOES: Moves an effect sprite along an angle away from where it began, until it comes to the
; screen's edge or its frames are used up.
; HOW: The same as for a figure, with places that are words.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF61F, $CFF61F)
BattleGfxEffectFlyOut:
    ldx.b mover_now
    ldy.b mover_word_offset
    lda.w sprite_motion_over,x
    bne .L2
    lda.w sprite_y,y
    jsr.w BattleGfxScreenTile
    beq .L1
    cmp.b #$0E
    beq .L1
    lda.w sprite_x,y
    jsr.w BattleGfxScreenTile
    beq .L1
    cmp.b #$0F
    beq .L1
    dec.w sprite_steps_left,x
    beq .L1
    clc
    lda.w sprite_walked,x
    adc.w sprite_speed,x
    sta.w sprite_walked,x
    sta.b gfx_scratch_00
    lda.w sprite_walk_heading,x
    sta.w sprite_heading,x
    jsr.w BattleGfxPathSine
    sta.b mover_place
    ldx.b mover_now
    clc
    lda.w sprite_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place+1
    ldy.b mover_now
    ldx.b mover_word_offset
    clc
    lda.w sprite_from_y,y
    adc.b mover_place
    sta.w sprite_y,x
    stz.w sprite_y+1,x
    clc
    lda.w sprite_from_x,y
    adc.b mover_place+1
    sta.w sprite_x,x
    stz.w sprite_x+1,x
    bra .L2
.L1:
    lda.b #$01
    sta.w sprite_motion_over,x
.L2:
    rts

; @routine CF:F68D BattleGfxEffectCircle
; WHAT IT DOES: Moves an effect sprite round a circle about a middle of its own.
; HOW: Turns its angle on and works out both ways. When the frames are used up it counts as arrived. Only the
; low bytes of its place are written.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF68D, $CFF68D)
BattleGfxEffectCircle:
    ldy.b mover_now
    lda.w sprite_motion_over,y
    bne .L1
    lda.w sprite_circle_radius,y
    sta.b gfx_scratch_00
    clc
    lda.w sprite_circle_angle,y
    adc.w sprite_circle_turn,y
    sta.w sprite_circle_angle,y
    jsr.w BattleGfxPathSine
    sta.b mover_place
    clc
    lda.w sprite_circle_angle,y
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place+1
    ldx.b mover_word_offset
    clc
    lda.w sprite_circle_x,y
    adc.b mover_place+1
    sta.w sprite_x,x
    clc
    lda.w sprite_circle_y,y
    adc.b mover_place
    sta.w sprite_y,x
    sec
    lda.w sprite_circle_steps,x
    sbc.b #$01
    sta.w sprite_circle_steps,x
    lda.w sprite_circle_steps+1,x
    sbc.b #$00
    sta.w sprite_circle_steps+1,x
    ora.w sprite_circle_steps,x
    bne .L1
    tyx
    inc.w sprite_motion_over,x
.L1:
    rts

; @routine CF:F7FC BattleGfxEffectOrbit
; WHAT IT DOES: Lets an effect sprite go round a figure on a flat circle: before the figure on the near half,
; behind it on the far half.
; HOW: The table of links between effects and figures has eleven bytes for each effect. The link to its
; figure gets the bit for before or for behind by the half turn the angle is in. The way down is half the way
; across.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF7FC, $CFF7FC)
BattleGfxEffectOrbit:
    lda.b mover_now
    tay
    sta.b gfx_scratch_00
    lda.w sprite_motion_over,y
    bne .L3
    lda.b #$0B
    sta.b wave_sine
    stz.b first_side_slope
    jsr.w BattleGfxPathMultiply
    clc
    lda.b wave_product
    adc.w sprite_order_fighter,y
    tax
    lda.w sprite_circle_angle,y
    cmp.b #$80
    bcs .L1
    lda.w sprite_order_marks,x
    and.b #$3F
    ora.b #$80
    bra .L2
.L1:
    lda.w sprite_order_marks,x
    and.b #$3F
    ora.b #$40
.L2:
    sta.w sprite_order_marks,x
    lda.w sprite_circle_radius,y
    lsr a
    sta.b gfx_scratch_00
    clc
    lda.w sprite_circle_angle,y
    adc.w sprite_circle_turn,y
    sta.w sprite_circle_angle,y
    jsr.w BattleGfxPathSine
    sta.b mover_place
    lda.w sprite_circle_radius,y
    sta.b gfx_scratch_00
    clc
    lda.w sprite_circle_angle,y
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_place+1
    ldx.b mover_word_offset
    clc
    lda.w sprite_circle_x,y
    adc.b mover_place+1
    sta.w sprite_x,x
    clc
    lda.w sprite_circle_y,y
    adc.b mover_place
    sta.w sprite_y,x
    sec
    lda.w sprite_circle_steps,x
    sbc.b #$01
    sta.w sprite_circle_steps,x
    lda.w sprite_circle_steps+1,x
    sbc.b #$00
    sta.w sprite_circle_steps+1,x
    ora.w sprite_circle_steps,x
    bne .L3
    tyx
    inc.w sprite_motion_over,x
.L3:
    rts
