; The animation scripts' commands that turn figures: the way a figure looks, and the direction it heads
; in, of which there are 256 to a full circle.

; @routine C1:5FDE BattleGfxScriptTurn
; WHAT IT DOES: The script's command that makes a figure look some way, such as towards the enemy.
; HOW: The operand picks one of the ways to find a direction, which is asked for from the figure's place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15FDE, $C16063)
BattleGfxScriptTurn:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_11
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L4
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_2
    lda.w fighter_x,x
    sta.b gfx_work_1
    lda.w fighter_y,x
    sta.b gfx_work_1+1
    lda.b gfx_work_11
    jsr.w BattleGfxScriptFacing
    ldx.b gfx_work_2
    lda.w script_facing
    sta.w fighter_facing,x
    bra .L5
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    stx.b gfx_work_2
    lda.w fighter_x,x
    sta.b gfx_work_1
    lda.w fighter_y,x
    sta.b gfx_work_1+1
    lda.b gfx_work_11
    jsr.w BattleGfxScriptFacing
    ldx.b gfx_work_2
    lda.w script_facing
    sta.w fighter_facing,x
    iny
    bra .L2
.L3:
    bra .L5
.L4:
    lda.w script_sprite
    asl a
    tax
    lda.w sprite_x,x
    sta.b gfx_work_1
    lda.w sprite_y,x
    sta.b gfx_work_1+1
    ldx.w script_sprite
    lda.b gfx_work_11
    jsr.w BattleGfxScriptFacing
    ldx.w script_sprite
    lda.w script_facing
    sta.w sprite_facing,x
.L5:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:6093 BattleGfxScriptHeadAs
; WHAT IT DOES: The script's command that makes a figure head the same way as another.
; HOW: The operand names one of the action's fighters, or from 10 on a sprite. For all targets the
; original starts at the wrong place in the list, at the first helper: without helpers nothing is set.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C16093, $C16118)
BattleGfxScriptHeadAs:
    iny
    lda.b [anim_script_pointer],y
    cmp.b #$0A
    bcs .L1
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_heading,x
    bra .L2
.L1:
    sec
    sbc.b #$0A
    tax
    lda.w sprite_heading,x
.L2:
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L6
    cmp.b #$04
    beq .L3
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w fighter_heading,x
    bra .L7
.L3:
    tdc
    tax
.L4:
    lda.w action_fighters+1,x
    bmi .L5
    tay
    lda.b gfx_work_1
    sta.w fighter_heading,y
    inx
    bra .L4
.L5:
    bra .L7
.L6:
    ldx.w script_sprite
    lda.b gfx_work_1
    sta.w sprite_heading,x
.L7:
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:60E6 BattleGfxScriptHeadAlong
; WHAT IT DOES: The script's command that makes a figure head in the direction from one place to another.
; HOW: The two operands each pick one of the ways to find a place, first where from, then where to. For all
; targets it has the same mistake as the command before.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C160E6, $C1616B)
BattleGfxScriptHeadAlong:
    iny
    lda.b [anim_script_pointer],y
    sta.w heading_first_place
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w script_point_x
    sta.w heading_goal_x
    lda.w script_point_y
    sta.w heading_goal_y
    lda.w heading_first_place
    jsr.w BattleGfxScriptPoint
    lda.w script_point_x
    sta.b way_start_x
    lda.w script_point_y
    sta.b way_start_y
    lda.w heading_goal_x
    sta.b way_end_x
    lda.w heading_goal_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L4
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    lda.b way_angle
    sta.w fighter_heading,x
    bra .L5
.L1:
    tdc
    tax
.L2:
    lda.w action_fighters+1,x
    bmi .L3
    tay
    lda.b way_angle
    sta.w fighter_heading,y
    inx
    bra .L2
.L3:
    bra .L5
.L4:
    ldx.w script_sprite
    lda.b way_angle
    sta.w sprite_heading,x
.L5:
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:6154 BattleGfxScriptHeadAside
; WHAT IT DOES: The script's command that turns a figure's direction by an angle.
; HOW: The operand is added. For all targets it has the same mistake as the two commands before.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C16154, $C161D9)
BattleGfxScriptHeadAside:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L4
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    clc
    lda.w fighter_heading,x
    adc.b gfx_work_1
    sta.w fighter_heading,x
    bra .L5
.L1:
    tdc
    tax
.L2:
    lda.w action_fighters+1,x
    bmi .L3
    tay
    clc
    lda.w fighter_heading,y
    adc.b gfx_work_1
    sta.w fighter_heading,y
    inx
    bra .L2
.L3:
    bra .L5
.L4:
    ldx.w script_sprite
    clc
    lda.w sprite_heading,x
    adc.b gfx_work_1
    sta.w sprite_heading,x
.L5:
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:6258 BattleGfxScriptHead
; WHAT IT DOES: The script's command that sets a figure's direction.
; HOW: The operand is the direction. This one finds the targets rightly.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C16258, $C162DD)
BattleGfxScriptHead:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L6
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w fighter_heading,x
    bra .L7
.L3:
    tdc
    tax
.L4:
    lda.w action_targets,x
    bmi .L5
    tay
    lda.b gfx_work_1
    sta.w fighter_heading,y
    inx
    bra .L4
.L5:
    bra .L7
.L6:
    ldx.w script_sprite
    lda.b gfx_work_1
    sta.w sprite_heading,x
.L7:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
