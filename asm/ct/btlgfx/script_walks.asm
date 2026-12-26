; Battle animation scripts: the commands that make a figure walk on in the direction it is
; heading: until something is in the way, a number of steps, or whichever comes first.

; @routine C1:6751 BattleGfxScriptWalkOn
; WHAT IT DOES: Animation command: the figure walks on the way it is heading until the ground
; in front of it is blocked or it is stopped, and the script waits for that.
; HOW: The first time the walk is started, with no end to its steps. Then, each frame, the
; map square 16 dots ahead is looked up (one byte a square of 16 by 16 dots, its two top bits
; for a wall and for somebody standing there). While the way is free the script stays where
; it is. For the targets together the second loop goes on where the first one stopped, at the
; end of the list, so nobody is counted as walking: the script goes on at once and the
; targets, never marked as moving, stay where they are. That is how the original does it.
; WAITS: no; the script itself stays on the command until the walk is over.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16751, $C167D6)
BattleGfxScriptWalkOn:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L15
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L6
.L2:
    tax
    lda.w action_fighters,x
    tay
    lda.w fighter_moving,y
    bne .L3
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    dec a
    sta.w fighter_steps_left,y
.L3:
    lda.w fighter_motion_over,y
    bne .L4
    lda.b #$10
    sta.b byte_factor_2
    lda.w fighter_walk_heading,y
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    clc
    lda.w fighter_walk_heading,y
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    clc
    lda.w fighter_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w fighter_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    beq .L5
.L4:
    tdc
    sta.w fighter_moving,y
    jmp.w .L21
.L5:
    lda.b #$01
    sta.w fighter_moving,y
    jmp.w .L20
.L6:
    tdc
    tax
    stx.b gfx_work_1
.L7:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L8
    tay
    lda.w fighter_moving,y
    bne .L8
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    dec a
    sta.w fighter_steps_left,y
    inc.b gfx_work_1
    bra .L7
.L8:
    stz.b gfx_work_3
.L9:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L13
    tay
    lda.w fighter_motion_over,y
    bne .L10
    lda.b #$10
    sta.b byte_factor_2
    lda.w fighter_walk_heading,y
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    clc
    lda.w fighter_walk_heading,y
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    clc
    lda.w fighter_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w fighter_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    beq .L11
.L10:
    tdc
    sta.w fighter_moving,y
    bra .L12
.L11:
    lda.b #$01
    sta.w fighter_moving,y
    inc.b gfx_work_3
.L12:
    inc.b gfx_work_1
    bra .L9
.L13:
    lda.b gfx_work_3
    beq .L14
    jmp.w .L20
.L14:
    jmp.w .L21
.L15:
    ldy.w script_sprite
    lda.w sprite_moving,y
    beq .L16
    jmp.w .L17
.L16:
    lda.w sprite_heading,y
    sta.w sprite_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    inc a
    sta.w sprite_motion,y
    tdc
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    dec a
    sta.w sprite_steps_left,y
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.w sprite_from_y,y
.L17:
    ldx.w script_sprite
    lda.w sprite_motion_over,x
    bne .L18
    lda.b #$10
    sta.b byte_factor_2
    lda.w sprite_walk_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    ldx.w script_sprite
    clc
    lda.w sprite_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    tya
    asl a
    tay
    clc
    lda.w sprite_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w sprite_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    beq .L19
    ldx.w script_sprite
.L18:
    stz.w sprite_moving,x
    bra .L21
.L19:
    ldx.w script_sprite
    lda.b #$01
    sta.w sprite_moving,x
.L20:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L21:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:69C3 BattleGfxScriptWalkSteps
; WHAT IT DOES: Animation command: the figure walks the number of steps in the operand the way
; it is heading, and the script waits until it is there or has been stopped.
; HOW: The first time the walk is started with its number of steps; after that the frame work
; tells when it is over. For the targets together the script waits until the last has stopped;
; those who have are no longer marked as moving.
; WAITS: no; the script itself stays on the command until the walk is over.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C169C3, $C16A48)
BattleGfxScriptWalkSteps:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_walk_steps
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L15
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L5
.L2:
    tax
    lda.w action_fighters,x
    tay
    lda.w fighter_moving,y
    bne .L3
    lda.w script_walk_steps
    sta.w fighter_steps_left,y
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    lda.b #$01
    sta.w fighter_moving,y
    bra .L4
.L3:
    lda.w fighter_motion_over,y
    beq .L4
    tyx
    stz.w fighter_moving,x
    jmp.w .L18
.L4:
    jmp.w .L17
.L5:
    tdc
    tax
    stx.b gfx_work_1
.L6:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L7
    tay
    lda.w fighter_moving,y
    bne .L8
    lda.w script_walk_steps
    sta.w fighter_steps_left,y
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    lda.b #$01
    sta.w fighter_moving,y
    inc.b gfx_work_1
    bra .L6
.L7:
    bra .L13
.L8:
    tdc
    tay
    sty.b gfx_work_3
.L9:
    lda.w action_targets,y
    bmi .L12
    tax
    lda.w fighter_motion_over,x
    beq .L10
    stz.w fighter_moving,x
    bra .L11
.L10:
    inc.b gfx_work_3
.L11:
    iny
    bra .L9
.L12:
    lda.b gfx_work_3
    beq .L14
.L13:
    jmp.w .L17
.L14:
    jmp.w .L18
.L15:
    ldy.w script_sprite
    lda.w sprite_moving,y
    bne .L16
    lda.w script_walk_steps
    sta.w sprite_steps_left,y
    lda.w sprite_heading,y
    sta.w sprite_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    inc a
    sta.w sprite_motion,y
    tdc
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.w sprite_from_y,y
    lda.b #$01
    sta.w sprite_moving,y
    bra .L17
.L16:
    lda.w sprite_motion_over,y
    beq .L17
    tyx
    stz.w sprite_moving,x
    bra .L18
.L17:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L18:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:6AF0 BattleGfxScriptWalkStepsFree
; WHAT IT DOES: Animation command: the figure walks the number of steps in the operand the way
; it is heading, but stops as soon as the ground in front of it is blocked or it would run
; into another figure. This part does one fighter; the targets together and the effect
; sprites are handed on.
; HOW: As the plain walk, and then each frame the map square ahead is looked up and the
; figure's place compared with everybody else's. The steps are counted down here as well as in
; the frame work.
; WAITS: no; the script itself stays on the command until the walk is over.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16AF0, $C16B75)
BattleGfxScriptWalkStepsFree:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_walk_steps
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w BattleGfxScriptWalkFreeSprite
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L6
.L2:
    tax
    lda.w action_fighters,x
    tay
    lda.w fighter_moving,y
    bne .L3
    lda.w script_walk_steps
    sta.w fighter_steps_left,y
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    lda.b #$01
    sta.w fighter_moving,y
.L3:
    lda.w fighter_motion_over,y
    bne .L4
    lda.b #$10
    sta.b byte_factor_2
    lda.w fighter_walk_heading,y
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    clc
    lda.w fighter_walk_heading,y
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    clc
    lda.w fighter_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w fighter_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    bne .L4
    sty.b gfx_work_1
    phy
    tyx
    jsr.w BattleGfxFighterMeets
    sta.b gfx_work_1
    ply
    lda.b gfx_work_1
    bmi .L4
    tyx
    dec.w fighter_steps_left,x
    bne .L5
.L4:
    tdc
    sta.w fighter_moving,y
    jmp.w BattleGfxScriptWalkFreeOver
.L5:
    jmp.w BattleGfxScriptWalkFreeStay
.L6:
    tdc
    tax
    stx.b gfx_work_1
.L7:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi .L8
    tay
    lda.w fighter_moving,y
    bne .L8
    lda.w script_walk_steps
    sta.w fighter_steps_left,y
    lda.w fighter_heading,y
    sta.w fighter_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w fighter_facing,y
    lda.w fighter_x,y
    sta.w fighter_from_x,y
    lda.w fighter_y,y
    sta.w fighter_from_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    inc a
    sta.w fighter_motion,y
    tdc
    sta.w fighter_walked,y
    sta.w fighter_motion_over,y
    lda.b #$01
    sta.w fighter_moving,y
    inc.b gfx_work_1
    bra .L7
.L8:
    stz.b gfx_work_3

; @routine C1:6BE9 BattleGfxScriptWalkFreeTarget
; WHAT IT DOES: The free walk of the targets together: looks whether the next one of the list
; has to stop.
; HOW: A target that has stopped, is blocked, has met somebody or has done its steps is marked
; as not moving and the next is looked at; the first that can still walk ends the round. The
; place in the list is written over by the look for others in the way, so after a target
; whose ground was free the list goes on at a wrong place. That is the original's slip.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16BE9, $C16C6E)
BattleGfxScriptWalkFreeTarget:
    ldx.b gfx_work_1
    lda.w action_targets,x
    bmi BattleGfxScriptWalkFreeDone
    tay
    lda.w fighter_motion_over,y
    bne .L1
    lda.b #$10
    sta.b byte_factor_2
    lda.w fighter_walk_heading,y
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    clc
    lda.w fighter_walk_heading,y
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    clc
    lda.w fighter_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w fighter_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    bne .L1
    sty.b gfx_work_1
    phy
    tyx
    jsr.w BattleGfxFighterMeets
    sta.b gfx_work_1
    ply
    lda.b gfx_work_1
    bmi .L1
    tyx
    dec.w fighter_steps_left,x
    bne BattleGfxScriptWalkFreeDone
.L1:
    tdc
    sta.w fighter_moving,y
    bra BattleGfxScriptWalkFreeNext

; @routine C1:6C44 BattleGfxScriptWalkFreeCount
; WHAT IT DOES: Counts one more target as still walking and goes on to the next one. Nothing
; reaches it, which is why the count stays 0 and the script never waits for the targets.
; HOW: Adds 1 to the count and runs on into the step to the next target.
; WAITS: no.
; Entry: a, handed on. Exit: nothing.
    %at($C16C44, $C16CC9)
BattleGfxScriptWalkFreeCount:
    inc.b gfx_work_3

; @routine C1:6C46 BattleGfxScriptWalkFreeNext
; WHAT IT DOES: The free walk of the targets together: on to the next one of the list.
; HOW: Moves the place in the list on and looks at that target.
; WAITS: no.
; Entry: a, handed on. Exit: a, its high byte 0.
    %at($C16C46, $C16CCB)
BattleGfxScriptWalkFreeNext:
    inc.b gfx_work_1
    bra BattleGfxScriptWalkFreeTarget

; @routine C1:6C4A BattleGfxScriptWalkFreeDone
; WHAT IT DOES: The free walk of the targets together: decides whether the script goes on.
; HOW: It stays on the command while the count of walking targets is not 0; the count is
; always 0, so it goes on.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C16C4A, $C16CCF)
BattleGfxScriptWalkFreeDone:
    lda.b gfx_work_3
    beq .L1
    jmp.w BattleGfxScriptWalkFreeStay
.L1:
    jmp.w BattleGfxScriptWalkFreeOver

; @routine C1:6C54 BattleGfxScriptWalkFreeSprite
; WHAT IT DOES: The free walk of an effect sprite: so many steps the way it is heading, or
; until the ground in front of it is blocked.
; HOW: Started the first time; then each frame the map square ahead is looked up and the steps
; are counted down. Others in the way do not matter to it.
; WAITS: no; the script itself stays on the command until the walk is over.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C16C54, $C16CD9)
BattleGfxScriptWalkFreeSprite:
    ldy.w script_sprite
    lda.w sprite_moving,y
    beq .L1
    jmp.w .L2
.L1:
    lda.w script_walk_steps
    sta.w sprite_steps_left,y
    lda.w sprite_heading,y
    sta.w sprite_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    inc a
    sta.w sprite_motion,y
    tdc
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.w sprite_from_y,y
    lda.b #$01
    sta.w sprite_moving,y
.L2:
    ldx.w script_sprite
    lda.w sprite_motion_over,x
    bne .L3
    lda.b #$10
    sta.b byte_factor_2
    lda.w sprite_walk_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    ldx.w script_sprite
    clc
    lda.w sprite_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    tya
    asl a
    tay
    clc
    lda.w sprite_y,y
    adc.b gfx_work_2
    and.b #$F0
    sta.b gfx_work_2
    clc
    lda.w sprite_x,y
    adc.b gfx_work_2+1
    jsr.w BattleGfxOver16
    ora.b gfx_work_2
    tax
    lda.w ground_map,x
    and.b #$C0
    bne .L3
    ldx.w script_sprite
    dec.w sprite_steps_left,x
    bne BattleGfxScriptWalkFreeStay
.L3:
    ldx.w script_sprite
    stz.w sprite_moving,x
    bra BattleGfxScriptWalkFreeOver

; @routine C1:6CE9 BattleGfxScriptWalkFreeStay
; WHAT IT DOES: The free walk is still going on: the script stays on the command.
; HOW: Moves the script on by 0.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C16CE9, $C16D6E)
BattleGfxScriptWalkFreeStay:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance

; @routine C1:6CEE BattleGfxScriptWalkFreeOver
; WHAT IT DOES: The free walk is over: the script goes on after the command.
; HOW: Moves the script on by the command's 2 bytes.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C16CEE, $C16D73)
BattleGfxScriptWalkFreeOver:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:7C2B BattleGfxFighterMeets
; WHAT IT DOES: Looks whether a fighter stands so close to another that they touch.
; HOW: Its place is given to the routines that put a box round it and compare that with
; everybody else's.
; WAITS: no.
; Entry: the fighter, also in the script's scratch word. Exit: 0 nobody, $80 one of the party,
; $81 an enemy; the high byte is 0.
    %at($C17C2B, $C17CB0)
BattleGfxFighterMeets:
    lda.w fighter_x,x
    sta.w box_middle_x,x
    lda.w fighter_y,x
    sta.w box_middle_y,x
    jsr.w BattleGfxFindBox
    jmp.w BattleGfxTouchesFighter
