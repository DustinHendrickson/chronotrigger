; Battle animation scripts: the commands that change how fighters look while they stand or
; move: the row of after-images, the shift up or down, the shaking, and what is done with a
; figure when it leaves the battle.

; @routine C1:691B BattleGfxScriptAfterImages
; WHAT IT DOES: Animation command: a fighter draws after-images behind it. Operands: how many
; frames pass between two of them, and a second number of which only the start is noted.
; HOW: Reads the operands, sets the mark to 3 and goes on with what is shared with the command
; that ends them.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C1691B, $C169A0)
BattleGfxScriptAfterImages:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1+1
    lda.b #$03
    sta.b gfx_work_11
    sta.b script_command_mode

; @routine C1:692B BattleGfxScriptSetAfterImages
; WHAT IT DOES: Starts or ends the after-images of one fighter or of all the targets.
; HOW: Puts the four places where the images are drawn on the fighter's own place, sets the
; countdowns to 1 and the mark last. Effect sprites have none.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C1692B, $C169B0)
BattleGfxScriptSetAfterImages:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L4
.L1:
    cmp.b #$04
    bcs .L2
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w after_image_delay,x
    lda.b gfx_work_1+1
    sta.w after_image_second_delay,x
    lda.b #$01
    sta.w after_image_countdown,x
    sta.w after_image_second_countdown,x
    lda.w fighter_x,x
    sta.w after_image_1_x,x
    sta.w after_image_2_x,x
    sta.w after_image_3_x,x
    sta.w after_image_4_x,x
    lda.w fighter_y,x
    sta.w after_image_1_y,x
    sta.w after_image_2_y,x
    sta.w after_image_3_y,x
    sta.w after_image_4_y,x
    lda.b script_command_mode
    sta.w after_image_mark,x
    bra .L4
.L2:
    tdc
    tay
.L3:
    lda.w action_targets,y
    bmi .L4
    tax
    lda.b gfx_work_1
    sta.w after_image_delay,x
    lda.b gfx_work_1+1
    sta.w after_image_second_delay,x
    lda.b #$01
    sta.w after_image_countdown,x
    sta.w after_image_second_countdown,x
    lda.w fighter_x,x
    sta.w after_image_1_x,x
    sta.w after_image_2_x,x
    sta.w after_image_3_x,x
    sta.w after_image_4_x,x
    lda.w fighter_y,x
    sta.w after_image_1_y,x
    sta.w after_image_2_y,x
    sta.w after_image_3_y,x
    sta.w after_image_4_y,x
    lda.b script_command_mode
    sta.w after_image_mark,x
    iny
    bra .L3
.L4:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:69BA BattleGfxScriptAfterImagesEnd
; WHAT IT DOES: Animation command: the fighter's after-images end.
; HOW: As when they start, with the mark at 0; the numbers written with it are what the scratch
; bytes happen to hold.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C169BA, $C16A3F)
BattleGfxScriptAfterImagesEnd:
    lda.b #$01
    sta.b gfx_work_11
    stz.b script_command_mode
    jmp.w BattleGfxScriptSetAfterImages

; @routine C1:6F9A BattleGfxScriptShiftDown
; WHAT IT DOES: Animation command: the fighter is drawn further and further up or down until it
; is so many dots from its place. Operands: the shift to end at, and what is added a frame.
; HOW: Reads the operands and goes on with what is shared with the command that ends at 0.
; WAITS: no; the script itself stays on the command until the shift is reached.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16F9A, $C1701F)
BattleGfxScriptShiftDown:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1+1
    lda.b #$03
    sta.b gfx_work_11

; @routine C1:6FA8 BattleGfxScriptShiftTo
; WHAT IT DOES: Moves the shift up or down of one fighter, or of all the targets, one frame
; further, and lets the script go on when it is reached.
; HOW: Compared for being equal only, so the sum must meet the end exactly. The targets are
; gone through until one is there: then the script goes on, whether or not the others are.
; WAITS: no; the script itself stays on the command until the shift is reached.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16FA8, $C1702D)
BattleGfxScriptShiftTo:
    ldx.w anim_script_slot
    cpx.w #$0008
    bcc .L1
    jmp.w .L6
.L1:
    cpx.w #$0004
    bne .L2
    jmp.w .L3
.L2:
    lda.w action_fighters,x
    tax
    lda.w fighter_shift_y,x
    cmp.b gfx_work_1
    beq .L6
    clc
    adc.b gfx_work_1+1
    sta.w fighter_shift_y,x
    bra .L5
.L3:
    tdc
    tay
.L4:
    lda.w action_targets,y
    bmi .L5
    tax
    lda.w fighter_shift_y,x
    cmp.b gfx_work_1
    beq .L6
    clc
    adc.b gfx_work_1+1
    sta.w fighter_shift_y,x
    iny
    bra .L4
.L5:
    tdc
    jmp.w BattleGfxScriptAdvance
.L6:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:6FEF BattleGfxScriptShiftBack
; WHAT IT DOES: Animation command: the fighter's shift up or down goes back to nothing.
; Operand: what is added a frame.
; HOW: The same as the command that shifts, with 0 as the end.
; WAITS: no; the script itself stays on the command until the shift is gone.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16FEF, $C17074)
BattleGfxScriptShiftBack:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1+1
    stz.b gfx_work_1
    lda.b #$02
    sta.b gfx_work_11
    bra BattleGfxScriptShiftTo

; @routine C1:6FFC BattleGfxScriptFigureMarkAdd
; WHAT IT DOES: Animation command: adds 1 to a mark of the fighter. Nothing in the game reads
; the mark, so the command does nothing that can be seen.
; HOW: For the targets together it goes through the fighters of the action from the second on,
; not through the list of targets as the other commands do.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16FFC, $C17081)
BattleGfxScriptFigureMarkAdd:
    ldx.w anim_script_slot
    cpx.w #$0008
    bcc .L1
    jmp.w .L5
.L1:
    cpx.w #$0004
    bne .L2
    jmp.w .L3
.L2:
    lda.w action_fighters,x
    tax
    inc.w fighter_unread_mark,x
    bra .L5
.L3:
    tdc
    tay
.L4:
    lda.w action_fighters+1,y
    bmi .L5
    tax
    inc.w fighter_unread_mark,x
    iny
    bra .L4
.L5:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:702B BattleGfxScriptFigureMarkClear
; WHAT IT DOES: Animation command: sets the same mark of the fighter back to 0.
; HOW: Goes through the same fighters as the command that adds to it.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C1702B, $C170B0)
BattleGfxScriptFigureMarkClear:
    ldx.w anim_script_slot
    cpx.w #$0008
    bcc .L1
    jmp.w .L5
.L1:
    cpx.w #$0004
    bne .L2
    jmp.w .L3
.L2:
    lda.w action_fighters,x
    tax
    stz.w fighter_unread_mark,x
    bra .L5
.L3:
    tdc
    tay
.L4:
    lda.w action_fighters+1,y
    bmi .L5
    tax
    stz.w fighter_unread_mark,x
    iny
    bra .L4
.L5:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:74B4 BattleGfxScriptShake
; WHAT IT DOES: Animation command: the fighter shakes to and fro along the way it is heading.
; Operands: how far, how many frames between two changes, how many frames in all. The script
; goes on at once.
; HOW: Notes the numbers and sets the motion; the frame work does the shaking and ends it.
; Effect sprites do not shake.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C174B4, $C17539)
BattleGfxScriptShake:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_2
    iny
    lda.b [anim_script_pointer],y
    inc a
    sta.b gfx_work_3
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L5
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w fighter_shake_width,x
    lda.b gfx_work_2
    sta.w fighter_shake_delay,x
    lda.b gfx_work_3
    sta.w fighter_shake_frames,x
    lda.b #$01
    sta.w fighter_shake_countdown,x
    sta.w fighter_shake_side,x
    sta.w fighter_step_delay,x
    sta.w fighter_step_countdown,x
    lda.b #$06
    sta.w fighter_motion,x
    lda.b #$01
    sta.w fighter_moving,x
    bra .L5
.L3:
    tdc
    tay
.L4:
    lda.w action_targets,y
    bmi .L5
    tax
    lda.b gfx_work_1
    sta.w fighter_shake_width,x
    lda.b gfx_work_2
    sta.w fighter_shake_delay,x
    lda.b gfx_work_3
    sta.w fighter_shake_frames,x
    lda.b #$01
    sta.w fighter_shake_countdown,x
    sta.w fighter_shake_side,x
    sta.w fighter_step_delay,x
    sta.w fighter_step_countdown,x
    lda.b #$06
    sta.w fighter_motion,x
    lda.b #$01
    sta.w fighter_moving,x
    iny
    bra .L4
.L5:
    lda.b #$04
    jmp.w BattleGfxScriptAdvance

; @routine C1:753A BattleGfxScriptSetPriority
; WHAT IT DOES: Animation command: sets the sprite priority of the figure, that is before or
; behind which layers it is drawn. A beaten enemy whose value is 0 does not dissolve.
; HOW: Writes the operand to the priority of the fighter, of each of the targets, or of the
; effect sprite.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C1753A, $C175BF)
BattleGfxScriptSetPriority:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    bra .L6
.L1:
    cmp.b #$04
    bne .L2
    bra .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w battler_priorities,x
    bra .L7
.L3:
    tdc
    tax
.L4:
    lda.w action_targets,x
    bmi .L5
    tay
    lda.b gfx_work_1
    sta.w battler_priorities,y
    inx
    bra .L4
.L5:
    bra .L7
.L6:
    ldx.w script_sprite
    lda.b gfx_work_1
    sta.w sprite_priorities,x
.L7:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:7579 BattleGfxScriptResetPriority
; WHAT IT DOES: Animation command: sets the figure's sprite priority back to what it was when
; the battle began.
; HOW: Copies the priority noted at the start of the battle. The byte after the command is read
; and noted but not used; it is the next command.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C17579, $C175FE)
BattleGfxScriptResetPriority:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    bra .L6
.L1:
    cmp.b #$04
    bne .L2
    bra .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.w battler_usual_priorities,x
    sta.w battler_priorities,x
    bra .L7
.L3:
    tdc
    tax
.L4:
    lda.w action_targets,x
    bmi .L5
    tay
    lda.w battler_usual_priorities,y
    sta.w battler_priorities,y
    inx
    bra .L4
.L5:
    bra .L7
.L6:
    ldx.w script_sprite
    lda.w sprite_usual_priorities,x
    sta.w sprite_priorities,x
.L7:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance
