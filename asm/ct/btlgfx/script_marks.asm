; The animation scripts' commands that show and hide figures and sprites, set what is drawn in front of
; what, and stop the scenery's colours.

; @routine C1:5806 BattleGfxScriptInFront
; WHAT IT DOES: The script's command that draws a fighter, or all targets, in front of everybody else.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15806, $C1588B)
BattleGfxScriptInFront:
    lda.b #$01
    sta.b gfx_work_11

; @routine C1:580A BattleGfxScriptSetInFront
; WHAT IT DOES: Sets or takes away the mark of a figure that is drawn in front of everybody.
; HOW: The mark's top bit has another meaning and stays. For a sprite it does nothing.
; WAITS: no.
; Entry: A's high byte; the mark in the working byte. Exit: A's high byte.
    %at($C1580A, $C1588F)
BattleGfxScriptSetInFront:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L3
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_in_front,x
    and.b #$80
    ora.b gfx_work_11
    sta.w fighter_in_front,x
    bra .L3
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    lda.w fighter_in_front,x
    and.b #$80
    ora.b gfx_work_11
    sta.w fighter_in_front,x
    iny
    bra .L2
.L3:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5840 BattleGfxScriptInRow
; WHAT IT DOES: The script's command that draws a fighter, or all targets, by their place again: who
; stands further down is in front.
; HOW: Takes the mark away.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15840, $C158C5)
BattleGfxScriptInRow:
    stz.b gfx_work_11
    bra BattleGfxScriptSetInFront

; @routine C1:5844 BattleGfxScriptHide
; WHAT IT DOES: The script's command that makes a fighter, or all targets, vanish from the picture.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15844, $C158C9)
BattleGfxScriptHide:
    lda.b #$01
    sta.b gfx_work_11

; @routine C1:5848 BattleGfxScriptSetHidden
; WHAT IT DOES: Sets or takes away the mark of a figure that is not drawn.
; HOW: The top bit, which also keeps a fighter from being aimed at, stays for targets, but is lost for a
; single fighter. For a sprite the command does nothing.
; WAITS: no.
; Entry: A's high byte; the mark in the working byte. Exit: A's high byte.
    %at($C15848, $C158CD)
BattleGfxScriptSetHidden:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L3
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    lda.b gfx_work_11
    sta.w fighter_hidden,x
    bra .L3
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    lda.w fighter_hidden,x
    and.b #$80
    ora.b gfx_work_11
    sta.w fighter_hidden,x
    iny
    bra .L2
.L3:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5879 BattleGfxScriptUnhide
; WHAT IT DOES: The script's command that shows a fighter, or all targets, again.
; HOW: Takes the mark away.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15879, $C158FE)
BattleGfxScriptUnhide:
    stz.b gfx_work_11
    bra BattleGfxScriptSetHidden

; @routine C1:587D BattleGfxScriptClearShift
; WHAT IT DOES: The script's command that draws a fighter, or all targets, exactly at their place again.
; HOW: Clears what is added to the place across and down. For a sprite it does nothing.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1587D, $C15902)
BattleGfxScriptClearShift:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L3
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    stz.w fighter_shift_x,x
    stz.w fighter_shift_y,x
    bra .L3
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    stz.w fighter_shift_x,x
    stz.w fighter_shift_y,x
    iny
    bra .L2
.L3:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:58AB BattleGfxScriptAppear
; WHAT IT DOES: The script's command that brings a fighter, or all targets, into the battle.
; HOW: Counts the mark that he is there up, and takes the one away that he is not to take part. For a
; sprite it does nothing. The next command is run at once.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C158AB, $C15930)
BattleGfxScriptAppear:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L3
    cmp.b #$04
    beq .L1
    tax
    lda.w action_fighters,x
    tax
    inc.w fighter_present,x
    stz.w fighter_is_out,x
    bra .L3
.L1:
    tdc
    tay
.L2:
    lda.w action_targets,y
    bmi .L3
    tax
    inc.w fighter_present,x
    stz.w fighter_is_out,x
    iny
    bra .L2
.L3:
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:58DC BattleGfxScriptStopSceneryColours
; WHAT IT DOES: The script's command that stops the scenery's own colour loops.
; HOW: Sets a mark for the frame's work.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C158DC, $C15961)
BattleGfxScriptStopSceneryColours:
    lda.b #$01
    sta.w hold_colour_cycles
    jmp.w BattleGfxScriptAdvance

; @routine C1:58E4 BattleGfxScriptStartSceneryColours
; WHAT IT DOES: The script's command that lets the scenery's colour loops go on.
; HOW: Takes the mark away.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C158E4, $C15969)
BattleGfxScriptStartSceneryColours:
    stz.w hold_colour_cycles
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5CF1 BattleGfxScriptComeBack
; WHAT IT DOES: The script's command that puts a fighter back into the picture so that he can be aimed at.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15CF1, $C15D76)
BattleGfxScriptComeBack:
    stz.b gfx_work_11

; @routine C1:5CF3 BattleGfxScriptSetAway
; WHAT IT DOES: Sets or takes away the top bit of a fighter's mark: he is out of the picture and cannot
; be aimed at.
; HOW: Only for a single fighter; for all targets and for sprites it does nothing.
; WAITS: no.
; Entry: A's high byte; the bit in the working byte. Exit: A's high byte.
    %at($C15CF3, $C15D78)
BattleGfxScriptSetAway:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L1
    cmp.b #$04
    bcs .L1
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_hidden,x
    and.b #$7F
    ora.b gfx_work_11
    sta.w fighter_hidden,x
.L1:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5D12 BattleGfxScriptGoAway
; WHAT IT DOES: The script's command that takes a fighter out of the picture so that he cannot be aimed at.
; HOW: Sets the top bit of his mark.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15D12, $C15D97)
BattleGfxScriptGoAway:
    lda.b #$80
    sta.b gfx_work_11
    bra BattleGfxScriptSetAway

; @routine C1:5FA5 BattleGfxScriptShowAllSprites
; WHAT IT DOES: The script's command that shows all eight sprites of the effect.
; HOW: Counts each one's mark up.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15FA5, $C1602A)
BattleGfxScriptShowAllSprites:
    ldx.w #$0007
.L1:
    inc.w sprite_shown,x
    dex
    bpl .L1
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5FB3 BattleGfxScriptHideAllSprites
; WHAT IT DOES: The script's command that hides all eight sprites of the effect.
; HOW: Clears each one's mark.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15FB3, $C16038)
BattleGfxScriptHideAllSprites:
    ldx.w #$0007
.L1:
    stz.w sprite_shown,x
    dex
    bpl .L1
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5FC1 BattleGfxScriptShowSprite
; WHAT IT DOES: The script's command that shows the sprite this part of the script is for.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15FC1, $C16046)
BattleGfxScriptShowSprite:
    stz.b gfx_work_11

; @routine C1:5FC3 BattleGfxScriptCountSpriteShown
; WHAT IT DOES: Counts the mark up by which a sprite is shown.
; HOW: The working byte is 0 when it is the command itself, which then moves the script on. Playing an
; animation once calls it too and stays at its own command.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15FC3, $C16048)
BattleGfxScriptCountSpriteShown:
    ldx.w script_sprite
    inc.w sprite_shown,x
    lda.b gfx_work_11
    bne .L1
    lda.b #$01
    jmp.w BattleGfxScriptAdvance
.L1:
    rts

; @routine C1:5FD3 BattleGfxScriptHideSprite
; WHAT IT DOES: The script's command that hides the sprite this part of the script is for.
; HOW: Clears its mark.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15FD3, $C16058)
BattleGfxScriptHideSprite:
    ldx.w script_sprite
    stz.w sprite_shown,x
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:6059 BattleGfxScriptSpriteBefore
; WHAT IT DOES: The script's command that draws the effect's sprite in front of a certain fighter.
; HOW: Runs on into the common part. The operand names one of the action's fighters.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C16059, $C160DE)
BattleGfxScriptSpriteBefore:
    lda.b #$80
    sta.b gfx_work_11
    bra BattleGfxScriptSpriteWith

; @routine C1:605F BattleGfxScriptSpriteBehind
; WHAT IT DOES: The script's command that draws the effect's sprite behind a certain fighter.
; HOW: Runs on into the common part. The operand names one of the action's fighters.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1605F, $C160E4)
BattleGfxScriptSpriteBehind:
    lda.b #$40
    sta.b gfx_work_11

; @routine C1:6063 BattleGfxScriptSpriteWith
; WHAT IT DOES: Ties a sprite of the effect to a fighter for the order in which things are drawn.
; HOW: There is a table with a row of eleven fighters for each of the eight sprites. The sprite's number
; goes to the fighter's place in it, with a bit for before or behind. An older entry of the
; sprite is not taken out.
; WAITS: no.
; Entry: A's high byte, the command's offset; the bit in the working byte. Exit: A's high byte.
    %at($C16063, $C160E8)
BattleGfxScriptSpriteWith:
    iny
    lda.b [anim_script_pointer],y
    tax
    lda.w action_fighters,x
    sta.b gfx_work_1
    lda.w script_sprite
    sta.b byte_factor_1
    tax
    lda.b gfx_work_1
    sta.w sprite_order_fighter,x
    lda.b #$0B
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    clc
    lda.b byte_product
    adc.b gfx_work_1
    tax
    lda.w script_sprite
    and.b #$3F
    ora.b gfx_work_11
    sta.w sprite_order_marks,x
    lda.b #$02
    jmp.w BattleGfxScriptAdvance
