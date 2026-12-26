; Walking by the pad: what each way of the cross pad adds to the frame's step, for walking and for running.

; @routine C0:88EE MapWalkByPad
; WHAT IT DOES: Turns the cross pad into the leader's walking.
; HOW: The pad's four direction bits choose one of the routines below. Nothing happens while the view is
; being brought to a whole tile.
; WAITS: no.
; Entry: the pad's buttons as held now. Exit: nothing; the speeds and the frame's step are set.
    %at($C088EE, $C088EE)
MapWalkByPad:
    lda.w view_align_step
    bne .L1
    lda.w action_held_low
    and.b #$0F
    asl a
    sep #$10
    tax
    jsr.w (MapWalkByWay,x)
    rep #$10
.L1:
    rts

; @routine C0:8924 MapWalkNone
; WHAT IT DOES: Nothing: no direction is held, or two that cannot be held together.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08924, $C08924)
MapWalkNone:
    rts

; @routine C0:8925 MapWalkRight
; WHAT IT DOES: The leader walks right, or runs with the run button held.
; HOW: One or two pixels are added to the step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08925, $C08925)
MapWalkRight:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$20
    sta.b pad_speed_x
    lda.b frame_step_x
    clc
    adc.b #$20
    sta.b frame_step_x
    rts
.L1:
    lda.b #$10
    sta.b pad_speed_x
    lda.b frame_step_x
    clc
    adc.b #$10
    sta.b frame_step_x
    rts

; @routine C0:8944 MapWalkLeft
; WHAT IT DOES: The leader walks left, or runs with the run button held.
; HOW: One or two pixels are taken from the step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08944, $C08944)
MapWalkLeft:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$E0
    sta.b pad_speed_x
    lda.b frame_step_x
    sec
    sbc.b #$20
    sta.b frame_step_x
    rts
.L1:
    lda.b #$F0
    sta.b pad_speed_x
    lda.b frame_step_x
    sec
    sbc.b #$10
    sta.b frame_step_x
    rts

; @routine C0:8963 MapWalkUp
; WHAT IT DOES: The leader walks up, or runs with the run button held.
; HOW: One or two pixels are taken from the step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08963, $C08963)
MapWalkUp:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$E0
    sta.b pad_speed_y
    lda.b frame_step_y
    sec
    sbc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$F0
    sta.b pad_speed_y
    lda.b frame_step_y
    sec
    sbc.b #$10
    sta.b frame_step_y
    rts

; @routine C0:8982 MapWalkDown
; WHAT IT DOES: The leader walks down, or runs with the run button held.
; HOW: One or two pixels are added to the step.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08982, $C08982)
MapWalkDown:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$20
    sta.b pad_speed_y
    lda.b frame_step_y
    clc
    adc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$10
    sta.b pad_speed_y
    lda.b frame_step_y
    clc
    adc.b #$10
    sta.b frame_step_y
    rts

; @routine C0:89A1 MapWalkDownRight
; WHAT IT DOES: The leader walks down and right, or runs with the run button held.
; HOW: The full speed counts in both directions, so a slanting way is faster than a straight one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C089A1, $C089A1)
MapWalkDownRight:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$20
    sta.b pad_speed_x
    sta.b pad_speed_y
    lda.b frame_step_x
    clc
    adc.b #$20
    sta.b frame_step_x
    lda.b frame_step_y
    clc
    adc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$10
    sta.b pad_speed_x
    sta.b pad_speed_y
    lda.b frame_step_x
    clc
    adc.b #$10
    sta.b frame_step_x
    lda.b frame_step_y
    clc
    adc.b #$10
    sta.b frame_step_y
    rts

; @routine C0:89D2 MapWalkDownLeft
; WHAT IT DOES: The leader walks down and left, or runs with the run button held.
; HOW: The full speed counts in both directions.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C089D2, $C089D2)
MapWalkDownLeft:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$E0
    sta.b pad_speed_x
    lda.b frame_step_x
    sec
    sbc.b #$20
    sta.b frame_step_x
    lda.b #$20
    sta.b pad_speed_y
    lda.b frame_step_y
    clc
    adc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$F0
    sta.b pad_speed_x
    lda.b frame_step_x
    sec
    sbc.b #$10
    sta.b frame_step_x
    lda.b #$10
    sta.b pad_speed_y
    lda.b frame_step_y
    clc
    adc.b #$10
    sta.b frame_step_y
    rts

; @routine C0:8A07 MapWalkUpRight
; WHAT IT DOES: The leader walks up and right, or runs with the run button held.
; HOW: The full speed counts in both directions.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08A07, $C08A07)
MapWalkUpRight:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$20
    sta.b pad_speed_x
    lda.b frame_step_x
    clc
    adc.b #$20
    sta.b frame_step_x
    lda.b #$E0
    sta.b pad_speed_y
    lda.b frame_step_y
    sec
    sbc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$10
    sta.b pad_speed_x
    lda.b frame_step_x
    clc
    adc.b #$10
    sta.b frame_step_x
    lda.b #$F0
    sta.b pad_speed_y
    lda.b frame_step_y
    sec
    sbc.b #$10
    sta.b frame_step_y
    rts

; @routine C0:8A3C MapWalkUpLeft
; WHAT IT DOES: The leader walks up and left, or runs with the run button held.
; HOW: The full speed counts in both directions.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08A3C, $C08A3C)
MapWalkUpLeft:
    lda.w action_held
    bit.b #$02
    beq .L1
    lda.b #$E0
    sta.b pad_speed_x
    sta.b pad_speed_y
    lda.b frame_step_x
    sec
    sbc.b #$20
    sta.b frame_step_x
    lda.b frame_step_y
    sec
    sbc.b #$20
    sta.b frame_step_y
    rts
.L1:
    lda.b #$F0
    sta.b pad_speed_x
    sta.b pad_speed_y
    lda.b frame_step_x
    sec
    sbc.b #$10
    sta.b frame_step_x
    lda.b frame_step_y
    sec
    sbc.b #$10
    sta.b frame_step_y
    rts

; The jump table of MapWalkByPad.
    %at($C08902, $C08902)
MapWalkByWay:
    dw lo16(MapWalkNone)
    dw lo16(MapWalkRight)
    dw lo16(MapWalkLeft)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkDown)
    dw lo16(MapWalkDownRight)
    dw lo16(MapWalkDownLeft)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkUp)
    dw lo16(MapWalkUpRight)
    dw lo16(MapWalkUpLeft)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkNone)
    dw lo16(MapWalkNone)
