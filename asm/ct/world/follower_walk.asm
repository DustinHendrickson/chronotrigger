; The two followers on the world map. Each is an object that walks after the leader along the trail
; of places the leader has been, in at most two straight legs, and stops when near enough.

; @routine C2:3AE2 WorldFollowerRun
; WHAT IT DOES: A follower's object, once a frame: does what suits who has the pad now (the leader
; on foot, the Epoch, a Dactyl, or somebody getting on or off).
; HOW: Nothing when there is no such member in the party. When the means of travel or the kind of
; guidance has just changed, the state starts over at 0. The means of travel picks the handler.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C23AE2, $C23AE2)
WorldFollowerRun:
    tdc
    lda.w world_object_member_or_tiles,x
    tax
    lda.l party_members,x
    bpl .L1
    clc
    rts
.L1:
    ldx.b world_current_object
    lda.w world_travel_by
    cmp.w world_travel_by_before
    beq .L2
    stz.w world_object_state,x
.L2:
    lda.w world_guidance
    cmp.w world_guidance_before
    beq .L3
    stz.w world_object_state,x
.L3:
    lda.w world_travel_by
    asl a
    tax
    jmp.w (WorldFollowerByTravel,x)

; @routine C2:3B1B WorldFollowerOnFoot
; WHAT IT DOES: A follower on foot, behind the leader or led by a script.
; HOW: While the main loop is on its way elsewhere the follower stands. Otherwise eight handlers times
; the kind of guidance (0 the pad, 1 a script), plus the object's state, pick the handler.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23B1B, $C23B1B)
WorldFollowerOnFoot:
    lda.w world_main_state
    cmp.b #$01
    beq .L1
    cmp.b #$00
    beq .L1
    sep #$20
    ldx.b world_current_object
    lda.w world_object_way,x
    and.b #$7F
    sta.w world_object_way,x
    lda.w world_object_member_or_tiles,x
    tax
    lda.l party_members,x
    sta.b world_argument_1
    jsr.w WorldWalkerShowStanding
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.w world_guidance
    asl a
    asl a
    asl a
    sta.b world_argument_1
    ldx.b world_current_object
    lda.w world_object_state,x
    asl a
    adc.b world_argument_1
    tax
    jmp.w (WorldFollowerFootState,x)

; @routine C2:3B68 WorldFollowerNothing
; WHAT IT DOES: Nothing this frame: the follower rides along.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23B68, $C23B68)
WorldFollowerNothing:
    clc
    rts

; @routine C2:3BC2 WorldFollowerFootStart
; WHAT IT DOES: Puts a follower on the map, on foot, at the party's place.
; HOW: Sets the sprite's attributes (another set in one of the worlds), a palette and pictures of the
; follower's own, the place, no speed and the way to look, and shows the standing picture. Goes
; straight on to the waiting state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23BC2, $C23BC2)
WorldFollowerFootStart:
    sep #$20
    ldx.b world_current_object
    inc.w world_object_state,x
    ldy.w place_number
    cpy.w #$01F5
    bne .L1
    lda.b #$B0
    bra .L2
.L1:
    lda.b #$A0
.L2:
    sta.w world_object_look,x
    lda.w world_object_member_or_tiles,x
    cmp.b #$01
    bne .L3
    lda.b #$0A
    ora.w world_object_look,x
    sta.w world_object_look,x
    lda.b #$20
    sta.w world_object_tiles,x
    stz.w world_object_tiles_high,x
    bra .L4
.L3:
    lda.b #$0C
    ora.w world_object_look,x
    sta.w world_object_look,x
    lda.b #$40
    sta.w world_object_tiles,x
    stz.w world_object_tiles_high,x
.L4:
    rep #$20
    lda.w world_walker_places
    sta.w world_object_x,x
    stz.w world_object_x_fraction,x
    lda.w world_walker_places+2
    sta.w world_object_y,x
    stz.w world_object_y_fraction,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    sep #$20
    lda.w party_way
    and.b #$03
    sta.w world_object_old_way,x
    sta.w world_object_way,x
    stz.w world_object_foot_or_limit,x
    jsr.w WorldFollowerShowStanding

; @routine C2:3C39 WorldFollowerWait
; WHAT IT DOES: A follower stands and, when the leader has gone too far ahead, sets out after.
; HOW: Every 8 frames the distance is tested: 16 pixels for the first follower, 32 for the second. If
; the leader is out of that box, a place on the trail is the target, the way there is planned as
; one or two legs, and the first leg begins in the same frame. Otherwise the follower stands, and
; after 240 frames shows a waiting picture.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23C39, $C23C39)
WorldFollowerWait:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w #$0008
    bcc .L5
    lda.w world_object_member_or_tiles,x
    bit.w #$0001
    beq .L1
    jsr.w WorldFollowerNearFirst
    bcs .L4
    bra .L2
.L1:
    jsr.w WorldFollowerNearSecond
    bcs .L4
.L2:
    jsr.w WorldFollowerTargetTrail
    jsr.w WorldFollowerDistance
    jsr.w WorldFollowerPlan
    jsr.w WorldFollowerFirstLeg
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    stz.w world_object_frames,x
    stz.w world_sprite_x_or_work_word,x
    lda.w world_object_plan,x
    bit.b #$10
    beq .L3
    lda.b #$02
    sta.w world_object_state,x
    bra WorldFollowerAcross
.L3:
    lda.b #$03
    sta.w world_object_state,x
    jmp.w WorldFollowerVertical
.L4:
    rep #$20
    stz.w world_object_frames,x
.L5:
    sep #$20
    tdc
    txy
    lda.w world_object_member_or_tiles,y
    cmp.b #$02
    beq .L8
    inc.w world_idle_frames+1
    lda.w world_idle_frames+1
    cmp.b #$F0
    bcc .L7
    cmp.b #$FF
    beq .L6
    lda.b #$A3
    jsr.w WorldSetPicture
.L6:
    lda.b #$FE
    sta.w world_idle_frames+1
    bra .L11
.L7:
    tyx
    jsr.w WorldFollowerShowStanding
    bra .L11
.L8:
    inc.w world_idle_frames+2
    lda.w world_idle_frames+2
    cmp.b #$F0
    bcc .L10
    cmp.b #$FF
    beq .L9
    lda.b #$A4
    jsr.w WorldSetPicture
.L9:
    lda.b #$FE
    sta.w world_idle_frames+2
    bra .L11
.L10:
    tyx
    jsr.w WorldFollowerShowStanding
.L11:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:3CDA WorldFollowerAcross
; WHAT IT DOES: A follower walks a leg to the left or right.
; HOW: After at least 8 frames, whenever on a whole tile, the way is planned anew. Until then it
; moves on; at the end of the leg the second leg, up or down, begins if there is one, or the
; follower stands.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23CDA, $C23CDA)
WorldFollowerAcross:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w #$0008
    bcc .L1
    lda.w world_object_x,x
    and.w #$0007
    bne .L1
    sep #$20
    lda.b #$01
    sta.w world_object_state,x
    rep #$20
    jmp.w WorldFollowerWait
.L1:
    lda.w world_object_x,x
    cmp.w world_object_target_x,x
    beq .L2
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    bra .L4
.L2:
    lda.w world_object_plan,x
    and.w #$000F
    dec a
    beq .L3
    sep #$20
    sta.w world_object_plan,x
    lda.b #$03
    sta.w world_object_state,x
    rep #$20
    jsr.w WorldFollowerGoVertical
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    bra .L4
.L3:
    sep #$20
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldFollowerShowStanding
    rep #$20
.L4:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:3D3B WorldFollowerVertical
; WHAT IT DOES: A follower walks a leg up or down.
; HOW: Like the leg across, with the other coordinate; a second leg goes left or right.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23D3B, $C23D3B)
WorldFollowerVertical:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w #$0008
    bcc .L1
    lda.w world_object_y,x
    and.w #$0007
    bne .L1
    sep #$20
    lda.b #$01
    sta.w world_object_state,x
    rep #$20
    jmp.w WorldFollowerWait
.L1:
    lda.w world_object_y,x
    cmp.w world_object_target_y,x
    beq .L2
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    bra .L4
.L2:
    lda.w world_object_plan,x
    and.w #$000F
    dec a
    beq .L3
    sep #$20
    sta.w world_object_plan,x
    lda.b #$02
    sta.w world_object_state,x
    rep #$20
    jsr.w WorldFollowerGoAcross
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    bra .L4
.L3:
    sep #$20
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldFollowerShowStanding
    rep #$20
.L4:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:3D9C WorldFollowerScriptStart
; WHAT IT DOES: A script leads the follower: once it has named the follower's own script, that
; starts.
; HOW: Until an address is given nothing happens. It then becomes the object's script and runs its
; first steps at once.
; WAITS: no; asks again each frame until there is an address.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23D9C, $C23D9C)
WorldFollowerScriptStart:
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    asl a
    tay
    rep #$20
    lda.w world_walker_scripts,y
    beq .L1
    sta.w world_object_script,x
    sep #$20
    lda.b #$7F
    sta.w world_object_script_bank,x
    stz.w world_look_y_or_script_wait,x
    inc.w world_object_state,x
    jsr.w WorldRunScript
    rep #$20
.L1:
    clc
    rts

; @routine C2:3DC1 WorldFollowerScriptRun
; WHAT IT DOES: A follower's script goes on.
; HOW: Runs the script for this frame; at its end the state goes on to one that does nothing. The
; place is kept in the follower's entry of the list the party's place heads.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23DC1, $C23DC1)
WorldFollowerScriptRun:
    jsr.w WorldRunScript
    bcc .L1
    ldx.b world_current_object
    inc.w world_object_state,x
.L1:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    asl a
    asl a
    tay
    lda.w world_object_x,x
    sta.w world_walker_places,y
    lda.w world_object_y,x
    sta.w world_walker_places+2,y
    clc
    rts

; @routine C2:3DE3 WorldFollowerScriptDone
; WHAT IT DOES: The follower's script is over: nothing until the party is given back.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23DE3, $C23DE3)
WorldFollowerScriptDone:
    clc
    rts

; @routine C2:3EE1 WorldFollowerNearFirst
; WHAT IT DOES: Says whether the first follower is near enough to the leader to stay where it is.
; HOW: The party's place must be within 16 pixels on every side. Near the map's edges the box does
; not go round.
; WAITS: no.
; Entry: x: the follower's slot. Exit: carry set if near.
    %at($C23EE1, $C23EE1)
WorldFollowerNearFirst:
    lda.w world_object_y,x
    sec
    sbc.w #$0010
    sta.b world_argument_1
    lda.w world_object_y,x
    clc
    adc.w #$0011
    sta.b world_object_state
    lda.w world_object_x,x
    sec
    sbc.w #$0010
    sta.b world_sprite_x_or_work_word
    lda.w world_object_x,x
    clc
    adc.w #$0011
    sta.b world_try_y
    lda.w world_walker_places
    sta.b world_look_x
    lda.w world_walker_places+2
    sta.b world_look_y_or_script_wait
    lda.b world_look_y_or_script_wait
    cmp.b world_argument_1
    bcc .L1
    cmp.b world_object_state
    bcs .L1
    lda.b world_look_x
    cmp.b world_sprite_x_or_work_word
    bcc .L1
    cmp.b world_try_y
    bcs .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:3F27 WorldFollowerNearSecond
; WHAT IT DOES: Says whether the second follower is near enough to the leader to stay where it is.
; HOW: The party's place must be within 32 pixels on every side. Near the map's edges the box does
; not go round.
; WAITS: no.
; Entry: x: the follower's slot. Exit: carry set if near.
    %at($C23F27, $C23F27)
WorldFollowerNearSecond:
    lda.w world_object_y,x
    sec
    sbc.w #$0020
    sta.b world_argument_1
    lda.w world_object_y,x
    clc
    adc.w #$0021
    sta.b world_object_state
    lda.w world_object_x,x
    sec
    sbc.w #$0020
    sta.b world_sprite_x_or_work_word
    lda.w world_object_x,x
    clc
    adc.w #$0021
    sta.b world_try_y
    lda.w world_walker_places
    sta.b world_look_x
    lda.w world_walker_places+2
    sta.b world_look_y_or_script_wait
    lda.b world_look_y_or_script_wait
    cmp.b world_argument_1
    bcc .L1
    cmp.b world_object_state
    bcs .L1
    lda.b world_look_x
    cmp.b world_sprite_x_or_work_word
    bcc .L1
    cmp.b world_try_y
    bcs .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:3F6D WorldFollowerTargetTrail
; WHAT IT DOES: The follower's target becomes a place the leader has been.
; HOW: The newest place on the trail for the first follower, the one before it for the second.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C23F6D, $C23F6D)
WorldFollowerTargetTrail:
    lda.w world_object_member_or_tiles,x
    bit.w #$0001
    beq .L1
    lda.w world_trail_at
    dec a
    dec a
    bra .L2
.L1:
    lda.w world_trail_at
    sec
    sbc.w #$0004
.L2:
    and.w #$001F
    tay
    lda.w world_trail_x,y
    sta.w world_object_target_x,x
    lda.w world_trail_y,y
    sta.w world_object_target_y,x
    rts

; @routine C2:3FA7 WorldFollowerDistance
; WHAT IT DOES: Works out how far the follower has to go to its target, across and down.
; HOW: Target minus place, signed. The way round the map's edge is not considered.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C23FA7, $C23FA7)
WorldFollowerDistance:
    lda.w world_object_target_x,x
    sec
    sbc.w world_object_x,x
    sta.w world_object_x_distance_or_tiles,x
    lda.w world_object_target_y,x
    sec
    sbc.w world_object_y,x
    sta.w world_object_y_distance,x
    rts

; @routine C2:40E4 WorldFollowerTurn
; WHAT IT DOES: The follower looks the way it goes.
; HOW: The old way is kept beside the new one, and the sign for walking stays. The speed across comes
; before the one down. With no speed at all the original stays in a loop for ever; the legs are
; planned so that this does not happen.
; WAITS: no.
; Entry: x: the follower's slot. Exit: a: only its high byte means anything, 0.
    %at($C240E4, $C240E4)
WorldFollowerTurn:
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    sta.w world_object_old_way,x
    lda.w world_object_way,x
    and.b #$80
    sta.w world_object_way,x
    rep #$20
    lda.w world_object_x_speed,x
    beq .L2
    bpl .L1
    lda.w #$0002
    bra .L4
.L1:
    lda.w #$0003
    bra .L4
.L2:
    lda.w world_object_y_speed,x
    beq .L5
    bpl .L3
    lda.w #$0000
    bra .L4
.L3:
    lda.w #$0001
.L4:
    sep #$20
    ora.w world_object_way,x
    sta.w world_object_way,x
    rep #$20
    rts
.L5:
    bra .L5

; @routine C2:4125 WorldFollowerFirstLeg
; WHAT IT DOES: Gives the follower the speed for the first leg of its way.
; HOW: The plan says whether that goes up or down, or across.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24125, $C24125)
WorldFollowerFirstLeg:
    sep #$20
    lda.w world_object_plan,x
    bit.b #$20
    rep #$20
    bne .L1
    jsr.w WorldFollowerGoAcross
    rts
.L1:
    jsr.w WorldFollowerGoVertical
    rts

; @routine C2:4138 WorldFollowerGoAcross
; WHAT IT DOES: The follower goes left or right, one pixel a frame.
; HOW: By the sign of the distance; the other speeds are 0.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24138, $C24138)
WorldFollowerGoAcross:
    lda.w world_object_x_distance_or_tiles,x
    bpl .L1
    lda.w #$FFFF
    bra .L2
.L1:
    lda.w #$0001
.L2:
    sta.w world_object_x_speed,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_y_speed_fraction,x
    rts

; @routine C2:4152 WorldFollowerGoVertical
; WHAT IT DOES: The follower goes up or down, one pixel a frame.
; HOW: By the sign of the distance; the other speeds are 0.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24152, $C24152)
WorldFollowerGoVertical:
    lda.w world_object_y_distance,x
    bpl .L1
    lda.w #$FFFF
    bra .L2
.L1:
    lda.w #$0001
.L2:
    sta.w world_object_y_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_x_speed_fraction,x
    rts

; @routine C2:416C WorldFollowerShowStanding
; WHAT IT DOES: The follower stands: its standing picture, the way it looks.
; HOW: Takes off the sign for walking and asks for the picture of the character in the follower's
; place in the party.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C2416C, $C2416C)
WorldFollowerShowStanding:
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    sta.w world_object_way,x
    tdc
    lda.w world_object_member_or_tiles,x
    tax
    lda.l party_members,x
    sta.b world_argument_1
    jmp.w WorldWalkerShowStanding

; @routine C2:4184 WorldFollowerShowWalking
; WHAT IT DOES: The follower walks: its walking picture, if it did not walk that way already.
; HOW: The counter for the waiting picture starts over. The old way and the new one are compared,
; and the sign for walking.
; WAITS: no.
; Entry: a: only its high byte means anything, 0; x: the follower's slot. Exit: the slot.
    %at($C24184, $C24184)
WorldFollowerShowWalking:
    sep #$20
    txy
    lda.w world_object_member_or_tiles,y
    tax
    stz.w world_idle_frames,x
    tyx
    lda.w world_object_way,x
    and.b #$7F
    cmp.w world_object_old_way,x
    bne .L1
    lda.w world_object_way,x
    bmi .L2
.L1:
    lda.w world_object_way,x
    ora.b #$80
    sta.w world_object_way,x
    tdc
    lda.w world_object_member_or_tiles,x
    tax
    lda.l party_members,x
    sta.b world_argument_1
    jsr.w WorldWalkerShowWalking
.L2:
    rts

; The jump table of WorldFollowerRun.
    %at($C23B0F, $C23B0F)
WorldFollowerByTravel:
    dw lo16(WorldFollowerOnFoot)
    dw lo16(WorldFollowerNothing)
    dw lo16(WorldFollowerNothing)
    dw lo16(WorldFollowerNothing)
    dw lo16(WorldFollowerBoards)
    dw lo16(WorldFollowerLeavesCraft)

; The jump table of WorldFollowerOnFoot.
    %at($C23B58, $C23B58)
WorldFollowerFootState:
    dw lo16(WorldFollowerFootStart)
    dw lo16(WorldFollowerWait)
    dw lo16(WorldFollowerAcross)
    dw lo16(WorldFollowerVertical)
    dw lo16(WorldFollowerScriptStart)
    dw lo16(WorldFollowerScriptRun)
    dw lo16(WorldFollowerScriptDone)
    skip 2
