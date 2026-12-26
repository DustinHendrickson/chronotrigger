; The animation scripts of the battle: running their sixteen parts, and the commands that end a part,
; wait, and call one piece of script from another. Parts 0 to 2 are for who acts and the two helpers,
; 3 for the first target, 4 for all targets, 8 to 15 for the effect's own sprites 0 to 7.

; @routine C1:4BBE BattleGfxRunScriptParts
; WHAT IT DOES: Gives every part of the action's script that is under way its turn in this frame.
; HOW: The parts for fighters come first, that for all targets only if there are any, then those for
; sprites. While the numbers of damage are up, the sprites' parts stand still.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C14BBE, $C14C43)
BattleGfxRunScriptParts:
    lda.w script_part_active
    beq .L1
    ldy.w #$0000
    lda.b #$00
    jsr.w BattleGfxRunScriptPart
.L1:
    lda.w script_part_active+1
    beq .L2
    ldy.w #$0001
    lda.b #$04
    jsr.w BattleGfxRunScriptPart
.L2:
    lda.w script_part_active+2
    beq .L3
    ldy.w #$0002
    lda.b #$08
    jsr.w BattleGfxRunScriptPart
.L3:
    lda.w script_part_active+3
    beq .L4
    ldy.w #$0003
    lda.b #$0C
    jsr.w BattleGfxRunScriptPart
.L4:
    lda.w script_part_active+4
    beq .L5
    lda.w number_records+253
    ora.w number_records+254
    beq .L5
    ldy.w #$0004
    lda.b #$10
    jsr.w BattleGfxRunScriptPart
.L5:
    lda.w numbers_shown
    beq .L6
    jmp.w .L14
.L6:
    lda.w script_part_active+8
    beq .L7
    stz.w script_sprite
    ldy.w #$0008
    lda.b #$20
    jsr.w BattleGfxRunScriptPart
.L7:
    lda.w script_part_active+9
    beq .L8
    lda.b #$01
    sta.w script_sprite
    ldy.w #$0009
    lda.b #$24
    jsr.w BattleGfxRunScriptPart
.L8:
    lda.w script_part_active+10
    beq .L9
    lda.b #$02
    sta.w script_sprite
    ldy.w #$000A
    lda.b #$28
    jsr.w BattleGfxRunScriptPart
.L9:
    lda.w script_part_active+11
    beq .L10
    lda.b #$03
    sta.w script_sprite
    ldy.w #$000B
    lda.b #$2C
    jsr.w BattleGfxRunScriptPart
.L10:
    lda.w script_part_active+12
    beq .L11
    lda.b #$04
    sta.w script_sprite
    ldy.w #$000C
    lda.b #$30
    jsr.w BattleGfxRunScriptPart
.L11:
    lda.w script_part_active+13
    beq .L12
    lda.b #$05
    sta.w script_sprite
    ldy.w #$000D
    lda.b #$34
    jsr.w BattleGfxRunScriptPart
.L12:
    lda.w script_part_active+14
    beq .L13
    lda.b #$06
    sta.w script_sprite
    ldy.w #$000E
    lda.b #$38
    jsr.w BattleGfxRunScriptPart
.L13:
    lda.w script_part_active+15
    beq .L14
    lda.b #$07
    sta.w script_sprite
    ldy.w #$000F
    lda.b #$3C
    jsr.w BattleGfxRunScriptPart
.L14:
    rts

; @routine C1:4C9E BattleGfxRunScriptPart
; WHAT IT DOES: Runs one part of a script until a command says that it is enough for this frame.
; HOW: A part that waits only counts down. Else its commands are looked up one after the other; each
; moves the script on by itself, and sets a mark if the next one is to be run at once. The place is
; kept in a list of four bytes a part.
; WAITS: no.
; Entry: four times the part's number, and its number. Exit: A's high byte.
    %at($C14C9E, $C14D23)
BattleGfxRunScriptPart:
    sta.w script_part_offset
    tax
    lda.w script_part_pointers,x
    sta.b anim_script_pointer
    lda.w script_part_pointers+1,x
    sta.b anim_script_pointer+1
    lda.w script_part_pointers+2,x
    sta.b anim_script_pointer+2
    sty.w anim_script_slot
    tyx
    lda.w script_part_waits,x
    beq .L1
    dec.w script_part_waits,x
    bra .L3
.L1:
    stz.w script_run_on
    tdc
    tay
    lda.b [anim_script_pointer],y
    sta.w anim_script_command
    cmp.b #$DB
    bcs .L2
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    jsr.w (BattleGfxScriptCommand,x)
    lda.w script_run_on
    bne .L1
.L2:
    lda.w script_part_offset
    tax
    lda.b anim_script_pointer
    sta.w script_part_pointers,x
    lda.b anim_script_pointer+1
    sta.w script_part_pointers+1,x
    lda.b anim_script_pointer+2
    sta.w script_part_pointers+2,x
.L3:
    rts

; @routine C1:4CF0 BattleGfxScriptEndPart
; WHAT IT DOES: The script's command that ends this part of it.
; HOW: Takes the part's mark away; it gets no more turns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14CF0, $C14D75)
BattleGfxScriptEndPart:
    ldx.w anim_script_slot
    stz.w script_part_active,x
    rts

; @routine C1:4CF7 BattleGfxScriptEndAction
; WHAT IT DOES: The script's command that ends the whole animation. All bytes without a command of
; their own do this too.
; HOW: Sets the mark the action's loop looks at, but stays at the command while the numbers of damage
; are still up.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C14CF7, $C14D7C)
BattleGfxScriptEndAction:
    lda.w numbers_shown
    beq .L1
    tdc
    jmp.w BattleGfxScriptAdvance
.L1:
    inc.w action_ended
    rts

; @routine C1:56CC BattleGfxScriptCall
; WHAT IT DOES: The script's command that runs a piece of script kept for all.
; HOW: Keeps the place behind the command for this part, and goes on at the piece the operand picks
; from the list of pointers at the bank's beginning. There is one place to keep: a piece cannot call
; another.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C156CC, $C15751)
BattleGfxScriptCall:
    iny
    lda.b [anim_script_pointer],y
    asl a
    tax
    lda.w script_part_offset
    tay
    rep #$21
    lda.w #$0002
    adc.b anim_script_pointer
    sta.w script_part_return,y
    lda.b anim_script_pointer+2
    adc.w #$0000
    sta.w script_part_return+2,y
    lda.l party_animation_bank,x
    sta.b anim_script_pointer
    lda.w #$00CE
    sta.b anim_script_pointer+2
    tdc
    sep #$20
    inc.w script_run_on
    jmp.w BattleGfxScriptAdvance

; @routine C1:56FB BattleGfxScriptReturn
; WHAT IT DOES: The script's command that goes back to where a common piece was called.
; HOW: Takes the place kept for this part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C156FB, $C15780)
BattleGfxScriptReturn:
    lda.w script_part_offset
    tay
    rep #$20
    lda.w script_part_return,y
    sta.b anim_script_pointer
    lda.w script_part_return+2,y
    sta.b anim_script_pointer+2
    tdc
    sep #$20
    inc.w script_run_on
    jmp.w BattleGfxScriptAdvance

; @routine C1:5714 BattleGfxScriptWait
; WHAT IT DOES: The script's command that waits a number of frames.
; HOW: Sets the part's countdown.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15714, $C15799)
BattleGfxScriptWait:
    iny
    ldx.w anim_script_slot
    lda.b [anim_script_pointer],y
    sta.w script_part_waits,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5722 BattleGfxScriptReturnIfZero
; WHAT IT DOES: The script's command that goes back from a common piece if the fourth of the numbers it
; works with is 0.
; HOW: Else goes on with the next command, in the next frame.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15722, $C157A7)
BattleGfxScriptReturnIfZero:
    lda.w script_memory_y
    beq BattleGfxScriptReturn
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:572C BattleGfxScriptWaitVariable
; WHAT IT DOES: The script's command that waits until one of its variables has a certain value. The
; parts of a script keep time with each other this way.
; HOW: First operand the variable, second the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1572C, $C157B1)
BattleGfxScriptWaitVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    iny
    lda.w script_variables,x
    cmp.b [anim_script_pointer],y
    beq .L1
    tdc
    bra .L2
.L1:
    inc.w script_run_on
    lda.b #$03
.L2:
    jmp.w BattleGfxScriptAdvance

; @routine C1:5743 BattleGfxScriptWaitFirst
; WHAT IT DOES: The script's command that waits until the first of the numbers it works with has a
; certain value.
; HOW: The operand is the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15743, $C157C8)
BattleGfxScriptWaitFirst:
    iny
    lda.b [anim_script_pointer],y
    cmp.w script_number_1
    beq .L1
    tdc
    bra .L2
.L1:
    inc.w script_run_on
    lda.b #$02
.L2:
    jmp.w BattleGfxScriptAdvance

; @routine C1:5756 BattleGfxScriptWaitSecond
; WHAT IT DOES: The same with the second number.
; HOW: The operand is the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15756, $C157DB)
BattleGfxScriptWaitSecond:
    iny
    lda.b [anim_script_pointer],y
    cmp.w script_number_2
    beq .L1
    tdc
    bra .L2
.L1:
    inc.w script_run_on
    lda.b #$02
.L2:
    jmp.w BattleGfxScriptAdvance

; @routine C1:5769 BattleGfxScriptEndIfNoTarget
; WHAT IT DOES: The script's command that ends this part if the action has fewer targets than the
; operand says, so that only as many sprites fly as there are enemies to hit.
; HOW: The list of targets ends with a byte whose top bit is set.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15769, $C157EE)
BattleGfxScriptEndIfNoTarget:
    iny
    lda.b [anim_script_pointer],y
    tax
    lda.w action_targets,x
    bmi .L1
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L1:
    jmp.w BattleGfxScriptEndPart

; @routine C1:5D18 BattleGfxScriptSkipByte
; WHAT IT DOES: A command of the script that does nothing for a frame.
; HOW: Passes over itself and one operand.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15D18, $C15D9D)
BattleGfxScriptSkipByte:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; The jump table of BattleGfxRunScriptPart.
    %at($C17A6B, $C17AF0)
BattleGfxScriptCommand:
    dw lo16(BattleGfxScriptEndPart)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptPlay)
    dw lo16(BattleGfxScriptPlayOnce)
    dw lo16(BattleGfxScriptShowFirst)
    dw lo16(BattleGfxScriptShowFirst)
    dw lo16(BattleGfxScriptShowFirst)
    dw lo16(BattleGfxScriptOwnSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptSpeed)
    dw lo16(BattleGfxScriptGoTo)
    dw lo16(BattleGfxScriptGoToMark)
    dw lo16(BattleGfxScriptGoToPoint)
    dw lo16(BattleGfxScriptCurveTo)
    dw lo16(BattleGfxScriptCurveToMark)
    dw lo16(BattleGfxScriptCurveToPoint)
    dw lo16(BattleGfxScriptWalkRoundTo)
    dw lo16(BattleGfxScriptWalkRoundToMark)
    dw lo16(BattleGfxScriptWalkRoundToPoint)
    dw lo16(BattleGfxScriptPutAt)
    dw lo16(BattleGfxScriptPutAtMark)
    dw lo16(BattleGfxScriptPutAtPoint)
    dw lo16(BattleGfxScriptFollow)
    dw lo16(BattleGfxScriptFollowNobody)
    dw lo16(BattleGfxScriptCall)
    dw lo16(BattleGfxScriptReturn)
    dw lo16(BattleGfxScriptWait)
    dw lo16(BattleGfxScriptReturnIfZero)
    dw lo16(BattleGfxScriptWaitVariable)
    dw lo16(BattleGfxScriptWaitFirst)
    dw lo16(BattleGfxScriptWaitSecond)
    dw lo16(BattleGfxScriptEndIfNoTarget)
    dw lo16(BattleGfxScriptShowStep)
    dw lo16(BattleGfxScriptInFront)
    dw lo16(BattleGfxScriptInRow)
    dw lo16(BattleGfxScriptHide)
    dw lo16(BattleGfxScriptUnhide)
    dw lo16(BattleGfxScriptClearShift)
    dw lo16(BattleGfxScriptAppear)
    dw lo16(BattleGfxScriptStopSceneryColours)
    dw lo16(BattleGfxScriptStartSceneryColours)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptSetVariable)
    dw lo16(BattleGfxScriptSetFirst)
    dw lo16(BattleGfxScriptSetSecond)
    dw lo16(BattleGfxScriptMarkPoint)
    dw lo16(BattleGfxScriptCountUpVariable)
    dw lo16(BattleGfxScriptCountUpFirst)
    dw lo16(BattleGfxScriptCountUpSecond)
    dw lo16(BattleGfxScriptCountDownVariable)
    dw lo16(BattleGfxScriptCountDownFirst)
    dw lo16(BattleGfxScriptCountDownSecond)
    dw lo16(BattleGfxScriptAddToVariable)
    dw lo16(BattleGfxScriptAddToFirst)
    dw lo16(BattleGfxScriptAddVariableToFirst)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptCopyVariable)
    dw lo16(BattleGfxScriptKeepFirst)
    dw lo16(BattleGfxScriptMarkBeside)
    dw lo16(BattleGfxScriptMarkHere)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptEffectPoint)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptAddWithin)
    dw lo16(BattleGfxScriptSwapSecond)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptSwapSecond)
    dw lo16(BattleGfxScriptSwapThird)
    dw lo16(BattleGfxScriptSwapFourth)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptNumbers)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptComeBack)
    dw lo16(BattleGfxScriptGoAway)
    dw lo16(BattleGfxScriptSkipByte)
    dw lo16(BattleGfxScriptColours)
    dw lo16(BattleGfxScriptStartColourLoop)
    dw lo16(BattleGfxScriptStartColourLoop)
    dw lo16(BattleGfxScriptStartColourLoop)
    dw lo16(BattleGfxScriptStartColourLoop)
    dw lo16(BattleGfxScriptStopColourLoop)
    dw lo16(BattleGfxScriptStopColourLoop)
    dw lo16(BattleGfxScriptStopColourLoop)
    dw lo16(BattleGfxScriptStopColourLoop)
    dw lo16(BattleGfxScriptColourFighters)
    dw lo16(BattleGfxScriptOwnColours)
    dw lo16(BattleGfxScriptStartColourRound)
    dw lo16(BattleGfxScriptFlicker)
    dw lo16(BattleGfxScriptStopColourRound)
    dw lo16(BattleGfxScriptShowAllSprites)
    dw lo16(BattleGfxScriptHideAllSprites)
    dw lo16(BattleGfxScriptShowSprite)
    dw lo16(BattleGfxScriptHideSprite)
    dw lo16(BattleGfxScriptTurn)
    dw lo16(BattleGfxScriptSpriteBefore)
    dw lo16(BattleGfxScriptSpriteBehind)
    dw lo16(BattleGfxScriptHeadAs)
    dw lo16(BattleGfxScriptHeadAlong)
    dw lo16(BattleGfxScriptHeadAside)
    dw lo16(BattleGfxScriptSound)
    dw lo16(BattleGfxScriptSound)
    dw lo16(BattleGfxScriptSoundAtPoint)
    dw lo16(BattleGfxScriptSoundAtPoint)
    dw lo16(BattleGfxScriptWeaponSound)
    dw lo16(BattleGfxScriptWeaponSecondSound)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptShakeScreen)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptTieEffectPoint)
    dw lo16(BattleGfxScriptHead)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptLeapPoint)
    dw lo16(BattleGfxScriptLeapMemory)
    dw lo16(BattleGfxScriptDipPoint)
    dw lo16(BattleGfxScriptDipMemory)
    dw lo16(BattleGfxScriptLeapPoint)
    dw lo16(BattleGfxScriptLeapMemory)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptWalkOn)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptAfterImages)
    dw lo16(BattleGfxScriptAfterImagesEnd)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptWalkSteps)
    dw lo16(BattleGfxScriptWalkStepsFree)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptCirclePoint)
    dw lo16(BattleGfxScriptCircleMemory)
    dw lo16(BattleGfxScriptEllipsePoint)
    dw lo16(BattleGfxScriptEllipseMemory)
    dw lo16(BattleGfxScriptShiftDown)
    dw lo16(BattleGfxScriptShiftBack)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptFigureMarkAdd)
    dw lo16(BattleGfxScriptFigureMarkClear)
    dw lo16(BattleGfxScriptHighLeap)
    dw lo16(BattleGfxScriptDashToPeak)
    dw lo16(BattleGfxScriptLeapWait)
    dw lo16(BattleGfxScriptDashWait)
    dw lo16(BattleGfxScriptMoveUntilDone)
    dw lo16(BattleGfxScriptRememberWayPoint)
    dw lo16(BattleGfxScriptShake)
    dw lo16(BattleGfxScriptSetPriority)
    dw lo16(BattleGfxScriptResetPriority)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
    dw lo16(BattleGfxScriptEndAction)
