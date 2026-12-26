; Full-screen effects of battle, script opcodes: moving the effect's picture. Each script has a
; place for its layer (the point it is pinned to) and a way it has moved since; the frame's work adds
; the two. The scroll registers move the screen and not the picture, so a place is stored negated.
; 
; `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
; part of the indexes made from operands.

; @routine CD:187E BattleGfxScreenSplitLines
; WHAT IT DOES: Screen script opcode: shifts the lines of the effect's layer sideways, some to the
; left and some to the right by the same distance.
; HOW: A positive operand is added to the distance; $FF leaves it as it is; other negative ones set it
; to 0. The scroll table is the wave table, 32 entries one way and 32 the other.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD187E, $CD187E)
BattleGfxScreenSplitLines:
    lda.b #$03
    sta.w scroll_builder
    lda.b [screen_script_pointer]
    sta.w battle_bg3_waves
    bpl .L2
    cmp.b #$FF
    beq .L1
    stz.w line_split_distance
.L1:
    tdc
.L2:
    clc
    adc.w line_split_distance
    sta.w line_split_distance
    rep #$20
    sta.b screen_scratch
    eor.w #$FFFF
    inc a
    sta.b screen_scratch+2
    tdc
    tax
.L3:
    lda.b screen_scratch
    sta.w wave_offsets,x
    stz.w wave_offsets+2,x
    lda.b screen_scratch+2
    sta.w wave_offsets+128,x
    stz.w wave_offsets+130,x
    inx
    inx
    inx
    inx
    cpx.w #$0080
    bne .L3
    tdc
    sep #$20
    rts

; @routine CD:19E5 BattleGfxScreenScatter
; WHAT IT DOES: Screen script opcode: rolls random distances, or moves the layer by one of them.
; HOW: With the operand's top bit set six numbers from 0 to 31 are taken from the table of random
; bytes. Otherwise bits 0, 1 and 3 choose a number for the way across and the one 3 places on for the
; way down; bit 6 turns both directions round.
; WAITS: no.
; Entry: only the high byte of the accumulator, and the carry, which goes into the first random
; number. Exit: the same high byte, or 0 after a move.
    %at($CD19E5, $CD19E5)
BattleGfxScreenScatter:
    lda.b [screen_script_pointer]
    bmi .L2
    and.b #$0B
    clc
    adc.b screen_script_record
    tax
    lda.w script_variables_kept,x
    sta.b screen_scratch
    lda.b [screen_script_pointer]
    and.b #$40
    beq .L1
    phx
    jsr.w BattleGfxLayerUp
    plx
    lda.w script_variables_kept+3,x
    sta.b screen_scratch
    jmp.w BattleGfxLayerLeft
.L1:
    phx
    jsr.w BattleGfxLayerDown
    plx
    lda.w script_variables_kept+3,x
    sta.b screen_scratch
    jmp.w BattleGfxLayerRight
.L2:
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept,x
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept+1,x
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept+2,x
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept+3,x
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept+4,x
    jsr.w BattleGfxScatteredByte
    ldx.b screen_script_record
    and.b #$1F
    sta.w script_variables_kept+5,x
    rts

; @routine CD:1AEB BattleGfxScreenStartSwing
; WHAT IT DOES: Screen script opcode: gets the layer ready to bob up and down.
; HOW: The operand is how many steps a swing has: the step is 65535 over it. The way down so far is
; kept as the middle.
; WAITS: no; the division is over by the time its result is read.
; Entry: nothing. Exit: 0.
    %at($CD1AEB, $CD1AEB)
BattleGfxScreenStartSwing:
    lda.b #$FF
    sta.l WRDIVL
    sta.l WRDIVH
    lda.b [screen_script_pointer]
    sta.l WRDIVB
    ldx.b screen_script_record
    rep #$20
    stz.w script_swing_way,x
    lda.w #$FFFF
    sta.w script_variables_kept,x
    sta.w script_variables_kept+4,x
    stz.w script_variables_kept+6,x
    lda.l RDDIVL
    sta.w script_variables_kept+2,x
    lda.w script_moved_y,x
    sta.w script_swing_middle,x
    tdc
    sep #$20
    rts

; @routine CD:1B9F BattleGfxScreenToEnemyHeight
; WHAT IT DOES: Screen script opcode: moves the layer up or down to the height of the first enemy.
; HOW: Effects are drawn for an enemy at one height; the difference is the distance. No operand is
; read, but the script pointer is not put back for it, so the script holds one.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1B9F, $CD1B9F)
BattleGfxScreenToEnemyHeight:
    lda.b #$6F
    sec
    sbc.w fighter_y+3
    tax
    stx.b screen_scratch
    jmp.w BattleGfxLayerUp

; @routine CD:1C32 BattleGfxScreenPinToTarget
; WHAT IT DOES: Screen script opcode: pins the layer to one of the points of the action.
; HOW: The operand is the point's number; it runs on into the routine that does it.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1C32, $CD1C32)
BattleGfxScreenPinToTarget:
    lda.b [screen_script_pointer]

; @routine CD:1C34 BattleGfxPinLayerToTarget
; WHAT IT DOES: Pins the running script's layer to one of the points of the action.
; HOW: The first two points are kept on the screen before that.
; WAITS: no.
; Entry: the point's number. Exit: 0.
    %at($CD1C34, $CD1C34)
BattleGfxPinLayerToTarget:
    asl a
    tay
    jsr.w BattleGfxKeepFirstPairOnScreen
    ldx.b screen_script_record
    rep #$20
    lda.w action_points,y
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_x,x
    lda.w action_points+1,y
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_y,x
    tdc
    sep #$20
    rts

; @routine CD:1C63 BattleGfxScreenCircleTarget
; WHAT IT DOES: Screen script opcode: lets the layer go round the first point of the action.
; HOW: The layer is pinned to the point, whose place becomes the middle. The operand chooses the size
; of the path.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1C63, $CD1C63)
BattleGfxScreenCircleTarget:
    tdc
    jsr.w BattleGfxPinLayerToTarget
    ldx.b screen_script_record
    lda.w script_layer_x,x
    eor.b #$FF
    inc a
    sta.b screen_scratch+8
    lda.w script_layer_y,x
    eor.b #$FF
    inc a
    sta.b screen_scratch+9
    bra BattleGfxCirclePathSizes

; @routine CD:1C7B BattleGfxScreenSpiral
; WHAT IT DOES: Screen script opcode: lets the layer wander round the middle of the screen, in wider
; and wider rounds, and on the far side every other frame.
; HOW: The four sizes of the path are one counter, which goes up every fourth frame. Operand 0 has
; them replaced at once by a fixed set. On odd frames the place is turned over in both directions.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1C7B, $CD1C7B)
BattleGfxScreenSpiral:
    lda.b #$80
    sta.b screen_scratch+8
    lda.b #$87
    sta.b screen_scratch+9
    lda.b battle_frame_count
    and.b #$03
    bne .L1
    inc.w spiral_count
.L1:
    lda.w spiral_count
    sta.b screen_scratch+4
    sta.b screen_scratch+5
    sta.b screen_scratch+7
    asl a
    sta.b screen_scratch+6
    lda.b [screen_script_pointer]
    bne .L2
    jsr.w BattleGfxCirclePathSizes
    bra .L3
.L2:
    jsr.w BattleGfxCirclePathStep
.L3:
    lda.b battle_frame_count
    and.b #$01
    beq .L4
    ldx.b screen_script_record
    lda.w script_layer_y,x
    eor.b #$FF
    inc a
    sta.w script_layer_y,x
    lda.w script_layer_x,x
    eor.b #$FF
    inc a
    sta.w script_layer_x,x
.L4:
    rts

; @routine CD:1CBF BattleGfxCirclePathSizes
; WHAT IT DOES: Fetches the sizes of the path a layer goes round on, and takes the next step on it.
; HOW: The operand of the running opcode is the number of a set of four bytes. Runs on into the step.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1CBF, $CD1CBF)
BattleGfxCirclePathSizes:
    lda.b [screen_script_pointer]
    asl a
    asl a
    tax
    rep #$20
    lda.l path_circle_sizes,x
    sta.b screen_scratch+4
    lda.l path_circle_sizes+2,x
    sta.b screen_scratch+6
    tdc
    sep #$20

; @routine CD:1CD5 BattleGfxCirclePathStep
; WHAT IT DOES: Takes the script's layer one step along a winding path round a point.
; HOW: Three angles of the script go round at different speeds. A cosine of the first and one of the
; third add up to the way across, a sine of the first and one of the second to the way down.
; WAITS: no.
; Entry: the sizes and the middle in the scratch bytes. Exit: 0.
    %at($CD1CD5, $CD1CD5)
BattleGfxCirclePathStep:
    ldx.b screen_script_record
    lda.w script_variables_kept+7,x
    clc
    adc.b #$06
    sta.w script_variables_kept+7,x
    lda.w script_variables_kept+6,x
    clc
    adc.b #$05
    sta.w script_variables_kept+6,x
    lda.w script_variables_kept+5,x
    clc
    adc.b #$02
    sta.w script_variables_kept+5,x
    tdc
    tay
    sep #$10
    ldx.b screen_script_record
    ldy.b screen_scratch+4
    lda.w script_variables_kept+5,x
    jsr.w BattleGfxEffectCosineTimes
    sta.b screen_scratch
    ldx.b screen_script_record
    ldy.b screen_scratch+5
    lda.w script_variables_kept+5,x
    jsr.w BattleGfxEffectSineTimes
    sta.b screen_scratch+2
    ldx.b screen_script_record
    ldy.b screen_scratch+6
    lda.w script_variables_kept+7,x
    jsr.w BattleGfxEffectCosineTimes
    ldx.b screen_script_record
    clc
    adc.b screen_scratch+8
    clc
    adc.b screen_scratch
    rep #$20
    eor.w #$FFFF
    inc a
    sta.w script_layer_x,x
    tdc
    sep #$20
    ldx.b screen_script_record
    ldy.b screen_scratch+7
    lda.w script_variables_kept+6,x
    jsr.w BattleGfxEffectSineTimes
    ldx.b screen_script_record
    clc
    adc.b screen_scratch+9
    clc
    adc.b screen_scratch+2
    rep #$20
    eor.w #$FFFF
    inc a
    sta.w script_layer_y,x
    tdc
    sep #$20
    rep #$10
    rts

; @routine CD:1D98 BattleGfxScreenShake
; WHAT IT DOES: Screen script opcode: starts or ends a shaking of the backgrounds.
; HOW: With the top bit of the first operand set it ends. Otherwise there are, for the way across and
; then for the way down, the strength to begin with, the strength to come to and the frames
; between two changes of it, and last the bits that say which background shakes which way. A way with
; both strengths 0 stays off. There are always 8 operands.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1D98, $CD1D98)
BattleGfxScreenShake:
    lda.b [screen_script_pointer]
    bmi .L1
    stz.w shake_x_count
    stz.w shake_x_fade_count
    stz.w shake_y_count
    stz.w shake_y_fade_count
    lda.b #$01
    sta.w shake_x_period
    sta.w shake_y_period
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w shake_x_strength
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_x_goal
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_x_fade_period
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_y_strength
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_y_goal
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_y_fade_period
    iny
    lda.b [screen_script_pointer],y
    sta.w shake_layers
    lda.w shake_x_strength
    ora.w shake_x_goal
    sta.w shake_x_on
    lda.w shake_y_strength
    ora.w shake_y_goal
    sta.w shake_y_on
    bra .L2
.L1:
    stz.w shake_x_on
    stz.w shake_y_on
    stz.w shake_layers
.L2:
    rep #$20
    lda.b screen_script_pointer
    clc
    adc.w #$0007
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:1FA0 BattleGfxScreenPinToTriangle
; WHAT IT DOES: Screen script opcode: pins the layer to the middle of a triangle.
; HOW: The operand is the triangle, whose middle is worked out first.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1FA0, $CD1FA0)
BattleGfxScreenPinToTriangle:
    jsr.w BattleGfxScreenTriangleMiddle
    lda.b [screen_script_pointer]
    tay
    ldx.b screen_script_record
    rep #$20
    lda.w triangle_x,y
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_x,x
    lda.w triangle_y,y
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_y,x
    tdc
    sep #$20
    rts

; @routine CD:1FC8 BattleGfxScreenRipple
; WHAT IT DOES: Screen script opcode: lets the picture ripple like something seen through water.
; HOW: Fills a scroll table for 212 lines, two lines an entry. The way across is a sine that goes a
; step on each entry and starts at the frame counter; the way down is a slower and flatter one, added
; to the place the layer has. The operand is read and not used.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1FC8, $CD1FC8)
BattleGfxScreenRipple:
    lda.b [screen_script_pointer]
    sta.b screen_scratch
    rep #$20
    lda.w script_layer_y
    clc
    adc.w script_moved_y
    sta.b screen_scratch+4
    tdc
    sep #$20
    lda.b battle_frame_count
    tax
    stx.b screen_scratch
    asl a
    asl a
    tax
    stx.b screen_scratch+2
    tdc
    tay
.L1:
    lda.b screen_scratch+2
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$32
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxRippleAcross
    bcc .L4
.L2:
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxRippleDown
    bra .L5
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$32
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    jsr.w BattleGfxRippleAcross
    bcs .L2
.L4:
    lda.l RDMPYH
    jsr.w BattleGfxRippleDown
.L5:
    inc.b screen_scratch
    inc.b screen_scratch+2
    rep #$20
    tya
    clc
    adc.w #$0008
    tay
    tdc
    sep #$20
    cpy.w #$0350
    bne .L1
    rts

; @routine CD:204B BattleGfxRippleAcross
; WHAT IT DOES: Puts the way across of the ripple into two lines of the scroll table, and starts the
; multiplication for the way down.
; HOW: The byte is widened with its sign. The sine is a table of sizes; its sign is that of the angle.
; WAITS: no; the caller reads the product.
; Entry: the way across, the lines' place in the table, whether the way is negative. Exit: the
; accumulator, of which only the high byte counts, and whether the product must be negated.
    %at($CD204B, $CD204B)
BattleGfxRippleAcross:
    bpl .L2
    rep #$20
    ora.w #$FF00
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    tdc
    sep #$20
    lda.b screen_scratch
    bpl .L1
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$0F
    sta.l WRMPYB
    sec
    rts
.L1:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$0F
    sta.l WRMPYB
    clc
    rts
.L2:
    rep #$20
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    sep #$20
    lda.b screen_scratch
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$0F
    sta.l WRMPYB
    sec
    rts
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b #$0F
    sta.l WRMPYB
    clc
    rts

; @routine CD:20B1 BattleGfxRippleDown
; WHAT IT DOES: Puts the way down of the ripple into two lines of the scroll table.
; HOW: 32 more than the ripple, widened with its sign, plus the place the layer has.
; WAITS: no.
; Entry: the way down, the lines' place in the table. Exit: nothing.
    %at($CD20B1, $CD20B1)
BattleGfxRippleDown:
    clc
    adc.b #$20
    bpl .L1
    rep #$21
    ora.w #$FF00
    adc.b screen_scratch+4
    sta.w line_table_one_lead+2,y
    sta.w line_table_one+2,y
    sep #$20
    rts
.L1:
    rep #$21
    adc.b screen_scratch+4
    sta.w line_table_one_lead+2,y
    sta.w line_table_one+2,y
    sep #$20
    rts

; @routine CD:253B BattleGfxScreenWave
; WHAT IT DOES: Screen script opcode: lets backgrounds sway in waves that run along the lines.
; HOW: Operands: which backgrounds (bits 5 to 7) and how often the wave moves on (a mask for the frame
; counter), the strength, the speed. The top bit of the speed asks for a full table of 64 entries for
; the way of the third background's scroll table; without it there are 32 entries with steps twice
; as large. The first background stays still in a battle with a special enemy of the first kind.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD253B, $CD253B)
BattleGfxScreenWave:
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.b screen_scratch
    iny
    lda.b [screen_script_pointer]
    and.b #$1F
    sta.b screen_scratch+2
    lda.b [screen_script_pointer],y
    bpl .L7
    and.b #$7F
    sta.b screen_scratch+4
    sep #$10
    lda.b battle_frame_count
    and.b screen_scratch+2
    bne .L1
    lda.w wave_angle
    clc
    adc.b screen_scratch+4
    sta.w wave_angle
.L1:
    lda.w wave_angle
    tax
    tdc
    tay
.L2:
    txa
    bpl .L5
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
.L3:
    bpl .L4
    sta.w wave_offsets,y
    lda.b #$FF
    sta.w wave_offsets+1,y
    bra .L6
.L4:
    sta.w wave_offsets,y
    tdc
    sta.w wave_offsets+1,y
    bra .L6
.L5:
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    bra .L3
.L6:
    txa
    clc
    adc.b #$04
    tax
    iny
    iny
    iny
    iny
    bne .L2
    lda.b #$03
    sta.w scroll_builder
    jmp.w .L14
.L7:
    sep #$10
    lda.b battle_frame_count
    and.b screen_scratch+2
    bne .L8
    lda.w wave_angle
    clc
    adc.b [screen_script_pointer],y
    sta.w wave_angle
.L8:
    lda.w wave_angle
    tax
    tdc
    tay
.L9:
    txa
    bpl .L12
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch
    sta.l WRMPYB
    iny
    iny
    iny
    iny
    lda.l RDMPYH
    eor.b #$FF
    inc a
.L10:
    bpl .L11
    sta.w wave_offsets-4,y
    lda.b #$FF
    sta.w wave_offsets-3,y
    bra .L13
.L11:
    sta.w wave_offsets-4,y
    tdc
    sta.w wave_offsets-3,y
    bra .L13
.L12:
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch
    sta.l WRMPYB
    iny
    iny
    iny
    iny
    lda.l RDMPYH
    bra .L10
.L13:
    txa
    clc
    adc.b #$08
    tax
    cpy.b #$80
    bne .L9
    lda.b #$02
    sta.w scroll_builder
.L14:
    rep #$10
    tdc
    tax
    stx.w battle_bg1_waves
    stx.w battle_bg2_waves
    stx.w battle_bg3_waves
    lda.b [screen_script_pointer]
    asl a
    rol.w battle_bg3_waves
    asl a
    rol.w battle_bg2_waves
    asl a
    rol.w battle_bg1_waves
    ldy.b screen_script_pointer
    iny
    iny
    sty.b screen_script_pointer
    lda.w special_enemy_kind
    and.b #$7F
    cmp.b #$01
    bne .L15
    tdc
    tax
    stx.w battle_bg1_waves
.L15:
    rts

; @routine CD:2DD6 BattleGfxScreenMoveLayer
; WHAT IT DOES: Screen script opcode: moves the script's layer in one of eight directions.
; HOW: Bits 0 to 4 of the operand are the distance less 1, bits 5 to 7 the direction.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2DD6, $CD2DD6)
BattleGfxScreenMoveLayer:
    lda.b [screen_script_pointer]
    and.b #$1F
    inc a
    tax
    stx.b screen_scratch
    lda.b [screen_script_pointer]
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    jmp.w (BattleGfxMoveLayerWay,x)

; @routine CD:2DFA BattleGfxLayerUpRight
; WHAT IT DOES: Moves the script's layer up and to the right.
; HOW: The scroll down goes up, the scroll across goes down.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2DFA, $CD2DFA)
BattleGfxLayerUpRight:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_y,x
    adc.b screen_scratch
    sta.w script_moved_y,x
    lda.w script_moved_x,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_x,x
    tdc
    sep #$20
    rts

; @routine CD:2E13 BattleGfxLayerUp
; WHAT IT DOES: Moves the script's layer up.
; HOW: The distance is added to the scroll down.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E13, $CD2E13)
BattleGfxLayerUp:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_y,x
    adc.b screen_scratch
    sta.w script_moved_y,x
    tdc
    sep #$20
    rts

; @routine CD:2E23 BattleGfxLayerUpLeft
; WHAT IT DOES: Moves the script's layer up and to the left.
; HOW: The distance is added to both scrolls.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E23, $CD2E23)
BattleGfxLayerUpLeft:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_y,x
    adc.b screen_scratch
    sta.w script_moved_y,x
    lda.w script_moved_x,x
    clc
    adc.b screen_scratch
    sta.w script_moved_x,x
    tdc
    sep #$20
    rts

; @routine CD:2E3C BattleGfxLayerRight
; WHAT IT DOES: Moves the script's layer to the right.
; HOW: The distance is taken from the scroll across.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E3C, $CD2E3C)
BattleGfxLayerRight:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_x,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_x,x
    tdc
    sep #$20
    rts

; @routine CD:2E4D BattleGfxLayerLeft
; WHAT IT DOES: Moves the script's layer to the left.
; HOW: The distance is added to the scroll across.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E4D, $CD2E4D)
BattleGfxLayerLeft:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_x,x
    clc
    adc.b screen_scratch
    sta.w script_moved_x,x
    tdc
    sep #$20
    rts

; @routine CD:2E5E BattleGfxLayerDownRight
; WHAT IT DOES: Moves the script's layer down and to the right.
; HOW: The distance is taken from both scrolls.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E5E, $CD2E5E)
BattleGfxLayerDownRight:
    ldx.b screen_script_record
    rep #$20
    lda.w script_moved_y,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_y,x
    lda.w script_moved_x,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_x,x
    tdc
    sep #$20
    rts

; @routine CD:2E78 BattleGfxLayerDown
; WHAT IT DOES: Moves the script's layer down.
; HOW: The distance is taken from the scroll down.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E78, $CD2E78)
BattleGfxLayerDown:
    ldx.b screen_script_record
    rep #$20
    lda.w script_moved_y,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_y,x
    tdc
    sep #$20
    rts

; @routine CD:2E89 BattleGfxLayerDownLeft
; WHAT IT DOES: Moves the script's layer down and to the left.
; HOW: The scroll across goes up, the scroll down goes down.
; WAITS: no.
; Entry: the distance in a scratch word. Exit: 0.
    %at($CD2E89, $CD2E89)
BattleGfxLayerDownLeft:
    ldx.b screen_script_record
    rep #$21
    lda.w script_moved_x,x
    adc.b screen_scratch
    sta.w script_moved_x,x
    lda.w script_moved_y,x
    sec
    sbc.b screen_scratch
    sta.w script_moved_y,x
    tdc
    sep #$20
    rts

; The jump table of BattleGfxScreenMoveLayer.
    %at($CD2DEA, $CD2DEA)
BattleGfxMoveLayerWay:
    dw lo16(BattleGfxLayerDownLeft)
    dw lo16(BattleGfxLayerDown)
    dw lo16(BattleGfxLayerDownRight)
    dw lo16(BattleGfxLayerLeft)
    dw lo16(BattleGfxLayerRight)
    dw lo16(BattleGfxLayerUpLeft)
    dw lo16(BattleGfxLayerUp)
    dw lo16(BattleGfxLayerUpRight)
