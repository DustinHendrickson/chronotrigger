; Full-screen effects of battle: the engine that runs their scripts. Two scripts run side by side,
; each with a record of 16 bytes, and every step may show another tile map.
; 
; In a script a byte below $7F shows a tile map and ends the step, $7F only ends the step, $FF ends
; the script, and everything else is an opcode with its operands behind it. While an opcode runs, the
; script pointer stands at its first operand. The engine moves it on by one afterwards, so an opcode
; with several operands adds the rest itself, and one without takes one back.
; 
; `kept` in these routines is the 16-bit accumulator the original is entered with. Reading a byte
; leaves its high half alone, and that half goes into every index made from the byte.

; @routine CD:15D5 BattleGfxStartScreenScript
; WHAT IT DOES: Starts one of the two scripts of a full-screen effect.
; HOW: A table gives the script's place. Its first byte is the number of frames a step lasts; the
; script proper follows. The countdown and the mark that it runs are counted up from 0.
; WAITS: no.
; Entry: the script's number, the record ($00 or $10). Exit: 0.
    %at($CD15D5, $CD15D5)
BattleGfxStartScreenScript:
    phy
    phx
    phx
    rep #$20
    asl a
    tax
    lda.l screen_script_addresses,x
    sta.b shake_setting
    tdc
    sep #$20
    tay
    plx
    lda.b #$D1
    sta.b screen_scratch_offset
    sta.w script_bank,x
    lda.b [shake_setting],y
    and.b #$0F
    sta.w script_step_frames,x
    inc.w script_step_countdown,x
    rep #$20
    lda.b shake_setting
    inc a
    sta.w script_pointer,x
    tdc
    sep #$20
    inc.w script_running,x
    plx
    ply
    rts

; @routine CD:1609 BattleGfxRunScreenScripts
; WHAT IT DOES: The frame's work on a full-screen effect: gives each script whose time has come its
; next step, and ends the effect when both have ended.
; HOW: The kind of scroll table is set back first; opcodes choose another one every frame they need
; it. A few effects start from 0, the others from 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1609, $CD1609)
BattleGfxRunScreenScripts:
    lda.w layers_to_restore
    bne .L5
    lda.w effect_running
    beq .L5
    jsr.w BattleGfxEffectUsesLayers
    bcc .L1
    lda.b #$01
.L1:
    sta.w scroll_builder
    tdc
    tax
    tay
.L2:
    lda.w script_running,x
    beq .L3
    dec.w script_step_countdown,x
    bne .L4
    lda.w script_step_frames,x
    sta.w script_step_countdown,x
    phy
    jsr.w BattleGfxScreenScriptStep
    ply
    bra .L4
.L3:
    iny
.L4:
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    tdc
    sep #$20
    cpx.w #$0020
    bne .L2
    cpy.w #$0002
    bne .L5
    stz.w effect_running
    inc.w layers_to_restore
.L5:
    rts

; @routine CD:1654 BattleGfxScreenScriptStep
; WHAT IT DOES: Runs a script up to the end of its step.
; HOW: Opcodes are done one after the other until a byte that ends the step. The byte of a tile map,
; plus the script's frame offset, is a number of maps of $200 bytes in the buffer; it is noted for
; the transfer.
; WAITS: no.
; Entry: only the high byte of the accumulator, the record. Exit: nothing.
    %at($CD1654, $CD1654)
BattleGfxScreenScriptStep:
    phx
    ldy.w script_pointer,x
    sty.b screen_script_pointer
    lda.w script_bank,x
    sta.b screen_script_pointer+2
.L1:
    lda.b [screen_script_pointer]
    bmi .L3
    cmp.b #$7F
    bne .L2
    rep #$20
    lda.b screen_script_pointer
    inc a
    sta.w script_pointer,x
    tdc
    sep #$20
    bra .L4
.L2:
    clc
    adc.w script_frame_offset,x
    rep #$20
    xba
    asl a
    clc
    adc.w #$D000
    sta.w effect_map_source
    lda.b screen_script_pointer
    inc a
    sta.w script_pointer,x
    tdc
    sep #$20
    inc.w effect_map_ready
    bra .L4
.L3:
    cmp.b #$FF
    beq .L5
    jsr.w BattleGfxScreenScriptOpcode
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    bra .L1
.L4:
    plx
    rts
.L5:
    stz.w script_running,x
    plx
    rts

; @routine CD:16A6 BattleGfxScreenScriptOpcode
; WHAT IT DOES: Does one opcode of a screen script.
; HOW: The byte without its top bit, doubled, is the index of the routine. The script pointer goes on
; to the first operand, and the record's number is kept where every opcode finds it.
; WAITS: no.
; Entry: the opcode in the low byte, the record. Exit: the accumulator, of which only the high byte
; counts, and the record.
    %at($CD16A6, $CD16A6)
BattleGfxScreenScriptOpcode:
    stx.b screen_script_record
    asl a
    tax
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    jsr.w (BattleGfxScreenOpcode,x)
    ldx.b screen_script_record
    rts

; @routine CD:17A9 BattleGfxScreenSetByte
; WHAT IT DOES: Screen script opcode: puts a byte anywhere in the first bank of work RAM.
; HOW: Operands: the value, then the address as a word.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD17A9, $CD17A9)
BattleGfxScreenSetByte:
    lda.b [screen_script_pointer]
    pha
    ldy.w #$0001
    rep #$20
    lda.b [screen_script_pointer],y
    tax
    inc.b screen_script_pointer
    tdc
    sep #$20
    pla
    sta.w gfx_scratch_00,x
    rts

; @routine CD:18C8 BattleGfxScreenCountUp
; WHAT IT DOES: Screen script opcode: adds 1 to one of the 16 variables that screen scripts share
; with the battle's animation scripts.
; HOW: The operand is the variable's number.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD18C8, $CD18C8)
BattleGfxScreenCountUp:
    lda.b [screen_script_pointer]
    tax
    inc.w script_variables,x
    rts

; @routine CD:19C2 BattleGfxScreenAddToVariable
; WHAT IT DOES: Screen script opcode: adds a number to one of the shared variables, or clears it.
; HOW: With the top bit of the first operand set the variable is cleared and the second operand
; goes unused.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD19C2, $CD19C2)
BattleGfxScreenAddToVariable:
    lda.b [screen_script_pointer]
    bmi .L1
    tax
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.b screen_scratch
    lda.w script_variables,x
    clc
    adc.b screen_scratch
    sta.w script_variables,x
    bra .L2
.L1:
    and.b #$7F
    tax
    stz.w script_variables,x
.L2:
    ldx.b screen_script_pointer
    inx
    stx.b screen_script_pointer
    rts

; @routine CD:1D4D BattleGfxScreenCountLast
; WHAT IT DOES: Screen script opcode: adds 1 to the last of the shared variables, without an operand.
; HOW: Animation scripts that wait for the variable go on. Other opcodes use it as a radius.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1D4D, $CD1D4D)
BattleGfxScreenCountLast:
    inc.w script_variables+15
    ldy.b screen_script_pointer
    dey
    sty.b screen_script_pointer
    rts

; @routine CD:1F4D BattleGfxScreenMapPlace
; WHAT IT DOES: Screen script opcode: chooses where in video memory the next tile map goes.
; HOW: The operand is the index the transfer uses once and then sets back to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1F4D, $CD1F4D)
BattleGfxScreenMapPlace:
    lda.b [screen_script_pointer]
    sta.w effect_map_place
    rts

; @routine CD:2DCB BattleGfxScreenSetSpeed
; WHAT IT DOES: Screen script opcode: sets how many frames each step of the script lasts from now on.
; HOW: The number goes to the running countdown too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2DCB, $CD2DCB)
BattleGfxScreenSetSpeed:
    ldx.b screen_script_record
    lda.b [screen_script_pointer]
    sta.w script_step_frames,x
    sta.w script_step_countdown,x
    rts

; The jump table of BattleGfxScreenScriptOpcode.
    %at($CD16B5, $CD16B5)
BattleGfxScreenOpcode:
    dw lo16(BattleGfxScreenSpecial)
    dw lo16(BattleGfxScreenSetSpeed)
    dw lo16(BattleGfxScreenMoveLayer)
    dw lo16(BattleGfxScreenLoopStart)
    dw lo16(BattleGfxScreenLoopEnd)
    dw lo16(BattleGfxScreenFrameLoopStart)
    dw lo16(BattleGfxScreenFrameLoopEnd)
    dw lo16(BattleGfxScreenLayout)
    dw lo16(BattleGfxScreenClearWindow)
    dw lo16(BattleGfxScreenCircleMove)
    dw lo16(BattleGfxScreenCircleSet)
    dw lo16(BattleGfxScreenDrawCircle)
    dw lo16(BattleGfxScreenSavePositions)
    dw lo16(BattleGfxScreenLoadPositions)
    dw lo16(BattleGfxScreenColorChange)
    dw lo16(BattleGfxScreenWave)
    dw lo16(BattleGfxScreenMosaicStep)
    dw lo16(BattleGfxScreenCall)
    dw lo16(BattleGfxScreenReturn)
    dw lo16(BattleGfxScreenLayersAndMath)
    dw lo16(BattleGfxScreenWindowsBg12)
    dw lo16(BattleGfxScreenWindowsBg34)
    dw lo16(BattleGfxScreenWindowsSprites)
    dw lo16(BattleGfxScreenTurningLine)
    dw lo16(BattleGfxScreenWindowLogic)
    dw lo16(BattleGfxScreenWindowLogicSprites)
    dw lo16(BattleGfxScreenMathControl)
    dw lo16(BattleGfxScreenMathLayers)
    dw lo16(BattleGfxScreenFixedColor)
    dw lo16(BattleGfxScreenMainLayers)
    dw lo16(BattleGfxScreenSubLayers)
    dw lo16(BattleGfxScreenMainWindowLayers)
    dw lo16(BattleGfxScreenSubWindowLayers)
    dw lo16(BattleGfxScreenDrawTriangle)
    dw lo16(BattleGfxScreenTriangleSet)
    dw lo16(BattleGfxScreenTriangleMove)
    dw lo16(BattleGfxScreenTriangleCorners)
    dw lo16(BattleGfxScreenSaveTriangles)
    dw lo16(BattleGfxScreenLoadTriangles)
    dw lo16(BattleGfxScreenSolidSet)
    dw lo16(BattleGfxScreenTriangleMoveSolid)
    dw lo16(BattleGfxScreenBackUntilVariable)
    dw lo16(BattleGfxScreenPinToTarget)
    dw lo16(BattleGfxScreenCircleOnTarget)
    dw lo16(BattleGfxScreenBeamAlongSecondPair)
    dw lo16(BattleGfxScreenTriangleMiddle)
    dw lo16(BattleGfxScreenDrawScaledTriangle)
    dw lo16(BattleGfxScreenTriangleOnParty)
    dw lo16(BattleGfxScreenMode)
    dw lo16(BattleGfxScreenTriangleScale)
    dw lo16(BattleGfxScreenKeepWindow)
    dw lo16(BattleGfxScreenRipple)
    dw lo16(BattleGfxScreenPinToTriangle)
    dw lo16(BattleGfxScreenDrawSquare)
    dw lo16(BattleGfxScreenDrawSquare)
    dw lo16(BattleGfxScreenMapPlace)
    dw lo16(BattleGfxScreenDrawBeamTriangle)
    dw lo16(BattleGfxScreenColors)
    dw lo16(BattleGfxScreenSolidSpin)
    dw lo16(BattleGfxScreenSolidModel)
    dw lo16(BattleGfxScreenSolidTurn)
    dw lo16(BattleGfxScreenCircleStyle)
    dw lo16(BattleGfxScreenSolidThirdModel)
    dw lo16(BattleGfxScreenBackWhileColors)
    dw lo16(BattleGfxScreenShake)
    dw lo16(BattleGfxScreenWaitLine)
    dw lo16(BattleGfxScreenTriangleGrow)
    dw lo16(BattleGfxScreenCountLast)
    dw lo16(BattleGfxScreenSpiral)
    dw lo16(BattleGfxScreenCircleTarget)
    dw lo16(BattleGfxScreenTriangleRock)
    dw lo16(BattleGfxScreenTriangleToEnemyHeight)
    dw lo16(BattleGfxScreenToEnemyHeight)
    dw lo16(BattleGfxScreenFightersOtherPalettes)
    dw lo16(BattleGfxScreenJump)
    dw lo16(BattleGfxScreenJumpIfSpecialEnemy)
    dw lo16(BattleGfxPointDirection)
    dw lo16(BattleGfxScreenStartSwing)
    dw lo16(BattleGfxScreenSwingStep)
    dw lo16(BattleGfxScreenEchoWindowOpposite)
    dw lo16(BattleGfxScreenJumpByLowNibble)
    dw lo16(BattleGfxScreenJumpByHighNibble)
    dw lo16(BattleGfxScreenColorsFromVariable)
    dw lo16(BattleGfxScreenCircleGrow)
    dw lo16(BattleGfxScreenCircleShrink)
    dw lo16(BattleGfxScreenBackUntilGone)
    dw lo16(BattleGfxScreenBackUntilWide)
    dw lo16(BattleGfxScreenScatter)
    dw lo16(BattleGfxScreenAddToVariable)
    dw lo16(BattleGfxScreenBeamBetweenPoints)
    dw lo16(BattleGfxScreenConeToTarget)
    dw lo16(BattleGfxScreenEchoWindow)
    dw lo16(BattleGfxScreenSound)
    dw lo16(BattleGfxScreenTriangleOnTargetsFar)
    dw lo16(BattleGfxScreenHoldFighters)
    dw lo16(BattleGfxScreenPinAtRandom)
    dw lo16(BattleGfxScreenKeepSprites)
    dw lo16(BattleGfxScreenSwapSpritePalettes)
    dw lo16(BattleGfxScreenNoLineWait)
    dw lo16(BattleGfxScreenTriangleOnTargets)
    dw lo16(BattleGfxScreenSoundAtPoint)
    dw lo16(BattleGfxScreenCountUp)
    dw lo16(BattleGfxScreenHoldColorCycles)
    dw lo16(BattleGfxScreenSplitLines)
    dw lo16(BattleGfxScreenBandHeight)
    dw lo16(BattleGfxScreenBandWidth)
    dw lo16(BattleGfxScreenBackdropColor)
    dw lo16(BattleGfxScreenSwirl)
    dw lo16(BattleGfxScreenStretch)
    dw lo16(BattleGfxScreenDriftWave)
    dw lo16(BattleGfxScreenCurtain)
    dw lo16(BattleGfxScreenColorsCount)
    dw lo16(BattleGfxScreenRadiusFromVariable)
    dw lo16(BattleGfxScreenBackWhileLoading)
    dw lo16(BattleGfxScreenLoadGraphics)
    dw lo16(BattleGfxScreenSwirlRunning)
    dw lo16(BattleGfxScreenSwayingBeam)
    dw lo16(BattleGfxScreenLayerMask)
    dw lo16(BattleGfxScreenBackUntilSignal)
    dw lo16(BattleGfxScreenColorStage)
    dw lo16(BattleGfxScreenCopyColor)
    dw lo16(BattleGfxScreenSetByte)
