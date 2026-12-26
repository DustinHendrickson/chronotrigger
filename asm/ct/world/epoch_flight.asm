; The Epoch on the world map: standing, taking off, hovering, flying from tile to tile and coming
; down. The Epoch is an object with a slot of its own; its state picks what is done each frame.
; Its status byte: bits 0 and 1 count who is aboard, bit 2 says a visit has been asked for, bit 3
; that there is a place to visit under it, bit 4 that it travels through time, bit 5 that it can
; fly, bit 6 that it is under way, bit 7 that it is in the world at all.

; @routine C2:42DD WorldEpochRun
; WHAT IT DOES: The Epoch's object, once a frame.
; HOW: The object's state picks the handler: start, stand, take off, hover, fly, land, go through
; time, arrive, wait for the party to get off.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C242DD, $C242DD)
WorldEpochRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEpochState,x)

; @routine C2:42F8 WorldEpochStart
; WHAT IT DOES: Puts the Epoch on the map as it was left: standing on the ground, hovering with the
; party aboard, or arriving from another time.
; HOW: The status picks the case. On the ground it has a picture with or without wings. In the air
; it looks the party's way and the tiles below are looked up. On arrival the sound program gets
; an order and a script of the world's own code bank leads the Epoch in.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C242F8, $C242F8)
WorldEpochStart:
    ldx.b world_current_object
    rep #$20
    lda.w world_epoch_x
    sta.w world_object_x,x
    lda.w world_epoch_y
    sta.w world_object_y,x
    stz.w world_object_x_fraction,x
    stz.w world_object_y_fraction,x
    stz.w world_object_tiles,x
    sep #$20
    lda.w world_epoch_status
    bit.b #$40
    bne .L3
    inc.w world_object_state,x
    lda.b #$A0
    sta.w world_object_look,x
    lda.b #$01
    sta.w world_object_way,x
    sta.w world_object_old_way,x
    stz.w world_epoch_is_up
    lda.w world_epoch_status
    bit.b #$20
    bne .L1
    lda.b #$2D
    jsr.w WorldSetPicture
    bra .L2
.L1:
    lda.b #$18
    jsr.w WorldSetPicture
.L2:
    jsr.w WorldPictureScript
    clc
    rts
.L3:
    lda.w world_epoch_status
    bit.b #$10
    bne .L4
    lda.b #$03
    sta.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    lda.w party_way
    and.b #$03
    sta.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$01
    sta.w world_epoch_is_up
    lda.b #$0C
    trb.w world_epoch_status
    jsr.w WorldEpochShowWay
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTilesBelowPlace
    jsr.w WorldPictureScript
    clc
    rts
.L4:
    lda.b #$86
    sta.w world_sound_order
    stz.w world_sound_order_song
    stz.w world_sound_order_volume
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    lda.b #$07
    sta.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    lda.w party_way
    and.b #$03
    sta.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$0C
    trb.w world_epoch_status
    lda.b #$01
    sta.w world_epoch_is_up
    rep #$20
    lda.w #$4B8C
    sta.w world_object_script,x
    sep #$20
    lda.b #$C2
    sta.w world_object_script_bank,x
    stz.w world_look_y_or_script_wait,x
    clc
    rts

; @routine C2:43CB WorldEpochStand
; WHAT IT DOES: The Epoch stands on the ground until the party is aboard. Then it takes off, or, if it
; cannot fly yet, goes to the screen for travelling through time.
; HOW: The means of travel says when everybody is in. For taking off, the Epoch's music starts, the
; tiles below are looked up, and it rises half a pixel a frame for 48 frames; the first is done at
; once.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C243CB, $C243CB)
WorldEpochStand:
    lda.w world_travel_by
    cmp.b #$02
    beq .L1
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.b #$40
    tsb.w world_epoch_status
    ldx.b world_current_object
    lda.w world_epoch_status
    bit.b #$20
    bne .L2
    lda.b #$10
    tsb.w world_epoch_status
    lda.b #$08
    sta.w world_main_state
    ldx.b world_current_object
    lda.b #$06
    sta.w world_object_state,x
    ldy.w #$0000
    sty.w world_chosen_time
    jmp.w WorldEpochDrawOnly
.L2:
    ldx.b world_current_object
    inc.w world_object_state,x
    jsr.w WorldEpochMusic
    rep #$20
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTilesBelowPlace
    rep #$20
    lda.w #$8000
    sta.w world_object_y_speed_fraction,x
    lda.w #$FFFF
    sta.w world_object_y_speed,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_frames,x
    sep #$20
    lda.b #$30
    sta.w world_object_foot_or_limit,x
    lda.b #$19
    jsr.w WorldSetPicture

; @routine C2:443C WorldEpochTakeOff
; WHAT IT DOES: The Epoch rises and then hovers. At one point of the story it does not get that far:
; a scene starts instead.
; HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place
; goes back to the tile it hovers over, 24 pixels down, and the drawing takes the height into
; account from here on. At the story's one point, a script of the world's own code bank starts,
; once, and the main loop waits for it.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2443C, $C2443C)
WorldEpochTakeOff:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$08
    bne .L1
    lda.b #$B0
    sta.w world_object_look,x
.L1:
    lda.w world_object_frames,x
    cmp.w world_object_foot_or_limit,x
    bcs .L2
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    sep #$20
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    lda.w world_story_point
    cmp.b #$D3
    bne .L4
    lda.w world_main_state
    cmp.b #$01
    bne .L3
    lda.b #$07
    sta.w world_main_state
    lda.b #$C2
    ldx.w #$4A9B
    jsr.w WorldStartScript
    jsr.w WorldPictureScript
.L3:
    clc
    rts
.L4:
    inc.w world_object_state,x
    jsr.w WorldEpochShowWay
    jsr.w WorldEpochMusic
    lda.b #$01
    sta.w world_epoch_is_up
    rep #$20
    clc
    lda.w #$0018
    adc.w world_object_y,x
    sta.w world_object_y,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    sep #$20
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,x
    sta.w party_way

; @routine C2:44B7 WorldEpochHover
; WHAT IT DOES: The Epoch hovers over a tile and the pad is read.
; HOW: Only while the main loop is in its usual state. The button for landing is looked at first;
; the rest is the orders' business.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C244B7, $C244B7)
WorldEpochHover:
    lda.w world_main_state
    cmp.b #$01
    bne WorldEpochDrawOnly
    rep #$20
    ldx.b world_current_object
    lda.w world_pad
    beq WorldEpochDrawOnly
    bit.w #$0080
    bne WorldEpochLandOrVisit

; @routine C2:44CC WorldEpochOrders
; WHAT IT DOES: Does what the pad asks of the hovering Epoch: travel through time, the menu, the
; picture of the world, or flying one way.
; HOW: One button after the other is tested; the first that is held counts.
; The code would crash with an 8-bit accumulator. A landing that is refused because Dactyls stand
; there seems to come here that way, but the test it comes from always leaves 16 bits then.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C244CC, $C244CC)
WorldEpochOrders:
    ldx.b world_current_object
    lda.w world_pad
    bit.w #$0001
    beq .L1
    jmp.w WorldEpochAskTimeTravel
.L1:
    bit.w #$0040
    beq .L2
    jmp.w WorldEpochAskMenu
.L2:
    bit.w #$0004
    beq .L3
    jmp.w WorldEpochAskWorldPicture
.L3:
    bit.w #$0800
    beq .L4
    jmp.w WorldEpochFlyUp
.L4:
    bit.w #$0400
    beq .L5
    jmp.w WorldEpochFlyDown
.L5:
    bit.w #$0200
    beq .L6
    jmp.w WorldEpochFlyLeft
.L6:
    bit.w #$0100
    beq WorldEpochDrawOnly
    jmp.w WorldEpochFlyRight

; @routine C2:4509 WorldEpochDrawOnly
; WHAT IT DOES: The Epoch's picture goes on; nothing else happens this frame.
; HOW: Runs the object's animation.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24509, $C24509)
WorldEpochDrawOnly:
    sep #$20
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:4510 WorldEpochLandOrVisit
; WHAT IT DOES: The Epoch lands, or, over a place that can be visited from the air, the party goes
; there.
; HOW: Over such a place a script of the world's own code bank starts, once. Landing needs six tiles
; that nothing marks as closed, no Dactyls there, and a last test of the world's helpers to pass;
; otherwise the other buttons are looked at. The Epoch then sinks from 24 pixels up, half a pixel a
; frame for 49 frames, looking down, and the world's music comes back.
; WAITS: no.
; Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
    %at($C24510, $C24510)
WorldEpochLandOrVisit:
    sep #$20
    lda.w world_epoch_status
    bit.b #$08
    beq .L1
    bit.b #$04
    bne WorldEpochDrawOnly
    lda.b #$07
    sta.w world_main_state
    lda.b #$04
    tsb.w world_epoch_status
    lda.b #$C2
    ldx.w #$4C8F
    jsr.w WorldStartScript
    bra WorldEpochDrawOnly
.L1:
    rep #$20
    lda.w world_object_tiles_above,x
    ora.w world_object_member_or_tiles,x
    ora.w world_object_x_distance_or_tiles,x
    and.w #$0707
    bne WorldEpochOrders
    sep #$20
    ldx.w world_epoch_x
    stx.b world_look_x
    ldx.w world_epoch_y
    stx.b world_look_y_or_script_wait
    ldx.w #$4946
    stx.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    jsr.w WorldDactylsAreHere
    bcc .L2
    jmp.w WorldEpochOrders
.L2:
    jsl WorldEpochMayNotLand
    rep #$20
    bcc .L3
    jmp.w WorldEpochOrders
.L3:
    ldx.b world_current_object
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    lda.w #$8000
    sta.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    clc
    lda.w #$FFE8
    adc.w world_object_y,x
    sta.w world_object_y,x
    sep #$20
    lda.b #$01
    sta.w world_object_way,x
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,x
    sta.w party_way
    lda.b #$31
    sta.w world_object_foot_or_limit,x
    lda.b #$1A
    jsr.w WorldSetPicture
    stz.w world_epoch_is_up
    jsr.w WorldOrderPictureSong
    ldx.b world_current_object
    lda.b #$05
    sta.w world_object_state,x
    jmp.w WorldEpochDrawOnly

; @routine C2:45B3 WorldEpochAskWorldPicture
; WHAT IT DOES: The picture of the whole world is asked for from the Epoch.
; HOW: Sets the main loop's state.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C245B3, $C245B3)
WorldEpochAskWorldPicture:
    sep #$20
    lda.b #$06
    sta.w world_main_state
    jmp.w WorldEpochDrawOnly

; @routine C2:45BD WorldEpochAskMenu
; WHAT IT DOES: The menu is asked for from the Epoch.
; HOW: Sets the main loop's state.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C245BD, $C245BD)
WorldEpochAskMenu:
    sep #$20
    lda.b #$05
    sta.w world_main_state
    jmp.w WorldEpochDrawOnly

; @routine C2:45C7 WorldEpochAskTimeTravel
; WHAT IT DOES: The screen for travelling through time is asked for from the Epoch.
; HOW: Marks the Epoch as travelling, with no world chosen yet, and sets the main loop's state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C245C7, $C245C7)
WorldEpochAskTimeTravel:
    sep #$20
    lda.b #$10
    tsb.w world_epoch_status
    lda.b #$08
    sta.w world_main_state
    ldx.b world_current_object
    lda.b #$06
    sta.w world_object_state,x
    ldy.w #$0000
    sty.w world_chosen_time
    jmp.w WorldEpochDrawOnly

; @routine C2:45E3 WorldEpochFlyUp
; WHAT IT DOES: The Epoch flies up the map.
; HOW: Turns it and sets out.
; WAITS: no.
; Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
    %at($C245E3, $C245E3)
WorldEpochFlyUp:
    sep #$20
    lda.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$00
    sta.w world_object_way,x
    bra WorldEpochSetOut

; @routine C2:45F2 WorldEpochFlyDown
; WHAT IT DOES: The Epoch flies down the map.
; HOW: Turns it and sets out.
; WAITS: no.
; Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
    %at($C245F2, $C245F2)
WorldEpochFlyDown:
    sep #$20
    lda.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$01
    sta.w world_object_way,x
    bra WorldEpochSetOut

; @routine C2:4601 WorldEpochFlyLeft
; WHAT IT DOES: The Epoch flies to the left.
; HOW: Turns it and sets out.
; WAITS: no.
; Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
    %at($C24601, $C24601)
WorldEpochFlyLeft:
    sep #$20
    lda.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$02
    sta.w world_object_way,x
    bra WorldEpochSetOut

; @routine C2:4610 WorldEpochFlyRight
; WHAT IT DOES: The Epoch flies to the right.
; HOW: Turns it and sets out.
; WAITS: no.
; Entry: x: the Epoch's slot. Exit: carry clear: the object stays.
    %at($C24610, $C24610)
WorldEpochFlyRight:
    sep #$20
    lda.w world_object_way,x
    sta.w world_object_old_way,x
    lda.b #$03
    sta.w world_object_way,x

; @routine C2:461D WorldEpochSetOut
; WHAT IT DOES: The Epoch sets out for the next tile the way it looks.
; HOW: A list gives two pixels a frame for each of the four ways. If it has turned, it gets the
; picture for that way and the party looks along. The target tile is worked out and the tiles there
; are looked up for a later landing. The first step is done at once.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2461D, $C2461D)
WorldEpochSetOut:
    ldy.b world_current_object
    tdc
    lda.w world_object_way,y
    asl a
    asl a
    tax
    rep #$20
    lda.l world_epoch_speeds,x
    sta.w world_object_x_speed,y
    lda.l world_epoch_speeds+2,x
    sta.w world_object_y_speed,y
    tdc
    sta.w world_object_x_speed_fraction,y
    sta.w world_object_y_speed_fraction,y
    sep #$20
    lda.w world_object_way,y
    cmp.w world_object_old_way,y
    beq .L1
    lda.w party_way
    and.b #$FC
    ora.w world_object_way,y
    sta.w party_way
    jsr.w WorldEpochShowWay
.L1:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldTargetNextTile
    jsr.w WorldTargetWrap
    lda.w world_object_target_x,x
    sta.b world_look_x
    lda.w world_object_target_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTilesBelowPlace
    stz.w world_step_flag
    inc.w world_object_state,x

; @routine C2:4675 WorldEpochFly
; WHAT IT DOES: The Epoch flies towards the next tile, and the map scrolls along.
; HOW: Moves by the speed, scrolls the two layers across and down, and keeps the Epoch's place. On the
; target tile it hovers again.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24675, $C24675)
WorldEpochFly:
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
    sta.w world_epoch_x
    lda.w world_object_y,x
    sta.w world_epoch_y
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

; @routine C2:46E2 WorldEpochLand
; WHAT IT DOES: The Epoch sinks to the ground and stands there.
; HOW: After 32 frames it is drawn among what stands on the ground. When its frames are over it is no
; longer under way, gets the picture for the ground, and its object starts over.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C246E2, $C246E2)
WorldEpochLand:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$20
    bne .L1
    lda.b #$A0
    sta.w world_object_look,x
.L1:
    lda.w world_object_frames,x
    cmp.w world_object_foot_or_limit,x
    bcs .L2
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    lda.b #$40
    trb.w world_epoch_status
    stz.w world_object_state,x
    lda.b #$18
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

; The jump table of WorldEpochRun.
    %at($C242E6, $C242E6)
WorldEpochState:
    dw lo16(WorldEpochStart)
    dw lo16(WorldEpochStand)
    dw lo16(WorldEpochTakeOff)
    dw lo16(WorldEpochHover)
    dw lo16(WorldEpochFly)
    dw lo16(WorldEpochLand)
    dw lo16(WorldEpochLeaveInTime)
    dw lo16(WorldEpochFollowScript)
    dw lo16(WorldEpochWaitExit)
