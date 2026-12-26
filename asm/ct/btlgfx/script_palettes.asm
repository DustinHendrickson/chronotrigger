; The animation scripts' commands that change colours: single lines of the effect's sprites, lines that go
; round in a loop, and fighters that take on or flicker in the effect's colours.

; @routine C1:5D1D BattleGfxScriptColours
; WHAT IT DOES: The script's command that puts new colours into one of the lines for sprites.
; HOW: The operand picks an entry in the action's list of colours: the number of a set, and the half line
; it goes to. With the top bit of the second byte it is a set of seven colours, else one of
; three.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15D1D, $C15DA2)
BattleGfxScriptColours:
    iny
    lda.b [anim_script_pointer],y
    rep #$20
    asl a
    clc
    adc.w action_colour_list
    tax
    tdc
    sep #$20
    lda.l enemy_animation_bank+1,x
    sta.b gfx_work_2
    and.b #$07
    asl a
    asl a
    asl a
    tay
    lda.b gfx_work_2
    bmi .L2
    lda.l enemy_animation_bank,x
    rep #$20
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.b #$06
    sta.b gfx_work_2
.L1:
    lda.l small_colour_sets,x
    sta.w shown_sprite_palettes+2,y
    inx
    iny
    dec.b gfx_work_2
    bne .L1
    bra .L4
.L2:
    lda.l enemy_animation_bank,x
    rep #$20
    asl a
    sta.b gfx_work_1
    asl a
    sta.b gfx_work_2
    clc
    adc.b gfx_work_1
    sta.b gfx_work_3
    lda.b gfx_work_2
    asl a
    clc
    adc.b gfx_work_3
    tax
    tdc
    sep #$20
    lda.b #$0E
    sta.b gfx_work_2
.L3:
    lda.l large_colour_sets,x
    sta.w shown_sprite_palettes+2,y
    inx
    iny
    dec.b gfx_work_2
    bne .L3
.L4:
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5D93 BattleGfxScriptStartColourLoop
; WHAT IT DOES: The four commands of the script that start one of four colour loops.
; HOW: The operands are the frames for each step, and the first and last entry of the action's list of
; colours that the loop goes through. The frame's work does the rest.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15D93, $C15E18)
BattleGfxScriptStartColourLoop:
    sec
    lda.w anim_script_command
    sbc.b #$61
    tax
    iny
    lda.b [anim_script_pointer],y
    sta.w colour_loop_periods,x
    iny
    lda.b [anim_script_pointer],y
    sta.w colour_loop_first,x
    iny
    lda.b [anim_script_pointer],y
    sta.w colour_loop_last,x
    lda.b #$01
    sta.w colour_loop_countdowns,x
    sta.w colour_loop_on,x
    lda.b #$FF
    sta.w colour_loop_steps,x
    inc.w script_run_on
    lda.b #$04
    jmp.w BattleGfxScriptAdvance

; @routine C1:5DC1 BattleGfxScriptStopColourLoop
; WHAT IT DOES: The four commands of the script that stop one of the colour loops.
; HOW: Takes the loop's mark away; the colours stay as they are.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15DC1, $C15E46)
BattleGfxScriptStopColourLoop:
    sec
    lda.w anim_script_command
    sbc.b #$65
    tax
    stz.w colour_loop_on,x
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5DD3 BattleGfxScriptColourFighters
; WHAT IT DOES: The script's command that draws a fighter, or all targets, in a set of colours of the
; effect, such as all in one shade.
; HOW: The operand is the set. Runs on into the common part.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15DD3, $C15E58)
BattleGfxScriptColourFighters:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    lda.b #$02
    sta.b gfx_work_11

; @routine C1:5DDC BattleGfxScriptSetFighterColours
; WHAT IT DOES: The common part: brings a set of the effect's colours and has the fighters drawn in it.
; HOW: The fighters change to a line of colours kept for this, which is filled with the set and white.
; Special enemies that are drawn as background get the set there too, over and over up to the end of
; the background's lines. The part for a sprite does what the one for all targets does.
; WAITS: no.
; Entry: A's high byte; the set and the command's length in the working places. Exit: A's high byte.
    %at($C15DDC, $C15E61)
BattleGfxScriptSetFighterColours:
    stz.b gfx_work_2
    lda.w anim_script_slot
    cmp.b #$04
    bcs .L2
    tax
    lda.w action_fighters,x
    tax
    cmp.b #$03
    bcc .L1
    lda.w special_enemy_kind
    beq .L1
    lda.w special_enemy_parts,x
    beq .L1
    inc.b gfx_work_2
.L1:
    lda.b #$08
    sta.w battler_palettes,x
    bra .L5
.L2:
    tdc
    tax
.L3:
    lda.w action_targets,x
    bmi .L5
    tay
    lda.w special_enemy_kind
    beq .L4
    lda.w special_enemy_parts,y
    beq .L4
    inc.b gfx_work_2
.L4:
    lda.b #$08
    sta.w battler_palettes,y
    inx
    bra .L3
.L5:
    lda.b gfx_work_1
    rep #$20
    asl a
    asl a
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tax
    stx.b gfx_work_3
    tdc
    sep #$20
    tdc
    tay
.L6:
    lda.l fighter_colour_sets,x
    sta.w shown_sprite_palettes+130,y
    inx
    iny
    cpy.w #$0018
    bne .L6
    lda.b #$FF
    sta.w shown_sprite_palettes+130,y
    sta.w shown_sprite_palettes+131,y
    sta.w shown_sprite_palettes+132,y
    sta.w shown_sprite_palettes+133,y
    sta.w shown_sprite_palettes+134,y
    sta.w shown_sprite_palettes+135,y
    lda.b gfx_work_2
    beq .L10
    lda.w special_enemy_colours
    rep #$20
    asl a
    tay
.L7:
    ldx.b gfx_work_3
    lda.w #$000C
    sta.b gfx_work_4
.L8:
    lda.l fighter_colour_sets,x
    sta.w shown_palettes,y
    inx
    inx
    iny
    iny
    cpy.w #$0100
    beq .L9
    dec.b gfx_work_4
    bne .L8
    bra .L7
.L9:
    tdc
    sep #$20
.L10:
    inc.w script_run_on
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:5E87 BattleGfxScriptOwnColours
; WHAT IT DOES: The script's command that draws a fighter, or all targets, in their own colours again.
; HOW: Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15E87, $C15F0C)
BattleGfxScriptOwnColours:
    lda.b #$01
    sta.b gfx_work_11

; @routine C1:5E8B BattleGfxScriptGiveColoursBack
; WHAT IT DOES: The common part: gives the fighters their own line of colours back.
; HOW: In a battle with a special enemy the background's colours are brought back too when a single enemy
; is meant; for all targets that is left out.
; WAITS: no.
; Entry: A's high byte; the command's length in the working byte. Exit: A's high byte.
    %at($C15E8B, $C15F10)
BattleGfxScriptGiveColoursBack:
    lda.w anim_script_slot
    cmp.b #$04
    bcs .L4
    tax
    lda.w action_fighters,x
    tax
    cmp.b #$03
    bcc .L1
    lda.w special_enemy_kind
    beq .L1
    lda.w fighter_palettes,x
    sta.w battler_palettes,x
    bra .L2
.L1:
    lda.w fighter_palettes,x
    sta.w battler_palettes,x
    bra .L6
.L2:
    lda.w special_enemy_colours
    rep #$20
    asl a
    tax
.L3:
    lda.w screen_palettes,x
    sta.w shown_palettes,x
    inx
    inx
    cpx.w #$0100
    bne .L3
    tdc
    sep #$20
    bra .L6
.L4:
    tdc
    tax
.L5:
    lda.w action_targets,x
    bmi .L6
    tay
    lda.w fighter_palettes,y
    sta.w battler_palettes,y
    inx
    bra .L5
.L6:
    lda.b gfx_work_11
    jmp.w BattleGfxScriptAdvance

; @routine C1:5EDF BattleGfxScriptStartColourRound
; WHAT IT DOES: The script's command that lets the effect's colours on the fighters go round, so that they
; run over the figures.
; HOW: The operand is the frames for each step. If one of those hit is a special enemy drawn as
; background and in the effect's colours, the background's colours go round too.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15EDF, $C15F64)
BattleGfxScriptStartColourRound:
    iny
    lda.b [anim_script_pointer],y
    sta.w colour_round_period
    lda.b #$01
    sta.w colour_round_countdown
    sta.w colour_round_on
    lda.w special_enemy_kind
    beq .L3
    tdc
    tax
.L1:
    lda.w first_two_targets,x
    bmi .L3
    tay
    lda.w special_enemy_parts,y
    beq .L2
    lda.w battler_palettes,y
    cmp.b #$08
    bne .L2
    inc.w background_colours_round
    bra .L3
.L2:
    inx
    bra .L1
.L3:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5F13 BattleGfxScriptFlicker
; WHAT IT DOES: The script's command that lets a fighter, or all targets, change to and fro between their
; own colours and a set of the effect's, until the script's first variable is 0.
; HOW: The first operand is the set, the second the frames between two changes. Each fighter has a
; countdown and a mark for which colours he is in. The script stays at the command meanwhile. For
; a sprite it is passed over.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15F13, $C15F98)
BattleGfxScriptFlicker:
    lda.b #$03
    sta.b gfx_work_11
    lda.w script_variables
    bne .L1
    jmp.w BattleGfxScriptGiveColoursBack
.L1:
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_8
    lda.w anim_script_slot
    cmp.b #$08
    bcs BattleGfxFlickerPassOver
    cmp.b #$04
    beq BattleGfxFlickerTargets
    tax
    lda.w action_fighters,x
    tax
    lda.w flicker_countdown,x
    beq .L2
    dec.w flicker_countdown,x
    bra BattleGfxFlickerWait
.L2:
    lda.b gfx_work_8
    sta.w flicker_countdown,x
    stz.b gfx_work_11
    lda.w flicker_side,x
    eor.b #$01
    sta.w flicker_side,x
    beq BattleGfxFlickerOwn
    jmp.w BattleGfxScriptSetFighterColours

; @routine C1:5F57 BattleGfxFlickerLeftOver
; WHAT IT DOES: Nothing calls it: a branch that is left over.
; HOW: Goes on to staying at the command.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C15F57, $C15FDC)
BattleGfxFlickerLeftOver:
    bra BattleGfxFlickerWait

; @routine C1:5F59 BattleGfxFlickerOwn
; WHAT IT DOES: The half of the flicker that shows a single fighter in his own colours.
; HOW: Passes on to the giving back of colours.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15F59, $C15FDE)
BattleGfxFlickerOwn:
    jmp.w BattleGfxScriptGiveColoursBack

; @routine C1:5F5C BattleGfxFlickerWait
; WHAT IT DOES: The end of the flicker for a single fighter in a frame without a change.
; HOW: Passes on to staying at the command.
; WAITS: no.
; Entry: nothing. Exit: A's high byte.
    %at($C15F5C, $C15FE1)
BattleGfxFlickerWait:
    bra BattleGfxFlickerStay

; @routine C1:5F5E BattleGfxFlickerTargets
; WHAT IT DOES: The flicker for all targets.
; HOW: Begins with the first of them.
; WAITS: no.
; Entry: nothing. Exit: A's high byte.
    %at($C15F5E, $C15FE3)
BattleGfxFlickerTargets:
    tdc
    tax
    stx.b gfx_work_7

; @routine C1:5F62 BattleGfxFlickerTarget
; WHAT IT DOES: Counts one target's countdown down, and changes the colours when it is over.
; HOW: While he only counts, the next target gets his turn. A change is made for all targets together, and
; those behind the one whose countdown was over are not counted down in that frame.
; WAITS: no.
; Entry: A's high byte; which target is in a working place. Exit: A's high byte.
    %at($C15F62, $C15FE7)
BattleGfxFlickerTarget:
    ldx.b gfx_work_7
    lda.w action_targets,x
    bmi BattleGfxFlickerStay
    tax
    lda.w flicker_countdown,x
    beq .L1
    dec.w flicker_countdown,x
    bra BattleGfxFlickerNextTarget
.L1:
    lda.b gfx_work_8
    sta.w flicker_countdown,x
    stz.b gfx_work_11
    lda.w flicker_side,x
    eor.b #$01
    sta.w flicker_side,x
    beq BattleGfxFlickerTargetsOwn
    jmp.w BattleGfxScriptSetFighterColours

; @routine C1:5F88 BattleGfxFlickerTargetsLeftOver
; WHAT IT DOES: Nothing calls it: a branch that is left over.
; HOW: Goes on to staying at the command.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C15F88, $C1600D)
BattleGfxFlickerTargetsLeftOver:
    bra BattleGfxFlickerStay

; @routine C1:5F8A BattleGfxFlickerTargetsOwn
; WHAT IT DOES: The half of the flicker that shows all targets in their own colours.
; HOW: Passes on to the giving back of colours.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15F8A, $C1600F)
BattleGfxFlickerTargetsOwn:
    jmp.w BattleGfxScriptGiveColoursBack

; @routine C1:5F8D BattleGfxFlickerNextTarget
; WHAT IT DOES: Goes on to the next target of the flicker.
; HOW: Counts the working place up and goes back.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15F8D, $C16012)
BattleGfxFlickerNextTarget:
    inc.b gfx_work_7
    bra BattleGfxFlickerTarget

; @routine C1:5F91 BattleGfxFlickerStay
; WHAT IT DOES: Stays at the flicker command for another frame.
; HOW: Moves the script on by nothing.
; WAITS: no.
; Entry: nothing. Exit: A's high byte.
    %at($C15F91, $C16016)
BattleGfxFlickerStay:
    tdc
    jmp.w BattleGfxScriptAdvance

; @routine C1:5F95 BattleGfxFlickerPassOver
; WHAT IT DOES: Passes over the flicker command in a sprite's part of the script.
; HOW: Moves the script on by the command's length.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15F95, $C1601A)
BattleGfxFlickerPassOver:
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:5F9A BattleGfxScriptStopColourRound
; WHAT IT DOES: The script's command that stops the going round of the effect's colours on the fighters.
; HOW: Takes the marks for the figures and for the background away.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15F9A, $C1601F)
BattleGfxScriptStopColourRound:
    stz.w colour_round_on
    stz.w background_colours_round
    lda.b #$01
    jmp.w BattleGfxScriptAdvance
