; The fighters' animation: which figures are looked at in a frame, how far each one's animation has
; run, and which picture it needs now.

; @routine C1:2D9F BattleGfxAnimate
; WHAT IT DOES: Moves the animation of one group of fighters on: the party, or one of the three
; groups of other figures.
; HOW: For the party each member's count is taken down; when it runs out his pose is found from his
; state, he is turned towards an enemy, and the next frame of the pose's animation is looked up
; for the way he looks. Only one picture is built in a round: who comes too late goes first the
; next time. A member who waits takes the pose for escaping while L and R are held. One who only
; stands and waits keeps his picture, unless he is the active one, has been turned, or his pose is
; new. A frame lasts a fifth of the table's number.
; WAITS: no.
; Entry: the high byte of A; the group has a place of its own. Exit: nothing.
    %at($C12D9F, $C12E24)
BattleGfxAnimate:
    stz.w picture_made
    lda.b figure_tile_turn
    beq .L1
    jmp.w BattleGfxAnimateEnemies
.L1:
    lda.b #$03
    sta.b gfx_work_3
    lda.w picture_put_off
    beq .L2
    stz.w picture_put_off
    tdc
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L5
.L2:
    lda.w picture_put_off+1
    beq .L3
    stz.w picture_put_off+1
    lda.b #$01
    sta.w group_order
    inc a
    sta.w group_order+1
    tdc
    sta.w group_order+2
    bra .L5
.L3:
    lda.w picture_put_off+2
    beq .L4
    stz.w picture_put_off+2
    lda.b #$02
    sta.w group_order
    tdc
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L5
.L4:
    tdc
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
.L5:
    tdc
    tax
    stx.b gfx_work_8
.L6:
    ldx.b gfx_work_8
    lda.w group_order,x
    tax
    stx.b gfx_work_9
    lda.w fighter_present,x
    bne .L7
    jmp.w .L16
.L7:
    lda.w picture_made
    cmp.b #$01
    bne .L8
    inc.w picture_put_off,x
    jmp.w .L16
.L8:
    ldx.b gfx_work_9
    dec.w member_frame_waits,x
    beq .L9
    jmp.w .L16
.L9:
    jsr.w BattleGfxFindPose
    jsr.w BattleGfxFaceEnemy
    jsr.w BattleGfxShowState
    lda.w pose_found
    cmp.b #$03
    bne .L10
    lda.w escape_held_frames
    ora.w escape_held_frames+1
    beq .L10
    lda.b #$2B
    sta.w pose_found
    ldx.b gfx_work_9
    lda.b #$FF
    sta.w member_pose_steps,x
.L10:
    lda.b gfx_work_9
    asl a
    clc
    adc.b gfx_work_9
    tax
    lda.w battler_movement_pointers,x
    sta.w fighter_picture_lists
    lda.w battler_movement_pointers+1,x
    sta.w fighter_picture_lists+1
    lda.w battler_duration_pointers,x
    sta.w fighter_time_lists
    lda.w battler_duration_pointers+1,x
    sta.w fighter_time_lists+1
    lda.w pose_found
    rep #$20
    asl a
    asl a
    sta.b gfx_work_2
    clc
    adc.w fighter_time_lists
    sta.w fighter_time_lists
    clc
    lda.b gfx_work_2
    adc.w fighter_picture_lists
    sta.w fighter_picture_lists
    tdc
    sep #$20
    ldx.b gfx_work_9
    lda.w fighter_facing,x
    sta.b product_factor_byte
    lda.w pose_list_lengths,x
    sta.b product_factor_word
    lda.w pose_list_lengths_high,x
    sta.b product_factor_word+1
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.b gfx_work_2
    lda.b gfx_work_9
    sta.w picture_fighter
    asl a
    tay
    ldx.b gfx_work_9
    clc
    lda.w member_pose_steps,x
    adc.b #$01
.L11:
    sta.w member_pose_steps,x
    rep #$21
    adc.w fighter_time_lists
    tax
    tdc
    sep #$20
    lda.l pose_data,x
    bne .L12
    tdc
    ldx.b gfx_work_9
    bra .L11
.L12:
    ldx.b gfx_work_9
    sta.b dividend
    stz.b dividend+1
    lda.b #$05
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    bne .L13
    inc a
.L13:
    sta.w member_frame_waits,x
    ldx.b gfx_work_9
    lda.w member_pose_steps,x
    rep #$21
    adc.b gfx_work_2
    clc
    adc.w fighter_picture_lists
    tax
    tdc
    sep #$20
    lda.l pose_data,x
    sta.w picture_number
    ldx.b gfx_work_9
    lda.w pose_found
    cmp.w member_poses_before,x
    beq .L14
    sta.w member_poses_before,x
    bra .L15
.L14:
    cmp.b #$03
    bne .L15
    lda.b gfx_work_1
    bne .L15
    lda.w active_menu_member
    cmp.b gfx_work_9
    bne .L16
.L15:
    jsr.w BattleGfxBuildPicture
.L16:
    inc.b gfx_work_8
    lda.b gfx_work_8
    cmp.b #$03
    beq .L17
    jmp.w .L6
.L17:
    rts

; @routine C1:2F1F BattleGfxAnimateNothing
; WHAT IT DOES: Nothing. No code is known to come here.
; HOW: Jumps to a return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12F1F, $C12FA4)
BattleGfxAnimateNothing:
    jmp.w BattleGfxAnimateDone

; @routine C1:3234 BattleGfxAnimateEnemies
; WHAT IT DOES: Moves the animation of three of the eight figures after the party on.
; HOW: The group's number says which three; who had to wait for his picture last time goes first.
; When an enemy's pose or the way it looks has changed, its frames and times are taken out of its
; tables; the times are made a fifth as long by a table. When its count runs out, the frame's
; picture is built, if there is room for it in this round, and the count is set to the next
; frame's time; a time of 0 is the end, and four frames are the most. The group's number is taken
; down by one at the start and put right again at the end.
; WAITS: no.
; Entry: a, the group in the low byte. Exit: nothing.
    %at($C13234, $C132B9)
BattleGfxAnimateEnemies:
    stz.w figure_in_group
    dec a
    bne .L1
    dec.b figure_tile_turn
    jmp.w .L4
.L1:
    dec a
    bne .L2
    dec.b figure_tile_turn
    jmp.w .L9
.L2:
    dec a
    bne .L3
    dec.b figure_tile_turn
    jmp.w .L14
.L3:
    jmp.w BattleGfxAnimateDone
.L4:
    lda.w picture_put_off+3
    beq .L5
    stz.w picture_put_off+3
    tdc
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L8
.L5:
    lda.w picture_put_off+4
    beq .L6
    stz.w picture_put_off+4
    lda.b #$01
    sta.w group_order
    inc a
    sta.w group_order+1
    tdc
    sta.w group_order+2
    bra .L8
.L6:
    lda.w picture_put_off+5
    beq .L7
    stz.w picture_put_off+5
    lda.b #$02
    sta.w group_order
    tdc
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L8
.L7:
    tdc
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
.L8:
    jmp.w .L18
.L9:
    lda.w picture_put_off+6
    beq .L10
    stz.w picture_put_off+6
    lda.b #$03
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L13
.L10:
    lda.w picture_put_off+7
    beq .L11
    stz.w picture_put_off+7
    lda.b #$04
    sta.w group_order
    inc a
    sta.w group_order+1
    lda.b #$03
    sta.w group_order+2
    bra .L13
.L11:
    lda.w picture_put_off+8
    beq .L12
    stz.w picture_put_off+8
    lda.b #$05
    sta.w group_order
    lda.b #$03
    sta.w group_order+1
    inc a
    sta.w group_order+2
    bra .L13
.L12:
    lda.b #$03
    sta.w group_order
    inc a
    sta.w group_order+1
    inc a
    sta.w group_order+2
.L13:
    jmp.w .L18
.L14:
    lda.w picture_put_off+9
    beq .L15
    stz.w picture_put_off+9
    lda.b #$06
    sta.w group_order
    inc a
    sta.w group_order+1
    lda.b #$FF
    sta.w group_order+2
    bra .L17
.L15:
    lda.w picture_put_off+10
    beq .L16
    stz.w picture_put_off+10
    lda.b #$07
    sta.w group_order
    dec a
    sta.w group_order+1
    lda.b #$FF
    sta.w group_order+2
    bra .L17
.L16:
    lda.b #$06
    sta.w group_order
    inc a
    sta.w group_order+1
    lda.b #$FF
    sta.w group_order+2
.L17:
    jmp.w .L18
.L18:
    lda.w figure_in_group
    tax
    lda.w group_order,x
    bmi .L19
    tax
    stx.b wandering_enemy
    lda.w enemies_present,x
    bne .L20
.L19:
    jmp.w .L34
.L20:
    lda.w enemy_walk_kinds,x
    cmp.w enemy_wanted_moves,x
    bne .L21
    lda.w fighter_facing+3,x
    cmp.w enemy_facing_before,x
    bne .L21
    jmp.w .L27
.L21:
    lda.w enemy_wanted_moves,x
    sta.w enemy_walk_kinds,x
    lda.w fighter_facing+3,x
    sta.w enemy_facing_before,x
    txa
    asl a
    clc
    adc.b wandering_enemy
    tax
    lda.w battler_duration_pointers+9,x
    sta.b enemy_times_pointer
    lda.w battler_duration_pointers+10,x
    sta.b enemy_times_pointer+1
    lda.w battler_duration_pointers+11,x
    sta.b enemy_times_pointer+2
    lda.w battler_movement_pointers+9,x
    sta.b enemy_frames_pointer
    lda.w battler_movement_pointers+10,x
    sta.b enemy_frames_pointer+1
    lda.w battler_movement_pointers+11,x
    sta.b enemy_frames_pointer+2
    ldx.b wandering_enemy
    lda.w fighter_facing+3,x
    sta.b product_factor_byte
    lda.w pose_list_lengths+3,x
    sta.b product_factor_word
    lda.w pose_list_lengths_high+3,x
    sta.b product_factor_word+1
    jsr.w BattleGfxMultiplyWord
    ldx.b wandering_enemy
    lda.w enemy_walk_kinds,x
    tax
    lda.l enemy_move_kinds,x
    bne .L22
    lda.b #$0C
    bra .L24
.L22:
    dec a
    bne .L23
    ldx.b wandering_enemy
    stz.w enemy_stands_watching,x
    lda.b #$04
    bra .L24
.L23:
    lda.b #$18
.L24:
    sta.b gfx_work_4
    rep #$21
    adc.b word_product
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b #$08
    sta.b gfx_work_1
    ldx.b wandering_enemy
    lda.l enemy_frame_places,x
    tax
    phx
    ldy.b gfx_work_2
.L25:
    lda.b [enemy_frames_pointer],y
    sta.w enemy_frames,x
    iny
    inx
    dec.b gfx_work_1
    bne .L25
    lda.b #$08
    sta.b gfx_work_1
    plx
    stx.b gfx_work_3
    lda.b gfx_work_4
    tay
.L26:
    lda.b [enemy_times_pointer],y
    tax
    lda.l enemy_time_fifths,x
    ldx.b gfx_work_3
    sta.w enemy_frame_times,x
    iny
    inc.b gfx_work_3
    dec.b gfx_work_1
    bne .L26
.L27:
    ldx.b wandering_enemy
    dec.w enemy_frame_waits,x
    bne .L34
    lda.b wandering_enemy
    jsr.w BattleGfxTimes8
    sta.b gfx_work_1
    clc
    adc.w enemy_pose_steps,x
    tay
    lda.w enemy_frame_times,y
    bne .L28
    stz.w enemy_pose_steps,x
    lda.b gfx_work_1
    tay
.L28:
    lda.w enemy_frames,y
    sta.w picture_number
    clc
    lda.b wandering_enemy
    adc.b #$03
    sta.w picture_fighter
    tax
    lda.w picture_made
    beq .L30
    dec a
    bne .L29
    lda.w battler_sizes,x
    bne .L29
    lda.w picture_fighter
    cmp.b #$04
    beq .L30
    cmp.b #$06
    bcs .L30
.L29:
    inc.w picture_put_off,x
    ldx.b wandering_enemy
    inc.w enemy_frame_waits,x
    bra .L34
.L30:
    lda.w battler_sizes,x
    cmp.b #$03
    bcs .L31
    jsr.w BattleGfxBuildPicture
.L31:
    ldx.b wandering_enemy
    inc.w enemy_pose_steps,x
    lda.w enemy_pose_steps,x
    cmp.b #$04
    bne .L32
    stz.w enemy_pose_steps,x
.L32:
    lda.b wandering_enemy
    jsr.w BattleGfxTimes8
    sta.b gfx_work_1
    clc
    adc.w enemy_pose_steps,x
    tay
    lda.w enemy_frame_times,y
    bne .L33
    stz.w enemy_pose_steps,x
    lda.b gfx_work_1
    tay
    lda.w enemy_frame_times,y
.L33:
    sta.w enemy_frame_waits,x
.L34:
    inc.w figure_in_group
    lda.w figure_in_group
    cmp.b #$03
    beq .L35
    jmp.w .L18
.L35:
    lda.b figure_tile_turn
    cmp.w group_before
    beq BattleGfxAnimateDone
    cmp.b #$03
    bcs BattleGfxAnimateDone
    inc.b figure_tile_turn

; @routine C1:34A6 BattleGfxAnimateDone
; WHAT IT DOES: Nothing: the return at the end of the animation.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C134A6, $C1352B)
BattleGfxAnimateDone:
    rts
