; What the map says about a spot the leader steps on: objects near it, treasure, the shape of its walls, its
; height, the exits and doors, and the push of moving ground.

; @routine C0:9923 MapObjectBlocksStep
; WHAT IT DOES: Looks for an object that the leader would run into at the spot stepped to.
; HOW: Goes through the map's objects from the one after the last down to the second. Left out are those not
; shown, those of no kind and the three of the party. Closer than 14 pixels both across and down, the object
; is remembered as the one touched, and the search is over: a solid one stops the step, another lets the
; leader through. Every object looked at leaves its number in the place of the one touched on the way; the
; place holds $80 again if none is near.
;   The two subtractions use the carry as they find it: the row's difference is one too small for an object
; that comes before the third of the party, and the column's always.
; WAITS: no.
; Entry: the spot is stored. Exit: true if a solid object is in the way.
    %at($C09923, $C09923)
MapObjectBlocksStep:
    rep #$20
    lda.w #$0080
    sta.w talk_object
    sep #$30
    lda.l script_object_count
    asl a
    tax
.L1:
    lda.w object_on_screen,x
    bne .L3
.L2:
    dex
    dex
    bne .L1
    lda.b #$80
    sta.w talk_object
    rep #$10
    clc
    rts
.L3:
    lda.w object_type,x
    bmi .L2
    cpx.w leader_object
    beq .L2
    cpx.w second_member_object
    beq .L2
    cpx.w third_member_object
    beq .L2
    lda.w object_solidity,x
    bit.b #$01
    beq .L8
    stx.w talk_object
    rep #$20
    lda.w object_map_y,x
    sbc.b spot_y
    bpl .L5
    eor.w #$FFFF
    inc a
    cmp.w #$00E0
    bcs .L7
.L4:
    lda.w object_map_x,x
    sbc.b spot_x
    bpl .L6
    eor.w #$FFFF
    inc a
    cmp.w #$00E0
    bcs .L7
    sep #$20
    rep #$10
    sec
    rts
.L5:
    cmp.w #$00E0
    bcs .L7
    bra .L4
.L6:
    cmp.w #$00E0
    bcs .L7
    sep #$20
    rep #$10
    sec
    rts
.L7:
    sep #$20
    bra .L2
.L8:
    stx.w talk_object
    rep #$20
    lda.w object_map_y,x
    sbc.b spot_y
    bpl .L10
    eor.w #$FFFF
    inc a
    cmp.w #$00E0
    bcs .L7
.L9:
    lda.w object_map_x,x
    sbc.b spot_x
    bpl .L11
    eor.w #$FFFF
    inc a
    cmp.w #$00E0
    bcs .L7
    sep #$20
    rep #$10
    clc
    rts
.L10:
    cmp.w #$00E0
    bcs .L7
    bra .L9
.L11:
    cmp.w #$00E0
    bcs .L7
    sep #$20
    rep #$10
    clc
    rts

; @routine C0:9AA1 MapTreasureOrGround
; WHAT IT DOES: Tells whether a tile holds a treasure, which nobody walks over, and if not, takes out what
; the map says about its ground.
; HOW: The tile number is held inside the map, then looked up in the plane that has the number of the
; treasure on each tile, or $80.
; WAITS: no.
; Entry: a = the tile, row and column. Exit: true if there is a treasure; else the ground is stored.
    %at($C09AA1, $C09AA1)
MapTreasureOrGround:
    rep #$10
    rep #$20
    and.b layer1_column_mask
    sep #$20
    tax
    lda.l map_chest_numbers,x
    bmi MapTakeGround
    sec
    rts

; @routine C0:9AB2 MapTakeGround
; WHAT IT DOES: Takes out what the map says about a tile's ground.
; HOW: Copies its three property bytes: the shape; the push and the mark of a door; the heights.
; WAITS: no.
; Entry: x = the tile. Exit: false, for the one who asked about a treasure.
    %at($C09AB2, $C09AB2)
MapTakeGround:
    lda.l layer_map_extra_bits,x
    sta.b strip_column_or_ground_shape
    lda.l map_properties,x
    sta.b strip_row_or_ground_properties
    lda.l map_properties_second,x
    sta.b strip_tiles_or_ground_heights
    sep #$10
    clc
    rts

; @routine C0:9AC8 MapGroundAt
; WHAT IT DOES: Takes out what the map says about a tile's ground, whether a treasure is on it or not.
; HOW: The tile number is held inside the map first.
; WAITS: no.
; Entry: a = the tile, row and column. Exit: nothing.
    %at($C09AC8, $C09AC8)
MapGroundAt:
    rep #$10
    rep #$20
    and.b layer1_column_mask
    sep #$20
    tax
    bra MapTakeGround

; @routine C0:9AD3 MapGroundAtSpot
; WHAT IT DOES: Works out what the ground is at one exact spot of a tile: its height, whether it lies apart
; from the height that goes with all, and how a sprite standing there is hidden by the map.
; HOW: A tile has two grounds and a shape that says where each is: all of one, a slanting line between them
; (22 kinds, from three tables: how far the column is shifted, where the line begins, which side is which), a
; half or a quarter. The last shape is a ladder: it is marked, and a step up or down there is one pixel,
; never two. The place down is used in quarters of its fine part, so a tile is 64 high here.
;   With 16-bit index registers the numbers looked up get the high byte of A with them; it is 0 then.
; WAITS: no.
; Entry: the tile's property bytes and the spot are stored; y = the caller's, handed back unless a slanting
; line was tested. Exit: y, or 0 after a slanting line.
    %at($C09AD3, $C09AD3)
MapGroundAtSpot:
    stz.b strip_rest_or_ground_marks
    stz.b ground_shape_number
    stz.b strip_third_or_spot_height
    stz.b strip_first_or_spot_apart
    stz.b strip_second_or_spot_upper_depth
    lda.b spot_y
    lsr a
    lsr a
    sta.b layer_scratch_end
    lda.b strip_column_or_ground_shape
    and.b #$FC
    lsr a
    lsr a
    beq .L5
    dec a
    beq .L6
    dec a
    sta.b ground_shape_number
    cmp.b #$16
    bcc .L1
    brl .L7
.L1:
    tax
    lda.l slope_shifts,x
    bmi .L3
    tay
    lda.b spot_x
.L2:
    lsr a
    dey
    bne .L2
    sta.b layer_scratch_row
    lda.l slope_beginnings,x
    clc
    adc.b layer_scratch_row
    sec
    sbc.b layer_scratch_end
    sta.b layer_scratch_row
    lda.l slope_sides,x
    eor.b layer_scratch_row
    bpl .L5
    bra .L6
.L3:
    and.b #$7F
    tay
    lda.b spot_x
.L4:
    lsr a
    dey
    bne .L4
    eor.b #$FF
    sta.b layer_scratch_row
    lda.l slope_beginnings,x
    clc
    adc.b layer_scratch_row
    sec
    sbc.b layer_scratch_end
    sta.b layer_scratch_row
    lda.l slope_sides,x
    eor.b layer_scratch_row
    bpl .L5
    bra .L6
.L5:
    lda.b strip_tiles_or_ground_heights
    and.b #$03
    sta.b strip_third_or_spot_height
    lda.b strip_tiles_or_ground_heights
    and.b #$04
    sta.b strip_first_or_spot_apart
    lda.b strip_row_or_ground_properties
    lsr a
    lsr a
    and.b #$10
    ora.b #$20
    sta.b strip_second_or_spot_upper_depth
    lda.b strip_tiles_or_ground_heights
    lsr a
    lsr a
    and.b #$10
    ora.b #$20
    sta.b spot_lower_depth
    rts
.L6:
    lda.b strip_tiles_or_ground_heights
    and.b #$18
    lsr a
    lsr a
    lsr a
    sta.b strip_third_or_spot_height
    lda.b strip_tiles_or_ground_heights
    and.b #$20
    sta.b strip_first_or_spot_apart
    lda.b strip_row_or_ground_properties
    lsr a
    lsr a
    and.b #$10
    ora.b #$20
    sta.b strip_second_or_spot_upper_depth
    lda.b strip_tiles_or_ground_heights
    lsr a
    lsr a
    and.b #$10
    ora.b #$20
    sta.b spot_lower_depth
    rts
.L7:
    beq .L8
    cmp.b #$17
    beq .L9
    cmp.b #$18
    beq .L14
    cmp.b #$19
    beq .L16
    cmp.b #$1A
    beq .L13
    cmp.b #$1B
    beq .L10
    cmp.b #$1C
    beq .L17
    bra .L5
.L8:
    lda.b spot_x
    bpl .L6
    brl .L5
.L9:
    lda.b spot_y
    bpl .L6
    brl .L5
.L10:
    lda.b spot_x
    bpl .L11
    brl .L5
.L11:
    lda.b spot_y
    bpl .L12
    brl .L5
.L12:
    brl .L6
.L13:
    lda.b spot_x
    bmi .L11
    brl .L5
.L14:
    lda.b spot_x
    bpl .L15
    brl .L5
.L15:
    lda.b spot_y
    bmi .L12
    brl .L5
.L16:
    lda.b spot_x
    bmi .L15
    brl .L5
.L17:
    lda.b #$04
    sta.b strip_rest_or_ground_marks
    lda.b frame_step_y
    beq .L19
    bmi .L18
    lda.b #$10
    sta.b frame_step_y
    brl .L5
.L18:
    lda.b #$F0
    sta.b frame_step_y
.L19:
    brl .L5

; @routine C0:9C37 MapHeightCloses
; WHAT IT DOES: Tells whether the height of the ground at a spot keeps the leader from it.
; HOW: Height 0 is closed to all. Height 3 is open to all, the others only to a leader who is on the same
; height or on 3. Ground marked as apart is open to a leader on any height but 3.
; WAITS: no.
; Entry: the ground is worked out. Exit: true if it is closed.
    %at($C09C37, $C09C37)
MapHeightCloses:
    lda.b strip_first_or_spot_apart
    bne .L3
    lda.b strip_third_or_spot_height
    beq .L1
    cmp.b #$03
    beq .L2
    cmp.w leader_height
    beq .L2
    lda.w leader_height
    cmp.b #$03
    beq .L2
.L1:
    sec
    rts
.L2:
    clc
    rts
.L3:
    lda.w leader_height
    cmp.b #$03
    beq .L1
    clc
    rts

; @routine C0:9C5C MapStepTaken
; WHAT IT DOES: The step is made: looks at the ground the leader comes to, for exits, doors, height and
; push.
; HOW: The ground at the spot itself is worked out, and the step is given up after all if it is closed.
; While no exit is waiting, the tile's exit number leads to a record of seven bytes; if the leader is on
; its column, near enough to its row, or on its row, the map it leads to, the place there and the way to
; face are stored and the exit is marked. The tile one below that spot, or above it when the leader goes
; up, is marked as a door to open if its properties say so. Then the height is kept, unless the ground lies
; apart, and the sprite priorities, and the push of the ground is set: 1, 2 or half a pixel, up, down, left
; or right.
;   When an exit is waiting already, the door's tile is looked up with an 8-bit index: only its column
; counts, and only the low byte of its number is stored. An oversight; the exit leaves the map anyway.
; WAITS: no.
; Entry: the leader's place and the step. Exit: nothing.
    %at($C09C5C, $C09C5C)
MapStepTaken:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.b frame_step_x
    sta.b spot_x
    sta.b door_spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    lda.b frame_step_y
    bit.w #$0080
    beq .L1
    lda.b spot_y
    sec
    sbc.w #$0100
    sta.b door_spot_y
    bra .L2
.L1:
    lda.b spot_y
    clc
    adc.w #$0100
    sta.b door_spot_y
.L2:
    lda.b spot_y
    sep #$20
    lda.b spot_column
    jsr.w MapGroundAt
    jsr.w MapGroundAtSpot
    jsr.w MapHeightCloses
    bcc .L3
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L3:
    lda.w field_requests
    bit.b #$80
    beq .L4
    brl .L8
.L4:
    lda.b spot_row
    and.b layer1_row_mask
    xba
    lda.b spot_column
    and.b layer1_column_mask
    rep #$10
    tax
    lda.l map_exit_numbers,x
    bmi .L9
    sta.w WRMPYA
    lda.b #$07
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.b place_exits_first
    tax
    sep #$20
    lda.l map_exit_records,x
    cmp.b spot_column
    beq .L5
    lda.l exit_record_row,x
    cmp.b spot_row
    beq .L7
    bra .L8
.L5:
    lda.l exit_record_row,x
    sec
    sbc.b spot_row
    bpl .L6
    eor.b #$FF
    inc a
.L6:
    cmp.b #$3F
    bcs .L8
.L7:
    lda.l exit_record_facing,x
    sta.b layer_scratch_column
    lsr a
    and.b #$0F
    sta.w exit_facing
    lda.b layer_scratch_column
    and.b #$80
    tsb.w exit_facing
    lda.b layer_scratch_column
    and.b #$01
    sta.w exit_place_number+1
    lda.l exit_record_place,x
    sta.w exit_place_number
    lda.l exit_record_to_column,x
    sta.w exit_position
    lda.l exit_record_to_row,x
    sta.w exit_position+1
    lda.w field_requests
    ora.b #$80
    sta.w field_requests
.L8:
    lda.b spot_row
    and.b layer1_row_mask
    xba
    lda.b spot_column
    and.b layer1_column_mask
.L9:
    lda.b door_spot_row
    and.b layer1_row_mask
    xba
    lda.b door_spot_column
    and.b layer1_column_mask
    tax
    lda.l map_properties,x
    bit.b #$10
    beq .L10
    stx.w door_x
    lda.w field_requests
    ora.b #$10
    sta.w field_requests
.L10:
    sep #$10
    lda.b strip_first_or_spot_apart
    bne .L11
    lda.b strip_third_or_spot_height
    sta.w leader_height
    ldx.w leader_object
    lda.b strip_second_or_spot_upper_depth
    sta.w object_upper_depth,x
    lda.b spot_lower_depth
    sta.w object_lower_depth,x
.L11:
    lda.b strip_rest_or_ground_marks
    sta.b leader_ground_marks
    lda.b strip_row_or_ground_properties
    and.b #$0C
    beq .L18
    cmp.b #$04
    beq .L12
    cmp.b #$08
    beq .L13
    lda.b #$20
    sta.b layer_scratch_column
    bra .L14
.L12:
    lda.b #$08
    sta.b layer_scratch_column
    bra .L14
.L13:
    lda.b #$10
    sta.b layer_scratch_column
.L14:
    lda.b #$08
    tsb.b leader_ground_marks
    lda.b strip_row_or_ground_properties
    and.b #$03
    beq .L17
    dec a
    beq .L16
    dec a
    beq .L15
    lda.b layer_scratch_column
    sta.b ground_push_x
    stz.b ground_push_y
    rts
.L15:
    lda.b #$00
    sec
    sbc.b layer_scratch_column
    sta.b ground_push_x
    stz.b ground_push_y
    rts
.L16:
    lda.b layer_scratch_column
    sta.b ground_push_y
    stz.b ground_push_x
    rts
.L17:
    lda.b #$00
    sec
    sbc.b layer_scratch_column
    sta.b ground_push_y
    stz.b ground_push_x
    rts
.L18:
    stz.b ground_push_x
    stz.b ground_push_y
    rts
