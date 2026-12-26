; Event commands that move an object in one go: jumps, and steps in a direction for a number of frames.

; @routine C0:4D06 EventJumpToTile
; WHAT IT DOES: Event command $7A: the object jumps to a tile, in an arc, and the script waits until it
; has landed.
; HOW: The direction to the tile gives the two speeds. The time in the air is the way across divided by
; its speed, or the way down if there is none across; for a jump on the spot it is the command's last
; byte. That byte is also how much the object falls more each frame, and half of what it falls in all is
; the speed upwards at the start.
; WAITS: for the landing, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C04D06, $C04D06)
EventJumpToTile:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L2
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    stz.w object_command_under_way,x
    stz.w object_jumps,x
    tyx
    inx
    inx
    inx
    inx
    sec
    rts
.L2:
    sty.b script_position_kept
    tyx
    inx
    lda.l script_data,x
    sta.b way_to_column
    inx
    lda.l script_data,x
    sta.b way_to_row
    inx
    lda.l script_data,x
    sta.b field_scratch_c1
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    jsr.w ObjectDirectionTo
    ldx.b current_object
    jsr.w ObjectStepByDirection
    lda.b way_to_column
    sec
    sbc.b way_from_column
    beq .L5
    bcs .L3
    eor.b #$FF
    inc a
.L3:
    xba
    lda.b #$00
    rep #$20
    sta.w WRDIVL
    sep #$20
    lda.w object_step_x,x
    beq .L5
    bpl .L4
    eor.b #$FF
    inc a
.L4:
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w object_steps_left,x
    sta.w WRMPYA
    lda.b field_scratch_c1
    sta.w WRMPYB
    sta.w object_fall,x
    nop
    nop
    rep #$20
    lda.w RDMPYL
    lsr a
    eor.w #$FFFF
    inc a
    clc
    adc.w object_step_y,x
    sta.w object_step_y,x
    sep #$20
    bra .L9
.L5:
    lda.b way_to_row
    sec
    sbc.b way_from_row
    beq .L8
    bcs .L6
    eor.b #$FF
    inc a
.L6:
    xba
    lda.b #$00
    rep #$20
    sta.w WRDIVL
    sep #$20
    lda.w object_step_y,x
    beq .L8
    bpl .L7
    eor.b #$FF
    inc a
.L7:
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w object_steps_left,x
    sta.w WRMPYA
    lda.b field_scratch_c1
    sta.w WRMPYB
    sta.w object_fall,x
    nop
    nop
    rep #$20
    lda.w RDMPYL
    lsr a
    eor.w #$FFFF
    inc a
    clc
    adc.w object_step_y,x
    sta.w object_step_y,x
    sep #$20
    bra .L9
.L8:
    lda.b field_scratch_c1
    sta.w object_steps_left,x
    sta.w WRMPYA
    lda.b field_scratch_c1
    sta.w WRMPYB
    sta.w object_fall,x
    nop
    nop
    rep #$20
    lda.w RDMPYL
    lsr a
    eor.w #$FFFF
    inc a
    clc
    adc.w object_step_y,x
    sta.w object_step_y,x
    sep #$20
.L9:
    lda.b #$01
    sta.w object_command_under_way,x
    sta.w object_jumps,x
    ldx.b script_position_kept
    clc
    rts

; @routine C0:4E25 EventJumpBySpeed
; WHAT IT DOES: Event command $7B: the object jumps with the speeds the command gives, and the script
; waits until the time is up.
; HOW: The four bytes are the speed across, the speed down, how much it falls more each frame, and the
; number of frames.
; WAITS: for the landing, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte, or the object's when the jump begins.
    %at($C04E25, $C04E25)
EventJumpBySpeed:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L2
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    stz.w object_command_under_way,x
    stz.w object_jumps,x
    tyx
    inx
    inx
    inx
    inx
    inx
    sec
    rts
.L2:
    sty.b script_position_kept
    tyx
    inx
    lda.l script_data,x
    ldy.b current_object
    sta.w object_step_x,y
    inx
    lda.l script_data,x
    sta.w object_step_y,y
    inx
    lda.l script_data,x
    sta.w object_fall,y
    inx
    lda.l script_data,x
    sta.w object_steps_left,y
    lda.b #$01
    sta.w object_command_under_way,y
    sta.w object_jumps,y
    ldx.b script_position_kept
    clc
    rts

; @routine C0:4E73 EventMoveInDirection
; WHAT IT DOES: Event command $92: the object walks in a direction for a number of frames, facing that
; way.
; HOW: The direction is one of 256, and a table makes the side to face out of it. Nothing stops the walk.
; The animation is chosen by the speed, and the object stands when it has arrived.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C04E73, $C04E73)
EventMoveInDirection:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L2
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    stz.w object_command_under_way,x
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    inx
    sec
    rts
.L2:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    lda.b #$80
    sta.l object_walk_state,x
    tyx
    inx
    inx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_steps_left,x
    inc.w object_command_under_way,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:4EC7 EventSlideInDirection
; WHAT IT DOES: Event command $9C: the object moves in a direction for a number of frames, without
; turning or walking.
; HOW: Like $92, but side and animation stay as they are.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C04EC7, $C04EC7)
EventSlideInDirection:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L2
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    stz.w object_command_under_way,x
    tyx
    inx
    inx
    inx
    sec
    rts
.L2:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b direction_or_pose_wanted
    sep #$20
    inx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_steps_left,x
    lda.b #$80
    sta.l object_walk_state,x
    inc.w object_command_under_way,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    ldx.b script_position_kept
    clc
    rts

; @routine C0:4F0A EventSlideByVariables
; WHAT IT DOES: Event command $9D: like $9C, with direction and time from two of the script's variables.
; HOW: The command's bytes are the variables' numbers.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C04F0A, $C04F0A)
EventSlideByVariables:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L2
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    stz.w object_command_under_way,x
    tyx
    inx
    inx
    inx
    sec
    rts
.L2:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    and.w #$00FF
    sta.b direction_or_pose_wanted
    tyx
    inx
    inx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ldx.b current_object
    sta.w object_steps_left,x
    lda.b #$80
    sta.l object_walk_state,x
    inc.w object_command_under_way,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    ldx.b script_position_kept
    clc
    rts
