; Objects that walk in a direction of 256 to a full turn: the direction from one tile to another, and the
; step it makes with the object's speed. 0 is right, $40 down, $80 left and $C0 up.

; @routine C0:ABA2 ObjectDirectionTo
; WHAT IT DOES: Works out the direction from one tile to another.
; HOW: The signs of the two distances give the quarter; in the second and fourth the distances change places.
; Distances of 64 and more are divided by 4 and those of 32 and more by 2, both together, and the two of five
; bits each find the direction in a table.
; WAITS: no.
; Entry: the two tiles are stored. Exit: nothing; the direction is stored.
    %at($C0ABA2, $C0ABA2)
ObjectDirectionTo:
    stz.b direction_or_pose_wanted_high
    lda.b way_to_row
    sec
    sbc.b way_from_row
    bcc .L2
    sta.b direction_distance_2
    lda.b way_to_column
    sec
    sbc.b way_from_column
    bcc .L1
    sta.b direction_distance_1_or_shape_place
    stz.b direction_or_pose_wanted
    bra .L4
.L1:
    eor.b #$FF
    inc a
    xba
    lda.b direction_distance_2
    sta.b direction_distance_1_or_shape_place
    xba
    sta.b direction_distance_2
    lda.b #$40
    sta.b direction_or_pose_wanted
    bra .L4
.L2:
    eor.b #$FF
    inc a
    sta.b direction_distance_2
    lda.b way_to_column
    sec
    sbc.b way_from_column
    bcs .L3
    eor.b #$FF
    inc a
    sta.b direction_distance_1_or_shape_place
    lda.b #$80
    sta.b direction_or_pose_wanted
    bra .L4
.L3:
    xba
    lda.b direction_distance_2
    sta.b direction_distance_1_or_shape_place
    xba
    sta.b direction_distance_2
    lda.b #$C0
    sta.b direction_or_pose_wanted
.L4:
    lda.b direction_distance_1_or_shape_place
    bit.b #$40
    bne .L5
    lda.b direction_distance_2
    bit.b #$40
    bne .L5
    lda.b direction_distance_1_or_shape_place
    bit.b #$20
    bne .L6
    lda.b direction_distance_2
    bit.b #$20
    bne .L6
    lda.b direction_distance_1_or_shape_place
    rep #$20
    and.w #$001F
    sta.b direction_index_or_shape_frames
    lda.b direction_distance_2
    and.w #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.b direction_index_or_shape_frames
    tax
    sep #$20
    lda.w quarter_directions,x
    clc
    adc.b direction_or_pose_wanted
    sta.b direction_or_pose_wanted
    rts
.L5:
    lda.b direction_distance_1_or_shape_place
    rep #$20
    and.w #$007F
    lsr a
    lsr a
    sta.b direction_index_or_shape_frames
    lda.b direction_distance_2
    and.w #$007C
    asl a
    asl a
    asl a
    ora.b direction_index_or_shape_frames
    tax
    sep #$20
    lda.w quarter_directions,x
    clc
    adc.b direction_or_pose_wanted
    sta.b direction_or_pose_wanted
    rts
.L6:
    lda.b direction_distance_1_or_shape_place
    rep #$20
    and.w #$003F
    lsr a
    sta.b direction_index_or_shape_frames
    lda.b direction_distance_2
    and.w #$003E
    asl a
    asl a
    asl a
    asl a
    ora.b direction_index_or_shape_frames
    tax
    sep #$20
    lda.w quarter_directions,x
    clc
    adc.b direction_or_pose_wanted
    sta.b direction_or_pose_wanted
    rts

; @routine C0:AC69 ObjectStepByDirection
; WHAT IT DOES: Makes an object's step from its direction and speed.
; HOW: Speed times sine for down and, a quarter further, for across, with the multiplier. Both steps are
; stored as words.
; WAITS: no; the multiplier is given its time.
; Entry: x = the object, which is also the one handled; the direction is stored. Exit: the object.
    %at($C0AC69, $C0AC69)
ObjectStepByDirection:
    sep #$10
    stz.w object_step_x,x
    stz.w object_step_y,x
    lda.w object_speed,x
    sta.w WRMPYA
    ldx.b direction_or_pose_wanted
    lda.w sine_table,x
    cpx.b #$80
    bcs .L1
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    sta.b field_scratch_count
    sta.w object_step_y,x
    bra .L2
.L1:
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.b field_scratch_count
    sta.w object_step_y,x
.L2:
    lda.w object_step_y,x
    bpl .L3
    lda.b #$FF
    sta.w object_step_y_high,x
    bra .L4
.L3:
    stz.w object_step_y_high,x
.L4:
    lda.b direction_or_pose_wanted
    clc
    adc.b #$40
    tax
    lda.w sine_table,x
    cpx.b #$80
    bcc .L5
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.w object_step_x,x
    rep #$10
    bra .L6
.L5:
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    sta.w object_step_x,x
    rep #$10
.L6:
    lda.w object_step_x,x
    bpl .L7
    lda.b #$FF
    sta.w object_step_x_high,x
    rts
.L7:
    stz.w object_step_x_high,x
    rts

; @routine C0:ACFD ObjectStepOnGround
; WHAT IT DOES: Makes an object's step from its direction and speed, and lets it walk only where the ground
; is open to it.
; HOW: The step is worked out as bytes, and the tile it leads to is looked up. If that is closed to objects
; and this one is told to keep off, a random direction is drawn and tried once by the routine that follows.
; Else the sprite priorities are set, from the ground or from what an event has chosen, and the step is
; stored. Without a step nothing is looked up.
; WAITS: no; the multiplier is given its time.
; Entry: x = the object, which is also the one handled; y = the caller's. Exit: the object, or y if there is
; no step.
    %at($C0ACFD, $C0ACFD)
ObjectStepOnGround:
    sep #$10
    stz.w object_step_x,x
    stz.w object_step_y,x
    lda.w object_speed,x
    sta.w WRMPYA
    ldx.b direction_or_pose_wanted
    lda.w sine_table,x
    cpx.b #$80
    bcs .L1
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b field_scratch_count
    bra .L2
.L1:
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.b field_scratch_count
.L2:
    lda.b direction_or_pose_wanted
    clc
    adc.b #$40
    tax
    lda.w sine_table,x
    cpx.b #$80
    bcc .L3
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.b field_scratch_row
    bra .L4
.L3:
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b field_scratch_row
.L4:
    lda.b field_scratch_row
    beq .L6
    bpl .L5
    lda.b #$FF
    sta.b field_scratch_row+1
    bra .L7
.L5:
    stz.b field_scratch_row+1
    bra .L7
.L6:
    stz.b field_scratch_row+1
    lda.b field_scratch_count
    beq .L11
.L7:
    lda.b field_scratch_count
    bpl .L8
    lda.b #$FF
    sta.b field_scratch_high
    bra .L9
.L8:
    stz.b field_scratch_high
.L9:
    ldx.b current_object
    rep #$20
    lda.w object_map_x,x
    clc
    adc.b field_scratch_row
    sta.b field_scratch_df
    lda.w object_map_y,x
    clc
    adc.b field_scratch_count
    sep #$20
    lda.b field_scratch_df+1
    rep #$30
    and.w layer1_column_mask
    sep #$20
    tax
    ldy.b current_object
    lda.w object_move_switches,y
    bit.b #$01
    beq .L12
    lda.l map_properties,x
    sta.b field_scratch_e1
    lda.l map_properties_second,x
    sta.b field_scratch_e5
    bmi .L13
    lda.w object_depth_rule,y
    bpl .L10
    sep #$10
    lda.b field_scratch_e5
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_lower_depth,x
    lda.b field_scratch_e1
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.w object_upper_depth,x
    bra .L11
.L10:
    sta.b field_scratch_word
    ldx.b current_object
    and.b #$30
    sta.w object_lower_depth,x
    lda.b field_scratch_word
    asl a
    asl a
    asl a
    asl a
    and.b #$30
    sta.w object_upper_depth,x
.L11:
    ldx.b current_object
    lda.b field_scratch_row
    sta.w object_step_x,x
    lda.b field_scratch_count
    sta.w object_step_y,x
    rep #$10
    rts
.L12:
    lda.l map_properties,x
    sta.b field_scratch_e1
    lda.l map_properties_second,x
    sta.b field_scratch_e5
    lda.w object_depth_rule,y
    bpl .L10
    sep #$10
    lda.b field_scratch_e5
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_lower_depth,x
    lda.b field_scratch_e1
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.w object_upper_depth,x
    bra .L11
.L13:
    sep #$10
    inc.b field_random_index
    ldx.b field_random_index
    lda.w random_numbers,x
    sta.b direction_or_pose_wanted
    ldx.b current_object
    brl .L14
.L14:
    sep #$10
    lda.w object_speed,x
    sta.w WRMPYA
    ldx.b direction_or_pose_wanted
    lda.w sine_table,x
    cpx.b #$80
    bcs .L15
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b field_scratch_count
    bra .L16
.L15:
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.b field_scratch_count
.L16:
    lda.b direction_or_pose_wanted
    clc
    adc.b #$40
    tax
    lda.w sine_table,x
    cpx.b #$80
    bcc .L17
    eor.b #$FF
    inc a
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.b field_scratch_row
    bra ObjectStepSecondTry
.L17:
    sta.w WRMPYB
    nop
    nop
    nop
    ldx.b current_object
    lda.w RDMPYH
    sta.b field_scratch_row

; @routine C0:AE97 ObjectStepSecondTry
; WHAT IT DOES: Lets an object make the step that is worked out if the ground there is open, else it stands
; this frame.
; HOW: As the first try, but a closed tile makes the step 0, whether the object is told to keep off or not.
; WAITS: no.
; Entry: the step is stored; y = the object. Exit: nothing.
    %at($C0AE97, $C0AE97)
ObjectStepSecondTry:
    lda.b field_scratch_row
    beq .L2
    bpl .L1
    lda.b #$FF
    sta.b field_scratch_row+1
    bra .L3
.L1:
    stz.b field_scratch_row+1
    bra .L3
.L2:
    lda.b field_scratch_count
    beq .L7
.L3:
    lda.b field_scratch_count
    bpl .L4
    lda.b #$FF
    sta.b field_scratch_high
    bra .L5
.L4:
    stz.b field_scratch_high
.L5:
    ldx.b current_object
    rep #$20
    lda.w object_map_x,x
    clc
    adc.b field_scratch_row
    sta.b field_scratch_df
    lda.w object_map_y,x
    clc
    adc.b field_scratch_count
    sep #$20
    lda.b field_scratch_df+1
    rep #$30
    and.w layer1_column_mask
    sep #$20
    tax
    lda.l map_properties,x
    sta.b field_scratch_e1
    lda.l map_properties_second,x
    sta.b field_scratch_e5
    bmi .L8
    lda.w object_depth_rule,y
    bpl .L6
    sep #$10
    lda.b field_scratch_e5
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_lower_depth,x
    lda.b field_scratch_e1
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.w object_upper_depth,x
    bra .L7
.L6:
    sta.b field_scratch_word
    ldx.b current_object
    and.b #$30
    sta.w object_lower_depth,x
    lda.b field_scratch_word
    asl a
    asl a
    asl a
    asl a
    and.b #$30
    sta.w object_upper_depth,x
.L7:
    ldx.b current_object
    lda.b field_scratch_row
    sta.w object_step_x,x
    lda.b field_scratch_count
    sta.w object_step_y,x
    rep #$10
    rts
.L8:
    sep #$10
    stz.b field_scratch_count
    stz.b field_scratch_row
    brl .L7

; @routine C0:AF30 ObjectStepAlongOneAxis
; WHAT IT DOES: Leaves only the shorter half of a step, then goes on as the second try. Nothing calls it.
; HOW: The sizes of the two halves are compared; the larger one becomes 0, and the one down if they are
; equal.
; WAITS: no.
; Entry: the step is stored; y = the object. Exit: nothing.
    %at($C0AF30, $C0AF30)
ObjectStepAlongOneAxis:
    lda.b field_scratch_row
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    sta.b field_scratch_word
    lda.b field_scratch_count
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    cmp.b field_scratch_word
    bcs .L3
    stz.b field_scratch_row
    brl ObjectStepSecondTry
.L3:
    stz.b field_scratch_count
    brl ObjectStepSecondTry
