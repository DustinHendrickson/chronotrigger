; The animation scripts' commands that play sounds, and the one that shakes the screen.

; @routine C1:619E BattleGfxScriptSound
; WHAT IT DOES: The two commands of the script that play a sound in the middle.
; HOW: The operand is the sound. The two commands give the sound program two different orders.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1619E, $C16223)
BattleGfxScriptSound:
    iny
    lda.b [anim_script_pointer],y
    sta.w sound_value_1
    sec
    lda.w anim_script_command
    sbc.b #$78
    clc
    adc.b #$18
    sta.w sound_command
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:61C1 BattleGfxScriptSoundAtPoint
; WHAT IT DOES: The two commands of the script that play a sound where something is.
; HOW: The first operand is the sound, the second picks one of the ways to find a place; how far across
; it is goes to the sound program as the place between left and right.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C161C1, $C16246)
BattleGfxScriptSoundAtPoint:
    iny
    lda.b [anim_script_pointer],y
    sta.w sound_value_1
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w script_point_x
    sta.w sound_value_2
    sec
    lda.w anim_script_command
    sbc.b #$7A
    clc
    adc.b #$18
    sta.w sound_command
    jsl SoundDoorRequest
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:61EB BattleGfxScriptWeaponSound
; WHAT IT DOES: The script's command that plays the first sound of the attacker's weapon.
; HOW: The weapon's number picks it from a table.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C161EB, $C16270)
BattleGfxScriptWeaponSound:
    lda.w attack_weapon
    tax
    lda.l weapon_first_sounds,x
    bra BattleGfxScriptSoundOfActor

; @routine C1:61F5 BattleGfxScriptWeaponSecondSound
; WHAT IT DOES: The script's command that plays the second sound of the attacker's weapon.
; HOW: As the first, with another table. Runs on into the common part.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C161F5, $C1627A)
BattleGfxScriptWeaponSecondSound:
    lda.w attack_weapon
    tax
    lda.l weapon_second_sounds,x

; @routine C1:61FD BattleGfxScriptSoundOfActor
; WHAT IT DOES: Plays a sound where the fighter who acts is.
; HOW: How far across he is goes to the sound program as the place between left and right.
; WAITS: no.
; Entry: the sound. Exit: A's high byte.
    %at($C161FD, $C16282)
BattleGfxScriptSoundOfActor:
    sta.w sound_value_1
    lda.b #$18
    sta.w sound_command
    lda.w action_fighters
    tax
    lda.w fighter_x,x
    sta.w sound_value_2
    jsl SoundDoorRequest
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:621B BattleGfxScriptShakeScreen
; WHAT IT DOES: The script's command that shakes the screen.
; HOW: The first operand's lower half says how many bytes the setting has, itself among them; they are
; copied to the shaking's working places, and that is set up.
; WAITS: no.
; Entry: the command's offset. Exit: A's high byte.
    %at($C1621B, $C162A0)
BattleGfxScriptShakeScreen:
    iny
    lda.b [anim_script_pointer],y
    and.b #$0F
    sta.b gfx_work_1
    sta.b gfx_work_1+1
    tdc
    tax
.L1:
    lda.b [anim_script_pointer],y
    sta.b shake_setting,x
    iny
    inx
    dec.b gfx_work_1
    bne .L1
    jsl BattleGfxScreenShakeEntry
    clc
    lda.b gfx_work_1+1
    adc.b #$01
    jmp.w BattleGfxScriptAdvance
