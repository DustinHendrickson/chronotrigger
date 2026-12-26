; The bike race's tasks for its view, its scripts and the race that is only watched.

; @routine 7E:3F59 SceneRacePickScript
; WHAT IT DOES: Lets chance choose how an object of the race goes on.
; HOW: Sets the place in the object's script to one of two, by a bit of a random number. The interpreter goes
; on two bytes after it.
; WAITS: no.
; Entry: page the object's page. Exit: nothing.
    %ram_at($7E3F59, $7E3F59)
SceneRacePickScript:
    jsr.w SceneRandomByte
    and.w #$0002
    tax
    lda.w race_script_choices,x
    sta.b object_a_script
    rts

; @routine 7E:416D SceneRaceSettleView
; WHAT IT DOES: A frame task: takes the race's view back to its usual length, horizon and distance.
; HOW: In two frames out of four each of the three goes a step towards its goal.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E416D, $7E416D)
SceneRaceSettleView:
    lda.b frame_count
    lsr a
    lsr a
    bcc .L1
    rts
.L1:
    lda.w #$0A00
    tcd
    lda.b view_size
    cmp.w #$00A0
    beq .L3
    bmi .L2
    dec.b view_size
    bra .L3
.L2:
    inc.b view_size
.L3:
    lda.b horizon_line_or_title_wave
    cmp.w #$0038
    beq .L5
    bmi .L4
    dec.b horizon_line_or_title_wave
    bra .L5
.L4:
    inc.b horizon_line_or_title_wave
.L5:
    lda.b view_scroll_y
    cmp.w #$0090
    beq .L7
    bmi .L6
    dec.b view_scroll_y
    bra .L7
.L6:
    inc.b view_scroll_y
.L7:
    rts

; @routine 7E:424D SceneRaceStopWatching
; WHAT IT DOES: A frame task: any button ends the race that is only watched.
; HOW: Starts the window's wipe, the way being written over by the scene, with a sound of its own if no other
; command is under way. Then the task that ends the scene takes its place, with 32 frames to go.
; WAITS: for the sound program to take the command.
; Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
    %ram_at($7E424D, $7E424D)
SceneRaceStopWatching:
    sep #$20
    ldx.b pad_buttons
    beq .L2
    lda.w window_shape_work_50
    bne .L2
    lda.b #$02
    sta.w window_shape_work_50
    lda.w scene_without_sound
    bne .L1
    ldx.w #$80BA
    stx.w sound_value_1
    lda.b #$18
    sta.w sound_command
    jsr.w SceneSoundDirect
.L1:
    ldx.w #$0020
    stx.w frames_until_restart
    lda.b #$00
    sta.l watched_race_mark
    ldx.w #$4283
    jmp.w SceneReplaceFrameTask
.L2:
    rts

; @routine 7E:4283 SceneRaceCountDown
; WHAT IT DOES: A frame task: ends the scene when the frames given have gone by.
; HOW: Counts down and sets the end mark at 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4283, $7E4283)
SceneRaceCountDown:
    dec.w frames_until_restart
    bne .L1
    inc.b scene_over_or_bank_start
.L1:
    rts

; @routine 7E:428B SceneRaceScrollRoad
; WHAT IT DOES: A frame task: moves the road on under the view and sets the point it turns about.
; HOW: The road's place grows by its speed and wraps at 1024. The offset of the point looked at is added to
; give the scroll, and half a screen across and a whole one down give the centre.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E428B, $7E428B)
SceneRaceScrollRoad:
    rep #$20
    pea.w $0A00
    pld
    lda.b view_scroll_x
    clc
    adc.b end_script_wait
    and.w #$03FF
    sta.b view_scroll_x
    lda.b view_scroll_x
    clc
    adc.w view_offset_x
    sta.w road_scroll+4
    clc
    adc.w #$007F
    sta.w road_centre_x
    lda.w object_b_work_04
    clc
    adc.w view_offset_y
    sta.w road_scroll+6
    clc
    adc.w #$00E0
    sta.w road_centre_y
    rts

; @routine 7E:42BD SceneRaceTurnPads
; WHAT IT DOES: A frame task: moves three words of buttons on by one place each.
; HOW: The second becomes the first, the third the second, and the first the third, which the race takes the
; held buttons from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E42BD, $7E42BD)
SceneRaceTurnPads:
    lda.b pad_buttons
    sta.b scene_scratch
    lda.b pad_buttons_put_aside
    sta.b pad_buttons
    lda.b held_buttons
    sta.b pad_buttons_put_aside
    lda.b scene_scratch
    sta.b held_buttons
    rts

; @routine 7E:42CE SceneRaceKeepGround
; WHAT IT DOES: A frame task: has the ground's line table worked out anew when the view has changed.
; HOW: Compares length, angle, horizon, nearness and line step with those the table was made for. From the
; first that differs on, all are noted. If the length differs, the table of lines by depth is cleared too.
; WAITS: no.
; Entry: line carried through. Exit: the same if nothing changed, else the place after the table's last line.
    %ram_at($7E42CE, $7E42CE)
SceneRaceKeepGround:
    lda.w #$0A00
    tcd
    lda.b view_size
    cmp.b shown_view_size
    bne .L1
    lda.b view_angle
    cmp.b shown_view_angle
    bne .L2
    lda.b horizon_line_or_title_wave
    cmp.b shown_horizon
    bne .L3
    lda.b ground_nearness
    cmp.b shown_nearness
    bne .L4
    lda.b matrix_b_or_line_step
    cmp.b shown_line_step
    bne .L5
    rts
.L1:
    sta.b shown_view_size
    jsr.w SceneRaceForgetLines
    lda.b view_angle
.L2:
    sta.b shown_view_angle
    lda.b horizon_line_or_title_wave
.L3:
    sta.b shown_horizon
    lda.b ground_nearness
.L4:
    sta.b shown_nearness
    lda.b matrix_b_or_line_step
.L5:
    sta.b shown_line_step
    jmp.w SceneGroundBuild

; @routine 7E:4309 SceneRaceForgetLines
; WHAT IT DOES: Forgets on which line of the road each depth lies.
; HOW: Clears the table of 256 bytes: a word of 0, carried on by a block move.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4309, $7E4309)
SceneRaceForgetLines:
    stz.w road_line_of_depth
    ldx.w #$1446
    ldy.w #$1447
    lda.w #$00FE
    mvn $00,$00
    rts

; @routine 7E:4339 SceneRaceLookAround
; WHAT IT DOES: A frame task: turns and lifts the race's view by the buttons, and finds which buttons steer.
; HOW: In the race's other form L and R turn the view, each with a swing that builds up. The way the view
; faces, in eighths of a turn, picks the buttons for left and right. X and A take the view's length, distance
; and horizon a step up or down in every second frame, between two limits.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4339, $7E4339)
SceneRaceLookAround:
    lda.w #$0A00
    tcd
    lda.w scene_work_44
    beq .L1
    lda.w held_buttons
    jsr.w SceneRaceSwingRight
    jsr.w SceneRaceSwingLeft
    lda.b swing_right
    lsr a
    lsr a
    sta.b object_a_scratch
    lda.b swing_left
    lsr a
    lsr a
    sta.b object_a_scratch+2
    lda.b view_angle
    clc
    adc.b object_a_scratch
    sec
    sbc.b object_a_scratch+2
    sta.b view_angle
.L1:
    lda.w view_angle
    clc
    adc.w #$0040
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$000E
    tax
    lda.l steer_left_buttons,x
    sta.w steer_left_mask
    lda.l steer_right_buttons,x
    sta.w steer_right_mask
    lda.w held_buttons
    bit.w #$0040
    beq .L2
    lda.w frame_count
    lsr a
    bcc .L2
    lda.b view_size
    cmp.w #$007F
    bpl .L3
    inc.b view_scroll_y
    inc.b view_size
    inc.b horizon_line_or_title_wave
    rts
.L2:
    lda.w held_buttons
    bit.w #$0080
    beq .L3
    lda.w frame_count
    lsr a
    bcc .L3
    lda.b view_size
    cmp.w #$0060
    bmi .L3
    dec.b view_scroll_y
    dec.b view_size
    dec.b horizon_line_or_title_wave
.L3:
    rts
