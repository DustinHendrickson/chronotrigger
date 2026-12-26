; Where the view has to stop: at the map's limits, and while the leader is away from the middle of the
; screen.

; @routine C0:99DE MapViewStepAtLimits
; WHAT IT DOES: Takes away the part of the frame's step that the view must not make.
; HOW: The whole pixels of each half of the step go to one of four tests; when the test says so, that half of
; the step is cleared. A step down that was cleared runs on into the test for a step up, with what the first
; test left in the register: an oversight that can only clear the same half once more.
; WAITS: no.
; Entry: the step. Exit: nothing.
    %at($C099DE, $C099DE)
MapViewStepAtLimits:
    lda.b frame_step_x
    beq .L2
    bmi .L1
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapViewStopsRight
    bcc .L2
    stz.b frame_step_x
    bra .L2
.L1:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapViewStopsLeft
    bcc .L2
    stz.b frame_step_x
.L2:
    lda.b frame_step_y
    beq .L4
    bmi .L3
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapViewStopsDown
    bcc .L4
    stz.b frame_step_y
.L3:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MapViewStopsUp
    bcc .L4
    stz.b frame_step_y
.L4:
    rts

; @routine C0:9A1F MapViewStopsDown
; WHAT IT DOES: Tells whether the view must not go down.
; HOW: Past the lower limit it must not. In the limit's own tile it must not go beyond the tile's end. Above
; it, it waits until the leader has come down to the middle of the screen.
; WAITS: no.
; Entry: a = the pixels to go. Exit: c = true if the view must stay; a is what the last compare had in hand.
    %at($C09A1F, $C09A1F)
MapViewStopsDown:
    sta.b layer_scratch_column
    lda.b view_bottom
    lsr a
    cmp.b scroll_limit_bottom
    bcc .L2
    bne .L1
    lda.b layer1_pixel_y
    clc
    adc.b layer_scratch_column
    cmp.b #$10
    rts
.L1:
    sec
    rts
.L2:
    lda.b #$88
    ldx.w leader_object
    cmp.w object_screen_y,x
    rts

; @routine C0:9A3D MapViewStopsUp
; WHAT IT DOES: Tells whether the view must not go up.
; HOW: Before the upper limit it must not. In the limit's own tile it must not go beyond the tile's
; beginning. Below it, it waits until the leader has come up to the middle of the screen.
; WAITS: no.
; Entry: a = the pixels to go. Exit: true if the view must stay.
    %at($C09A3D, $C09A3D)
MapViewStopsUp:
    sta.b layer_scratch_row
    lda.b view_top
    lsr a
    sta.b layer_scratch_column
    lda.b scroll_limit_top
    cmp.b layer_scratch_column
    bcc .L2
    bne .L1
    lda.b layer1_pixel_y
    sec
    sbc.b layer_scratch_row
    bpl .L3
.L1:
    sec
    rts
.L2:
    ldx.w leader_object
    lda.w object_screen_y,x
    cmp.b #$88
    rts
.L3:
    clc
    rts

; @routine C0:9A60 MapViewStopsRight
; WHAT IT DOES: Tells whether the view must not go right.
; HOW: As for down, with the right limit and the columns.
; WAITS: no.
; Entry: a = the pixels to go. Exit: true if the view must stay.
    %at($C09A60, $C09A60)
MapViewStopsRight:
    sta.b layer_scratch_column
    lda.b view_right
    lsr a
    cmp.b scroll_limit_right
    bcc .L2
    bne .L1
    lda.b layer1_pixel_x
    clc
    adc.b layer_scratch_column
    cmp.b #$10
    rts
.L1:
    sec
    rts
.L2:
    lda.b #$80
    ldx.w leader_object
    cmp.w object_screen_x,x
    rts

; @routine C0:9A7E MapViewStopsLeft
; WHAT IT DOES: Tells whether the view must not go left.
; HOW: As for up, with the left limit and the columns.
; WAITS: no.
; Entry: a = the pixels to go. Exit: true if the view must stay.
    %at($C09A7E, $C09A7E)
MapViewStopsLeft:
    sta.b layer_scratch_row
    lda.b view_left
    lsr a
    sta.b layer_scratch_column
    lda.b scroll_limit_left
    cmp.b layer_scratch_column
    bcc .L2
    bne .L1
    lda.b layer1_pixel_x
    sec
    sbc.b layer_scratch_row
    bpl .L3
.L1:
    sec
    rts
.L2:
    ldx.w leader_object
    lda.w object_screen_x,x
    cmp.b #$80
    rts
.L3:
    clc
    rts
