; The animation scripts' commands that start a fighter's or a sprite's own animation, wait for it, or
; show a single picture of it, and those that set how fast a figure moves.

; @routine C1:4D04 BattleGfxScriptPlay
; WHAT IT DOES: The script's command that starts an animation which goes on over and over.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14D04, $C14D89)
BattleGfxScriptPlay:
    lda.b #$02
    sta.b gfx_work_11

; @routine C1:4D08 BattleGfxScriptStartAnimation
; WHAT IT DOES: Starts an animation for whoever this part of the script is for.
; HOW: The operand is the animation. For a fighter it is the place in his lists of times and pictures,
; four steps to a number; for a sprite it picks one of the sixteen lists of frames. The step before
; the first is set, so the first picture comes with the next frame. An animation that goes on moves
; the script on too, and its next command is run at once; one that is played once leaves that to who
; called.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte zero.
    %at($C14D08, $C14D8D)
BattleGfxScriptStartAnimation:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L6
.L1:
    cmp.b #$04
    beq .L3
    ldx.w anim_script_slot
    lda.w action_fighters,x
    sta.b gfx_work_6
    asl a
    tay
    clc
    adc.b gfx_work_6
    tax
    lda.w battler_movement_pointers,x
    sta.w fighter_picture_lists,y
    lda.w battler_movement_pointers+1,x
    sta.w fighter_picture_lists+1,y
    lda.w battler_duration_pointers,x
    sta.w fighter_time_lists,y
    lda.w battler_duration_pointers+1,x
    sta.w fighter_time_lists+1,y
    lda.b gfx_work_1
    rep #$20
    asl a
    asl a
    sta.b gfx_work_2
    clc
    adc.w fighter_time_lists,y
    sta.w fighter_time_lists,y
    clc
    lda.b gfx_work_2
    adc.w fighter_picture_lists,y
    sta.w fighter_picture_lists,y
    tdc
    sep #$20
    lda.b gfx_work_6
    tay
    lda.b gfx_work_11
    sta.w fighter_animation,y
    tdc
    sta.w fighter_picture_time,y
    dec a
    sta.w fighter_animation_step,y
    sta.w fighter_animation_facing,y
    lda.b gfx_work_11
    cmp.b #$01
    beq .L2
    jmp.w .L7
.L2:
    rts
.L3:
    tdc
    tax
    stx.b gfx_work_10
.L4:
    ldx.b gfx_work_10
    lda.w action_targets,x
    bmi .L5
    sta.b gfx_work_6
    asl a
    tay
    clc
    adc.b gfx_work_6
    tax
    lda.w battler_movement_pointers,x
    sta.w fighter_picture_lists,y
    lda.w battler_movement_pointers+1,x
    sta.w fighter_picture_lists+1,y
    lda.w battler_duration_pointers,x
    sta.w fighter_time_lists,y
    lda.w battler_duration_pointers+1,x
    sta.w fighter_time_lists+1,y
    lda.b gfx_work_1
    rep #$20
    asl a
    asl a
    sta.b gfx_work_2
    clc
    adc.w fighter_time_lists,y
    sta.w fighter_time_lists,y
    tax
    clc
    lda.b gfx_work_2
    adc.w fighter_picture_lists,y
    sta.w fighter_picture_lists,y
    tdc
    sep #$20
    lda.b gfx_work_6
    tay
    lda.b gfx_work_11
    sta.w fighter_animation,y
    tdc
    sta.w fighter_picture_time,y
    dec a
    sta.w fighter_animation_step,y
    sta.w fighter_animation_facing,y
    inc.b gfx_work_10
    bra .L4
.L5:
    lda.b gfx_work_11
    cmp.b #$01
    bne .L7
    bra .L8
.L6:
    ldy.w script_sprite
    lda.b gfx_work_1
    tax
    lda.w frame_list_marks,x
    sta.w sprite_frame_list_marks,y
    lda.w script_sprite
    asl a
    tay
    lda.b gfx_work_1
    asl a
    tax
    lda.w frame_lists,x
    sta.w sprite_frame_lists,y
    lda.w frame_lists+1,x
    sta.w sprite_frame_lists+1,y
    ldy.w script_sprite
    lda.b gfx_work_11
    sta.w sprite_animation,y
    tdc
    sta.w sprite_picture_time,y
    dec a
    sta.w sprite_animation_step,y
    sta.w sprite_facing_before,y
    lda.b gfx_work_11
    cmp.b #$01
    beq .L8
.L7:
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L8:
    rts

; @routine C1:4E22 BattleGfxScriptPlayOnce
; WHAT IT DOES: The script's command that plays an animation once and goes on when it is over.
; HOW: A mark tells whether it has been started. A sprite is shown while its animation runs and
; is taken away afterwards. For all targets the mark is the first one's, and it is not taken
; back when they are through, so a second such command in the same action does not start.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14E22, $C14EA7)
BattleGfxScriptPlayOnce:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L8
    cmp.b #$04
    beq .L3
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_played_once,x
    bne .L1
    inc.w fighter_played_once,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L1:
    lda.w fighter_animation,x
    bne .L2
    stz.w fighter_played_once,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L2:
    rts
.L3:
    lda.w action_targets
    tax
    lda.w fighter_played_once,x
    bne .L4
    inc.w fighter_played_once,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L4:
    tdc
    tay
.L5:
    lda.w action_targets,y
    bmi .L6
    tax
    lda.w fighter_animation,x
    bne .L7
    iny
    bra .L5
.L6:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L7:
    rts
.L8:
    ldx.w script_sprite
    lda.w sprite_played_once,x
    bne .L9
    inc.w sprite_played_once,x
    lda.b #$01
    sta.b gfx_work_11
    jsr.w BattleGfxScriptStartAnimation
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptCountSpriteShown
.L9:
    lda.w sprite_animation,x
    bne .L10
    stz.w sprite_played_once,x
    stz.w sprite_shown,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L10:
    rts

; @routine C1:4EA2 BattleGfxScriptShowFirst
; WHAT IT DOES: The script's command that shows the first picture of an animation and stays with it.
; HOW: As playing once, with a number one more than the step that is wanted. Three commands do this.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14EA2, $C14F27)
BattleGfxScriptShowFirst:
    lda.w anim_script_slot
    cmp.b #$08
    bcs BattleGfxScriptShowFirstSprite
    cmp.b #$04
    beq .L3
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_single_step,x
    bne .L1
    inc.w fighter_single_step,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L1:
    lda.w fighter_animation,x
    bne .L2
    stz.w fighter_single_step,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
.L2:
    rts
.L3:
    lda.w action_targets
    tax
    lda.w fighter_single_step,x
    bne .L4
    inc.w fighter_single_step,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L4:
    lda.w action_targets
    tax
    lda.w fighter_animation,x
    bne .L5
    stz.w fighter_single_step,x
    bra .L6
.L5:
    rts
.L6:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:4EF6 BattleGfxScriptLeftOver
; WHAT IT DOES: Nothing. Nothing calls it; it is what is left of an older branch.
; HOW: Only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14EF6, $C14F7B)
BattleGfxScriptLeftOver:
    rts

; @routine C1:4EF7 BattleGfxScriptShowFirstSprite
; WHAT IT DOES: The same for a sprite of the effect.
; HOW: Starts it, and goes on once the sprite's animation has stopped.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C14EF7, $C14F7C)
BattleGfxScriptShowFirstSprite:
    ldx.w script_sprite
    lda.w sprite_single_step,x
    bne .L1
    inc.w sprite_single_step,x
    lda.b #$01
    sta.b gfx_work_11
    jsr.w BattleGfxScriptStartAnimation
    tdc
    bra .L2
.L1:
    lda.w sprite_animation,x
    bne .L3
    stz.w sprite_single_step,x
    lda.b #$02
.L2:
    jmp.w BattleGfxScriptAdvance
.L3:
    rts

; @routine C1:4F1A BattleGfxScriptOwnSpeed
; WHAT IT DOES: The script's command that lets a fighter, or all targets, move at their own speed again.
; HOW: Copies two numbers: the dots of a step, and the frames between two steps. For a sprite it does
; nothing.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C14F1A, $C14F9F)
BattleGfxScriptOwnSpeed:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L3
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_usual_speed,x
    sta.w fighter_speed,x
    lda.w fighter_usual_delay,x
    sta.w fighter_step_delay,x
    bra .L3
.L1:
    tdc
    tax
.L2:
    lda.w action_targets,x
    bmi .L3
    tay
    lda.w fighter_usual_delay,y
    sta.w fighter_step_delay,y
    lda.w fighter_usual_speed,y
    sta.w fighter_speed,y
    inx
    bra .L2
.L3:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:4F54 BattleGfxScriptSpeed
; WHAT IT DOES: The eight commands of the script that set one of eight speeds, slow to fast.
; HOW: The command's number picks the frames between two steps and the dots of a step from two tables.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C14F54, $C14FD9)
BattleGfxScriptSpeed:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L4
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tay
    sec
    lda.w anim_script_command
    sbc.b #$08
    tax
    lda.l speed_delays,x
    sta.w fighter_step_delay,y
    lda.l speed_dots,x
    sta.w fighter_speed,y
    bra .L5
.L1:
    tdc
    tay
    sty.b gfx_work_1
.L2:
    ldy.b gfx_work_1
    lda.w action_targets,y
    bmi .L3
    tay
    sec
    lda.w anim_script_command
    sbc.b #$08
    tax
    lda.l speed_delays,x
    sta.w fighter_step_delay,y
    lda.l speed_dots,x
    sta.w fighter_speed,y
    inc.b gfx_work_1
    bra .L2
.L3:
    bra .L5
.L4:
    ldy.w script_sprite
    sec
    lda.w anim_script_command
    sbc.b #$08
    tax
    lda.l speed_delays,x
    sta.w sprite_step_delay,y
    lda.l speed_dots,x
    sta.w sprite_speed,y
.L5:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:577D BattleGfxScriptShowStep
; WHAT IT DOES: The script's command that shows one step of an animation and stays with it.
; HOW: The first operand is the animation, the second one more than the step. For all targets the
; first one's mark is not taken back, so the command works once in an action. For a sprite it goes
; wrong, as in the original: the animation is started as one that goes on, which moves the script on by
; two of the command's three bytes, and the last is then taken for a command.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1577D, $C15802)
BattleGfxScriptShowStep:
    sty.b gfx_work_2
    iny
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    ldy.b gfx_work_2
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L8
    cmp.b #$04
    beq .L3
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_single_step,x
    bne .L1
    lda.b gfx_work_1
    sta.w fighter_single_step,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L1:
    lda.w fighter_animation,x
    bne .L2
    stz.w fighter_single_step,x
    lda.b #$03
    jmp.w BattleGfxScriptAdvance
.L2:
    rts
.L3:
    lda.w action_targets
    tax
    lda.w fighter_single_step,x
    bne .L4
    lda.b gfx_work_1
    sta.w fighter_single_step,x
    lda.b #$01
    sta.b gfx_work_11
    jmp.w BattleGfxScriptStartAnimation
.L4:
    tdc
    tay
.L5:
    lda.w action_targets,y
    bmi .L6
    tax
    lda.w fighter_animation,x
    bne .L7
    iny
    bra .L5
.L6:
    lda.b #$03
    jmp.w BattleGfxScriptAdvance
.L7:
    rts
.L8:
    ldx.w script_sprite
    lda.w sprite_single_step,x
    bne .L9
    lda.b gfx_work_1
    sta.w sprite_single_step,x
    lda.b #$02
    sta.b gfx_work_11
    jsr.w BattleGfxScriptStartAnimation
    tdc
    bra .L10
.L9:
    lda.w sprite_animation,x
    bne .L11
    stz.w sprite_single_step,x
    lda.b #$03
.L10:
    jmp.w BattleGfxScriptAdvance
.L11:
    rts
