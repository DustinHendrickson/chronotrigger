; Full-screen effects of battle, script opcodes: the triangles that windows are cut to. There are two,
; and each has a middle, three corners with a radius and an angle each, two angles that squeeze it,
; three that turn it in space, and a scale. The bytes of the two lie side by side, so the number of
; the triangle, 0 or 1, is added to every place.
; 
; `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
; part of the indexes made from operands.

; @routine CD:18DF BattleGfxScreenTriangleOnTargets
; WHAT IT DOES: Screen script opcode: puts a triangle's corners on the first three points of the
; action.
; HOW: The operand is the triangle. The three bytes across first, then the three down.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD18DF, $CD18DF)
BattleGfxScreenTriangleOnTargets:
    lda.b [screen_script_pointer]
    tax
    lda.w action_points
    sta.w triangle_corners,x
    lda.w action_points+2
    sta.w triangle_corners+4,x
    lda.w action_points+4
    sta.w triangle_corners+8,x
    lda.w action_points+1
    sta.w triangle_corners+2,x
    lda.w action_points+3
    sta.w triangle_corners+6,x
    lda.w action_points+5
    sta.w triangle_corners+10,x
    rts

; @routine CD:1BAB BattleGfxScreenTriangleToEnemyHeight
; WHAT IT DOES: Screen script opcode: moves a triangle's middle up or down to the height of the first
; enemy.
; HOW: The operand is the triangle. Effects are drawn for an enemy at one height; the difference is
; taken from the middle.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD1BAB, $CD1BAB)
BattleGfxScreenTriangleToEnemyHeight:
    lda.b [screen_script_pointer]
    tax
    lda.b #$6F
    sec
    sbc.w fighter_y+3
    sta.b screen_scratch
    lda.w triangle_y,x
    sec
    sbc.b screen_scratch
    sta.w triangle_y,x
    rts

; @routine CD:1BC0 BattleGfxSineOf
; WHAT IT DOES: A sine times a size, for opcodes that work with 16-bit indexes.
; HOW: The size is in a scratch byte. The product's upper byte, with its sign.
; WAITS: no.
; Entry: the angle, 256 to the circle. Exit: the product.
    %at($CD1BC0, $CD1BC0)
BattleGfxSineOf:
    phx
    phy
    sep #$10
    ldy.b screen_scratch
    jsr.w BattleGfxEffectSineTimes
    rep #$10
    ply
    plx
    rts

; @routine CD:1BCE BattleGfxScreenTriangleRock
; WHAT IT DOES: Screen script opcode: lets a triangle rock in space about all three axes.
; HOW: Operands: the triangle, three speeds, three middle positions. The three angles of the corners
; serve as clocks here: their sines, 32, 32 and 36 high, are added to the middle positions and give
; the three turns.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1BCE, $CD1BCE)
BattleGfxScreenTriangleRock:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.w triangle_corner_angles,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles,x
    iny
    lda.w triangle_corner_angles+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles+2,x
    iny
    lda.w triangle_corner_angles+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles+4,x
    iny
    lda.b #$20
    sta.b screen_scratch
    lda.w triangle_corner_angles,x
    jsr.w BattleGfxSineOf
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns,x
    iny
    lda.b #$20
    sta.b screen_scratch
    lda.w triangle_corner_angles+2,x
    jsr.w BattleGfxSineOf
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+2,x
    iny
    lda.b #$24
    sta.b screen_scratch
    lda.w triangle_corner_angles+4,x
    jsr.w BattleGfxSineOf
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+4,x
    rep #$20
    lda.b screen_script_pointer
    clc
    adc.w #$0006
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:1D56 BattleGfxScreenTriangleGrow
; WHAT IT DOES: Screen script opcode: lets the three corners of a triangle move outwards up to a
; limit.
; HOW: Operands: the triangle, the limit, three steps. A corner whose next radius would not be below
; the limit stays where it is.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD1D56, $CD1D56)
BattleGfxScreenTriangleGrow:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.b screen_scratch
    iny
    lda.w triangle_corner_distances,x
    clc
    adc.b [screen_script_pointer],y
    cmp.b screen_scratch
    bcs .L1
    sta.w triangle_corner_distances,x
.L1:
    iny
    lda.w triangle_corner_distances+2,x
    clc
    adc.b [screen_script_pointer],y
    cmp.b screen_scratch
    bcs .L2
    sta.w triangle_corner_distances+2,x
.L2:
    iny
    lda.w triangle_corner_distances+4,x
    clc
    adc.b [screen_script_pointer],y
    cmp.b screen_scratch
    bcs .L3
    sta.w triangle_corner_distances+4,x
.L3:
    ldy.b screen_script_pointer
    iny
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:1E27 BattleGfxScreenSolidThirdModel
; WHAT IT DOES: Screen script opcode: draws a triangle as the third of the models in space.
; HOW: The operand is the triangle. Its depth is added to the model's.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1E27, $CD1E27)
BattleGfxScreenSolidThirdModel:
    lda.b [screen_script_pointer]
    tax
    lda.b #$20
    sta.b screen_scratch+10
    lda.w triangle_depth,x
    sta.b screen_scratch+12
    jmp.w BattleGfxDrawSolid

; @routine CD:1E45 BattleGfxScreenSolidTurn
; WHAT IT DOES: Screen script opcode: turns a triangle in space and moves it nearer or farther.
; HOW: Operands: the triangle, three angles and a depth to add.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD1E45, $CD1E45)
BattleGfxScreenSolidTurn:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.w triangle_turns,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns,x
    iny
    lda.w triangle_turns+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+2,x
    iny
    lda.w triangle_turns+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+4,x
    iny
    lda.w triangle_depth,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_depth,x
    iny
    ldy.b screen_script_pointer
    iny
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:1E7C BattleGfxScreenSolidModel
; WHAT IT DOES: Screen script opcode: draws a triangle as one of the models in space.
; HOW: The operand's lower half is the model's number, and its lowest bit is the triangle as well.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1E7C, $CD1E7C)
BattleGfxScreenSolidModel:
    lda.b [screen_script_pointer]
    and.b #$01
    tax
    lda.b [screen_script_pointer]
    asl a
    asl a
    asl a
    asl a
    sta.b screen_scratch+10
    lda.w triangle_depth,x
    sta.b screen_scratch+12
    jmp.w BattleGfxDrawSolid

; @routine CD:1E91 BattleGfxScreenSolidSpin
; WHAT IT DOES: Screen script opcode: draws a triangle as a model in space that spins by itself.
; HOW: The operand is the triangle and the model. The first angle goes on by 2 and the others by 1; no
; depth is added. Runs on into the drawing.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1E91, $CD1E91)
BattleGfxScreenSolidSpin:
    lda.b [screen_script_pointer]
    tax
    lda.b [screen_script_pointer]
    asl a
    asl a
    asl a
    asl a
    sta.b screen_scratch+10
    stz.b screen_scratch+12
    inc.w triangle_turns+2,x
    inc.w triangle_turns,x
    inc.w triangle_turns,x
    inc.w triangle_turns+4,x

; @routine CD:1EAA BattleGfxDrawSolid
; WHAT IT DOES: Works out where the three corners of a model in space appear, and draws the triangle.
; HOW: Each corner is turned and added to the middle; the scaling and drawing is the opcode for a
; triangle with known corners.
; WAITS: no.
; Entry: the triangle; the model's offset and a depth in scratch bytes. Exit: 0.
    %at($CD1EAA, $CD1EAA)
BattleGfxDrawSolid:
    tdc
    jsr.w BattleGfxTurnModelCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+2,x
    lda.b #$01
    jsr.w BattleGfxTurnModelCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+4,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+6,x
    lda.b #$02
    jsr.w BattleGfxTurnModelCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+8,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+10,x
    jmp.w BattleGfxScreenDrawScaledTriangle

; @routine CD:1EF7 BattleGfxTurnModelCorner
; WHAT IT DOES: Turns one corner of a model in space by a triangle's three angles.
; HOW: Four bytes a corner in the table, three of them used: across, down, and the depth, to which a
; scratch byte is added.
; WAITS: no.
; Entry: the corner, the triangle. Exit: nothing; the turned point is in work RAM.
    %at($CD1EF7, $CD1EF7)
BattleGfxTurnModelCorner:
    phx
    asl a
    asl a
    clc
    adc.b screen_scratch+10
    tax
    lda.l triangle_models,x
    tay
    sty.w point_x
    lda.l triangle_models+1,x
    tay
    sty.w point_y
    lda.l triangle_models+2,x
    clc
    adc.b screen_scratch+12
    tay
    sty.w point_depth
    plx
    phx
    lda.w triangle_turns,x
    tay
    sty.b screen_scratch+4
    lda.w triangle_turns+2,x
    tay
    sty.b screen_scratch+6
    lda.w triangle_turns+4,x
    tay
    sty.b screen_scratch+8
    lda.w triangle_scale,x
    tay
    sty.b corner_scratch_clear+1
    sep #$10
    jsr.w BattleGfxTurnPoint
    rep #$10
    plx
    rts

; @routine CD:1F47 BattleGfxScreenDrawBeamTriangle
; WHAT IT DOES: Screen script opcode: draws a beam that comes down from the top of the screen
; between two points.
; HOW: The operand is the triangle, of which only the first two corners count.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1F47, $CD1F47)
BattleGfxScreenDrawBeamTriangle:
    lda.b [screen_script_pointer]
    jsr.w BattleGfxDrawFallingBeam
    rts

; @routine CD:20D8 BattleGfxScreenTriangleScale
; WHAT IT DOES: Screen script opcode: changes a triangle's scale.
; HOW: Operands: the triangle, the number to add.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD20D8, $CD20D8)
BattleGfxScreenTriangleScale:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.w triangle_scale,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_scale,x
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:20F3 BattleGfxScreenTriangleOnParty
; WHAT IT DOES: Screen script opcode: puts a triangle's corners on the three party members.
; HOW: The operand is the triangle. The three places across first, then the three down.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD20F3, $CD20F3)
BattleGfxScreenTriangleOnParty:
    lda.b [screen_script_pointer]
    tax
    lda.w fighter_x
    sta.w triangle_corners,x
    lda.w fighter_x+1
    sta.w triangle_corners+4,x
    lda.w fighter_x+2
    sta.w triangle_corners+8,x
    lda.w fighter_y
    sta.w triangle_corners+2,x
    lda.w fighter_y+1
    sta.w triangle_corners+6,x
    lda.w fighter_y+2
    sta.w triangle_corners+10,x
    rts

; @routine CD:211B BattleGfxScaleFromMiddle
; WHAT IT DOES: Brings a coordinate of a corner nearer to the middle of the triangle.
; HOW: The way to the middle times the scale over 256. In one of the two branches the registers are
; written and read as words, which also reads the first pad; only the low byte of the sum is used.
; WAITS: no.
; Entry: the coordinate; the middle's and the scale in scratch bytes. Exit: the scaled coordinate.
    %at($CD211B, $CD211B)
BattleGfxScaleFromMiddle:
    tay
    sty.b screen_scratch
    stz.b screen_scratch+3
    rep #$20
    lda.b screen_scratch
    sec
    sbc.b screen_scratch+2
    sta.b screen_scratch+4
    lda.b screen_scratch+4
    bpl .L1
    eor.w #$FFFF
    inc a
    sep #$20
    sta.l WRMPYA
    lda.b corner_scratch_clear+1
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    rep #$20
    eor.w #$FFFF
    inc a
    clc
    adc.b screen_scratch+2
    sta.b screen_scratch+6
    tdc
    sep #$20
    lda.b screen_scratch+6
    rts
.L1:
    sta.l WRMPYA
    lda.b corner_scratch_clear+1
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    rep #$20
    clc
    adc.b screen_scratch+2
    sta.b screen_scratch+6
    tdc
    sep #$20
    lda.b screen_scratch+6
    rts

; @routine CD:2173 BattleGfxScreenDrawScaledTriangle
; WHAT IT DOES: Screen script opcode: draws a triangle with its scale.
; HOW: The operand's lowest bit is the triangle. Its corners are brought nearer to the middle, first
; the three places across and then the three down, and the window is cut to them.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2173, $CD2173)
BattleGfxScreenDrawScaledTriangle:
    lda.b [screen_script_pointer]
    and.b #$01
    sta.w window_number
    tax
    lda.w triangle_scale,x
    sta.b corner_scratch_clear+1
    lda.w triangle_x,x
    sta.b screen_scratch+2
    lda.w triangle_corners,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch
    lda.w triangle_corners+4,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch+2
    lda.w triangle_corners+8,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch+4
    lda.w triangle_y,x
    sta.b screen_scratch+2
    lda.w triangle_corners+2,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch+1
    lda.w triangle_corners+6,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch+3
    lda.w triangle_corners+10,x
    jsr.w BattleGfxScaleFromMiddle
    sta.b corner_scratch+5
    stz.w corner_scratch_clear
    jmp.w BattleGfxDrawTriangleCorners

; @routine CD:21C0 BattleGfxScreenTriangleMiddle
; WHAT IT DOES: Screen script opcode: works out the middle of a triangle from its corners, and sets
; its scale back to full.
; HOW: The operand is the triangle. The middle is where two lines cross that go from a corner to the
; middle of the side across from it. Each line is written as a slope and the height at which it meets
; the left edge; the place where they cross is the difference of the heights over the difference of
; the slopes. Halfway points in nearly the same column or row are moved apart by 4 dots first.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD21C0, $CD21C0)
BattleGfxScreenTriangleMiddle:
    lda.b [screen_script_pointer]
    tax
    lda.b #$FF
    sta.w triangle_scale,x
    lda.w triangle_corners,x
    sec
    sbc.w triangle_corners+4,x
    bcs .L1
    eor.b #$FF
    inc a
    lsr a
    eor.b #$FF
    inc a
    bra .L2
.L1:
    lsr a
.L2:
    clc
    adc.w triangle_corners+4,x
    sta.b corner_scratch
    lda.w triangle_corners+2,x
    sec
    sbc.w triangle_corners+6,x
    bcs .L3
    eor.b #$FF
    inc a
    lsr a
    eor.b #$FF
    inc a
    bra .L4
.L3:
    lsr a
.L4:
    clc
    adc.w triangle_corners+6,x
    sta.b corner_scratch+1
    lda.w triangle_corners+8,x
    sta.b corner_scratch+2
    lda.w triangle_corners+10,x
    sta.b corner_scratch+3
    lda.w triangle_corners,x
    sec
    sbc.w triangle_corners+8,x
    bcs .L5
    eor.b #$FF
    inc a
    lsr a
    eor.b #$FF
    inc a
    bra .L6
.L5:
    lsr a
.L6:
    clc
    adc.w triangle_corners+8,x
    sta.b corner_scratch+4
    lda.w triangle_corners+2,x
    sec
    sbc.w triangle_corners+10,x
    bcs .L7
    eor.b #$FF
    inc a
    lsr a
    eor.b #$FF
    inc a
    bra .L8
.L7:
    lsr a
.L8:
    clc
    adc.w triangle_corners+10,x
    sta.b corner_scratch+5
    lda.w triangle_corners+4,x
    sta.b corner_scratch+6
    lda.w triangle_corners+6,x
    sta.b corner_scratch+7
    phb
    tdc
    pha
    plb
    lda.b corner_scratch
    sec
    sbc.b corner_scratch+4
    cmp.b #$FC
    bcs .L9
    cmp.b #$04
    bcs .L10
.L9:
    lda.b corner_scratch
    clc
    adc.b #$04
    sta.b corner_scratch
.L10:
    lda.b corner_scratch+1
    sec
    sbc.b corner_scratch+5
    cmp.b #$FC
    bcs .L11
    cmp.b #$04
    bcs .L12
.L11:
    lda.b corner_scratch+1
    clc
    adc.b #$04
    sta.b corner_scratch+1
.L12:
    lda.b corner_scratch
    cmp.b corner_scratch+2
    bcc .L13
    ldx.b corner_scratch
    ldy.b corner_scratch+2
    sty.b corner_scratch
    stx.b corner_scratch+2
.L13:
    lda.b corner_scratch+4
    cmp.b corner_scratch+6
    bcc .L14
    ldx.b corner_scratch+4
    ldy.b corner_scratch+6
    sty.b corner_scratch+4
    stx.b corner_scratch+6
.L14:
    lda.b corner_scratch+3
    sta.b slope_end
    lda.b corner_scratch+1
    sta.b slope_start
    lda.b corner_scratch+2
    sec
    sbc.b corner_scratch
    sta.b slope_lines
    jsr.w BattleGfxSlope
    sty.b screen_scratch
    lda.b corner_scratch+7
    sta.b slope_end
    lda.b corner_scratch+5
    sta.b slope_start
    lda.b corner_scratch+6
    sec
    sbc.b corner_scratch+4
    sta.b slope_lines
    jsr.w BattleGfxSlope
    sty.b screen_scratch+2
    lda.b corner_scratch
    sta.b factor_or_from_point_x
    rep #$20
    lda.b screen_scratch
    bpl .L15
    eor.w #$FFFF
    inc a
    sta.b factor_or_to_point_x
    sep #$20
    tdc
    jsr.w BattleGfxMultiplyByWord
    rep #$20
    lda.b result_or_point_distance_x+1
    eor.w #$FFFF
    inc a
    sta.b result_or_point_distance_x+1
    bra .L16
.L15:
    sta.b factor_or_to_point_x
    sep #$20
    tdc
    jsr.w BattleGfxMultiplyByWord
    rep #$20
.L16:
    lda.b corner_scratch+1
    and.w #$00FF
    sec
    sbc.b result_or_point_distance_x+1
    sta.b screen_scratch+4
    tdc
    sep #$20
    lda.b corner_scratch+4
    sta.b factor_or_from_point_x
    rep #$20
    lda.b screen_scratch+2
    bpl .L17
    eor.w #$FFFF
    inc a
    sta.b factor_or_to_point_x
    sep #$20
    tdc
    jsr.w BattleGfxMultiplyByWord
    rep #$20
    lda.b result_or_point_distance_x+1
    eor.w #$FFFF
    inc a
    sta.b result_or_point_distance_x+1
    bra .L18
.L17:
    sta.b factor_or_to_point_x
    sep #$20
    tdc
    jsr.w BattleGfxMultiplyByWord
    rep #$20
.L18:
    lda.b corner_scratch+5
    and.w #$00FF
    sec
    sbc.b result_or_point_distance_x+1
    sta.b screen_scratch+6
    lda.b screen_scratch+6
    sec
    sbc.b screen_scratch+4
    bpl .L20
    eor.w #$FFFF
    inc a
    sta.b factor_or_from_point_x
    lda.b screen_scratch
    sec
    sbc.b screen_scratch+2
    bpl .L19
    eor.w #$FFFF
    inc a
    bra .L22
.L19:
    sta.b factor_or_to_point_x
    bra .L21
.L20:
    sta.b factor_or_from_point_x
    lda.b screen_scratch
    sec
    sbc.b screen_scratch+2
    bpl .L22
    eor.w #$FFFF
    inc a
    sta.b factor_or_to_point_x
.L21:
    jsr.w BattleGfxScaleDivision
    jsr.w BattleGfxDivideWords
    lda.b result_or_point_distance_x
    eor.w #$FFFF
    inc a
    sta.b result_or_point_distance_x
    bra .L23
.L22:
    sta.b factor_or_to_point_x
    jsr.w BattleGfxScaleDivision
    jsr.w BattleGfxDivideWords
.L23:
    tdc
    sep #$20
    plb
    lda.b [screen_script_pointer]
    tax
    lda.b result_or_point_distance_x
    sta.w triangle_x,x
    phx
    sta.b factor_or_from_point_x
    ldx.b screen_scratch
    stx.b factor_or_to_point_x
    jsr.w BattleGfxMultiplyByWord
    rep #$20
    lda.b result_or_point_distance_x+1
    clc
    adc.b screen_scratch+4
    sta.b result_or_point_distance_x+1
    tdc
    sep #$20
    plx
    lda.b result_or_point_distance_x+1
    sta.w triangle_y,x
    rts

; @routine CD:238D BattleGfxScaleDivision
; WHAT IT DOES: Gets two numbers ready for a division whose result keeps as many of its fractions as
; fit.
; HOW: The first number goes up as far as it can, 8 bits at most, and the second goes down by what is
; left of the 8, so that the quotient comes out 256 times as large, as the slopes are.
; WAITS: no.
; Entry: the two numbers in work RAM. Exit: the last bit shifted out, which the division takes along.
    %at($CD238D, $CD238D)
BattleGfxScaleDivision:
    jmp.w .L4
.L1:
    lda.b factor_or_from_point_x
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts
.L2:
    lda.b factor_or_from_point_x
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts
.L3:
    lda.b factor_or_to_point_x
    xba
    and.w #$00FF
    sta.b factor_or_to_point_x
    rts
.L4:
    lda.b factor_or_from_point_x
    asl a
    bcs .L3
    asl a
    bcs .L2
    asl a
    bcs .L1
    asl a
    bcs .L9
    asl a
    bcs .L8
    asl a
    bcs .L7
    asl a
    bcs .L6
    asl a
    bcs .L5
    lda.b factor_or_from_point_x
    xba
    and.w #$FF00
    sta.b factor_or_from_point_x
    rts
.L5:
    lda.b factor_or_from_point_x
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    sta.b factor_or_to_point_x
    rts
.L6:
    lda.b factor_or_from_point_x
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts
.L7:
    lda.b factor_or_from_point_x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts
.L8:
    lda.b factor_or_from_point_x
    asl a
    asl a
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts
.L9:
    lda.b factor_or_from_point_x
    asl a
    asl a
    asl a
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b factor_or_to_point_x
    rts

; @routine CD:2660 BattleGfxScreenSolidSet
; WHAT IT DOES: Screen script opcode: sets the three angles by which a triangle is turned in space.
; HOW: Operands: the triangle, the three angles. The depth goes to 0 and the scale to full.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD2660, $CD2660)
BattleGfxScreenSolidSet:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w triangle_turns,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_turns+2,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_turns+4,x
    stz.w triangle_depth,x
    lda.b #$FF
    sta.w triangle_scale,x
    ldy.b screen_script_pointer
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:2690 BattleGfxScreenSaveTriangles
; WHAT IT DOES: Screen script opcode: puts both triangles away in one of eight places.
; HOW: The operand is the place; a table gives its offset.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2690, $CD2690)
BattleGfxScreenSaveTriangles:
    lda.b [screen_script_pointer]
    asl a
    tax
    rep #$20
    lda.l saved_triangle_offsets,x
    tax
    tdc
    tay
.L1:
    lda.w triangle_x,y
    sta.w saved_triangles,x
    inx
    inx
    iny
    iny
    cpy.w #$002A
    bne .L1
    tdc
    sep #$20
    rts

; @routine CD:26C0 BattleGfxScreenLoadTriangles
; WHAT IT DOES: Screen script opcode: brings both triangles back from one of eight places.
; HOW: The operand is the place; a table gives its offset.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD26C0, $CD26C0)
BattleGfxScreenLoadTriangles:
    lda.b [screen_script_pointer]
    asl a
    tax
    rep #$20
    lda.l saved_triangle_offsets,x
    tax
    tdc
    tay
.L1:
    lda.w saved_triangles,x
    sta.w triangle_x,y
    inx
    inx
    iny
    iny
    cpy.w #$002A
    bne .L1
    tdc
    sep #$20
    rts

; @routine CD:26E0 BattleGfxScreenTriangleCorners
; WHAT IT DOES: Screen script opcode: sets the shape of a triangle.
; HOW: Operands: the triangle, the angles of the three corners, their distances from the middle.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD26E0, $CD26E0)
BattleGfxScreenTriangleCorners:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_angles,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_angles+2,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_angles+4,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_distances,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_distances+2,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_distances+4,x
    rep #$20
    lda.b screen_script_pointer
    clc
    adc.w #$0006
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:2717 BattleGfxScreenTriangleMove
; WHAT IT DOES: Screen script opcode: moves, grows, squeezes and turns a triangle in the plane, and
; works out its corners.
; HOW: Operands: the triangle; numbers to add to the middle across and down, to the three distances,
; to the two angles of the squeeze and to the three corners' angles.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2717, $CD2717)
BattleGfxScreenTriangleMove:
    sep #$10
    lda.b [screen_script_pointer]
    tax
    ldy.b #$01
    lda.w triangle_x,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_x,x
    iny
    lda.w triangle_y,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_y,x
    iny
    lda.w triangle_corner_distances,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances,x
    lda.w triangle_corner_distances+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances+2,x
    lda.w triangle_corner_distances+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances+4,x
    iny
    lda.w triangle_squeeze_x,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_squeeze_x,x
    iny
    lda.w triangle_squeeze_y,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_squeeze_y,x
    iny
    lda.w triangle_corner_angles,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles,x
    lda.w triangle_corner_angles+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles+2,x
    lda.w triangle_corner_angles+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_angles+4,x
    jsr.w BattleGfxFlatTriangle
    rep #$30
    lda.b screen_script_pointer
    clc
    adc.w #$0006
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:278E BattleGfxScreenTriangleSet
; WHAT IT DOES: Screen script opcode: sets a triangle with three equal sides, a corner to the left.
; HOW: Operands: the triangle, its middle across and down, its size. The angles are a third of the
; circle apart, and it is not squeezed.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD278E, $CD278E)
BattleGfxScreenTriangleSet:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w triangle_x,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_y,x
    iny
    lda.b [screen_script_pointer],y
    sta.w triangle_corner_distances,x
    sta.w triangle_corner_distances+2,x
    sta.w triangle_corner_distances+4,x
    lda.b #$C0
    sta.w triangle_corner_angles,x
    lda.b #$15
    sta.w triangle_corner_angles+2,x
    lda.b #$6A
    sta.w triangle_corner_angles+4,x
    lda.b #$40
    sta.w triangle_squeeze_x,x
    sta.w triangle_squeeze_y,x
    ldy.b screen_script_pointer
    iny
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:27CA BattleGfxScreenTriangleMoveSolid
; WHAT IT DOES: Screen script opcode: moves, grows and turns a triangle in space, and works out its
; corners.
; HOW: Operands: the triangle; numbers to add to the middle across, down and in depth, to the three
; distances, to the three turns and to the scale.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD27CA, $CD27CA)
BattleGfxScreenTriangleMoveSolid:
    sep #$10
    lda.b [screen_script_pointer]
    tax
    ldy.b #$01
    lda.w triangle_x,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_x,x
    iny
    lda.w triangle_y,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_y,x
    iny
    lda.w triangle_depth,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_depth,x
    iny
    lda.w triangle_corner_distances,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances,x
    lda.w triangle_corner_distances+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances+2,x
    lda.w triangle_corner_distances+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_corner_distances+4,x
    iny
    lda.w triangle_turns,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns,x
    iny
    lda.w triangle_turns+2,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+2,x
    iny
    lda.w triangle_turns+4,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_turns+4,x
    iny
    lda.w triangle_scale,x
    clc
    adc.b [screen_script_pointer],y
    sta.w triangle_scale,x
    jsr.w BattleGfxTurnTriangle
    rep #$30
    lda.b screen_script_pointer
    clc
    adc.w #$0008
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:2843 BattleGfxTurnTriangle
; WHAT IT DOES: Works out where the corners of a triangle that is turned in space appear.
; HOW: Each corner is given by its angle and distance, turned, and added to the middle.
; WAITS: no.
; Entry: the triangle. Exit: nothing.
    %at($CD2843, $CD2843)
BattleGfxTurnTriangle:
    lda.w triangle_corner_distances,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles,x
    jsr.w BattleGfxTurnTriangleCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+2,x
    lda.w triangle_corner_distances+2,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+2,x
    jsr.w BattleGfxTurnTriangleCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+4,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+6,x
    lda.w triangle_corner_distances+4,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+4,x
    jsr.w BattleGfxTurnTriangleCorner
    lda.w turned_x
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+8,x
    lda.w turned_y
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+10,x
    rts

; @routine CD:28A1 BattleGfxTurnTriangleCorner
; WHAT IT DOES: Turns one corner of a triangle by its three angles.
; HOW: Cosine and sine of the corner's angle give the point in the plane, the triangle's depth the
; rest.
; WAITS: no.
; Entry: the corner's angle, the triangle; the distance in a scratch byte. Exit: nothing; the turned
; point is in work RAM.
    %at($CD28A1, $CD28A1)
BattleGfxTurnTriangleCorner:
    phx
    pha
    clc
    adc.b #$40
    jsr.w BattleGfxHalfSine
    sta.w point_y
    pla
    jsr.w BattleGfxHalfSine
    sta.w point_x
    lda.w triangle_depth,x
    sta.w point_depth
    lda.w triangle_turns,x
    sta.b screen_scratch+4
    lda.w triangle_turns+2,x
    sta.b screen_scratch+6
    lda.w triangle_turns+4,x
    sta.b screen_scratch+8
    lda.w triangle_scale,x
    sta.b corner_scratch_clear+1
    jsr.w BattleGfxTurnPoint
    plx
    rts

; @routine CD:28D2 BattleGfxFlatTriangle
; WHAT IT DOES: Works out the corners of a triangle that is only turned and squeezed in the plane.
; HOW: The angle counts from straight down: a cosine gives the way down, a sine the way across.
; Each direction is squeezed by the sine of an angle of its own.
; WAITS: no.
; Entry: the triangle. Exit: nothing.
    %at($CD28D2, $CD28D2)
BattleGfxFlatTriangle:
    lda.w triangle_squeeze_y,x
    sta.b screen_scratch
    lda.w triangle_corner_distances,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles,x
    clc
    adc.b #$40
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+2,x
    lda.w triangle_corner_distances+2,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+2,x
    clc
    adc.b #$40
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+6,x
    lda.w triangle_corner_distances+4,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+4,x
    clc
    adc.b #$40
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_y,x
    sta.w triangle_corners+10,x
    lda.w triangle_squeeze_x,x
    sta.b screen_scratch
    lda.w triangle_corner_distances,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles,x
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_x,x
    sta.w triangle_corners,x
    lda.w triangle_corner_distances+2,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+2,x
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+4,x
    lda.w triangle_corner_distances+4,x
    sta.b screen_scratch+2
    lda.w triangle_corner_angles+4,x
    jsr.w BattleGfxSqueezedSine
    clc
    adc.w triangle_x,x
    sta.w triangle_corners+8,x
    rts

; @routine CD:2952 BattleGfxScreenDrawTriangle
; WHAT IT DOES: Screen script opcode: draws a triangle with its corners as they are.
; HOW: The operand is the triangle.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2952, $CD2952)
BattleGfxScreenDrawTriangle:
    lda.b [screen_script_pointer]
    jsr.w BattleGfxDrawTriangle
    rts
