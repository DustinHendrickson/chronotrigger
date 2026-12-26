; Full-screen effects of battle, script opcodes: beams that go from one point of the action to
; another, and lines that turn about the middle of the screen.
; 
; The points of the action are kept in pairs of four bytes: where a beam starts, across and down, and
; where it ends. The animation scripts of the attack fill them.

; @routine CD:1937 BattleGfxScreenConeToTarget
; WHAT IT DOES: Screen script opcode: draws a cone from one point of the action that widens towards
; another.
; HOW: Operands: a number that is read and not used, the pair of points. The width is one of the
; shared variables, and it is laid across the direction of the second pair, whichever pair is drawn.
; It is drawn as the first of the two triangles.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1937, $CD1937)
BattleGfxScreenConeToTarget:
    ldx.w #$0004
    jsr.w BattleGfxPointDirection
    lda.w script_variables+14
    tay
    lda.w beam_angle
    sec
    sbc.b #$40
    sta.b screen_scratch
    clc
    adc.b #$80
    sta.b screen_scratch+2
    sep #$10
    lda.b screen_scratch
    jsr.w BattleGfxEffectCosineTimes
    sta.b screen_scratch+4
    lda.b screen_scratch
    jsr.w BattleGfxEffectSineTimes
    sta.b screen_scratch+6
    lda.b screen_scratch+2
    jsr.w BattleGfxEffectCosineTimes
    sta.b screen_scratch
    lda.b screen_scratch+2
    jsr.w BattleGfxEffectSineTimes
    sta.b screen_scratch+2
    ldy.b #$01
    lda.b [screen_script_pointer],y
    asl a
    asl a
    tay
    lda.b [screen_script_pointer]
    tax
    lda.w action_points+2,y
    clc
    adc.b screen_scratch+4
    sta.b corner_scratch
    lda.w action_points+3,y
    clc
    adc.b screen_scratch+6
    sta.b corner_scratch+1
    lda.w action_points+2,y
    clc
    adc.b screen_scratch
    sta.b corner_scratch+2
    lda.w action_points+3,y
    clc
    adc.b screen_scratch+2
    sta.b corner_scratch+3
    lda.w action_points,y
    sta.b corner_scratch+4
    lda.w action_points+1,y
    sta.b corner_scratch+5
    rep #$10
    stz.w window_number
    stz.w corner_scratch_clear
    jsr.w BattleGfxDrawTriangleCorners
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:19B1 BattleGfxScreenBeamBetweenPoints
; WHAT IT DOES: Screen script opcode: draws a beam of even width between a pair of points.
; HOW: Operands: which of the two windows, the pair. The pair is kept on the screen, its direction
; worked out, and the beam drawn.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD19B1, $CD19B1)
BattleGfxScreenBeamBetweenPoints:
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    asl a
    asl a
    tax
    jsr.w BattleGfxKeepPairOnScreen
    jsr.w BattleGfxPairDirection
    jmp.w BattleGfxDrawBeam

; @routine CD:1B1F BattleGfxPointDirection
; WHAT IT DOES: Keeps the first pair of points on the screen, and works out the direction between the
; points of the pair that is asked for.
; HOW: Runs on into the second half. It also has an opcode of its own; then the opcode's index in the
; table of routines is taken for the pair, and the direction is worked out from bytes far behind the
; points.
; WAITS: no.
; Entry: four times the pair's number. Exit: the accumulator, of which only the high byte counts.
    %at($CD1B1F, $CD1B1F)
BattleGfxPointDirection:
    jsr.w BattleGfxKeepFirstPairOnScreen

; @routine CD:1B22 BattleGfxPairDirection
; WHAT IT DOES: Works out the direction from the first to the second point of a pair.
; HOW: Hands the two points to the routine for an angle between two points and keeps the result.
; WAITS: no.
; Entry: four times the pair's number. Exit: the accumulator, of which only the high byte counts.
    %at($CD1B22, $CD1B22)
BattleGfxPairDirection:
    phx
    lda.w action_points,x
    sta.b factor_or_from_point_x
    lda.w action_points+1,x
    sta.b from_point_y
    lda.w action_points+2,x
    sta.b factor_or_to_point_x
    lda.w action_points+3,x
    sta.b to_point_y
    jsl BattleGfxScreenDirection
    lda.b screen_scratch
    sta.w beam_angle
    plx
    rts

; @routine CD:1B42 BattleGfxKeepAcross
; WHAT IT DOES: Keeps a place across the screen 8 dots from either edge.
; HOW: From 8 to 248.
; WAITS: no.
; Entry: the place. Exit: the place, or the nearer limit.
    %at($CD1B42, $CD1B42)
BattleGfxKeepAcross:
    cmp.b #$08
    bcs .L1
    lda.b #$08
    rts
.L1:
    cmp.b #$F8
    bcc .L2
    lda.b #$F8
.L2:
    rts

; @routine CD:1B50 BattleGfxKeepDown
; WHAT IT DOES: Keeps a place down the screen above the lowest lines.
; HOW: From 8 to 212.
; WAITS: no.
; Entry: the place. Exit: the place, or the nearer limit.
    %at($CD1B50, $CD1B50)
BattleGfxKeepDown:
    cmp.b #$08
    bcs .L1
    lda.b #$08
    rts
.L1:
    cmp.b #$D4
    bcc .L2
    lda.b #$D4
.L2:
    rts

; @routine CD:2433 BattleGfxKeepPairOnScreen
; WHAT IT DOES: Keeps the two points of a pair on the screen.
; HOW: Goes on in the common routine.
; WAITS: no.
; Entry: four times the pair's number. Exit: nothing.
    %at($CD2433, $CD2433)
BattleGfxKeepPairOnScreen:
    phx
    bra BattleGfxKeepPointsOnScreen

; @routine CD:2436 BattleGfxKeepFirstPairOnScreen
; WHAT IT DOES: Keeps the first two points of the action on the screen.
; HOW: Runs on into the common routine with the first pair. The index register it saves for its caller
; is not carried here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2436, $CD2436)
BattleGfxKeepFirstPairOnScreen:
    phx
    ldx.w #$0000

; @routine CD:243A BattleGfxKeepPointsOnScreen
; WHAT IT DOES: Moves the two points of a pair that lie too near an edge of the screen, or beyond it,
; onto the nearest place allowed.
; HOW: The place across and the place down have limits of their own.
; WAITS: no.
; Entry: four times the pair's number, and the index register to give back, which only the original
; needs. Exit: nothing.
    %at($CD243A, $CD243A)
BattleGfxKeepPointsOnScreen:
    lda.w action_points,x
    jsr.w BattleGfxKeepAcross
    sta.w action_points,x
    lda.w action_points+1,x
    jsr.w BattleGfxKeepDown
    sta.w action_points+1,x
    lda.w action_points+2,x
    jsr.w BattleGfxKeepAcross
    sta.w action_points+2,x
    lda.w action_points+3,x
    jsr.w BattleGfxKeepDown
    sta.w action_points+3,x
    plx
    rts

; @routine CD:2460 BattleGfxScreenBeamAlongSecondPair
; WHAT IT DOES: Screen script opcode: draws a beam of even width that lies across the direction of the
; second pair of points.
; HOW: Works out that direction and runs on into the drawing.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2460, $CD2460)
BattleGfxScreenBeamAlongSecondPair:
    ldx.w #$0004
    jsr.w BattleGfxPointDirection

; @routine CD:2466 BattleGfxDrawBeam
; WHAT IT DOES: Draws a beam between the two points of a pair: a window with four corners.
; HOW: Operands: which of the two windows, the pair. Half the width, one of the shared variables, is
; laid to both sides at either end, across the direction worked out before.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2466, $CD2466)
BattleGfxDrawBeam:
    lda.w script_variables+14
    tay
    lda.w beam_angle
    sec
    sbc.b #$40
    sta.b screen_scratch
    clc
    adc.b #$80
    sta.b screen_scratch+2
    sep #$10
    lda.b screen_scratch
    jsr.w BattleGfxEffectCosineTimes
    sta.b screen_scratch+4
    lda.b screen_scratch
    jsr.w BattleGfxEffectSineTimes
    sta.b screen_scratch+6
    lda.b screen_scratch+2
    jsr.w BattleGfxEffectCosineTimes
    sta.b screen_scratch
    lda.b screen_scratch+2
    jsr.w BattleGfxEffectSineTimes
    sta.b screen_scratch+2
    ldy.b #$01
    lda.b [screen_script_pointer],y
    asl a
    asl a
    tay
    lda.b [screen_script_pointer]
    tax
    lda.w action_points,y
    clc
    adc.b screen_scratch+4
    sta.w beam_corners,x
    lda.w action_points+1,y
    clc
    adc.b screen_scratch+6
    sta.w beam_corners+2,x
    lda.w action_points,y
    clc
    adc.b screen_scratch
    sta.w beam_corners+4,x
    lda.w action_points+1,y
    clc
    adc.b screen_scratch+2
    sta.w beam_corners+6,x
    lda.w action_points+2,y
    clc
    adc.b screen_scratch+4
    sta.w beam_corners+8,x
    lda.w action_points+3,y
    clc
    adc.b screen_scratch+6
    sta.w beam_corners+10,x
    lda.w action_points+2,y
    clc
    adc.b screen_scratch
    sta.w beam_corners+12,x
    lda.w action_points+3,y
    clc
    adc.b screen_scratch+2
    sta.w beam_corners+14,x
    rep #$10
    jsl BattleGfxDrawShape
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:30BE BattleGfxScreenTurningLine
; WHAT IT DOES: Screen script opcode: draws a line from the middle of the screen to its edge that
; turns like the hand of a clock, or sets where it stands.
; HOW: Operands: the position to set, the number to add, and flags: bit 7 only sets, bit 1 is the
; second line. A table gives the point at the edge for each of the 256 positions. The upper of the
; line's two ends goes first; the drawing gets the flags without bit 7.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD30BE, $CD30BE)
BattleGfxScreenTurningLine:
    tdc
    tax
    ldx.b screen_script_record
    ldy.w #$0002
    lda.b [screen_script_pointer],y
    and.b #$02
    beq .L1
    inx
.L1:
    ldy.w #$0002
    lda.b [screen_script_pointer],y
    bmi .L2
    lda.w script_line_positions,x
    bra .L3
.L2:
    lda.b [screen_script_pointer]
    sta.w script_line_positions,x
    bra .L5
.L3:
    ldy.w #$0001
    clc
    adc.b [screen_script_pointer],y
    sta.w script_line_positions,x
    sta.w line_angle
    rep #$20
    asl a
    tax
    lda.l screen_edge_points,x
    sta.w line_start
    lda.w #$7080
    sta.w line_end
    tdc
    sep #$20
    lda.w line_end+1
    cmp.w line_start+1
    bcs .L4
    ldx.w line_start
    phx
    ldx.w line_end
    stx.w line_start
    plx
    stx.w line_end
.L4:
    jsr.w BattleGfxLineDirections
    lda.w line_start
    sta.b screen_scratch+10
    lda.w line_start+1
    sta.b screen_scratch+12
    ldy.w #$0002
    lda.b [screen_script_pointer],y
    and.b #$7F
    jsl BattleGfxDrawLineWindowFar
.L5:
    ldy.b screen_script_pointer
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:3134 BattleGfxLineDirections
; WHAT IT DOES: Works out which way a line goes and how far, for drawing it dot by dot.
; HOW: Across and then down: a direction of 1, 0 or -1, and a length.
; WAITS: no.
; Entry: the line's two ends in work RAM. Exit: 0.
    %at($CD3134, $CD3134)
BattleGfxLineDirections:
    tdc
    tax
    stx.w line_directions
    stx.w line_length_x
    lda.w line_start
    cmp.w line_end
    beq .L2
    bcc .L1
    dec.w line_directions
    lda.w line_start
    sec
    sbc.w line_end
    sta.w line_length_x
    bra .L2
.L1:
    inc.w line_directions
    lda.w line_end
    sec
    sbc.w line_start
    sta.w line_length_x
.L2:
    lda.w line_start+1
    cmp.w line_end+1
    beq .L4
    bcc .L3
    dec.w line_directions+1
    lda.w line_start+1
    sec
    sbc.w line_end+1
    sta.w line_length_y
    bra .L4
.L3:
    inc.w line_directions+1
    lda.w line_end+1
    sec
    sbc.w line_start+1
    sta.w line_length_y
.L4:
    rts
