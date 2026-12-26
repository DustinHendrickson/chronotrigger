; The leader against the walls and objects: whether the step of the frame can be made, whether the leader
; slides around a corner instead, and which half of a slanting step is left. The leader is as wide as 14
; pixels here and its place is the middle of its feet; places and steps are in 16ths of a pixel, 256 to a
; tile.

; @routine C0:8A6D MapStepAgainstWalls
; WHAT IT DOES: Tests the frame's step against the map and the objects, by the way it goes.
; HOW: The signs of the two halves of the step choose one of eight routines; a step of nothing is not tested.
; WAITS: no.
; Entry: the step. Exit: nothing; the step is what is left of it.
    %at($C08A6D, $C08A6D)
MapStepAgainstWalls:
    lda.b frame_step_y
    beq .L3
    bmi .L6
    lda.b frame_step_x
    beq .L2
    bmi .L1
    brl MapStepDownRight
.L1:
    brl MapStepDownLeft
.L2:
    brl MapStepDown
.L3:
    lda.b frame_step_x
    beq .L5
    bmi .L4
    brl MapStepRight
.L4:
    brl MapStepLeft
.L5:
    rts
.L6:
    lda.b frame_step_x
    beq .L8
    bmi .L7
    brl MapStepUpRight
.L7:
    brl MapStepUpLeft
.L8:
    brl MapStepUp

; @routine C0:8A9E MapTestSpot
; WHAT IT DOES: Tells whether the leader may stand at a spot of the map.
; HOW: A treasure's tile stops the leader for good. On any other tile the shape of its walls and its height
; are looked up for the exact spot.
;   It is also reached with 16-bit index registers. That changes nothing: the look at the treasure's tile
; sets the width itself, to 8 bits when it goes on.
; WAITS: no.
; Entry: the spot is stored. Exit: c = the spot is closed; z = false if a treasure closes it, so that no
; sliding is tried.
    %at($C08A9E, $C08A9E)
MapTestSpot:
    lda.b spot_y
    sep #$20
    lda.b spot_column
    jsr.w MapTreasureOrGround
    bcc .L1
    lda.b #$01
    rts
.L1:
    jsr.w MapGroundAtSpot
    jsr.w MapHeightCloses
    lda.b #$00
    rts

; @routine C0:8AB5 MapStepRight
; WHAT IT DOES: A step to the right.
; HOW: An object ahead stops it. Else the two corners of the right side are tested by the routine that right
; and left share.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08AB5, $C08AB5)
MapStepRight:
    stz.b frame_step_x_high
    stz.b frame_step_y_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    sec
    sbc.w #$0040
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc MapStepSideways
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts

; @routine C0:8AE4 MapStepSideways
; WHAT IT DOES: A step to the right or left: goes, stops, or slides around a corner that is in the way.
; HOW: Tests the lower corner of the side that leads, then the upper one. Both open: the leader goes. Both
; closed: it stops. One of them closed by a wall: the leader goes with a pixel up or down as well, away from
; the closed corner, if the corners are open there; if the leading corner still is not, it only slides that
; pixel, and if that is closed too it stands. A treasure in the way stops the step without a slide, but only
; where the lower corner meets it.
; WAITS: no.
; Entry: the leader's place, the step and the spot across are stored. Exit: nothing.
    %at($C08AE4, $C08AE4)
MapStepSideways:
    rep #$20
    lda.b strip_row_or_leader_test_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L1
    rep #$20
    lda.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L6
    jsr.w MapStepTaken
    rts
.L1:
    bne .L2
    rep #$20
    lda.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L3
.L2:
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L3:
    rep #$20
    lda.w #$FFF0
    sta.b frame_step_y
    clc
    adc.b strip_row_or_leader_test_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L4
    bra .L9
.L4:
    bne .L2
    rep #$20
    lda.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L5
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L5:
    brl MapStepTaken
.L6:
    rep #$20
    lda.w #$0010
    sta.b frame_step_y
    clc
    adc.b strip_row_or_leader_test_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L8
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L7:
    brl MapStepTaken
.L8:
    rep #$20
    lda.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L7
    bra .L11
.L9:
    rep #$20
    lda.b spot_x
    sec
    sbc.b frame_step_x
    sta.b spot_x
    stz.b frame_step_x
    lda.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L10
    rep #$20
    stz.b frame_step_y
    sep #$20
    rts
.L10:
    brl MapStepTaken
.L11:
    rep #$20
    lda.b spot_x
    sec
    sbc.b frame_step_x
    sta.b spot_x
    stz.b frame_step_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L12
    rep #$20
    stz.b frame_step_y
    sep #$20
    rts
.L12:
    brl MapStepTaken

; @routine C0:8BC4 MapStepLeft
; WHAT IT DOES: A step to the left.
; HOW: An object ahead stops it. Else the two corners of the left side are tested by the routine that right
; and left share.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08BC4, $C08BC4)
MapStepLeft:
    lda.b #$FF
    sta.b frame_step_x_high
    stz.b frame_step_y_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    clc
    adc.b frame_step_x
    sec
    sbc.w #$0070
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    sec
    sbc.w #$0040
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L1:
    brl MapStepSideways

; @routine C0:8BF9 MapStepUp
; WHAT IT DOES: A step up: goes, stops, or slides around a corner that is in the way.
; HOW: An object ahead stops it. Then the two upper corners are tested. Both open: the leader goes; both
; closed: it stops. One closed by a wall: the leader goes with a pixel to the side as well, away from the
; closed corner; if that corner is still closed it only slides, and if there is no room to slide it stands. A
; treasure stops the step without a slide.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08BF9, $C08BF9)
MapStepUp:
    lda.b #$FF
    sta.b frame_step_y_high
    stz.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    stz.b frame_step_y
    stz.b frame_step_y_high
    rts
.L1:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L2
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L7
    brl MapStepTaken
.L2:
    bne .L3
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L4
.L3:
    rep #$20
    stz.b frame_step_y
    sep #$20
    rts
.L4:
    rep #$20
    lda.w #$0010
    sta.b frame_step_x
    clc
    adc.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L5
    bra .L10
.L5:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L6
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L6:
    brl MapStepTaken
.L7:
    bne .L3
    rep #$20
    lda.w #$FFF0
    sta.b frame_step_x
    clc
    adc.b strip_column_or_leader_test_x
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L8
    bra .L12
.L8:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L9
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L9:
    brl MapStepTaken
.L10:
    rep #$20
    lda.b spot_y
    sec
    sbc.b frame_step_y
    sta.b spot_y
    stz.b frame_step_y
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L11
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L11:
    brl MapStepTaken
.L12:
    rep #$20
    lda.b spot_y
    sec
    sbc.b frame_step_y
    sta.b spot_y
    stz.b frame_step_y
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L13
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L13:
    brl MapStepTaken

; @routine C0:8D11 MapStepDown
; WHAT IT DOES: A step down: goes, stops, or slides around a corner that is in the way.
; HOW: As a step up, with the two corners at the feet.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08D11, $C08D11)
MapStepDown:
    stz.b frame_step_y_high
    stz.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    stz.b frame_step_y
    rts
.L1:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L2
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L7
    brl MapStepTaken
.L2:
    bne .L3
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L4
.L3:
    rep #$20
    stz.b frame_step_y
    sep #$20
    rts
.L4:
    rep #$20
    lda.w #$0010
    sta.b frame_step_x
    clc
    adc.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L5
    bra .L10
.L5:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L6
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L6:
    brl MapStepTaken
.L7:
    bne .L3
    rep #$20
    lda.w #$FFF0
    sta.b frame_step_x
    clc
    adc.b strip_column_or_leader_test_x
    adc.w #$0070
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L8
    bra .L12
.L8:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L9
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L9:
    brl MapStepTaken
.L10:
    rep #$20
    lda.b spot_y
    sec
    sbc.b frame_step_y
    sta.b spot_y
    stz.b frame_step_y
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L11
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L11:
    brl MapStepTaken
.L12:
    rep #$20
    lda.b spot_y
    sec
    sbc.b frame_step_y
    sta.b spot_y
    stz.b frame_step_y
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcc .L13
    rep #$20
    stz.b frame_step_x
    sep #$20
    rts
.L13:
    brl MapStepTaken

; @routine C0:8E21 MapStepUpRight
; WHAT IT DOES: A slanting step up and right: goes whole, goes in one of the two directions, or stops.
; HOW: An object ahead stops it. Then the corner that leads is tested and the two beside it, each where the
; step would bring it. The upper left one closed: only the way right is left, if the lower right one is open.
; The lower right one closed: only the way up. Those go on as the straight steps do, with their sliding. Only
; the corner that leads closed: the leader stops.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08E21, $C08E21)
MapStepUpRight:
    lda.b #$FF
    sta.b frame_step_y_high
    stz.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L1:
    rep #$20
    jsr.w MapTestSpot
    bcs .L2
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L3
    brl MapStepTaken
.L2:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L3
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L3:
    rep #$20
    stz.b frame_step_x
    sep #$20
    brl MapStepUp
.L4:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L5
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L5:
    rep #$20
    stz.b frame_step_y
    sep #$20
    brl MapStepRight

; @routine C0:8EF1 MapStepUpLeft
; WHAT IT DOES: A slanting step up and left: goes whole, goes in one of the two directions, or stops.
; HOW: As the step up and right, with the sides changed. In one of the tests of the left side the carry of a
; subtraction is added as well, so the spot is a 16th of a pixel further right.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08EF1, $C08EF1)
MapStepUpLeft:
    lda.b #$FF
    sta.b frame_step_y_high
    sta.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L1:
    rep #$20
    jsr.w MapTestSpot
    bcs .L2
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L3
    brl MapStepTaken
.L2:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L3
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L3:
    rep #$20
    stz.b frame_step_x
    sep #$20
    brl MapStepUp
.L4:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L5
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L5:
    rep #$20
    stz.b frame_step_y
    sep #$20
    brl MapStepLeft

; @routine C0:8FC1 MapStepDownLeft
; WHAT IT DOES: A slanting step down and left: goes whole, goes in one of the two directions, or stops.
; HOW: An object ahead stops it. Then the corner that leads is tested and the two beside it. The lower right
; one closed: only the way left is left, if the upper left one is open. The upper left one closed: only the
; way down. Only the corner that leads closed: the leader stops. One test of the left side is a 16th of a
; pixel off, by a carry.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C08FC1, $C08FC1)
MapStepDownLeft:
    stz.b frame_step_y_high
    lda.b #$FF
    sta.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L1:
    rep #$20
    jsr.w MapTestSpot
    bcs .L3
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L2
    brl .L5
.L2:
    brl MapStepTaken
.L3:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L5
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L4:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L6
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L5:
    rep #$20
    stz.b frame_step_x
    sep #$20
    brl MapStepDown
.L6:
    rep #$20
    stz.b frame_step_y
    sep #$20
    brl MapStepLeft

; @routine C0:909C MapStepDownRight
; WHAT IT DOES: A slanting step down and right: goes whole, goes in one of the two directions, or stops.
; HOW: As the step down and left, with the sides changed.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C0909C, $C0909C)
MapStepDownRight:
    stz.b frame_step_y_high
    stz.b frame_step_x_high
    ldx.w leader_object
    rep #$20
    lda.w object_map_x,x
    sta.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.w object_map_y,x
    sta.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sta.b spot_y
    sep #$20
    jsr.w MapObjectBlocksStep
    bcc .L1
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L1:
    rep #$20
    jsr.w MapTestSpot
    bcs .L3
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L2
    brl .L5
.L2:
    brl MapStepTaken
.L3:
    rep #$20
    lda.b strip_column_or_leader_test_x
    sec
    sbc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    jsr.w MapTestSpot
    bcs .L4
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcs .L5
    rep #$20
    stz.b frame_step_x
    stz.b frame_step_y
    sep #$20
    rts
.L4:
    rep #$20
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$0070
    clc
    adc.b frame_step_x
    sta.b spot_x
    lda.b strip_row_or_leader_test_y
    clc
    adc.b frame_step_y
    sec
    sbc.w #$0070
    sta.b spot_y
    jsr.w MapTestSpot
    bcc .L6
    rep #$20
    stz.b frame_step_y
    stz.b frame_step_x
    sep #$20
    rts
.L5:
    rep #$20
    stz.b frame_step_x
    sep #$20
    brl MapStepDown
.L6:
    rep #$20
    stz.b frame_step_y
    sep #$20
    brl MapStepRight
