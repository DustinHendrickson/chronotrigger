; Full-screen effects of battle, script opcodes: which layers show, how they mix, windows, mosaic
; and single colours. The opcodes write copies in work RAM, which the frame's work sends to the
; registers.
; 
; Several operands go through a mask first, so that a script can take layers out for the effects it
; runs on. An operand that is a bit field is in the order of the register it stands for.

; @routine CD:17BE BattleGfxScreenCopyColor
; WHAT IT DOES: Screen script opcode: gives one colour the value of another.
; HOW: Operands: the colour to take, the colour to set. Done in both copies of the palette.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD17BE, $CD17BE)
BattleGfxScreenCopyColor:
    lda.b [screen_script_pointer]
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    rep #$20
    asl a
    tay
    txa
    asl a
    tax
    lda.w screen_palettes,x
    sta.w screen_palettes,y
    lda.w shown_palettes,x
    sta.w shown_palettes,y
    inc.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:17FF BattleGfxScreenLayerMask
; WHAT IT DOES: Screen script opcode: sets the mask that later opcodes put over their layers.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD17FF, $CD17FF)
BattleGfxScreenLayerMask:
    lda.b [screen_script_pointer]
    sta.w layers_allowed
    rts

; @routine CD:1864 BattleGfxScreenBackdropColor
; WHAT IT DOES: Screen script opcode: sets colour 0, which shows where no layer has a dot.
; HOW: The operand is a word. Done in both copies of the palette.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1864, $CD1864)
BattleGfxScreenBackdropColor:
    rep #$20
    lda.b [screen_script_pointer]
    sta.w screen_palettes
    sta.w shown_palettes
    inc.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:20ED BattleGfxScreenMode
; WHAT IT DOES: Screen script opcode: sets the background mode for the part of the screen where the
; effect shows.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD20ED, $CD20ED)
BattleGfxScreenMode:
    lda.b [screen_script_pointer]
    sta.w screen_mode
    rts

; @routine CD:2EF7 BattleGfxScreenMosaicStep
; WHAT IT DOES: Screen script opcode: makes the mosaic blocks larger or smaller.
; HOW: The upper half of the operand names the backgrounds, the lower half is the change. The top
; bit, which also is the fourth background's, means smaller. The size stays from 0 to 15.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 where the size stopped at 0.
    %at($CD2EF7, $CD2EF7)
BattleGfxScreenMosaicStep:
    lda.b [screen_script_pointer]
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    sta.b screen_scratch
    lda.b [screen_script_pointer]
    bmi .L3
    and.b #$0F
    sta.b screen_scratch+2
    lda.w screen_mode+1
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    clc
    adc.b screen_scratch+2
    sta.b screen_scratch+4
    and.b #$F0
    beq .L1
    lda.b #$0F
    bra .L2
.L1:
    lda.b screen_scratch+4
.L2:
    asl a
    asl a
    asl a
    asl a
    ora.b screen_scratch
    bra .L6
.L3:
    and.b #$0F
    sta.b screen_scratch+2
    lda.w screen_mode+1
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    sec
    sbc.b screen_scratch+2
    sta.b screen_scratch+4
    and.b #$F0
    beq .L4
    tdc
    bra .L5
.L4:
    lda.b screen_scratch+4
.L5:
    asl a
    asl a
    asl a
    asl a
    ora.b screen_scratch
.L6:
    sta.w screen_mode+1
    rts

; @routine CD:2F6E BattleGfxScreenLayersAndMath
; WHAT IT DOES: Screen script opcode: sets the layers mixed in and the two colour math registers.
; HOW: Operands: the layers of the second screen, the colour math control, the layers math works on.
; The last goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2F6E, $CD2F6E)
BattleGfxScreenLayersAndMath:
    lda.b [screen_script_pointer]
    sta.w screen_layers+1
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w colour_math
    iny
    lda.b [screen_script_pointer],y
    and.w layers_allowed
    sta.w colour_math+1
    ldy.b screen_script_pointer
    iny
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:2F8B BattleGfxScreenWindowsBg12
; WHAT IT DOES: Screen script opcode: sets how the windows act on backgrounds 1 and 2.
; HOW: Bit 3 turns the second window of background 1 on; then the lines the effect leaves alone get
; empty windows, otherwise windows over the whole line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2F8B, $CD2F8B)
BattleGfxScreenWindowsBg12:
    lda.b [screen_script_pointer]
    and.b #$08
    beq .L1
    ldx.w #$00FF
    stx.w window_edges_one_wanted
    stx.w window_edges_two_wanted
    bra .L2
.L1:
    ldx.w #$FF00
    stx.w window_edges_one_wanted
    stx.w window_edges_two_wanted
.L2:
    lda.b [screen_script_pointer]
    sta.w window_choice_bg12
    rts

; @routine CD:2FAB BattleGfxScreenWindowsBg34
; WHAT IT DOES: Screen script opcode: sets how the windows act on backgrounds 3 and 4.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2FAB, $CD2FAB)
BattleGfxScreenWindowsBg34:
    lda.b [screen_script_pointer]
    sta.w window_choice_bg34
    rts

; @routine CD:2FB1 BattleGfxScreenWindowsSprites
; WHAT IT DOES: Screen script opcode: sets how the windows act on sprites and on the colour math.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2FB1, $CD2FB1)
BattleGfxScreenWindowsSprites:
    lda.b [screen_script_pointer]
    sta.w window_choice_sprites
    rts

; @routine CD:3017 BattleGfxScreenSubWindowLayers
; WHAT IT DOES: Screen script opcode: sets on which layers of the second screen windows act.
; HOW: The operand goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3017, $CD3017)
BattleGfxScreenSubWindowLayers:
    lda.b [screen_script_pointer]
    and.w layers_allowed
    sta.w window_layers+1
    rts

; @routine CD:3020 BattleGfxScreenMainWindowLayers
; WHAT IT DOES: Screen script opcode: sets on which layers of the main screen windows act.
; HOW: The operand goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3020, $CD3020)
BattleGfxScreenMainWindowLayers:
    lda.b [screen_script_pointer]
    and.w layers_allowed
    sta.w window_layers
    rts

; @routine CD:3029 BattleGfxScreenSubLayers
; WHAT IT DOES: Screen script opcode: sets the layers of the second screen, which are mixed in.
; HOW: The operand goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3029, $CD3029)
BattleGfxScreenSubLayers:
    lda.b [screen_script_pointer]
    and.w layers_allowed
    sta.w screen_layers+1
    rts

; @routine CD:3032 BattleGfxScreenMainLayers
; WHAT IT DOES: Screen script opcode: sets the layers of the main screen.
; HOW: The operand goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3032, $CD3032)
BattleGfxScreenMainLayers:
    lda.b [screen_script_pointer]
    and.w layers_allowed
    sta.w screen_layers
    rts

; @routine CD:303B BattleGfxScreenFixedColor
; WHAT IT DOES: Screen script opcode: sets the fixed colour that is mixed in, or makes it stronger or
; weaker.
; HOW: Operands: the colour's byte, a change of the intensity. With a change of 0 the byte is set;
; otherwise the byte is not used, the planes stay, and the intensity stops at 0 or 31.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD303B, $CD303B)
BattleGfxScreenFixedColor:
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    bmi .L2
    beq .L4
    lda.w fixed_colour_wanted
    and.b #$1F
    clc
    adc.b [screen_script_pointer],y
    sta.b screen_scratch
    and.b #$E0
    beq .L1
    lda.b #$1F
    sta.b screen_scratch
.L1:
    lda.w fixed_colour_wanted
    and.b #$E0
    ora.b screen_scratch
    bra .L5
.L2:
    lda.w fixed_colour_wanted
    and.b #$1F
    clc
    adc.b [screen_script_pointer],y
    sta.b screen_scratch
    and.b #$E0
    beq .L3
    stz.b screen_scratch
.L3:
    lda.w fixed_colour_wanted
    and.b #$E0
    ora.b screen_scratch
    bra .L5
.L4:
    lda.b [screen_script_pointer]
.L5:
    sta.w fixed_colour_wanted
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:3083 BattleGfxScreenMathLayers
; WHAT IT DOES: Screen script opcode: sets the layers colour math works on, and whether it adds,
; subtracts or halves.
; HOW: The operand goes through the mask.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3083, $CD3083)
BattleGfxScreenMathLayers:
    lda.b [screen_script_pointer]
    and.w layers_allowed
    sta.w colour_math+1
    rts

; @routine CD:308C BattleGfxScreenMathControl
; WHAT IT DOES: Screen script opcode: sets the colour math control: where it works and what it mixes.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD308C, $CD308C)
BattleGfxScreenMathControl:
    lda.b [screen_script_pointer]
    sta.w colour_math
    rts

; @routine CD:3092 BattleGfxScreenWindowLogic
; WHAT IT DOES: Screen script opcode: sets how the two windows are joined on the backgrounds.
; HOW: Bits 0 to 5 are the register's; bit 7 is the script's own. The windows of the lines the effect
; leaves alone are set to suit: the first is empty if background 3 has both upper bits, and over the
; whole line otherwise. Bit 7 makes the second one a single dot at the right edge.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3092, $CD3092)
BattleGfxScreenWindowLogic:
    lda.b [screen_script_pointer]
    bmi .L1
    and.b #$30
    cmp.b #$30
    bne .L2
    ldx.w #$00FF
    stx.w window_edges_one_wanted
    bra .L3
.L1:
    ldx.w #$FFFF
    stx.w window_edges_two_wanted
.L2:
    ldx.w #$FF00
    stx.w window_edges_one_wanted
.L3:
    lda.b [screen_script_pointer]
    and.b #$3F
    sta.w window_logic_layers
    rts

; @routine CD:30B8 BattleGfxScreenWindowLogicSprites
; WHAT IT DOES: Screen script opcode: sets how the two windows are joined on sprites and colour math.
; HOW: One operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD30B8, $CD30B8)
BattleGfxScreenWindowLogicSprites:
    lda.b [screen_script_pointer]
    sta.w window_logic_sprites
    rts
