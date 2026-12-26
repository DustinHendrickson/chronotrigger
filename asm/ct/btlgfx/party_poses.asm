; The party's short poses at the start and at the end of a battle, and the first drawing of the fighters.

; @routine C1:34A7 BattleGfxDrawAllFighters
; WHAT IT DOES: Makes the picture of every fighter on the field, once, when a battle starts.
; HOW: Goes through the eleven fighters (three of the party, eight enemies) and asks for the frame
; each one is to show first. Afterwards the counter and the two bytes after it hold 1, 2 and 3, the
; order in which fighters are drawn from then on.
; WAITS: no.
; Entry: nothing. Exit: A's high byte as the drawing left it.
    %at($C134A7, $C1352C)
BattleGfxDrawAllFighters:
    tdc
    tax
    stx.w member_frame_waits
.L1:
    ldx.w member_frame_waits
    lda.w fighter_present,x
    beq .L2
    lda.w member_frame_waits
    sta.w picture_fighter
    lda.w start_directions,x
    sta.w picture_number
    jsr.w BattleGfxBuildPictureNow
.L2:
    inc.w member_frame_waits
    lda.w member_frame_waits
    cmp.b #$0B
    bne .L1
    lda.b #$01
    sta.w member_frame_waits
    inc a
    sta.w member_frame_wait_second
    inc a
    sta.w member_frame_wait_third
    rts

; @routine C1:34DB BattleGfxPartyReadyPose
; WHAT IT DOES: Shows the party getting ready when a battle starts: everybody turns to the nearest
; enemy and draws the weapon.
; HOW: Turns the members, chooses the ready pose for all who take part, and plays it.
; WAITS: for the frames the pose takes.
; Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
    %at($C134DB, $C13560)
BattleGfxPartyReadyPose:
    jsr.w BattleGfxPartyFaceEnemies
    ldx.w #$0002
    ldy.w #$0004
.L1:
    lda.w fighter_sits_out,x
    beq .L2
    lda.b #$00
    sta.w script_part_pointers+52,y
    lda.b #$00
    sta.w script_part_pointers+53,y
    bra .L3
.L2:
    lda.b #$30
    sta.w script_part_pointers+52,y
    lda.b #$00
    sta.w script_part_pointers+53,y
.L3:
    dey
    dey
    dex
    bpl .L1
    lda.b #$01
    sta.w script_part_pointers+32
    stz.w script_part_pointers+33
    jmp.w BattleGfxPlayPartyPose

; @routine C1:350F BattleGfxPartyFaceEnemies
; WHAT IT DOES: Turns each member of the party towards the enemy nearest to him.
; HOW: Asks the display's own search for the nearest fighter of kind 2, works out the angle from the
; member to it, and looks up which of the four ways that is. A's high byte goes into the counter's
; upper half, as in the original; it is zero in the game.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte, zero after the angle.
    %at($C1350F, $C13594)
BattleGfxPartyFaceEnemies:
    lda.b #$02
    sta.w search_kind
    tax
    stx.b gfx_work_9
.L1:
    lda.b gfx_work_9
    sta.w search_fighter
    lda.b #$05
    jsr.w BattleGfxService
    ldx.b gfx_work_9
    lda.w fighter_x,x
    sta.b way_start_x
    lda.w fighter_y,x
    sta.b way_start_y
    lda.w found_fighter
    tax
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    tax
    lda.l facing_of_angle,x
    ldx.b gfx_work_9
    sta.w fighter_facing,x
    dec.b gfx_work_9
    bpl .L1
    rts

; @routine C1:354D BattleGfxPartyEscapePose
; WHAT IT DOES: Shows the party's pose when a battle ends without the enemies being beaten.
; HOW: Runs one frame's display work, stops the enemies' walking, gives all three members the pose,
; and plays it, the fallen members' too.
; WAITS: for the frames the pose takes.
; Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
    %at($C1354D, $C135D2)
BattleGfxPartyEscapePose:
    jsl BattleGfxScreenWorkEntry
    inc.w battle_over_mark
    jsr.w BattleGfxWaitFrame
    ldx.w #$0020
    stx.w script_part_pointers+52
    stx.w script_part_pointers+54
    stx.w script_part_pointers+56
    stz.w script_part_pointers+32
    lda.b #$01
    sta.w script_part_pointers+33
    bra BattleGfxPlayPartyPose

; @routine C1:356D BattleGfxPartyVictoryPose
; WHAT IT DOES: Shows the party's pose after the last enemy has fallen.
; HOW: Halts the enemies, takes away what shows the members' conditions, closes each member's
; command menu, redraws the windows without one, and plays the pose. A battle whose settings have
; bit 0 set ends without the pose.
; WAITS: for the frames it takes.
; Entry: A's high byte. Exit: A's high byte and the carry as the last call left them.
    %at($C1356D, $C135F2)
BattleGfxPartyVictoryPose:
    jsl BattleGfxScreenWorkEntry
    inc.w battle_over_mark
    ldx.w #$0007
.L1:
    stz.w enemy_walks,x
    dex
    bpl .L1
    ldx.w #$0002
    stx.b gfx_work_9
.L2:
    jsr.w BattleGfxStateShowsNot
    dec.b gfx_work_9
    bpl .L2
    stz.b menu_member_or_priority
    jsr.w BattleGfxRemoveMember
    jsr.w BattleGfxWaitFrame
    inc.b menu_member_or_priority
    jsr.w BattleGfxRemoveMember
    jsr.w BattleGfxWaitFrame
    inc.b menu_member_or_priority
    jsr.w BattleGfxRemoveMember
    jsr.w BattleGfxWaitFrame
    lda.b #$FF
    sta.w active_menu_member
    jsr.w BattleGfxDrawMenu
    lda.w battle_setup_flags
    and.b #$01
    beq .L3
    rts
.L3:
    ldx.w #$0002
    ldy.w #$0004
.L4:
    lda.w fighter_sits_out,x
    beq .L5
    lda.b #$00
    sta.w script_part_pointers+52,y
    lda.b #$00
    sta.w script_part_pointers+53,y
    bra .L6
.L5:
    lda.b #$28
    sta.w script_part_pointers+52,y
    lda.b #$00
    sta.w script_part_pointers+53,y
.L6:
    dey
    dey
    dex
    bpl .L4
    stz.w script_part_pointers+32
    stz.w script_part_pointers+33

; @routine C1:35DD BattleGfxPlayPartyPose
; WHAT IT DOES: Plays the pose chosen for each member of the party, all three at once, for 64 frames.
; HOW: A character's pictures lie in lists, eight steps to a pose: one list of times, and one of
; pictures for each way he can face. Both are copied for each member on the field; then every frame
; runs the display's work and one turn of the player below.
; WAITS: 64 frames.
; Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
    %at($C135DD, $C13662)
BattleGfxPlayPartyPose:
    ldx.w #$0017
.L1:
    stz.w number_sprites,x
    dex
    bpl .L1
    inx
    stx.b gfx_work_1
.L2:
    ldx.b gfx_work_1
    lda.w fighter_present,x
    beq .L5
    lda.w fighter_facing,x
    sta.b product_factor_byte
    lda.w pose_list_lengths,x
    sta.b product_factor_word
    lda.w pose_list_lengths_high,x
    sta.b product_factor_word+1
    jsr.w BattleGfxMultiplyWord
    rep #$20
    lda.b gfx_work_1
    asl a
    asl a
    asl a
    sta.b gfx_work_3
    lda.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tax
    lda.b gfx_work_1
    asl a
    tay
    clc
    lda.w script_part_pointers+52,y
    adc.w battler_duration_pointers,x
    sta.w fighter_time_lists
    clc
    lda.w script_part_pointers+52,y
    adc.w battler_movement_pointers,x
    clc
    adc.b word_product
    sta.w fighter_picture_lists
    tdc
    sep #$20
    ldy.b gfx_work_3
    ldx.w fighter_time_lists
    lda.b #$08
    sta.b gfx_work_2
.L3:
    lda.l pose_data,x
    lsr a
    sta.w number_sprites,y
    iny
    inx
    dec.b gfx_work_2
    bne .L3
    lda.b #$08
    sta.b gfx_work_2
    ldx.w fighter_picture_lists
    ldy.b gfx_work_3
.L4:
    lda.l pose_data,x
    sta.w pose_step_pictures,y
    iny
    inx
    dec.b gfx_work_2
    bne .L4
.L5:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    bne .L2
    lda.b #$01
    sta.w script_part_pointers
    inc a
    sta.w script_part_pointers+1
    inc a
    sta.w script_part_pointers+2
    lda.b #$FF
    sta.w script_part_pointers+4
    sta.w script_part_pointers+5
    sta.w script_part_pointers+6
    stz.b figure_tiles_allowed
    stz.b figure_tile_turn
    lda.b #$40
    sta.w script_part_pointers+12
.L6:
    jsr.w BattleGfxWaitFrame
    jsl BattleGfxScreenWorkEntry
    jsr.w BattleGfxPartyPoseStep
    dec.w script_part_pointers+12
    bne .L6
    stz.b figure_tiles_allowed
    stz.b figure_tile_turn
    rts

; @routine C1:369A BattleGfxPartyPoseStep
; WHAT IT DOES: Moves the party's pose on: every second frame, whoever's picture has been shown long
; enough gets the next one.
; HOW: A switch lets only every other call through. A member who has fallen is passed over unless the
; pose is one that all make. A step whose time is 0 changes no picture. One flag is read there whose
; two outcomes are the same.
; WAITS: no.
; Entry: A's high byte and the carry. Exit: the same two; both come back unchanged from a call that
; does nothing, else the carry is set.
    %at($C1369A, $C1371F)
BattleGfxPartyPoseStep:
    lda.b figure_tiles_allowed
    bne .L1
    inc.b figure_tiles_allowed
    rts
.L1:
    stz.b figure_tiles_allowed
    lda.b #$01
    sta.b figure_tile_turn
    tdc
    tax
    stx.w script_part_pointers+8
.L2:
    lda.w script_part_pointers+33
    bne .L3
    lda.w script_part_pointers+8
    jsl BattleGfxFindFighter
    ldx.b battle_record_offset
    lda.w fighter_down_state,x
    bmi .L7
.L3:
    ldx.w script_part_pointers+8
    lda.w fighter_present,x
    beq .L7
    dec.w script_part_pointers,x
    bne .L7
    inc.w script_part_pointers+4,x
    lda.w script_part_pointers+4,x
    cmp.b #$08
    bne .L5
.L4:
    bra .L7
.L5:
    lda.w script_part_pointers+4,x
    sta.b gfx_work_1
    lda.w script_part_pointers+8
    asl a
    asl a
    asl a
    clc
    adc.b gfx_work_1
    tay
    lda.w number_sprites,y
    sta.w script_part_pointers,x
    bne .L6
    lda.w script_part_pointers+32
    beq .L4
    bra .L7
.L6:
    lda.w script_part_pointers+8
    sta.w picture_fighter
    lda.w pose_step_pictures,y
    sta.w picture_number
    jsr.w BattleGfxBuildPicture
.L7:
    inc.w script_part_pointers+8
    lda.w script_part_pointers+8
    cmp.b #$03
    bne .L2
    stz.b figure_tile_turn
    stz.b figure_tiles_allowed
    rts
