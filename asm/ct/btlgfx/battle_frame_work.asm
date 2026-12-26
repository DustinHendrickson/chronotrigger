; What battle does with its picture once a frame, after the transfers: glowing colours, the frame counters,
; the button combinations, damage numbers that bounce, steps and trails of the figures.
; 
; There are eleven figures: 0 to 2 the party, 3 to 10 the enemies.

; @routine CF:E58A BattleGfxFrameWork
; WHAT IT DOES: One frame of battle's picture: colours that glow or turn, the timers, the demo's end, running
; away with L and R, moves of figures and effects, and at last the new sprite list.
; HOW: The flag that lets low hit points blink flips every 12 frames; the pointer's colour goes through 62
; steps. A 32-bit frame counter runs for the length of the battle. A script can have twelve colours of one
; sprite palette, and a stretch of the background's, turn round at a rate. The sprite list is not made anew
; while it is held. Clearing the wait flag at the end lets the main program go on.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing. When a button ended a demo battle it goes to the
; restart of the game and does not come back.
    %at($CFE58A, $CFE58A)
BattleGfxFrameWork:
    dec.w start_frame_countdown
    bne .L1
    lda.b #$0C
    sta.w start_frame_countdown
    lda.w low_life_blink
    eor.b #$01
    sta.w low_life_blink
.L1:
    lda.w joined_enemy_mark
    beq .L2
    lda.w battler_palettes+3
    sta.w battler_palettes+9
.L2:
    jsr.w BattleGfxGlowMembers
    inc.w sort_step
    lda.w sort_step
    cmp.b #$3E
    bne .L3
    tdc
    sta.w sort_step
.L3:
    asl a
    tax
    lda.w other_palettes_count
    beq .L4
    lda.w cursor_sprite_marks
    eor.b #$08
    bra .L5
.L4:
    lda.w cursor_sprite_marks
.L5:
    and.b #$08
    bne .L6
    lda.l pointer_colours,x
    sta.w shown_sprite_palettes+60
    lda.l pointer_colours+1,x
    sta.w shown_sprite_palettes+61
    bra .L7
.L6:
    lda.l pointer_colours,x
    sta.w shown_sprite_palettes+188
    lda.l pointer_colours+1,x
    sta.w shown_sprite_palettes+189
.L7:
    rep #$21
    lda.w battle_frames
    adc.w #$0001
    sta.w battle_frames
    lda.w battle_frames+2
    adc.w #$0000
    sta.w battle_frames+2
    tdc
    sep #$20
    lda.w colour_round_on
    bne .L8
    jmp.w .L14
.L8:
    dec.w colour_round_countdown
    beq .L9
    jmp.w .L14
.L9:
    lda.w colour_round_period
    sta.w colour_round_countdown
    ldx.w #$0016
    rep #$20
    lda.w shown_sprite_palettes+152
    sta.b mover_now
.L10:
    lda.w shown_sprite_palettes+128,x
    sta.w shown_sprite_palettes+130,x
    dex
    dex
    bpl .L10
    lda.b mover_now
    sta.w shown_sprite_palettes+130
    tdc
    sep #$20
    lda.w background_colours_round
    beq .L14
    lda.w special_enemy_colours
    and.b #$0F
    sta.b mover_now
    sec
    lda.b #$0F
    sbc.b mover_now
    tax
    stx.b mover_word_offset
    lda.w special_enemy_colours
    ora.b #$0F
    rep #$20
    asl a
    tax
    stx.b mover_long_offset
    lda.w shown_palettes,x
    sta.b mover_now
    dex
    dex
.L11:
    lda.w shown_palettes,x
    sta.w shown_palettes+2,x
    dex
    dex
    dec.b mover_word_offset
    bne .L11
    lda.b mover_now
    sta.w shown_palettes+2,x
    tdc
    sep #$20
    lda.w special_enemy_colours
    ora.b #$0F
    clc
    adc.b #$10
    rep #$20
    asl a
    sta.b mover_long_offset
.L12:
    lda.w #$000E
    sta.b mover_word_offset
    ldx.b mover_long_offset
    lda.w shown_palettes,x
    sta.b mover_now
    dex
    dex
.L13:
    lda.w shown_palettes,x
    sta.w shown_palettes+2,x
    dex
    dex
    dec.b mover_word_offset
    bne .L13
    lda.b mover_now
    sta.w shown_palettes+2,x
    clc
    lda.b mover_long_offset
    adc.w #$0020
    sta.b mover_long_offset
    and.w #$FF00
    beq .L12
    tdc
    sep #$20
.L14:
    lda.w sprite_table+3
    and.b #$F1
    ora.w cursor_sprite_marks
    sta.w sprite_table+3
    lda.w sprite_table+7
    and.b #$F1
    ora.w cursor_sprite_marks
    sta.w sprite_table+7
    lda.w sprite_table+11
    and.b #$F1
    ora.w cursor_sprite_marks
    sta.w sprite_table+11
    lda.w sprite_table+15
    and.b #$F1
    ora.w cursor_sprite_marks
    sta.w sprite_table+15
    lda.b menu_member_or_priority
    pha
    lda.w battle_setup_flags
    and.b #$20
    beq .L16
    lda.l JOY1L
    ora.l JOY1H
    beq .L15
    lda.b #$01
    sta.w demo_button_pressed
.L15:
    lda.w demo_button_pressed
    beq .L16
    lda.w battle_brightness
    dec a
    sta.w battle_brightness
    bne .L16
    lda.b #$80
    sta.w colour_band_blue+122
    jml SystemReset
.L16:
    lda.w action_playing
    bne .L19
    lda.l JOY1L
    and.b #$30
    cmp.b #$30
    bne .L18
    rep #$20
    inc.w escape_held_frames
    lda.w escape_held_frames
    cmp.w #$0078
    bcc .L17
    lda.w battle_setup_flags
    and.w #$0080
    bne .L17
    inc.w escape_effort
.L17:
    tdc
    sep #$20
    bra .L19
.L18:
    stz.w escape_tried
    stz.w escape_held_frames
    stz.w escape_held_frames+1
.L19:
    inc.w action_frame_count
    lda.w action_frame_count
    and.b #$03
    bne .L20
    inc.w quarter_frame_count
.L20:
    jsr.w BattleGfxStepPaths
    lda.w action_playing
    beq .L21
    jsr.w BattleGfxStepFigures
    jsr.w BattleGfxCarryEffects
    jsr.w BattleGfxKeepTrails
    jsr.w BattleGfxBounceNumbers
.L21:
    lda.w leading_enemy_present
    beq .L22
    jsr.w BattleGfxKeepFormation
.L22:
    lda.w sprites_held
    bne .L24
    lda.w action_playing
    beq .L23
    lda.w picture_send_state
    cmp.b #$02
    bne .L23
    dec.w picture_send_state
.L23:
    jsr.w BattleGfxBuildSpriteList
.L24:
    stz.b battle_frame_awaited
    pla
    sta.b menu_member_or_priority
    rtl

; @routine CF:E781 BattleGfxBounceNumbers
; WHAT IT DOES: Lets the damage numbers over the figures bounce, one step a frame.
; HOW: Two tables of steps for the height, one for figures with a mark of their own; $80 ends them and with
; it the bounce. Each figure's step is added to the height of its four digit sprites.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 after a step, else as it came.
    %at($CFE781, $CFE781)
BattleGfxBounceNumbers:
    lda.w numbers_bounce
    beq .L7
    lda.w number_bounce_step
    tax
    lda.l number_bounce_steps,x
    cmp.b #$80
    beq .L6
    tdc
    tay
.L1:
    lda.w shadow_off,y
    bne .L2
    lda.l number_bounce_steps,x
    sta.w number_bounce_height,y
    bra .L3
.L2:
    lda.l number_bounce_steps_other,x
    sta.w number_bounce_height,y
.L3:
    iny
    cpy.w #$000B
    bne .L1
    inc.w number_bounce_step
    tdc
    tax
    tay
.L4:
    lda.b #$04
    sta.b mover_now
.L5:
    clc
    lda.w number_sprites+1,x
    adc.w number_bounce_height,y
    sta.w number_sprites+1,x
    inx
    inx
    inx
    inx
    dec.b mover_now
    bne .L5
    iny
    cpy.w #$000B
    bne .L4
    bra .L7
.L6:
    stz.w numbers_bounce
.L7:
    rts

; @routine CF:E7D7 BattleGfxGlowMembers
; WHAT IT DOES: Makes two colours in the palettes of party members glow, for those whose state asks for it.
; HOW: A member's state picks a table of 62 colours; a place in it runs on by one colour a frame. The colour
; goes to numbers 1 and 12 of the member's palette. Not while the screen's palettes are swapped, nor for a
; figure that has no palette (8).
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 after any member glowed, else as it came; y, the
; place of member 0's palette if that member glowed, else 0.
    %at($CFE7D7, $CFE7D7)
BattleGfxGlowMembers:
    ldy.w #$0002
    sty.b mover_now
    sep #$10
.L1:
    ldy.b mover_now
    lda.w member_glow,y
    beq .L3
    lda.w other_palettes_count
    bne .L3
    rep #$10
    lda.w wanted_state_looks,y
    asl a
    tax
    clc
    lda.w member_glow_place,y
    rep #$20
    adc.l glow_colour_places,x
    tax
    tdc
    sep #$20
    lda.w battler_palettes,y
    cmp.b #$08
    beq .L3
    asl a
    asl a
    asl a
    asl a
    tay
    lda.l glow_colours,x
    sta.w shown_sprite_palettes+2,y
    sta.w shown_sprite_palettes+24,y
    lda.l glow_colours+1,x
    sta.w shown_sprite_palettes+3,y
    sta.w shown_sprite_palettes+25,y
    ldx.b mover_now
    inc.w member_glow_place,x
    inc.w member_glow_place,x
    lda.w member_glow_place,x
    cmp.b #$7C
    bne .L2
    stz.w member_glow_place,x
.L2:
    sep #$10
.L3:
    dec.b mover_now
    bpl .L1
    rep #$10
    rts

; @routine CF:EC78 BattleGfxStepFigures
; WHAT IT DOES: Moves the figures that are on a hop of eight steps.
; HOW: A figure on a hop has the number of its last steps still to go and the number of the hop, which picks
; eight steps across and eight down in two tables.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($CFEC78, $CFEC78)
BattleGfxStepFigures:
    tdc
    tay
.L1:
    lda.w fighter_on_path,y
    beq .L2
    lda.w path_step_countdown,y
    bmi .L2
    sec
    lda.b #$07
    sbc.w path_step_countdown,y
    tax
    stx.b mover_now
    lda.w path_turn,y
    rep #$20
    asl a
    asl a
    asl a
    clc
    adc.b mover_now
    tax
    tdc
    sep #$20
    clc
    lda.l hop_way_x,x
    adc.w fighter_x,y
    sta.w fighter_x,y
    clc
    lda.l hop_way_y,x
    adc.w fighter_y,y
    sta.w fighter_y,y
    sec
    lda.w path_step_countdown,y
    sbc.b #$01
    sta.w path_step_countdown,y
.L2:
    iny
    cpy.w #$000B
    bne .L1
    rts

; @routine CF:ECC2 BattleGfxCarryEffects
; WHAT IT DOES: Keeps the effect sprites that hang on something at their holder's place.
; HOW: Eight effects, last one first. An effect's holder byte has bit 7 for none, bit 6 for another effect
; (low three bits), else it is a figure. Places of effects are words.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CFECC2, $CFECC2)
BattleGfxCarryEffects:
    ldx.w #$0007
    stx.b mover_now
    sep #$10
.L1:
    ldx.b mover_now
    lda.w sprite_leader,x
    bmi .L3
    and.b #$40
    bne .L2
    lda.w sprite_leader,x
    tay
    txa
    asl a
    tax
    lda.w fighter_x,y
    sta.w sprite_x,x
    stz.w sprite_x+1,x
    lda.w fighter_y,y
    sta.w sprite_y,x
    stz.w sprite_y+1,x
    bra .L3
.L2:
    lda.w sprite_leader,x
    and.b #$07
    asl a
    tay
    txa
    asl a
    tax
    lda.w sprite_x,y
    sta.w sprite_x,x
    lda.w sprite_x+1,y
    sta.w sprite_x+1,x
    lda.w sprite_y,y
    sta.w sprite_y,x
    lda.w sprite_y+1,y
    sta.w sprite_y+1,x
.L3:
    dec.b mover_now
    bpl .L1
    rep #$10
    rts

; @routine CF:ED18 BattleGfxKeepTrails
; WHAT IT DOES: Remembers where the figures that leave a trail have been: four places back, for the copies
; drawn behind them.
; HOW: Every so many frames, each figure's places move down one in the row and the present one, with its
; offset, goes in at the top. The high bytes tell places left or above the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CFED18, $CFED18)
BattleGfxKeepTrails:
    ldx.w #$000A
    sep #$10
.L1:
    lda.w after_image_mark,x
    bne .L2
    jmp.w .L6
.L2:
    dec.w after_image_countdown,x
    beq .L3
    jmp.w .L6
.L3:
    lda.w after_image_delay,x
    sta.w after_image_countdown,x
    lda.w after_image_3_x,x
    sta.w after_image_4_x,x
    lda.w after_image_2_x,x
    sta.w after_image_3_x,x
    lda.w after_image_1_x,x
    sta.w after_image_2_x,x
    lda.w after_image_3_x_high,x
    sta.w after_image_4_x_high,x
    lda.w after_image_2_x_high,x
    sta.w after_image_3_x_high,x
    lda.w after_image_1_x_high,x
    sta.w after_image_2_x_high,x
    stz.w after_image_1_x_high,x
    lda.w fighter_shift_x,x
    bpl .L4
    dec.w after_image_1_x_high,x
.L4:
    clc
    adc.w fighter_x,x
    sta.w after_image_1_x,x
    lda.w after_image_1_x_high,x
    adc.b #$00
    sta.w after_image_1_x_high,x
    lda.w after_image_3_y,x
    sta.w after_image_4_y,x
    lda.w after_image_2_y,x
    sta.w after_image_3_y,x
    lda.w after_image_1_y,x
    sta.w after_image_2_y,x
    lda.w after_image_3_y_high,x
    sta.w after_image_4_y_high,x
    lda.w after_image_2_y_high,x
    sta.w after_image_3_y_high,x
    lda.w after_image_1_y_high,x
    sta.w after_image_2_y_high,x
    stz.w after_image_1_y_high,x
    lda.w fighter_shift_y,x
    bpl .L5
    dec.w after_image_1_y_high,x
.L5:
    clc
    adc.w fighter_y,x
    sta.w after_image_1_y,x
    lda.w after_image_1_y_high,x
    adc.b #$00
    sta.w after_image_1_y_high,x
.L6:
    dex
    bmi .L7
    jmp.w .L1
.L7:
    rep #$10
    rts

; @routine CF:F9D3 BattleGfxKeepFormation
; WHAT IT DOES: Keeps all enemies at fixed distances from one of them, in battles where they move as one.
; HOW: Each enemy that is there gets the leader's place plus its own two offsets, last one first; the leader
; is placed the same way when its turn comes.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFF9D3, $CFF9D3)
BattleGfxKeepFormation:
    lda.w leading_enemy
    tay
    ldx.w #$0007
.L1:
    lda.w enemies_present,x
    beq .L2
    clc
    lda.w fighter_x+3,y
    adc.w enemy_leader_distance_x,x
    sta.w fighter_x+3,x
    clc
    lda.w fighter_y+3,y
    adc.w enemy_leader_distance_y,x
    sta.w fighter_y+3,x
.L2:
    dex
    bpl .L1
    rts
