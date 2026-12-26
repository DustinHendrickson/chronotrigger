; Who moves along a path this frame, and by which kind of path; and the enemies' own walking between actions.
; 
; Paths come in pairs of tables with nineteen places: the eleven figures first, then the eight effect
; sprites.

; @routine CF:EFAF BattleGfxStepPaths
; WHAT IT DOES: Moves every figure and every effect sprite that is on a path. Between actions it lets the
; enemies walk instead, unless they are held.
; HOW: Each mover has a countdown, for slow paths, and a kind of path that picks the routine. Figures first,
; then effects, each from the last to the first.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 once anything moved, else as it came.
    %at($CFEFAF, $CFEFAF)
BattleGfxStepPaths:
    lda.w action_playing
    bne .L2
    lda.w enemy_walks_held
    beq .L1
    rts
.L1:
    jmp.w BattleGfxWalkEnemies
.L2:
    ldx.w #$000A
    stx.b mover_now
.L3:
    ldx.b mover_now
    lda.w fighter_moving,x
    beq .L4
    dec.w fighter_step_countdown,x
    bne .L4
    lda.w fighter_step_delay,x
    sta.w fighter_step_countdown,x
    rep #$20
    lda.b mover_now
    asl a
    sta.b mover_word_offset
    asl a
    sta.b mover_long_offset
    tdc
    sep #$20
    lda.w fighter_motion,x
    asl a
    tax
    jsr.w (BattleGfxFigurePath,x)
.L4:
    dec.b mover_now
    bpl .L3
    ldx.w #$0007
    stx.b mover_now
.L5:
    ldx.b mover_now
    lda.w sprite_moving,x
    beq .L6
    dec.w sprite_step_countdown,x
    bne .L6
    lda.w sprite_step_delay,x
    sta.w sprite_step_countdown,x
    rep #$20
    lda.b mover_now
    asl a
    sta.b mover_word_offset
    asl a
    sta.b mover_long_offset
    tdc
    sep #$20
    lda.w sprite_motion,x
    asl a
    tax
    jsr.w (BattleGfxEffectPath,x)
.L6:
    dec.b mover_now
    bpl .L5
    rts

; @routine CF:F978 BattleGfxWalkEnemies
; WHAT IT DOES: Lets the enemies that are walking between actions take their next step.
; HOW: A walk is eight points long, along an angle from where it began. Each enemy's countdown says how often
; it steps and another number how far. After the eighth point the walk is over.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 once anything moved, else as it came.
    %at($CFF978, $CFF978)
BattleGfxWalkEnemies:
    ldx.w #$0007
    stx.b mover_now
.L1:
    ldx.b mover_now
    lda.w enemy_walks,x
    beq .L3
    dec.w enemy_step_countdowns,x
    bne .L3
    lda.w enemy_usual_delay,x
    sta.w enemy_step_countdowns,x
    clc
    lda.w enemy_step_distance,x
    adc.w enemy_usual_speed,x
    sta.w enemy_step_distance,x
    sta.b gfx_scratch_00
    cmp.b #$08
    bne .L2
    stz.w enemy_walks,x
    stz.w enemy_step_distance,x
.L2:
    lda.w enemy_heading,x
    jsr.w BattleGfxPathSine
    sta.b mover_word_offset
    ldx.b mover_now
    clc
    lda.w enemy_heading,x
    adc.b #$40
    jsr.w BattleGfxPathSine
    sta.b mover_word_offset+1
    ldx.b mover_now
    clc
    lda.w enemy_walk_start_y,x
    adc.b mover_word_offset
    sta.w fighter_y+3,x
    clc
    lda.w enemy_walk_start_x,x
    adc.b mover_word_offset+1
    sta.w fighter_x+3,x
.L3:
    dec.b mover_now
    bpl .L1
    rts

; The jump table of BattleGfxStepPaths.
    %at($CFF01E, $CFF01E)
BattleGfxFigurePath:
    dw lo16(BattleGfxFigureLine)
    dw lo16(BattleGfxFigureLeapLine)
    dw lo16(BattleGfxFigureFlyOut)
    dw lo16(BattleGfxFigureCircle)
    dw lo16(BattleGfxFigureLeapTo)
    dw lo16(BattleGfxFigureOval)
    dw lo16(BattleGfxShake)
    dw lo16(BattleGfxFigureHoming)

; The jump table of BattleGfxStepPaths.
    %at($CFF02E, $CFF02E)
BattleGfxEffectPath:
    dw lo16(BattleGfxEffectLine)
    dw lo16(BattleGfxEffectLeapLine)
    dw lo16(BattleGfxEffectFlyOut)
    dw lo16(BattleGfxEffectCircle)
    dw lo16(BattleGfxEffectLeapTo)
    dw lo16(BattleGfxEffectOrbit)
    dw lo16(BattleGfxShake)
    dw lo16(BattleGfxEffectHoming)
