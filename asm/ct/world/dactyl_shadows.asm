; The objects that go along with the two Dactyls of the followers on the world map, one each: above
; them on the ground, below them in the air.

; @routine C2:5494 WorldWingShadowRun
; WHAT IT DOES: The object that goes along with a follower's Dactyl, once a frame.
; HOW: The object's state picks the handler: start, wait on the ground, take off, go along, sink.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C25494, $C25494)
WorldWingShadowRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldWingShadowState,x)

; @routine C2:54A7 WorldWingShadowStart
; WHAT IT DOES: Puts the object on the map: 48 pixels below its Dactyl if that is in the air, else 24
; pixels above the leader's Dactyl, where all three stand.
; HOW: The Dactyls' status picks the case, and with it the picture. On the ground it goes straight on
; to the waiting state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C254A7, $C254A7)
WorldWingShadowStart:
    ldx.b world_current_object
    lda.b #$B0
    sta.w world_object_look,x
    lda.w world_dactyl_status
    bit.b #$40
    beq .L3
    lda.b #$03
    sta.w world_object_state,x
    lda.b #$1F
    jsr.w WorldSetPicture
    rep #$20
    lda.w world_object_member_or_tiles,x
    cmp.w #$0001
    bne .L1
    lda.w world_first_wing_x
    sta.w world_object_x,x
    clc
    lda.w world_first_wing_y
    adc.w #$0030
    sta.w world_object_y,x
    bra .L2
.L1:
    lda.w world_second_wing_x
    sta.w world_object_x,x
    clc
    lda.w world_second_wing_y
    adc.w #$0030
    sta.w world_object_y,x
.L2:
    stz.w world_object_tiles,x
    clc
    rts
.L3:
    inc.w world_object_state,x
    rep #$20
    lda.w world_dactyl_x
    sta.w world_object_x,x
    clc
    lda.w world_dactyl_y
    adc.w #$FFE8
    sta.w world_object_y,x
    stz.w world_object_tiles,x
    lda.w #$004E
    jsr.w WorldSetPicture

; @routine C2:550E WorldWingShadowStand
; WHAT IT DOES: The object waits on the ground until the party is up on the Dactyls; then it sets out
; with its own.
; HOW: The means of travel says when everybody is up. It goes half a pixel a frame to the right with
; the first and to the left with the second, and half a pixel up; the first step is done at once.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2550E, $C2550E)
WorldWingShadowStand:
    lda.w world_travel_by
    cmp.b #$03
    beq .L1
    clc
    rts
.L1:
    ldx.b world_current_object
    inc.w world_object_state,x
    stz.w world_object_frames,x
    lda.w world_object_member_or_tiles,x
    cmp.b #$01
    rep #$20
    bne .L2
    tdc
    bra .L3
.L2:
    lda.w #$FFFF
.L3:
    sta.w world_object_x_speed,x
    lda.w #$8000
    sta.w world_object_x_speed_fraction,x
    sta.w world_object_y_speed_fraction,x
    lda.w #$FFFF
    sta.w world_object_y_speed,x
    sep #$20

; @routine C2:5542 WorldWingShadowTakeOff
; WHAT IT DOES: The object goes along with its rising Dactyl for 48 frames.
; HOW: Moves by the speed. When the Dactyl is up, the object is put 48 pixels down and gets its picture
; for the air, and goes straight on to the next state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25542, $C25542)
WorldWingShadowTakeOff:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$30
    bcs .L1
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    inc.w world_object_state,x
    rep #$20
    clc
    lda.w world_object_y,x
    adc.w #$0030
    sta.w world_object_y,x
    lda.w #$001F
    jsr.w WorldSetPicture

; @routine C2:556D WorldWingShadowFollow
; WHAT IT DOES: The object stays 24 pixels below its Dactyl in the air. When the Dactyls are called
; down, it leaves for the ground: 24 pixels above the leader's Dactyl.
; HOW: The place its Dactyl noted is read each frame and brought back onto the map. For coming down,
; the speed is what gets there in 48 frames.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2556D, $C2556D)
WorldWingShadowFollow:
    ldx.b world_current_object
    lda.w world_dactyl_status
    bit.b #$20
    beq .L1
    lda.b #$04
    sta.w world_object_state,x
    stz.w world_object_frames,x
    rep #$20
    lda.w world_dactyl_x
    sta.w world_object_target_x,x
    clc
    lda.w world_dactyl_y
    adc.w #$FFE8
    sta.w world_object_target_y,x
    clc
    lda.w world_object_y,x
    adc.w #$FFD0
    sta.w world_object_y,x
    jsr.w WorldObjectSpeedFor48Frames
    lda.b #$4E
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.w world_object_member_or_tiles,x
    cmp.b #$01
    rep #$20
    bne .L2
    lda.w world_first_wing_x
    ldy.w world_first_wing_y
    bra .L3
.L2:
    lda.w world_second_wing_x
    ldy.w world_second_wing_y
.L3:
    sta.w world_object_x,x
    tya
    clc
    adc.w #$0018
    sta.w world_object_y,x
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:55D1 WorldWingShadowSink
; WHAT IT DOES: The object goes to its place on the ground for 49 frames, and waits there.
; HOW: Moves by the speed set before, which is then taken off.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C255D1, $C255D1)
WorldWingShadowSink:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$31
    bcs .L1
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.b #$01
    sta.w world_object_state,x
    rep #$20
    stz.w world_object_x_fraction,x
    stz.w world_object_y_fraction,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    jsr.w WorldPictureScript
    clc
    rts

; The jump table of WorldWingShadowRun.
    %at($C2549D, $C2549D)
WorldWingShadowState:
    dw lo16(WorldWingShadowStart)
    dw lo16(WorldWingShadowStand)
    dw lo16(WorldWingShadowTakeOff)
    dw lo16(WorldWingShadowFollow)
    dw lo16(WorldWingShadowSink)
