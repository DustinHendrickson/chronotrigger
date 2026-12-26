; The Dactyl the leader rides on the world map: standing, taking off, hovering, flying from tile to
; tile and landing; and the object that goes along with it. The Dactyls' status byte: bits 0 and 1
; count who is up, bit 5 calls the other two down, bit 6 says they are under way, bit 7 that the
; party has them.

; @routine C2:4CC5 WorldDactylRun
; WHAT IT DOES: The leader's Dactyl, once a frame.
; HOW: The object's state picks the handler: start, stand, take off, hover, fly, land.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C24CC5, $C24CC5)
WorldDactylRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldDactylState,x)

; @routine C2:4CDA WorldDactylStart
; WHAT IT DOES: Puts the leader's Dactyl on the map as it was left: standing on the ground, or
; hovering with the party up.
; HOW: The status picks the case, and with it the picture, the sprite's attributes and whether the
; drawing takes a height into account.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24CDA, $C24CDA)
WorldDactylStart:
    ldx.b world_current_object
    rep #$20
    lda.w world_dactyl_x
    sta.w world_object_x,x
    lda.w world_dactyl_y
    sta.w world_object_y,x
    stz.w world_object_x_fraction,x
    stz.w world_object_y_fraction,x
    stz.w world_object_tiles,x
    sep #$20
    lda.b #$01
    sta.w world_object_way,x
    sta.w world_object_old_way,x
    lda.w world_dactyl_status
    bit.b #$40
    bne .L1
    inc.w world_object_state,x
    lda.b #$A8
    sta.w world_object_look,x
    stz.w world_dactyl_is_up
    lda.b #$24
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.b #$03
    sta.w world_object_state,x
    lda.b #$B8
    sta.w world_object_look,x
    lda.b #$01
    sta.w world_dactyl_is_up
    ldx.w #$0001
    lda.l world_dactyl_pictures,x
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:4D37 WorldDactylStand
; WHAT IT DOES: The Dactyl stands on the ground until the party is up; then it takes off.
; HOW: The means of travel says when everybody is up. The tiles below are looked up, and it rises half
; a pixel a frame; the first step is done at once.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24D37, $C24D37)
WorldDactylStand:
    lda.w world_travel_by
    cmp.b #$03
    beq .L1
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.b #$40
    tsb.w world_dactyl_status
    ldx.b world_current_object
    inc.w world_object_state,x
    rep #$20
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    rep #$20
    lda.w #$8000
    sta.w world_object_y_speed_fraction,x
    lda.w #$FFFF
    sta.w world_object_y_speed,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_frames,x
    lda.w #$0029
    jsr.w WorldSetPicture

; @routine C2:4D79 WorldDactylTakeOff
; WHAT IT DOES: The Dactyl rises for 48 frames and then hovers.
; HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place goes
; back to the tile it hovers over, 24 pixels down, and the drawing takes the height into account
; from here on.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24D79, $C24D79)
WorldDactylTakeOff:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$08
    bne .L1
    lda.b #$B8
    sta.w world_object_look,x
.L1:
    lda.w world_object_frames,x
    cmp.b #$30
    bcs .L2
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    inc.w world_object_state,x
    lda.b #$01
    sta.w world_dactyl_is_up
    rep #$20
    clc
    lda.w world_object_y,x
    adc.w #$0018
    sta.w world_object_y,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    lda.w #$0025
    jsr.w WorldSetPicture
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,x
    sta.w party_way

; @routine C2:4DCF WorldDactylHover
; WHAT IT DOES: The Dactyl hovers over a tile and the pad is read: land, menu, picture of the world, or
; fly one way.
; HOW: Only while the main loop is in its usual state. A landing that is not possible lets the other
; buttons count. For flying, a list gives two pixels a frame for each way, and the target tile is
; worked out and looked up; where the way is closed even for flying, the Dactyl only turns. A free
; way runs on into the flying state in the same frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24DCF, $C24DCF)
WorldDactylHover:
    lda.w world_main_state
    cmp.b #$01
    bne .L7
    rep #$20
    ldx.b world_current_object
    lda.w world_pad
    beq .L7
    bit.w #$0080
    bne .L8
.L1:
    rep #$20
    ldx.b world_current_object
    lda.w world_pad
    bit.w #$0040
    beq .L2
    jmp.w .L10
.L2:
    bit.w #$0004
    beq .L3
    jmp.w .L11
.L3:
    bit.w #$0800
    beq .L4
    jmp.w .L12
.L4:
    bit.w #$0400
    beq .L5
    jmp.w .L13
.L5:
    bit.w #$0200
    beq .L6
    jmp.w .L14
.L6:
    bit.w #$0100
    beq .L7
    jmp.w .L15
.L7:
    jsr.w WorldPictureScript
    clc
    rts
.L8:
    lda.w world_object_tiles_above,x
    ora.w world_object_member_or_tiles,x
    ora.w world_object_x_distance_or_tiles,x
    and.w #$0707
    bne .L1
    jsr.w WorldTileIsMarked
    bcs .L1
    ldx.w world_dactyl_x
    stx.b world_look_x
    ldx.w world_dactyl_y
    stx.b world_look_y_or_script_wait
    ldx.w #$494E
    stx.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    jsr.w WorldEpochIsHere
    bcs .L1
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    lsr a
    lsr a
    lsr a
    sta.b world_argument_1
    lda.w world_object_y,x
    lsr a
    lsr a
    lsr a
    sta.b world_argument_2
    sep #$20
    stz.b world_object_state
    lda.b #$34
    sta.b world_object_frames
    stz.b world_sprite_x_or_work_word
    lda.b #$0E
    sta.b world_try_x
    jsl WorldWhereToBox
    lda.b world_try_y
    bne .L9
    jmp.w .L1
.L9:
    rep #$20
    ldx.b world_current_object
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    lda.w #$8000
    sta.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    clc
    lda.w world_object_y,x
    adc.w #$FFE8
    sta.w world_object_y,x
    lda.w #$0029
    jsr.w WorldSetPicture
    lda.b #$01
    sta.w world_object_way,x
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,x
    sta.w party_way
    stz.w world_dactyl_is_up
    lda.b #$20
    tsb.w world_dactyl_status
    lda.b #$05
    sta.w world_object_state,x
    jmp.w .L7
.L10:
    sep #$20
    lda.b #$05
    sta.w world_main_state
    jmp.w .L7
.L11:
    sep #$20
    lda.b #$06
    sta.w world_main_state
    jmp.w .L7
.L12:
    tdc
    bra .L16
.L13:
    lda.w #$0001
    bra .L16
.L14:
    lda.w #$0002
    bra .L16
.L15:
    lda.w #$0003
.L16:
    sta.b world_look_x
    ldy.b world_current_object
    asl a
    asl a
    tax
    lda.l world_dactyl_speeds,x
    sta.w world_object_x_speed,y
    lda.l world_dactyl_speeds+2,x
    sta.w world_object_y_speed,y
    tyx
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_y_speed_fraction,x
    lda.b world_look_x
    sep #$20
    cmp.w world_object_way,y
    beq .L17
    sta.w world_object_way,y
    tax
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,y
    sta.w party_way
    lda.l world_dactyl_pictures,x
    jsr.w WorldSetPicture
.L17:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldTargetNextTile
    jsr.w WorldTargetWrap
    lda.w world_object_target_x,x
    sta.b world_look_x
    lda.w world_object_target_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    lda.w world_object_tiles_above,x
    and.b #$03
    cmp.b #$03
    bcs .L18
    lda.w world_layer_2_x_high,x
    and.b #$03
    cmp.b #$03
    bcs .L18
    lda.w world_object_member_or_tiles,x
    and.b #$03
    cmp.b #$03
    bcs .L18
    lda.w world_layer_3_x_high,x
    and.b #$03
    cmp.b #$03
    bcc .L19
.L18:
    rep #$20
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldPictureScript
    clc
    rts
.L19:
    stz.w world_step_flag
    inc.w world_object_state,x

; @routine C2:4F7E WorldDactylFly
; WHAT IT DOES: The Dactyl flies towards the next tile, and the map scrolls along.
; HOW: Moves by the speed, scrolls the two layers across and down, and keeps the Dactyl's place. On
; the target tile it hovers again.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24F7E, $C24F7E)
WorldDactylFly:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    sep #$20
    lda.w world_object_x_speed,x
    sta.b world_argument_2
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    ldx.b world_current_object
    lda.w world_object_y_speed,x
    sta.b world_argument_2
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldScrollUpOrDown
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldScrollUpOrDown
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x_speed,x
    sta.w world_moved_x
    lda.w world_object_y_speed,x
    sta.w world_moved_y
    jsr.w WorldPictureScript
    rep #$20
    lda.w world_object_x,x
    sta.w world_dactyl_x
    lda.w world_object_y,x
    sta.w world_dactyl_y
    lda.w world_object_x,x
    cmp.w world_object_target_x,x
    bne .L1
    lda.w world_object_y,x
    cmp.w world_object_target_y,x
    bne .L1
    lda.w #$0003
    sta.w world_object_state,x
.L1:
    clc
    rts

; @routine C2:4FEB WorldDactylLand
; WHAT IT DOES: The Dactyl sinks to the ground for 49 frames and stands there.
; HOW: After 32 frames it is drawn among what stands on the ground. At the end it is no longer under
; way, the call to the other two is taken back, and it gets the picture for the ground.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24FEB, $C24FEB)
WorldDactylLand:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$20
    bne .L1
    lda.b #$A8
    sta.w world_object_look,x
.L1:
    lda.w world_object_frames,x
    cmp.b #$31
    bcs .L2
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    lda.b #$40
    trb.w world_dactyl_status
    lda.b #$20
    trb.w world_dactyl_status
    lda.b #$01
    sta.w world_object_state,x
    lda.b #$24
    jsr.w WorldSetPicture
    rep #$20
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:504B WorldDactylShadowRun
; WHAT IT DOES: The object that goes along with the leader's Dactyl, once a frame.
; HOW: The object's state picks the handler: start, go along.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C2504B, $C2504B)
WorldDactylShadowRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldDactylShadowState,x)

; @routine C2:5058 WorldDactylShadowStart
; WHAT IT DOES: Sets the object up that goes along with the leader's Dactyl.
; HOW: Sets the sprite's attributes and goes straight on to the next state.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C25058, $C25058)
WorldDactylShadowStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    stz.w world_object_tiles,x
    stz.w world_object_tiles_high,x

; @routine C2:5068 WorldDactylShadowFollow
; WHAT IT DOES: The object stays with the leader's Dactyl: 24 pixels above it with one picture while it
; is on the ground, 24 pixels below it with another while it is in the air.
; HOW: The sign that the Dactyl is up picks a pair from a list: how far down, and the picture.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C25068, $C25068)
WorldDactylShadowFollow:
    ldy.b world_current_object
    lda.w world_dactyl_is_up
    asl a
    asl a
    tax
    rep #$20
    clc
    lda.l world_dactyl_shadow_places,x
    adc.w world_dactyl_y
    sta.w world_object_y,y
    lda.w world_dactyl_x
    sta.w world_object_x,y
    lda.l world_dactyl_shadow_places+2,x
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
    clc
    rts

; The jump table of WorldDactylRun.
    %at($C24CCE, $C24CCE)
WorldDactylState:
    dw lo16(WorldDactylStart)
    dw lo16(WorldDactylStand)
    dw lo16(WorldDactylTakeOff)
    dw lo16(WorldDactylHover)
    dw lo16(WorldDactylFly)
    dw lo16(WorldDactylLand)

; The jump table of WorldDactylShadowRun.
    %at($C25054, $C25054)
WorldDactylShadowState:
    dw lo16(WorldDactylShadowStart)
    dw lo16(WorldDactylShadowFollow)
