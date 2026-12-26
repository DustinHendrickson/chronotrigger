; The animation scripts' commands that put figures somewhere at once, keep a place for later, and tie
; the screen effects' points and the sprites to somebody.

; @routine C1:5611 BattleGfxScriptPutAt
; WHAT IT DOES: The script's command that puts a figure at a given place at once.
; HOW: The place is the two operands. Runs on into the common part.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15611, $C15696)
BattleGfxScriptPutAt:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1+1
    lda.b #$03
    sta.b gfx_work_11

; @routine C1:561F BattleGfxScriptPut
; WHAT IT DOES: The common part of the commands that put a figure somewhere at once: a fighter, all
; targets, or a sprite.
; HOW: Writes the place. A sprite's is a word each way; the high bytes become 0.
; WAITS: no.
; Entry: A's high byte; place and length of the command in the working places. Exit: A's high byte.
    %at($C1561F, $C156A4)
BattleGfxScriptPut:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L4
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_1
    sta.w fighter_x,x
    lda.b gfx_work_1+1
    sta.w fighter_y,x
    bra .L5
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    lda.b gfx_work_1
    sta.w fighter_x,x
    lda.b gfx_work_1+1
    sta.w fighter_y,x
    iny
    bra .L2
.L3:
    bra .L5
.L4:
    lda.w script_sprite
    asl a
    tax
    lda.b gfx_work_1
    sta.w sprite_x,x
    stz.w sprite_x+1,x
    lda.b gfx_work_1+1
    sta.w sprite_y,x
    stz.w sprite_y+1,x
.L5:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:566C BattleGfxScriptPutAtMark
; WHAT IT DOES: The same, to the place the script has set aside.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1566C, $C156F1)
BattleGfxScriptPutAtMark:
    lda.b #$01
    sta.b gfx_work_11
    lda.w script_memory_x
    sta.b gfx_work_1
    lda.w script_memory_y
    sta.b gfx_work_1+1
    jmp.w BattleGfxScriptPut

; @routine C1:567D BattleGfxScriptPutAtPoint
; WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
; HOW: The operand picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1567D, $C15702)
BattleGfxScriptPutAtPoint:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w script_point_x
    sta.b gfx_work_1
    lda.w script_point_y
    sta.b gfx_work_1+1
    lda.b #$02
    sta.b gfx_work_11
    jmp.w BattleGfxScriptPut

; @routine C1:5694 BattleGfxScriptFollow
; WHAT IT DOES: The script's command that lets a sprite stay with a figure and go where it goes.
; HOW: The operand names one of the action's fighters, or from 9 on another sprite; that is kept, and
; the frame's work copies the place. In a part for fighters the command does nothing.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15694, $C15719)
BattleGfxScriptFollow:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L3
    iny
    lda.b [anim_script_pointer],y
    cmp.b #$09
    bcs .L1
    tax
    lda.w action_fighters,x
    bra .L2
.L1:
    sec
    sbc.b #$09
    ora.b #$40
.L2:
    ldx.w script_sprite
    sta.w sprite_leader,x
.L3:
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:56BB BattleGfxScriptFollowNobody
; WHAT IT DOES: The script's command that ends a sprite's following.
; HOW: The operand is the sprite's number.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C156BB, $C15740)
BattleGfxScriptFollowNobody:
    iny
    lda.b [anim_script_pointer],y
    tax
    lda.b #$FF
    sta.w sprite_leader,x
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:591A BattleGfxScriptMarkPoint
; WHAT IT DOES: The script's command that sets a place aside for later commands.
; HOW: The operand picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1591A, $C1599F)
BattleGfxScriptMarkPoint:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w script_point_x
    sta.w script_memory_x
    lda.w script_point_y
    sta.w script_memory_y
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:59B9 BattleGfxScriptEffectPoint
; WHAT IT DOES: The six commands of the script that set one of the points the screen effects aim at.
; HOW: The first four commands and the last two lie apart; both ranges are brought together to 0 to 5.
; The operand picks one of the ways to find a place.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C159B9, $C15A3E)
BattleGfxScriptEffectPoint:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w anim_script_command
    cmp.b #$45
    bcc .L1
    sec
    sbc.b #$41
    bra .L2
.L1:
    sec
    sbc.b #$3D
.L2:
    asl a
    tax
    lda.w script_point_x
    sta.w action_points,x
    lda.w script_point_y
    sta.w action_points+1,x
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5A0C BattleGfxScriptMarkBeside
; WHAT IT DOES: The script's command that sets aside a place some way from another.
; HOW: The first operand picks the place, the other two are added to it across and down.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15A0C, $C15A91)
BattleGfxScriptMarkBeside:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.w script_memory_x
    iny
    lda.b [anim_script_pointer],y
    sta.w script_memory_y
    lda.b gfx_work_1
    jsr.w BattleGfxScriptPoint
    clc
    lda.w script_point_x
    adc.w script_memory_x
    sta.w script_memory_x
    clc
    lda.w script_point_y
    adc.w script_memory_y
    sta.w script_memory_y
    inc.w script_run_on
    lda.b #$04
    jmp.w BattleGfxScriptAdvance

; @routine C1:5A3E BattleGfxScriptMarkHere
; WHAT IT DOES: The script's command that sets aside the place where the figure is.
; HOW: A fighter's or a sprite's. In the part for all targets it takes the first one of them.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15A3E, $C15AC3)
BattleGfxScriptMarkHere:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L1
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_2
    lda.w fighter_x,x
    sta.w script_memory_x
    lda.w fighter_y,x
    sta.w script_memory_y
    bra .L2
.L1:
    lda.w script_sprite
    asl a
    tax
    lda.w sprite_x,x
    sta.w script_memory_x
    lda.w sprite_y,x
    sta.w script_memory_y
.L2:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:623C BattleGfxScriptTieEffectPoint
; WHAT IT DOES: The six commands of the script that tie one of the screen effects' points to a figure,
; so that the effect goes with it.
; HOW: The commands lie in two ranges. Kept is one more than the operand, since 0 means not tied. The
; four commands of the later range tie points 0 to 3, the two of the earlier points 4 and 5.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1623C, $C162C1)
BattleGfxScriptTieEffectPoint:
    lda.w anim_script_command
    cmp.b #$81
    bcs .L1
    sec
    sbc.b #$43
    bra .L2
.L1:
    sec
    sbc.b #$81
.L2:
    tax
    iny
    lda.b [anim_script_pointer],y
    inc a
    sta.w effect_point_ties,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
