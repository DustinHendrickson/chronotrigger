; Event commands that let an object walk to a tile or to another object. Each is read again every frame
; and takes one step at a time, so an object can walk after a goal that moves itself.

; @routine C0:305D ObjectStepToMiddle
; WHAT IT DOES: Brings an object that has reached its goal's tile to the middle of the tile's lower edge.
; HOW: Compares the place within the tile with $80 across and $F0 down, in steps of one pixel, and sets
; the speeds for one frame. The place down can never be greater, so the branch for the way up is never
; taken.
; WAITS: no.
; Entry: nothing. Exit: x = the object at work; carry set if it still had to move.
    %at($C0305D, $C0305D)
ObjectStepToMiddle:
    ldx.b current_object
    stz.w object_step_x,x
    stz.w object_step_y,x
    lda.w object_map_x,x
    and.b #$F0
    cmp.b #$80
    bne .L1
    lda.w object_map_y,x
    and.b #$F0
    cmp.b #$F0
    bne .L4
    clc
    rts
.L1:
    bcs .L2
    lda.b #$10
    sta.w object_step_x,x
    bra .L3
.L2:
    lda.b #$F0
    sta.w object_step_x,x
    bra .L3
.L3:
    lda.w object_map_y,x
    and.b #$F0
    cmp.b #$F0
    bne .L4
    lda.b #$01
    sta.w object_steps_left,x
    sec
    rts
.L4:
    bcs .L5
    lda.b #$10
    sta.w object_step_y,x
    lda.b #$01
    sta.w object_steps_left,x
    sec
    rts
.L5:
    lda.b #$F0
    sta.w object_step_y,x
    lda.b #$01
    sta.w object_steps_left,x
    sec
    rts

; @routine C0:30B3 ObjectStepOntoObject
; WHAT IT DOES: Brings an object that is beside its goal, another object, to exactly the same place.
; HOW: Compares the two places pixel by pixel in both directions and sets the speeds for one frame of
; movement.
; WAITS: no.
; Entry: the other object in work RAM. Exit: true if the object still had to move.
    %at($C030B3, $C030B3)
ObjectStepOntoObject:
    ldx.b current_object
    stz.w object_step_x,x
    stz.w object_step_y,x
    rep #$20
    lda.w object_map_x,x
    and.w #$FFF0
    sta.b field_scratch_word
    ldx.b other_object
    lda.w object_map_x,x
    and.w #$FFF0
    cmp.b field_scratch_word
    bne .L1
    ldx.b current_object
    lda.w object_map_y,x
    and.w #$FFF0
    sta.b field_scratch_word
    ldx.b other_object
    lda.w object_map_y,x
    and.w #$FFF0
    cmp.b field_scratch_word
    bne .L4
    sep #$20
    clc
    rts
.L1:
    bcc .L2
    sep #$20
    lda.b #$10
    ldx.b current_object
    sta.w object_step_x,x
    bra .L3
.L2:
    sep #$20
    lda.b #$F0
    ldx.b current_object
    sta.w object_step_x,x
    bra .L3
.L3:
    rep #$20
    ldx.b current_object
    lda.w object_map_y,x
    and.w #$FFF0
    sta.b field_scratch_word
    ldx.b other_object
    lda.w object_map_y,x
    and.w #$FFF0
    cmp.b field_scratch_word
    bne .L4
    ldx.b current_object
    sep #$20
    lda.b #$01
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sec
    rts
.L4:
    bcc .L5
    sep #$20
    lda.b #$10
    ldx.b current_object
    sta.w object_step_y,x
    lda.b #$01
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sec
    rts
.L5:
    sep #$20
    lda.b #$F0
    ldx.b current_object
    sta.w object_step_y,x
    lda.b #$01
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sec
    rts

; @routine C0:3546 EventFollowObject
; WHAT IT DOES: Event command $B5: the object walks after another one for ever.
; HOW: Does what $94 does and comes back to this command, arrived or not.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, y's low byte as the walk leaves it, carry clear.
    %at($C03546, $C03546)
EventFollowObject:
    sty.b field_scratch_place_2
    jsr.w EventWalkToObject
    ldx.b field_scratch_place_2
    clc
    rts

; @routine C0:354F EventFollowMember
; WHAT IT DOES: Event command $B6: the object walks after a member of the party for ever.
; HOW: Does what $95 does and comes back to this command, arrived or not. Unlike $B5 it hands on the
; walk's carry, so that the command is read again in the same frame once the object has arrived.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, y's low byte and carry as the walk leaves them.
    %at($C0354F, $C0354F)
EventFollowMember:
    sty.b field_scratch_place_2
    jsr.w EventWalkToMember
    ldx.b field_scratch_place_2
    rts

; @routine C0:4F61 EventWalkToTile
; WHAT IT DOES: Event command $96: the object walks to a tile, facing where it goes.
; HOW: Between steps the direction to the tile is worked out anew, and turned a little if another object
; stands in the way. On the tile the object may still go to its middle, if its switch for that is set,
; and then stands.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C04F61, $C04F61)
EventWalkToTile:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    sta.b way_to_column
    inx
    lda.l script_data,x
    sta.b way_to_row
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L4
    lda.b way_from_column
    cmp.b way_to_column
    bne .L4
    lda.w object_arrival_switches,x
    bit.b #$01
    beq .L2
    jsr.w ObjectStepToMiddle
    bcs .L3
.L2:
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts
.L4:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L5
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L5:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:4FEA EventStepToTile
; WHAT IT DOES: Event command $9A: the object walks towards a tile for a number of frames, or until it is
; there.
; HOW: Like $96, but the command's last byte is the length of the only step.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C04FEA, $C04FEA)
EventStepToTile:
    ldx.b current_object
    lda.w object_command_under_way,x
    beq .L1
    lda.w object_steps_left,x
    beq .L2
    tyx
    clc
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    sta.b way_to_column
    inx
    lda.l script_data,x
    sta.b way_to_row
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L4
    lda.b way_from_column
    cmp.b way_to_column
    bne .L4
    lda.w object_arrival_switches,x
    bit.b #$01
    beq .L2
    jsr.w ObjectStepToMiddle
    bcs .L3
.L2:
    stz.w object_command_under_way,x
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    inx
    inx
    sec
    rts
.L3:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts
.L4:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L5
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L5:
    tyx
    inx
    inx
    inx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    inc.w object_command_under_way,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:5084 EventWalkToTileByVariables
; WHAT IT DOES: Event command $97: the object walks to the tile that two of the script's variables name,
; facing where it goes.
; HOW: The command's bytes are the variables' numbers; the rest is as for $96.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05084, $C05084)
EventWalkToTileByVariables:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b way_to_column
    tyx
    inx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b way_to_row
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L4
    lda.b way_from_column
    cmp.b way_to_column
    bne .L4
    lda.w object_arrival_switches,x
    bit.b #$01
    beq .L2
    jsr.w ObjectStepToMiddle
    bcs .L3
.L2:
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts
.L4:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L5
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L5:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:5129 EventSlideToTile
; WHAT IT DOES: Event command $A0: the object moves to a tile without turning or walking.
; HOW: Like $96, but side and animation stay as they are.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05129, $C05129)
EventSlideToTile:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    sta.b way_to_column
    inx
    lda.l script_data,x
    sta.b way_to_row
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L4
    lda.b way_from_column
    cmp.b way_to_column
    bne .L4
    lda.w object_arrival_switches,x
    bit.b #$01
    beq .L2
    jsr.w ObjectStepToMiddle
    bcs .L3
.L2:
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts
.L4:
    jsr.w ObjectDirectionTo
    jsr.w ObjectFindBlocker
    bcc .L5
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
.L5:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    ldx.b script_position_kept
    clc
    rts

; @routine C0:5191 EventSlideToTileByVariables
; WHAT IT DOES: Event command $A1: the object moves to the tile that two of the script's variables name,
; without turning or walking.
; HOW: The command's bytes are the variables' numbers; the rest is as for $A0.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05191, $C05191)
EventSlideToTileByVariables:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b way_to_column
    tyx
    inx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b way_to_row
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L4
    lda.b way_from_column
    cmp.b way_to_column
    bne .L4
    lda.w object_arrival_switches,x
    bit.b #$01
    beq .L2
    jsr.w ObjectStepToMiddle
    bcs .L3
.L2:
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts
.L4:
    jsr.w ObjectDirectionTo
    jsr.w ObjectFindBlocker
    bcc .L5
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
.L5:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    ldx.b script_position_kept
    clc
    rts

; @routine C0:5215 EventWalkToObject
; WHAT IT DOES: Event command $94: the object walks to another one, facing where it goes.
; HOW: The command's byte is twice the other object's number; the common part does the rest.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05215, $C05215)
EventWalkToObject:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax

; @routine C0:5228 EventWalkAfter
; WHAT IT DOES: The common part of the commands that walk to an object: takes the next step, or ends the
; walk.
; HOW: The walk ends beside the other object, or, if the switch for that is set, at the very same place.
; It also ends if the other is out of play.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
; one, carry set. y's low byte as the step leaves it.
    %at($C05228, $C05228)
EventWalkAfter:
    lda.w object_type,x
    bmi .L3
    lda.w object_map_column,x
    sta.b way_to_column
    lda.w object_map_row,x
    sta.b way_to_row
    stx.b other_object
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    beq .L1
    inc a
    cmp.b way_to_row
    beq .L1
    dec a
    dec a
    cmp.b way_to_row
    bne .L5
.L1:
    lda.b way_from_column
    cmp.b way_to_column
    beq .L2
    inc a
    cmp.b way_to_column
    beq .L2
    dec a
    dec a
    cmp.b way_to_column
    bne .L5
.L2:
    ldx.b current_object
    lda.w object_arrival_switches,x
    bit.b #$02
    beq .L3
    jsr.w ObjectStepOntoObject
    bcs .L4
.L3:
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    sec
    rts
.L4:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts
.L5:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L6
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L6:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:52C0 EventSlideToObject
; WHAT IT DOES: Event command $9E: the object moves to another one without turning or walking.
; HOW: The command's byte is twice the other object's number; the common part does the rest.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C052C0, $C052C0)
EventSlideToObject:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax

; @routine C0:52D3 EventSlideAfter
; WHAT IT DOES: The common part of the commands that move to an object without turning or walking.
; HOW: Like the part for walking, but side and animation stay as they are.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
; one, carry set. y's low byte as the step leaves it.
    %at($C052D3, $C052D3)
EventSlideAfter:
    lda.w object_type,x
    bmi .L3
    lda.w object_map_column,x
    sta.b way_to_column
    lda.w object_map_row,x
    sta.b way_to_row
    stx.b other_object
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    beq .L1
    inc a
    cmp.b way_to_row
    beq .L1
    dec a
    dec a
    cmp.b way_to_row
    bne .L5
.L1:
    lda.b way_from_column
    cmp.b way_to_column
    beq .L2
    inc a
    cmp.b way_to_column
    beq .L2
    dec a
    dec a
    cmp.b way_to_column
    bne .L5
.L2:
    ldx.b current_object
    lda.w object_arrival_switches,x
    bit.b #$02
    beq .L3
    jsr.w ObjectStepOntoObject
    bcs .L4
.L3:
    tyx
    inx
    inx
    sec
    rts
.L4:
    tyx
    clc
    rts
.L5:
    jsr.w ObjectDirectionTo
    jsr.w ObjectFindBlocker
    bcc .L6
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
.L6:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    ldx.b script_position_kept
    clc
    rts

; @routine C0:534A EventStepToObject
; WHAT IT DOES: Event command $98: the object walks towards another one for a number of frames, or until
; it is there.
; HOW: The command's bytes are twice the other object's number, and the length of the only step.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C0534A, $C0534A)
EventStepToObject:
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
    tdc
    xba
    lda.l script_data,x
    tax

; @routine C0:536B EventStepAfter
; WHAT IT DOES: The common part of the two commands that walk towards an object for a number of frames.
; HOW: Like the part for walking all the way, but the command's last byte is the length of the only step.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: x = the other object, y = the command. Exit: x = this command again, carry clear; or the next
; one, carry set. y's low byte as the step leaves it.
    %at($C0536B, $C0536B)
EventStepAfter:
    lda.w object_type,x
    bmi .L3
    lda.w object_map_column,x
    sta.b way_to_column
    lda.w object_map_row,x
    sta.b way_to_row
    stx.b other_object
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    beq .L1
    inc a
    cmp.b way_to_row
    beq .L1
    dec a
    dec a
    cmp.b way_to_row
    bne .L5
.L1:
    lda.b way_from_column
    cmp.b way_to_column
    beq .L2
    inc a
    cmp.b way_to_column
    beq .L2
    dec a
    dec a
    cmp.b way_to_column
    bne .L5
.L2:
    ldx.b current_object
    lda.w object_arrival_switches,x
    bit.b #$02
    beq .L3
    jsr.w ObjectStepOntoObject
    bcs .L4
.L3:
    ldx.b current_object
    stz.w object_command_under_way,x
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    inx
    sec
    rts
.L4:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts
.L5:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L6
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L6:
    tyx
    inx
    inx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    inc.w object_command_under_way,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:5410 EventWalkToMember
; WHAT IT DOES: Event command $95: the object walks to a member of the party, facing where it goes.
; HOW: The command's byte is twice the member's place in the party, which gives the object.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05410, $C05410)
EventWalkToMember:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    tax
    brl EventWalkAfter

; @routine C0:5429 EventKeepNearMember
; WHAT IT DOES: Event command $8F: the object stays near a member of the party: it walks after it only
; while it is itself near the edge of the screen or beyond it.
; HOW: The object's tile is counted from the view's corner. In the two outermost columns and lines, or
; outside, it takes a step; otherwise, or beside the member, it stands and the script goes on.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C05429, $C05429)
EventKeepNearMember:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    tax
    lda.w object_type,x
    bmi .L5
    lda.w object_map_column,x
    sta.b way_to_column
    lda.w object_map_row,x
    sta.b way_to_row
    stx.b other_object
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    beq .L2
    inc a
    cmp.b way_to_row
    beq .L2
    dec a
    dec a
    cmp.b way_to_row
    bne .L3
.L2:
    lda.b way_from_column
    cmp.b way_to_column
    beq .L4
    inc a
    cmp.b way_to_column
    beq .L4
    dec a
    dec a
    cmp.b way_to_column
    beq .L4
.L3:
    lda.w view_left
    lsr a
    sta.b field_scratch_count
    lda.w view_top
    lsr a
    sta.b field_scratch_row
    lda.b way_from_column
    sec
    sbc.b field_scratch_count
    beq EventStepAfterMember
    cmp.b #$01
    beq EventStepAfterMember
    cmp.b #$0E
    bcs EventStepAfterMember
    lda.b way_from_row
    sec
    sbc.b field_scratch_row
    beq EventStepAfterMember
    cmp.b #$01
    beq EventStepAfterMember
    cmp.b #$0D
    bcs EventStepAfterMember
.L4:
    ldx.b current_object
.L5:
    jsr.w ObjectAnimateStand
    tyx
    inx
    inx
    sec
    rts

; @routine C0:54B0 EventKeepWalking
; WHAT IT DOES: Animates the object for its walk and lets the command be read again in the next frame.
; HOW: The end that the other walking commands have for an object that is still closing in, left over
; here.
; WAITS: no.
; Entry: nothing. Exit: nothing. Nothing is known to come here.
    %at($C054B0, $C054B0)
EventKeepWalking:
    jsr.w ObjectAnimateWalk
    tyx
    clc
    rts

; @routine C0:54B6 EventStepAfterMember
; WHAT IT DOES: Takes the next step towards a member of the party.
; HOW: The step that all walks share, facing where it goes.
; WAITS: by stopping the script for the frame.
; Entry: y = the command; the two tiles are kept already. Exit: x = this command again, y's low byte as
; the step leaves it, carry clear.
    %at($C054B6, $C054B6)
EventStepAfterMember:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    jsr.w ObjectFindBlocker
    bcc .L1
    lda.b direction_or_pose_wanted
    clc
    adc.b #$30
    sta.b direction_or_pose_wanted
    tax
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
.L1:
    ldx.b current_object
    lda.w object_script_delay,x
    sta.w object_steps_left,x
    sta.l object_walk_state,x
    sty.b script_position_kept
    jsr.w ObjectStepOnGround
    jsr.w ObjectAnimateWalk
    ldx.b script_position_kept
    clc
    rts

; @routine C0:54F5 EventSlideToMember
; WHAT IT DOES: Event command $9F: the object moves to a member of the party without turning or walking.
; HOW: The command's byte is twice the member's place in the party, which gives the object.
; WAITS: for the movement, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C054F5, $C054F5)
EventSlideToMember:
    ldx.b current_object
    lda.w object_steps_left,x
    beq .L1
    tyx
    clc
    rts
.L1:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    tax
    brl EventSlideAfter

; @routine C0:550E EventStepToMember
; WHAT IT DOES: Event command $99: the object walks towards a member of the party for a number of frames,
; or until it is there.
; HOW: The command's bytes are twice the member's place in the party, and the length of the only step.
; WAITS: for the walk, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set. y's low
; byte as the step leaves it.
    %at($C0550E, $C0550E)
EventStepToMember:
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
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    tax
    brl EventStepAfter
