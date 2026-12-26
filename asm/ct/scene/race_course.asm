; The bike race itself: speeds, steering, boosts and points of the two bikes, and what happens at the end.

; @routine 7E:44CE SceneRaceDrainPoints
; WHAT IT DOES: After a lost race, counts the player's points down to nothing.
; HOW: Every fourth frame the largest of 2000, 200, 20 and 2 that still fits is taken away. When none fits
; the task ends itself.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended itself.
    %ram_at($7E44CE, $7E44CE)
SceneRaceDrainPoints:
    lda.b frame_count
    and.w #$0003
    bne .L2
    lda.b race_points
    sec
    sbc.w #$07D0
    bcs .L1
    adc.w #$07D0
    sec
    sbc.w #$00C8
    bcs .L1
    adc.w #$00C8
    sec
    sbc.w #$0014
    bcs .L1
    adc.w #$0014
    sec
    sbc.w #$0002
    bcs .L1
    jmp.w SceneEndFrameTask
.L1:
    sta.b race_points
.L2:
    rts

; @routine 7E:45D6 SceneRaceSetUp
; WHAT IT DOES: Gives the bike race its starting values: speeds, sideways places, boosts and the steering
; buttons.
; HOW: The race's other form (flag set) changes numbers inside the sprite pictures and the routines that
; place the markers; the plain race starts with three boosts and a filling gauge. The steering masks are the
; table's first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E45D6, $7E45D6)
SceneRaceSetUp:
    lda.b scene_work_44
    beq .L1
    lda.b #$D8
    sta.l race_sprite_column_1
    sta.l gauge_length_operand
    sta.l gauge_end_operand
    lda.b #$E8
    sta.l race_sprite_column_2
    lda.b #$06
    sta.l race_large_sprites
    lda.b #$01
    sta.l race_small_sprites
    bra .L2
.L1:
    lda.b #$80
    sta.b boost_wait
    lda.b #$03
    sta.b boosts_left
.L2:
    rep #$20
    lda.w #$4000
    sta.b player_limit_ahead_or_figure_y
    sta.b player_limit_behind
    lda.w #$3000
    sta.b rival_limit_ahead
    lda.w #$5000
    sta.b rival_limit_behind
    stz.b player_steers
    lda.w #$6000
    sta.b scene_work_4e
    lda.w #$2000
    sta.b rival_side_or_light_height
    lda.w #$0020
    sta.b bikes_apart_before
    lda.w #$0001
    sta.b strip_changed
    sta.b boost_button_down
    stz.w rival_gone
    lda.l steer_left_buttons
    sta.w steer_left_mask
    lda.l steer_right_buttons
    sta.w steer_right_mask
    jmp.w SceneRaceForgetLines

; @routine 7E:4677 SceneRaceAfterWin
; WHAT IT DOES: The frame task of the bike race once the player has won: the bikes ride on, the player's
; glides to its last place on the road, and the scene fades when the A button is pressed.
; HOW: The button starts the fade task once. A little past the end the strip across the road is put back. In
; the other form of the race both bikes glide, to the far sides from each other's; in the plain one only the
; player's does, to the middle. When it is there and the difference in speed has died away, the step goes on
; and the rival is no longer drawn. The riding itself is SceneRaceRide, without buttons.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4677, $7E4677)
SceneRaceAfterWin:
    lda.b race_leaving
    bne .L1
    lda.b held_buttons
    bit.w #$0080
    beq .L1
    inc.b race_leaving
    ldx.w #$34E3
    jsr.w SceneAddFrameTask
.L1:
    lda.b strip_changed
    beq .L2
    lda.b bikes_middle+2
    cmp.w #$0008
    bne .L2
    lda.b bikes_middle
    sbc.w #$0400
    bcc .L2
    stz.b strip_changed
    ldx.w #$464D
    jsr.w SceneAddBlankTask
.L2:
    stz.b held_buttons
    lda.b race_step
    cmp.w #$0001
    beq .L4
.L3:
    jmp.w SceneRaceRide
.L4:
    stz.b rival_orders_or_companion_y
    lda.b scene_work_44
    beq .L5
    lda.w #$8000
    sta.b rival_orders_or_companion_y
.L5:
    lda.w scene_number
    and.w #$000F
    beq .L12
    lda.w scene_without_sound
    and.w #$00FF
    bne .L3
    lda.b scene_work_4e
    cmp.w #$2000
    beq .L8
    bmi .L6
    sbc.w #$0080
    bra .L7
.L6:
    adc.w #$0080
.L7:
    and.w #$FF80
    sta.b scene_work_4e
.L8:
    lda.b rival_side_or_light_height
    cmp.w #$6000
    beq .L11
    bmi .L9
    sbc.w #$0080
    bra .L10
.L9:
    adc.w #$0080
.L10:
    and.w #$FF80
    sta.b rival_side_or_light_height
.L11:
    bra .L16
.L12:
    stz.b player_hidden_or_figure_times
    lda.b player_place_or_figure_pose
    sbc.b rival_place
    cmp.w #$1000
    bmi .L13
    lda.w #$0001
    sta.b rival_hidden
.L13:
    lda.w scene_without_sound
    and.w #$00FF
    bne .L20
    lda.b scene_work_4e
    cmp.w #$4000
    beq .L16
    bmi .L14
    sbc.w #$0080
    bra .L15
.L14:
    adc.w #$0080
.L15:
    and.w #$FF80
    sta.b scene_work_4e
.L16:
    sep #$20
    lda.b kept_lead
    beq .L19
    bpl .L17
    inc a
    bra .L18
.L17:
    dec a
.L18:
    sta.b kept_lead
.L19:
    rep #$20
    lda.b kept_lead
    bne .L20
    lda.b rival_hidden
    beq .L20
    lda.b scene_work_4e
    and.w #$FFFE
    cmp.w #$4000
    bne .L20
    stz.b scene_work_65
    stz.b player_push_left
    inc.b race_step
    inc.w rival_gone
.L20:
    jmp.w SceneRaceRide

; @routine 7E:4755 SceneRaceWaitForMusic
; WHAT IT DOES: After the win, waits for the winner's music to reach its cue and then starts the closing
; camera.
; HOW: The cue is the low four bits of the sound program's fourth port. Nothing happens while the scene runs
; without sound. The camera's script is started over, and the task becomes the one that turns the view.
; WAITS: no; it looks once a frame.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
    %ram_at($7E4755, $7E4755)
SceneRaceWaitForMusic:
    sep #$20
    lda.w scene_without_sound
    bne .L1
    lda.w APUIO3
    and.b #$0F
    beq .L1
    stz.b frame_count
    ldx.w #$41A6
    stx.w object_a_script
    ldx.w #$416D
    jmp.w SceneReplaceFrameTask
.L1:
    rts

; @routine 7E:4788 SceneRaceWon
; WHAT IT DOES: The player's bike has reached the end first: sets the result, a mark for special points, and
; the ending.
; HOW: The points shown are half those counted. Exactly 777 gives mark 2; 123 or 1234 mark 3; 1000, 2000 or
; 3000 mark 4; a number of equal digits (111, 222 and so on, 1111, 2222, 3333) mark 1. Three bits more tell
; of at least 1300, 1500 and 2000 points. The camera's task stops, the one that listens to the music starts,
; and this one becomes SceneRaceAfterWin. If the player's bike is the one to the right, the two gliding goals
; change places.
; WAITS: no.
; Entry: y is handed on; s2 the task's place in the list. Exit: y.
    %ram_at($7E4788, $7E4788)
SceneRaceWon:
    lda.w #$0001
    sta.w scene_result
    lda.b player_lead
    and.w #$00FF
    sta.b kept_lead
    lda.w scene_number
    and.w #$000F
    bne .L1
    lda.w #$7000
    sta.b player_limit_ahead_or_figure_y
    sta.b player_limit_behind
    bra .L2
.L1:
    lda.w #$4000
    sta.b rival_limit_ahead
    lda.w #$4000
    sta.b rival_limit_behind
.L2:
    lda.w #$0FFF
    sta.w object_b_work_0c
    lda.w #$0505
    sta.w scene_fade_frames
    lda.b race_points
    lsr a
    sta.w race_points_or_text_place
    cmp.w #$0309
    bne .L3
    lda.w #$0002
    bra .L10
.L3:
    cmp.w #$007B
    beq .L4
    cmp.w #$04D2
    bne .L5
.L4:
    lda.w #$0003
    bra .L10
.L5:
    cmp.w #$03E8
    beq .L6
    cmp.w #$07D0
    beq .L6
    cmp.w #$0BB8
    bne .L7
.L6:
    lda.w #$0004
    bra .L10
.L7:
    ldx.w #$0016
.L8:
    cmp.l special_points,x
    beq .L9
    dex
    dex
    bne .L8
    bra .L11
.L9:
    lda.w #$0001
.L10:
    sep #$20
    sta.w scene_result_marks
.L11:
    sep #$20
    lda.b #$1B
    sta.w scene_music
    tdc
    ldx.w race_points_or_text_place
    cpx.w #$0514
    bmi .L12
    lda.b #$20
    cpx.w #$05DC
    bmi .L12
    ora.b #$40
    cpx.w #$07D0
    bmi .L12
    ora.b #$80
.L12:
    tsb.w scene_result_marks
    rep #$20
    ldx.w #$4339
    jsr.w SceneRemoveFrameTask
    ldx.w #$4755
    jsr.w SceneAddFrameTask
    inc.b strip_changed
    inc.w race_step
    stz.w scene_can_pause
    stz.b scene_work_65
    stz.b player_push_left
    lda.b scene_work_4e
    cmp.b rival_side_or_light_height
    bmi .L13
    lda.w #$6000
    sta.l player_glide_goal
    lda.w #$2000
    sta.l rival_glide_goal
.L13:
    ldx.w #$4677
    jmp.w SceneReplaceFrameTask

; @routine 7E:485D SceneRaceRun
; WHAT IT DOES: The frame task of the running bike race: looks who has reached the end, sees to the strip
; across the road, and lets the bikes ride.
; HOW: The player at the end first is a win. The rival first is a loss: the result is 2, the camera stops,
; the points are counted down, the end script starts, the boost and rival markers are switched off, and this
; task ends. The strip is put back once the bikes are away from the start, and blanked shortly before the
; end. When the player leads by $1000 or more, neither bike is drawn.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended or became
; another.
    %ram_at($7E485D, $7E485D)
SceneRaceRun:
    inc.b race_frames
    lda.b figure_character+1
    cmp.w #$0008
    bne .L1
    jmp.w SceneRaceWon
.L1:
    lda.b light_corner_3_height+1
    cmp.w #$0008
    bne .L2
    lda.w #$0002
    sta.w scene_result
    ldx.w #$4339
    jsr.w SceneRemoveFrameTask
    sep #$20
    lda.b #$60
    sta.l marker_opcode
    rep #$20
    lda.b scene_work_4a
    adc.b rival_speed_or_sway_y
    xba
    and.w #$00FF
    lsr a
    lsr a
    lsr a
    sta.w end_script_wait
    ldx.w #$449C
    jsr.w SceneAddBlankTask
    ldx.w #$44CE
    jsr.w SceneAddFrameTask
    lda.w #$4211
    sta.w object_a_script
    jmp.w SceneEndFrameTask
.L2:
    lda.b bikes_middle+2
    bne .L3
    lda.b bikes_middle
    cmp.w #$1000
    bmi .L3
    lda.b strip_changed
    beq .L3
    stz.b strip_changed
    ldx.w #$464D
    jsr.w SceneAddBlankTask
.L3:
    lda.b bikes_middle+2
    cmp.w #$0007
    bne .L4
    lda.b bikes_middle
    sbc.w #$F200
    bcc .L4
    lda.b strip_changed
    bne .L4
    inc.b strip_changed
    ldx.w #$4643
    jsr.w SceneAddBlankTask
.L4:
    stz.b rival_hidden
    stz.b player_hidden_or_figure_times
    lda.b player_place_or_figure_pose
    sec
    sbc.b rival_place
    sta.b scene_scratch
    lda.b figure_character+1
    sbc.b light_corner_3_height+1
    sta.b scene_scratch+2
    lda.b scene_scratch+2
    cmp.w #$0000
    bmi SceneRaceRide
    lda.b scene_scratch
    cmp.w #$1000
    bmi SceneRaceRide
    inc.b player_hidden_or_figure_times
    inc.b rival_hidden

; @routine 7E:48FD SceneRaceRide
; WHAT IT DOES: One frame of riding for both bikes: speed, boost, the rival's driving, steering, bumping into
; each other, the engine's sound, and the new places.
; HOW: Both speeds fall by 128 and then rise by 256 (248 for the rival) unless they were over the limit; the
; limits of who is ahead and who is behind differ, so that the bikes stay together. The road's scroll follows
; the middle of the two bikes. The left and right pushes grow while steered and always die away; the lead is
; kept as 1/32 of the distance. Sideways and lengthways nearness together make a touch, and the last position
; before it says how the bikes are thrown. The player's speed goes to the sound program as the engine's
; pitch. Many sums carry the result of the compare before them along, which makes them one more or less.
; WAITS: only for the sound program to take the bump's sound.
; Entry: nothing. Exit: nothing.
    %ram_at($7E48FD, $7E48FD)
SceneRaceRide:
    lda.b scene_work_4a
    sec
    sbc.w #$0080
    bpl .L1
    tdc
.L1:
    sta.b scene_work_4a
    lda.b rival_speed_or_sway_y
    sec
    sbc.w #$0080
    bpl .L2
    tdc
.L2:
    sta.b rival_speed_or_sway_y
    lda.b scene_work_4a
    clc
    adc.b scene_work_4c
    sta.b scene_work_4a
    lda.b rival_orders_or_companion_y
    bit.w #$8000
    beq .L3
    lda.b rival_speed_or_sway_y
    clc
    adc.b rival_gain_or_light_point_x
    sta.b rival_speed_or_sway_y
.L3:
    lda.w #$0100
    sta.b scene_work_4c
    lda.w #$00F8
    sta.b rival_gain_or_light_point_x
    lda.b player_limit
    cmp.b scene_work_4a
    bpl .L4
    stz.b scene_work_4c
.L4:
    lda.b rival_limit
    cmp.b rival_speed_or_sway_y
    bpl .L5
    stz.b rival_gain_or_light_point_x
.L5:
    lda.b race_step
    bne .L10
    lda.b boost_wait
    beq .L7
    lda.b boosts_left
    beq .L6
    lda.b boost_wait
    and.w #$0007
    bne .L6
    sep #$20
    pea.w $007E
    plb
    lda.w boost_gauge_left
    sec
    ror a
    sta.w boost_gauge_left
    sta.w boost_gauge_left+2
    lda.w boost_gauge_right
    ror a
    sta.w boost_gauge_right
    sta.w boost_gauge_right+2
    plb
    rep #$20
.L6:
    dec.b boost_wait
    bra .L10
.L7:
    lda.b held_buttons
    bit.w #$8000
    beq .L9
    lda.b boost_button_down
    bne .L10
    inc.b boost_button_down
    lda.b boosts_left
    beq .L10
    dec a
    sta.b boosts_left
    lda.w #$0080
    sta.b boost_wait
    sep #$20
    pea.w $007E
    plb
    stz.w boost_gauge_left
    stz.w boost_gauge_left+2
    stz.w boost_gauge_right
    stz.w boost_gauge_right+2
    plb
    rep #$20
    lda.b scene_work_4a
    adc.w #$1700
    bpl .L8
    lda.w #$7FFF
.L8:
    sta.b scene_work_4a
    bra .L10
.L9:
    stz.b boost_button_down
.L10:
    lda.b player_limit_ahead_or_figure_y
    sta.b player_limit
    lda.b rival_limit_ahead
    sta.b rival_limit
    lda.b player_lead
    bmi .L11
    lda.b rival_limit_behind
    sta.b rival_limit
    bra .L12
.L11:
    lda.b player_limit_behind
    sta.b player_limit
.L12:
    lda.b player_place_or_figure_pose
    clc
    adc.b rival_place
    sta.b bikes_middle
    lda.b figure_character+1
    adc.b light_corner_3_height+1
    lsr a
    sta.b bikes_middle+2
    lda.b bikes_middle
    ror a
    sta.b bikes_middle
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    adc.w #$0374
    and.w #$03FF
    sta.w view_scroll_x
    stz.b rival_orders_or_companion_y
    lda.b race_step
    bne .L18
    lda.w #$8000
    sta.b rival_orders_or_companion_y
    lda.b player_lead
    beq .L15
    bmi .L15
    inc.b race_points
    inc.b race_points
    lda.b whirl_wave_angle
    sec
    sbc.b rival_side_or_light_height+1
    bpl .L13
    lda.b rival_side_or_light_height+1
    sec
    sbc.b whirl_wave_angle
.L13:
    cmp.w #$0020
    bpl .L18
    lda.b whirl_wave_angle
    cmp.w #$0040
    bmi .L16
.L14:
    lda.w #$0100
    bra .L17
.L15:
    dec.b race_points
    lda.b scene_work_4e
    cmp.b rival_side_or_light_height
    bmi .L14
.L16:
    lda.w #$0200
.L17:
    tsb.b rival_orders_or_companion_y
.L18:
    stz.b player_steers
    lda.b held_buttons
    bit.b steer_right_mask
    beq .L20
    lda.w #$0001
    sta.b player_steers
    lda.b scene_work_65
    adc.w #$0028
    cmp.w #$0210
    bmi .L19
    lda.w #$0210
.L19:
    sta.b scene_work_65
.L20:
    lda.b scene_work_65
    sbc.w #$0010
    bpl .L21
    lda.w #$0000
.L21:
    sta.b scene_work_65
    lda.b held_buttons
    bit.b steer_left_mask
    beq .L23
    lda.w #$0002
    sta.b player_steers
    lda.b player_push_left
    adc.w #$0028
    cmp.w #$0210
    bmi .L22
    lda.w #$0210
.L22:
    sta.b player_push_left
.L23:
    lda.b player_push_left
    sbc.w #$0010
    bpl .L24
    lda.w #$0000
.L24:
    sta.b player_push_left
    lda.b rival_orders_or_companion_y
    bit.w #$0200
    beq .L26
    lda.b rival_push_right
    adc.w #$0018
    cmp.w #$0210
    bmi .L25
    lda.w #$0210
.L25:
    sta.b rival_push_right
.L26:
    lda.b rival_push_right
    sbc.w #$0010
    bpl .L27
    lda.w #$0000
.L27:
    sta.b rival_push_right
    lda.b rival_orders_or_companion_y
    bit.w #$0100
    beq .L29
    lda.b rival_push_left
    adc.w #$0018
    cmp.w #$0210
    bmi .L28
    lda.w #$0210
.L28:
    sta.b rival_push_left
.L29:
    lda.b rival_push_left
    sbc.w #$0010
    bpl .L30
    lda.w #$0000
.L30:
    sta.b rival_push_left
    lda.b light_corner_3_height+1
    sta.b scene_scratch
    lda.b rival_place
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    sta.b scene_scratch+2
    lda.b figure_character+1
    sta.b scene_scratch
    lda.b player_place_or_figure_pose
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    lsr.b scene_scratch
    ror a
    sbc.b scene_scratch+2
    sta.b player_lead
    lda.b race_step
    beq .L31
    jmp.w .L47
.L31:
    stz.b bikes_apart
    lda.w #$0100
    adc.b player_place_or_figure_pose
    sta.b scene_scratch
    lda.w #$00C0
    adc.b rival_place
    sta.b scene_scratch+2
    adc.w #$0200
    cmp.b scene_scratch
    bmi .L32
    lda.b scene_scratch+2
    sbc.w #$0180
    cmp.b scene_scratch
    bmi .L33
    inc.b bikes_apart
.L32:
    inc.b bikes_apart
.L33:
    stz.b bikes_apart_sideways
    lda.b rival_side_or_light_height
    sec
    sbc.w #$1000
    cmp.b scene_work_4e
    bpl .L34
    lda.b rival_side_or_light_height
    adc.w #$1000
    cmp.b scene_work_4e
    beq .L35
    bpl .L35
    inc.b bikes_apart_sideways
.L34:
    inc.b bikes_apart_sideways
.L35:
    lda.b bikes_apart_sideways
    asl a
    asl a
    asl a
    asl a
    ora.b bikes_apart
    sta.b bikes_apart
    beq .L36
    lda.b bikes_apart
    sta.b bikes_apart_before
    jmp.w .L45
.L36:
    lda.b bikes_apart_before
    cmp.w #$0001
    bne .L37
    jsr.w SceneRaceBumpPlayerAhead
    lda.b race_points
    clc
    adc.w #$0014
    sta.b race_points
    bra .L44
.L37:
    cmp.w #$0002
    bne .L38
    jsr.w SceneRaceBumpPlayerBehind
    lda.b race_points
    sec
    sbc.w #$000A
    sta.b race_points
    bra .L44
.L38:
    cmp.w #$0010
    bne .L39
    jsr.w SceneRaceBumpPlayerLeft
    bra .L44
.L39:
    cmp.w #$0011
    bne .L40
    jsr.w SceneRaceBumpPlayerAhead
    jsr.w SceneRaceBumpPlayerLeft
    bra .L44
.L40:
    cmp.w #$0012
    bne .L41
    jsr.w SceneRaceBumpPlayerLeft
    jsr.w SceneRaceBumpPlayerBehind
    bra .L44
.L41:
    cmp.w #$0020
    bne .L42
    jsr.w SceneRaceBumpPlayerRight
    bra .L44
.L42:
    cmp.w #$0021
    bne .L43
    jsr.w SceneRaceBumpPlayerAhead
    jsr.w SceneRaceBumpPlayerRight
    bra .L44
.L43:
    cmp.w #$0022
    bne .L44
    jsr.w SceneRaceBumpPlayerRight
    jsr.w SceneRaceBumpPlayerBehind
.L44:
    sep #$20
    lda.w scene_without_sound
    bne .L45
    lda.b #$80
    sta.w sound_value_2
    lda.b #$98
    sta.w sound_value_1
    lda.b #$19
    sta.w sound_command
    jsr.w SceneSoundDirect
.L45:
    sep #$20
    lda.w scene_without_sound
    bne .L46
    lda.b whirl_scripts_allowed
    sta.w APUIO1
    lda.b #$89
    sta.w APUIO0
.L46:
    rep #$20
.L47:
    lda.b scene_work_4a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$01FF
    clc
    adc.b player_place_or_figure_pose
    sta.b player_place_or_figure_pose
    lda.b figure_character+1
    adc.w #$0000
    sta.b figure_character+1
    lda.b rival_speed_or_sway_y
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$01FF
    clc
    adc.b rival_place
    sta.b rival_place
    lda.b light_corner_3_height+1
    adc.w #$0000
    sta.b light_corner_3_height+1
    lda.b scene_work_4e
    clc
    adc.b scene_work_65
    cmp.w #$7000
    bmi .L48
    lda.w #$7000
.L48:
    sta.b scene_work_4e
    lda.b scene_work_4e
    sec
    sbc.b player_push_left
    bpl .L49
    tdc
.L49:
    sta.b scene_work_4e
    lda.b rival_side_or_light_height
    clc
    adc.b rival_push_right
    cmp.w #$7000
    bmi .L50
    lda.w #$7000
.L50:
    sta.b rival_side_or_light_height
    lda.b rival_side_or_light_height
    sec
    sbc.b rival_push_left
    bpl .L51
    tdc
.L51:
    sta.b rival_side_or_light_height
    rts
