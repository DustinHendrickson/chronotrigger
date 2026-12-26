; Paths in a straight line, with and without leaps on the way, for figures and for effect sprites.
; 
; A mover's way is a speed across and one down, added up each frame as 8.8 numbers; the whole parts are added
; to the place it started from. A leap is a height with a rising speed that gravity takes from. At the top it
; begins to fall, ever faster, and when the speed runs over it bounces with a speed of its own. The game
; takes twice the height, unless the mover asks for the single one.
; 
; Scratch holds the mover's number, twice and four times the number, and what the sums hand on.

; @routine CF:F03E BattleGfxFigureLine
; WHAT IT DOES: Moves a figure one frame along a straight line.
; HOW: When the frames of the way are used up it marks the figure as arrived.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF03E, $CFF03E)
BattleGfxFigureLine:
    ldx.b mover_now
    lda.w fighter_motion_over,x
    bne .L2
    lda.w fighter_line_steps,x
    beq .L1
    ldx.b mover_word_offset
    rep #$21
    lda.w fighter_step_x,x
    adc.w fighter_moved_x,x
    sta.w fighter_moved_x,x
    clc
    lda.w fighter_step_y,x
    adc.w fighter_moved_y,x
    sta.w fighter_moved_y,x
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w fighter_moved_x+1,y
    adc.w fighter_from_x,x
    sta.w fighter_x,x
    clc
    lda.w fighter_moved_y+1,y
    adc.w fighter_from_y,x
    sta.w fighter_y,x
    dec.w fighter_line_steps,x
    bne .L2
.L1:
    lda.b #$01
    sta.w fighter_motion_over,x
.L2:
    rts

; @routine CF:F087 BattleGfxFigureLeapLine
; WHAT IT DOES: Moves a figure one frame along a straight line while it leaps, upwards or downwards.
; HOW: The height becomes the figure's offset, so that its shadow stays on the ground. When the frames of the
; way are used up the offset is taken away and the figure marked as arrived.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF087, $CFF087)
BattleGfxFigureLeapLine:
    ldx.b mover_now
    lda.w fighter_motion_over,x
    beq .L1
    jmp.w .L13
.L1:
    lda.w fighter_leap_steps,x
    bne .L2
    jmp.w .L12
.L2:
    ldx.b mover_word_offset
    rep #$21
    lda.w fighter_step_x,x
    adc.w fighter_moved_x,x
    sta.w fighter_moved_x,x
    clc
    lda.w fighter_step_y,x
    adc.w fighter_moved_y,x
    sta.w fighter_moved_y,x
    tdc
    sep #$20
    ldx.b mover_now
    lda.w fighter_speed,x
    tax
    stx.b mover_place
    rep #$20
    ldy.b mover_long_offset
    ldx.b mover_word_offset
.L3:
    lda.w fighter_falling,x
    bne .L4
    sec
    lda.w fighter_rise,y
    sbc.w fighter_gravity,x
    sta.w fighter_rise,y
    bcs .L5
    tdc
    sta.w fighter_rise,y
    sta.w fighter_rise+2,y
    inc a
    sta.w fighter_falling,x
    bra .L5
.L4:
    clc
    lda.w fighter_rise,y
    adc.w fighter_gravity,x
    sta.w fighter_rise,y
    bcc .L5
    lda.w fighter_first_rise,x
    sta.w fighter_rise,y
    tdc
    sta.w fighter_rise+2,y
    sta.w fighter_falling,x
.L5:
    lda.w fighter_falling,x
    bne .L6
    clc
    lda.w fighter_rise,y
    adc.w fighter_height,y
    sta.w fighter_height,y
    lda.w fighter_rise+2,y
    adc.w fighter_height+2,y
    sta.w fighter_height+2,y
    bra .L7
.L6:
    sec
    lda.w fighter_height,y
    sbc.w fighter_rise,y
    sta.w fighter_height,y
    lda.w fighter_height+2,y
    sbc.w fighter_rise+2,y
    sta.w fighter_height+2,y
.L7:
    dec.b mover_place
    bne .L3
    lda.w fighter_height+2,y
    sta.b wave_product
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w fighter_moved_x+1,y
    adc.w fighter_from_x,x
    sta.w fighter_x,x
    clc
    lda.w fighter_moved_y+1,y
    adc.w fighter_from_y,x
    sta.w fighter_y,x
    lda.w fighter_leap_downwards,x
    bne .L9
    lda.w fighter_leap_height,y
    beq .L8
    sec
    lda.b #$00
    sbc.b wave_product
    sta.w fighter_shift_y,x
    bra .L11
.L8:
    sec
    lda.b #$00
    sbc.b wave_product
    sec
    sbc.b wave_product
    sta.w fighter_shift_y,x
    bra .L11
.L9:
    lda.w fighter_leap_height,y
    beq .L10
    clc
    lda.b #$00
    adc.b wave_product
    sta.w fighter_shift_y,x
    bra .L11
.L10:
    clc
    lda.b #$00
    adc.b wave_product
    clc
    adc.b wave_product
    sta.w fighter_shift_y,x
.L11:
    ldx.b mover_now
    dec.w fighter_leap_steps,x
    bne .L13
.L12:
    stz.w fighter_shift_y,x
    lda.b #$01
    sta.w fighter_motion_over,x
.L13:
    rts

; @routine CF:F23D BattleGfxFigureLeapTo
; WHAT IT DOES: Lets a figure leap onto its goal, bounce there and come down on it.
; HOW: Four steps of the leap a frame. While falling it looks whether the goal is near: first within 16
; points and between 1 and 24 up, which counts as arrived once and starts the second stage, then exactly on
; it. The top of each leap counts as arrived too. The single height is worked out when asked for, but the
; double one is always stored over it: a jump is missing in the original.
; WAITS: no.
; Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF23D, $CFF23D)
BattleGfxFigureLeapTo:
    ldx.b mover_word_offset
    lda.w fighter_falling,x
    beq .L2
    ldx.b mover_now
    lda.w fighter_x,x
    sta.b mover_place
    lda.w fighter_y,x
    sta.b mover_place+1
    lda.w fighter_goal_x,x
    sta.b mover_goal
    lda.w fighter_goal_y,x
    sta.b mover_goal+1
    lda.w fighter_leap_part,x
    bne .L1
    lda.b #$10
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L2
    lda.w fighter_shift_y,x
    cmp.b #$E8
    bcc .L2
    inc.w fighter_motion_over,x
    inc.w fighter_leap_part,x
    rts
.L1:
    lda.b #$01
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L2
    inc.w fighter_motion_over,x
    rts
.L2:
    ldx.b mover_word_offset
    rep #$21
    lda.w fighter_step_x,x
    adc.w fighter_moved_x,x
    sta.w fighter_moved_x,x
    clc
    lda.w fighter_step_y,x
    adc.w fighter_moved_y,x
    sta.w fighter_moved_y,x
    tdc
    sep #$20
    ldx.w #$0004
    stx.b mover_place
    rep #$20
    ldy.b mover_long_offset
    ldx.b mover_word_offset
.L3:
    lda.w fighter_falling,x
    bne .L4
    sec
    lda.w fighter_rise,y
    sbc.w fighter_gravity,x
    sta.w fighter_rise,y
    bcs .L5
    tdc
    sta.w fighter_rise,y
    sta.w fighter_rise+2,y
    inc a
    sta.w fighter_falling,x
    phx
    ldx.b mover_now
    inc.w fighter_motion_over,x
    plx
    bra .L5
.L4:
    clc
    lda.w fighter_rise,y
    adc.w fighter_gravity,x
    sta.w fighter_rise,y
    bcc .L5
    lda.w fighter_first_rise,x
    sta.w fighter_rise,y
    tdc
    sta.w fighter_rise+2,y
    sta.w fighter_falling,x
.L5:
    lda.w fighter_falling,x
    bne .L6
    clc
    lda.w fighter_rise,y
    adc.w fighter_height,y
    sta.w fighter_height,y
    lda.w fighter_rise+2,y
    adc.w fighter_height+2,y
    sta.w fighter_height+2,y
    bra .L7
.L6:
    sec
    lda.w fighter_height,y
    sbc.w fighter_rise,y
    sta.w fighter_height,y
    lda.w fighter_height+2,y
    sbc.w fighter_rise+2,y
    sta.w fighter_height+2,y
.L7:
    dec.b mover_place
    bne .L3
    lda.w fighter_height+2,y
    sta.b wave_product
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w fighter_moved_x+1,y
    adc.w fighter_from_x,x
    sta.w fighter_x,x
    clc
    lda.w fighter_moved_y+1,y
    adc.w fighter_from_y,x
    sta.w fighter_y,x
    lda.w fighter_leap_height,y
    beq .L8
    sec
    lda.b #$00
    sbc.b wave_product
    sta.w fighter_shift_y,x
.L8:
    sec
    lda.b #$00
    sbc.b wave_product
    sec
    sbc.b wave_product
    sta.w fighter_shift_y,x
    rts

; @routine CF:F4B2 BattleGfxEffectLine
; WHAT IT DOES: Moves an effect sprite one frame along a straight line.
; HOW: When the frames of the way are used up it marks the effect as arrived.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF4B2, $CFF4B2)
BattleGfxEffectLine:
    ldx.b mover_now
    lda.w sprite_motion_over,x
    bne .L2
    lda.w sprite_line_steps,x
    beq .L1
    ldx.b mover_word_offset
    rep #$21
    lda.w sprite_step_x,x
    adc.w sprite_moved_x,x
    sta.w sprite_moved_x,x
    clc
    lda.w sprite_step_y,x
    adc.w sprite_moved_y,x
    sta.w sprite_moved_y,x
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w sprite_moved_x+1,y
    adc.w sprite_from_x,x
    sta.w sprite_x,y
    tdc
    sta.w sprite_x+1,y
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    sta.w sprite_y,y
    tdc
    sta.w sprite_y+1,y
    dec.w sprite_line_steps,x
    bne .L2
.L1:
    lda.b #$01
    sta.w sprite_motion_over,x
.L2:
    rts

; @routine CF:F503 BattleGfxEffectLeapLine
; WHAT IT DOES: Moves an effect sprite one frame along a straight line while it leaps, upwards or downwards.
; HOW: An effect has no shadow, so the height goes right into its place. When the frames of the way are used
; up it is marked as arrived.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF503, $CFF503)
BattleGfxEffectLeapLine:
    ldx.b mover_now
    lda.w sprite_motion_over,x
    beq .L1
    jmp.w .L13
.L1:
    lda.w sprite_leap_steps,x
    bne .L2
    jmp.w .L12
.L2:
    ldx.b mover_word_offset
    rep #$21
    lda.w sprite_step_x,x
    adc.w sprite_moved_x,x
    sta.w sprite_moved_x,x
    clc
    lda.w sprite_step_y,x
    adc.w sprite_moved_y,x
    sta.w sprite_moved_y,x
    tdc
    sep #$20
    ldx.b mover_now
    lda.w sprite_speed,x
    tax
    stx.b mover_place
    rep #$20
    ldx.b mover_word_offset
    ldy.b mover_long_offset
.L3:
    lda.w sprite_falling,x
    bne .L4
    sec
    lda.w sprite_rise,y
    sbc.w sprite_gravity,x
    sta.w sprite_rise,y
    bcs .L5
    tdc
    sta.w sprite_rise,y
    sta.w sprite_rise+2,y
    inc a
    sta.w sprite_falling,x
    bra .L5
.L4:
    clc
    lda.w sprite_rise,y
    adc.w sprite_gravity,x
    sta.w sprite_rise,y
    bcc .L5
    lda.w sprite_first_rise,x
    sta.w sprite_rise,y
    tdc
    sta.w sprite_rise+2,y
    sta.w sprite_falling,x
.L5:
    lda.w sprite_falling,x
    bne .L6
    clc
    lda.w sprite_rise,y
    adc.w sprite_height,y
    sta.w sprite_height,y
    lda.w sprite_rise+2,y
    adc.w sprite_height+2,y
    sta.w sprite_height+2,y
    bra .L7
.L6:
    sec
    lda.w sprite_height,y
    sbc.w sprite_rise,y
    sta.w sprite_height,y
    lda.w sprite_height+2,y
    sbc.w sprite_rise+2,y
    sta.w sprite_height+2,y
.L7:
    dec.b mover_place
    bne .L3
    lda.w sprite_height+2,y
    sta.b wave_product
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w sprite_moved_x+1,y
    adc.w sprite_from_x,x
    sta.w sprite_x,y
    tdc
    sta.w sprite_x+1,y
    lda.w sprite_leap_downwards,x
    bne .L9
    lda.w sprite_leap_height,y
    beq .L8
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    sec
    sbc.b wave_product
    sta.w sprite_y,y
    bra .L11
.L8:
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    sec
    sbc.b wave_product
    sec
    sbc.b wave_product
    sta.w sprite_y,y
    bra .L11
.L9:
    lda.w sprite_leap_height,y
    beq .L10
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    clc
    adc.b wave_product
    sta.w sprite_y,y
    bra .L11
.L10:
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    clc
    adc.b wave_product
    clc
    adc.b wave_product
    sta.w sprite_y,y
.L11:
    tdc
    sta.w sprite_y+1,y
    ldx.b mover_now
    dec.w sprite_leap_steps,x
    bne .L13
.L12:
    lda.b #$01
    sta.w sprite_motion_over,x
.L13:
    rts

; @routine CF:F6E2 BattleGfxEffectLeapTo
; WHAT IT DOES: Lets an effect sprite leap onto its goal, bounce there and come down on it.
; HOW: Four steps of the leap a frame. While falling it looks whether the goal is near: first within 24
; points, which counts as arrived once and starts the second stage, then exactly on it. The top of each leap
; counts as arrived too.
; WAITS: no.
; Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
; came.
    %at($CFF6E2, $CFF6E2)
BattleGfxEffectLeapTo:
    ldy.b mover_word_offset
    lda.w sprite_falling,y
    beq .L2
    ldx.b mover_now
    lda.w sprite_x,y
    sta.b mover_place
    lda.w sprite_y,y
    sta.b mover_place+1
    lda.w sprite_goal_x,x
    sta.b mover_goal
    lda.w sprite_goal_y,x
    sta.b mover_goal+1
    lda.w sprite_leap_part,x
    bne .L1
    lda.b #$18
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L2
    inc.w sprite_motion_over,x
    inc.w sprite_leap_part,x
    rts
.L1:
    lda.b #$01
    sta.b mover_near_limit
    jsr.w BattleGfxIsNear
    lda.b mover_near_goal
    beq .L2
    inc.w sprite_motion_over,x
    rts
.L2:
    ldx.b mover_word_offset
    rep #$21
    lda.w sprite_step_x,x
    adc.w sprite_moved_x,x
    sta.w sprite_moved_x,x
    clc
    lda.w sprite_step_y,x
    adc.w sprite_moved_y,x
    sta.w sprite_moved_y,x
    tdc
    sep #$20
    ldx.w #$0004
    stx.b mover_place
    rep #$20
    ldx.b mover_word_offset
    ldy.b mover_long_offset
.L3:
    lda.w sprite_falling,x
    bne .L4
    sec
    lda.w sprite_rise,y
    sbc.w sprite_gravity,x
    sta.w sprite_rise,y
    bcs .L5
    tdc
    sta.w sprite_rise,y
    sta.w sprite_rise+2,y
    inc a
    sta.w sprite_falling,x
    phx
    ldx.b mover_now
    inc.w sprite_motion_over,x
    plx
    bra .L5
.L4:
    clc
    lda.w sprite_rise,y
    adc.w sprite_gravity,x
    sta.w sprite_rise,y
    bcc .L5
    lda.w sprite_first_rise,x
    sta.w sprite_rise,y
    tdc
    sta.w sprite_rise+2,y
    sta.w sprite_falling,x
.L5:
    lda.w sprite_falling,x
    bne .L6
    clc
    lda.w sprite_rise,y
    adc.w sprite_height,y
    sta.w sprite_height,y
    lda.w sprite_rise+2,y
    adc.w sprite_height+2,y
    sta.w sprite_height+2,y
    bra .L7
.L6:
    sec
    lda.w sprite_height,y
    sbc.w sprite_rise,y
    sta.w sprite_height,y
    lda.w sprite_height+2,y
    sbc.w sprite_rise+2,y
    sta.w sprite_height+2,y
.L7:
    dec.b mover_place
    bne .L3
    lda.w sprite_height+2,y
    sta.b wave_product
    tdc
    sep #$20
    ldx.b mover_now
    ldy.b mover_word_offset
    clc
    lda.w sprite_moved_x+1,y
    adc.w sprite_from_x,x
    sta.w sprite_x,y
    tdc
    sta.w sprite_x+1,y
    lda.w sprite_leap_height,y
    beq .L8
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    sec
    sbc.b wave_product
    sta.w sprite_y,y
    bra .L9
.L8:
    clc
    lda.w sprite_moved_y+1,y
    adc.w sprite_from_y,x
    sec
    sbc.b wave_product
    sec
    sbc.b wave_product
    sta.w sprite_y,y
.L9:
    tdc
    sta.w sprite_y+1,y
    rts
