; The Epoch's second object on the world map, which goes along with it on the ground and in the
; air, and the watch for a place under the Epoch that can be visited from the air.

; @routine C2:495E WorldEpochShadowRun
; WHAT IT DOES: The object that goes along with the Epoch, once a frame.
; HOW: The object's state picks the handler: start, go along.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry set: the object ends.
    %at($C2495E, $C2495E)
WorldEpochShadowRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEpochShadowState,x)

; @routine C2:496B WorldEpochShadowStart
; WHAT IT DOES: Sets the object up that goes along with the Epoch, or ends it at once where the Epoch
; is not in this world.
; HOW: The world's number is compared with the one the Epoch was left in. Goes straight on to the
; next state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry set: the object ends.
    %at($C2496B, $C2496B)
WorldEpochShadowStart:
    rep #$20
    lda.w place_number
    and.w #$01FF
    cmp.w world_of_epoch
    sep #$20
    beq .L1
    sec
    rts
.L1:
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    stz.w world_object_tiles,x
    stz.w world_object_tiles_high,x

; @routine C2:498C WorldEpochShadowFollow
; WHAT IT DOES: The object stays with the Epoch: 24 pixels below it with one picture while it is in
; the air, 24 pixels above it with another while it is on the ground or has no wings.
; HOW: The Epoch's place and the sign that it is up in the air are read each frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2498C, $C2498C)
WorldEpochShadowFollow:
    ldx.b world_current_object
    lda.w world_epoch_status
    bit.b #$20
    beq .L1
    lda.w world_epoch_is_up
    bne .L2
.L1:
    lda.b #$4E
    jsr.w WorldSetPicture
    rep #$20
    lda.w world_epoch_x
    sta.w world_object_x,x
    clc
    lda.w world_epoch_y
    adc.w #$FFE8
    sta.w world_object_y,x
    bra .L3
.L2:
    lda.b #$1F
    jsr.w WorldSetPicture
    rep #$20
    lda.w world_epoch_x
    sta.w world_object_x,x
    clc
    lda.w world_epoch_y
    adc.w #$0018
    sta.w world_object_y,x
.L3:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:49CF WorldEpochPlaceWatch
; WHAT IT DOES: Watches whether the Epoch, with the party in it, is over the one place that can be
; visited from the air. If so, the place's name comes up and the button for landing leads there.
; HOW: The boxes of the Epoch and of the place, 8 pixels to all sides, are tested against each other
; each frame. The sign in the Epoch's status, the name's number and the sign that a marked place is
; near go on and off together.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C249CF, $C249CF)
WorldEpochPlaceWatch:
    lda.w world_travel_by
    cmp.b #$02
    bne .L2
    lda.w world_epoch_status
    bit.b #$10
    bne .L2
    ldx.w world_epoch_x
    stx.b world_look_x
    ldx.w world_epoch_y
    stx.b world_look_y_or_script_wait
    ldx.w #$4946
    stx.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    ldx.w world_air_place_x
    stx.b world_other_x
    ldx.w world_air_place_y
    stx.b world_other_y_or_animation_wait
    ldx.w #$4956
    stx.b world_tile_kinds_pointer
    lda.b #$C2
    sta.b world_tile_kinds_bank
    jsr.w WorldThingsTouch
    sep #$20
    bcc .L1
    lda.b #$08
    tsb.w world_epoch_status
    lda.b #$4C
    sta.w world_place_name
    lda.b #$02
    tsb.w world_place_signs
    clc
    rts
.L1:
    lda.b #$08
    trb.w world_epoch_status
    stz.w world_place_name
    lda.b #$02
    trb.w world_place_signs
.L2:
    clc
    rts

; The jump table of WorldEpochShadowRun.
    %at($C24967, $C24967)
WorldEpochShadowState:
    dw lo16(WorldEpochShadowStart)
    dw lo16(WorldEpochShadowFollow)
