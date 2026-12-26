; An action as it is seen: the loop that runs its animation, and the pictures of the fighters in it.

; @routine C1:4058 BattleGfxShowAction
; WHAT IT DOES: Shows one action of the battle from beginning to end: the attack, tech or item is
; animated until its script says it is over, the enemies that were moved about are left where they
; are, and members of the party who fell are shown falling.
; HOW: Clears what the last action left, starts the action's script, and then every frame runs the
; fighters' own animations, the windows, the effect's pictures and colours, the places it follows,
; the map of taken ground and the scripts themselves. When a script ends the show, the sound is
; faded, and the screen effect is waited for. All fighters are then set back to how they stand, one
; after the other. Three bytes at the end of a bank of the game, all zero, would make every action a
; critical hit, or one with the second set of scripts, or neither: a switch for testing.
; WAITS: for the whole of the animation, and for the screen effect after it.
; Entry: A's high byte, zero in the game. Exit: A's high byte and the carry as the last call left them.
    %at($C14058, $C140DD)
BattleGfxShowAction:
    inc.w enemy_walks_held
    jsl BattleGfxClearAction
    jsr.w BattleGfxWaitFrame
    stz.b figure_tiles_allowed
    lda.l test_critical_switch
    beq .L1
    lda.b #$80
    sta.w action_critical
    stz.w action_script_flags
    bra .L3
.L1:
    lda.l test_second_script_switch
    beq .L2
    lda.b #$40
    sta.w action_script_flags
    stz.w action_critical
    bra .L3
.L2:
    lda.l test_plain_switch
    beq .L3
    stz.w action_critical
    stz.w action_script_flags
.L3:
    lda.b figure_tile_turn
    pha
    lda.w action_script_flags
    and.b #$40
    tax
    stx.w second_script_mark
    jsl BattleGfxForgetPicturesSent
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    inc.w action_playing
    jsl BattleGfxSetActors
    jsr.w BattleGfxStartAction
.L4:
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxPlayFighters
    jsr.w BattleGfxMenuAndEffectStep
    jsl BattleGfxStepParts
    jsl BattleGfxStepColourLoops
    jsr.w BattleGfxFollowPlaces
    jsl BattleGfxMarkTakenSquares
    jsr.w BattleGfxFindAllBoxes
    jsr.w BattleGfxRunScriptParts
    lda.w action_ended
    beq .L4
    lda.b #$FF
    sta.w sound_value_1
    lda.b #$18
    sta.w sound_command
    jsl SoundDoorRequest
.L5:
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    lda.w effect_running
    bne .L5
    pla
    sta.b figure_tile_turn
    stz.w colour_round_on
    ldx.w #$0027
.L6:
    stz.w sprite_animation,x
    dex
    bpl .L6
    tdc
    tax
.L7:
    lda.w action_fighters,x
    bmi .L9
    cmp.b #$03
    bcc .L8
    tay
    lda.w fighter_x,y
    sta.w enemy_walk_start_x_by_fighter,y
    lda.w fighter_y,y
    sta.w enemy_walk_start_y_by_fighter,y
.L8:
    inx
    bra .L7
.L9:
    jsr.w BattleGfxWaitFrame
    jsl BattleGfxClearAction
    lda.w busy_battler
    pha
    stz.w busy_battler
    stz.w poses_round_done
.L10:
    jsr.w BattleGfxCheckStates
    lda.w poses_round_done
    beq .L10
    pla
    sta.w busy_battler
    stz.w picture_send_state
    tdc
    tax
.L11:
    lda.w kept_action_targets,x
    bmi .L16
    beq .L12
    dec a
    beq .L12
    dec a
    beq .L12
    inx
    bra .L11
.L12:
    jsr.w BattleGfxFindFallen
    jsr.w BattleGfxWaitFrame
    lda.w member_falls
    beq .L13
    stz.w member_falls
    stz.w picture_fighter
    lda.w party_members
    asl a
    asl a
    clc
    adc.w fighter_facing
    tax
    lda.l fallen_pictures,x
    sta.w picture_number
    jsr.w BattleGfxBuildPicture
.L13:
    lda.w member_falls+1
    beq .L14
    stz.w member_falls+1
    lda.b #$01
    sta.w picture_fighter
    lda.w party_members+1
    asl a
    asl a
    clc
    adc.w fighter_facing+1
    tax
    lda.l fallen_pictures,x
    sta.w picture_number
    jsr.w BattleGfxBuildPicture
.L14:
    lda.w member_falls+2
    beq .L15
    stz.w member_falls+2
    lda.b #$02
    sta.w picture_fighter
    lda.w party_members+2
    asl a
    asl a
    clc
    adc.w fighter_facing+2
    tax
    lda.l fallen_pictures,x
    sta.w picture_number
    jsr.w BattleGfxBuildPicture
.L15:
    lda.b #$02
    sta.w tiles_resend_countdown
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxWaitFrame
.L16:
    stz.w action_playing
    rts

; @routine C1:41BE BattleGfxFindFallen
; WHAT IT DOES: Finds which members of the party this action brings down.
; HOW: A member falls when the number to be shown over him takes hit points away, he still has some,
; and what he has is no more than the number. The three answers go to three flags.
; WAITS: no.
; Entry: nothing. Exit: A's high byte zero, the carry set.
    %at($C141BE, $C14243)
BattleGfxFindFallen:
    tdc
    tax
    tay
    sty.b gfx_work_1
    sty.b gfx_work_2
    sty.b gfx_work_3
    rep #$20
.L1:
    lda.b gfx_work_1
    xba
    lsr a
    tax
    lda.w shown_number_kinds,y
    beq .L3
    cmp.w #$0003
    bne .L3
    lda.w fighter_hp,x
    beq .L3
    lda.w number_records,y
    beq .L3
    eor.w #$FFFF
    inc a
    clc
    adc.w fighter_hp,x
    beq .L2
    bcs .L3
.L2:
    ldx.b gfx_work_1
    inc.b gfx_work_2,x
.L3:
    iny
    iny
    iny
    iny
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.w #$0003
    bne .L1
    tdc
    sep #$20
    lda.b gfx_work_2
    sta.w member_falls
    lda.b gfx_work_2+1
    sta.w member_falls+1
    lda.b gfx_work_3
    sta.w member_falls+2
    rts

; @routine C1:4212 BattleGfxFollowPlaces
; WHAT IT DOES: Keeps the six points that the screen effects of an animation aim at on the fighters or
; effect sprites they were tied to.
; HOW: Each point may have a number that says what it is tied to, one more than the number itself; its
; place is looked up anew every frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C14212, $C14297)
BattleGfxFollowPlaces:
    tdc
    tax
    stx.b gfx_work_7
.L1:
    ldx.b gfx_work_7
    lda.w effect_point_ties,x
    beq .L2
    dec a
    jsr.w BattleGfxScriptPoint
    lda.b gfx_work_7
    asl a
    tax
    lda.w script_point_x
    sta.w action_points,x
    lda.w script_point_y
    sta.w action_points+1,x
.L2:
    inc.b gfx_work_7
    lda.b gfx_work_7
    cmp.b #$06
    bne .L1
    rts

; @routine C1:423A BattleGfxPlayFighters
; WHAT IT DOES: Moves on the animations that an action's script has started for the fighters.
; HOW: Counts every fighter's picture time down, then looks, beginning after the one served last, for
; one that is due, and shows only that one its next picture: at most one new picture goes to the
; screen's memory at a time, and none while one is still waiting. An animation has a list of times and
; one of pictures; the time 0 ends it, or starts it over if it is of the kind that repeats. A fighter
; can also be told to show a single step and stay with it.
; WAITS: no.
; Entry: nothing. Exit: A's high byte.
    %at($C1423A, $C142BF)
BattleGfxPlayFighters:
    tdc
    tax
.L1:
    lda.w fighter_picture_time,x
    beq .L2
    dec.w fighter_picture_time,x
.L2:
    inx
    cpx.w #$000B
    bne .L1
    tdc
    tay
    lda.w animation_turn
    tax
.L3:
    lda.w fighter_animation,x
    beq .L4
    lda.w fighter_picture_time,x
    beq .L7
.L4:
    inx
    cpx.w #$000B
    bne .L5
    tdc
    tax
.L5:
    iny
    cpy.w #$000B
    bne .L3
.L6:
    rts
.L7:
    lda.w sprites_held
    bne .L6
    lda.w picture_send_state
    bne .L6
    stx.b gfx_work_1
    inx
    cpx.w #$000B
    bne .L8
    tdc
    tax
.L8:
    txa
    sta.w animation_turn
    ldx.b gfx_work_1
    lda.w fighter_facing,x
    cmp.w fighter_animation_facing,x
    beq .L9
    sta.w fighter_animation_facing,x
    bra .L10
.L9:
    lda.w fighter_animation_facing,x
.L10:
    sta.b product_factor_byte
    lda.w pose_list_lengths,x
    sta.b product_factor_word
    lda.w pose_list_lengths_high,x
    sta.b product_factor_word+1
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.b gfx_work_2
    lda.b gfx_work_1
    sta.w picture_fighter
    asl a
    tay
    ldx.b gfx_work_1
    clc
    lda.w fighter_animation_step,x
    adc.b #$01
    sta.w fighter_animation_step,x
    lda.w fighter_single_step,x
    beq .L11
    dec a
    sta.w fighter_animation_step,x
    stz.w fighter_animation,x
.L11:
    lda.w fighter_animation_step,x
    rep #$21
    adc.w fighter_time_lists,y
    tax
    tdc
    sep #$20
    lda.l pose_data,x
    bne .L13
    ldx.b gfx_work_1
    lda.w fighter_animation,x
    cmp.b #$02
    beq .L12
    stz.w fighter_animation,x
    bra .L14
.L12:
    ldx.b gfx_work_1
    tdc
    sta.w fighter_animation_step,x
    bra .L11
.L13:
    ldx.b gfx_work_1
    sta.w fighter_picture_time,x
    lda.w fighter_animation_step,x
    rep #$21
    adc.b gfx_work_2
    clc
    adc.w fighter_picture_lists,y
    tax
    tdc
    sep #$20
    lda.l pose_data,x
    sta.w picture_number
    jsr.w BattleGfxBuildPicture
    lda.b #$02
    sta.w picture_send_state
.L14:
    rts
