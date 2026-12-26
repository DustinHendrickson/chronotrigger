; The two Dactyls that carry the followers on the world map. In the air they keep their places
; beside the leader's Dactyl, a new course every four frames; on the ground they stand with it.

; @routine C2:5097 WorldWingDactylRun
; WHAT IT DOES: A follower's Dactyl, once a frame.
; HOW: The object's state picks the handler: start, stand, take off, take a new course, fly it, land.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C25097, $C25097)
WorldWingDactylRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldWingDactylState,x)

; @routine C2:50AC WorldWingDactylStart
; WHAT IT DOES: Puts a follower's Dactyl on the map as it was left: standing with the leader's, or in
; the air beside it.
; HOW: Both cases start at the leader's Dactyl. Each of the two has a palette of its own. In the air
; the way it looked is set to one that never is, so that the picture is chosen, and its place is
; noted for the object that goes along with it.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C250AC, $C250AC)
WorldWingDactylStart:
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
    lda.w world_object_member_or_tiles,x
    cmp.b #$01
    bne .L1
    lda.b #$AA
    bra .L2
.L1:
    lda.b #$AC
.L2:
    sta.w world_object_look,x
    lda.w world_dactyl_status
    bit.b #$40
    bne .L3
    inc.w world_object_state,x
    lda.b #$24
    jsr.w WorldSetPicture
    clc
    rts
.L3:
    lda.b #$03
    sta.w world_object_state,x
    lda.w world_object_look,x
    ora.b #$30
    sta.w world_object_look,x
    lda.b #$FF
    sta.w world_object_old_way,x
    tdc
    jsr.w WorldWingDactylShowWay
    rep #$20
    jsr.w WorldWingDactylNotePlace
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:5110 WorldWingDactylStand
; WHAT IT DOES: A follower's Dactyl stands until the party is up; then it takes off.
; HOW: The means of travel says when everybody is up. The first moves half a pixel a frame to the
; right and the second to the left, both one pixel up; each gets its picture, and the first step is
; done at once.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25110, $C25110)
WorldWingDactylStand:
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
    ldy.w #$006F
    bra .L3
.L2:
    lda.w #$FFFF
    ldy.w #$0074
.L3:
    sta.w world_object_x_speed,x
    lda.w #$8000
    sta.w world_object_x_speed_fraction,x
    lda.w #$FFFF
    sta.w world_object_y_speed,x
    stz.w world_object_y_speed_fraction,x
    tya
    jsr.w WorldSetPicture

; @routine C2:514C WorldWingDactylTakeOff
; WHAT IT DOES: A follower's Dactyl rises for 48 frames and then takes its place beside the leader's.
; HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place goes
; down by 24 pixels, as the drawing takes the height into account from here on, and its picture is
; chosen anew.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2514C, $C2514C)
WorldWingDactylTakeOff:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$08
    bne .L1
    lda.w world_object_look,x
    ora.b #$30
    sta.w world_object_look,x
.L1:
    lda.w world_object_frames,x
    cmp.b #$30
    bcs .L2
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldWingDactylNotePlace
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    inc.w world_object_state,x
    lda.w world_object_look,x
    ora.b #$30
    sta.w world_object_look,x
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
    sep #$20
    tdc
    lda.b #$FF
    sta.w world_object_old_way,x
    jsr.w WorldWingDactylShowWay

; @routine C2:51A5 WorldWingDactylHead
; WHAT IT DOES: A follower's Dactyl takes a new course: to its place beside the leader's, or, when the
; leader comes down, to the ground beside it.
; HOW: Coming down, the leader's Dactyl is the target, the speed is what gets there in 48 frames, and
; it looks down. In the air the target is the place beside the leader's Dactyl; the angle there
; gives a speed and a way to look, and on the spot it stands still in the air, looking the party's
; way. The course is flown at once.
; Coming down, the way it looked is taken from a place in scratch memory and not from the object:
; the original forgets the slot there. Nothing reads it before it is written again.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C251A5, $C251A5)
WorldWingDactylHead:
    lda.w world_dactyl_status
    bit.b #$20
    beq .L3
    ldx.b world_current_object
    lda.b #$05
    sta.w world_object_state,x
    stz.w world_object_frames,x
    stz.w world_object_tiles_above,x
    rep #$20
    clc
    lda.w world_object_y,x
    adc.w #$FFE8
    sta.w world_object_y,x
    jsr.w WorldWingDactylTargetLeader
    jsr.w WorldObjectSpeedFor48Frames
    ldx.b world_current_object
    lda.w world_object_way
    sta.w world_object_old_way,x
    lda.b #$01
    sta.w world_object_way,x
    lda.w world_object_member_or_tiles,x
    cmp.b #$01
    bne .L1
    lda.b #$6F
    bra .L2
.L1:
    lda.b #$74
.L2:
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
    clc
    rts
.L3:
    tdc
    jsr.w WorldWingDactylTarget
    jsr.w WorldWingDactylCourse
    bcc .L4
    jsr.w WorldWingDactylLookAlong
    bra .L5
.L4:
    rep #$20
    ldx.b world_current_object
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    sep #$20
    tdc
    lda.w world_object_way,x
    sta.w world_object_old_way,x
    lda.w party_way
    and.b #$03
    sta.w world_object_way,x
.L5:
    jsr.w WorldWingDactylShowWay
    ldx.b world_current_object
    inc.w world_object_state,x
    stz.w world_object_frames,x

; @routine C2:5227 WorldWingDactylFly
; WHAT IT DOES: A follower's Dactyl flies its course for four frames, then takes a new one.
; HOW: The speed is held down so that it does not fly past its target. Its place is noted for the
; object that goes along with it.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25227, $C25227)
WorldWingDactylFly:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$04
    bcs .L1
    rep #$20
    jsr.w WorldWingDactylHoldSpeed
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldWingDactylNotePlace
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    dec.w world_object_state,x
    jmp.w WorldWingDactylHead

; @routine C2:5249 WorldWingDactylLand
; WHAT IT DOES: A follower's Dactyl comes down beside the leader's for 49 frames, and stands.
; HOW: Moves by the speed set before. At the end it is drawn among what stands on the ground.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25249, $C25249)
WorldWingDactylLand:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$31
    bcs .L1
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldWingDactylNotePlace
    jsr.w WorldPictureScript
    clc
    rts
.L1:
    lda.b #$01
    sta.w world_object_state,x
    lda.w world_object_look,x
    and.b #$CF
    ora.b #$20
    sta.w world_object_look,x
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

; @routine C2:528A WorldWingDactylHoldSpeed
; WHAT IT DOES: Keeps a follower's Dactyl from flying past its target.
; HOW: For each coordinate, a speed larger than the distance left becomes that distance, with the
; speed's sign. The way round the map's edge is taken when it is shorter. For x the original
; reckons with half the map's width, 768 pixels, but takes 1024 for the whole, which is 1536.
; WAITS: no.
; Entry: x: the Dactyl's slot. Exit: nothing.
    %at($C2528A, $C2528A)
WorldWingDactylHoldSpeed:
    stz.b world_look_y_or_script_wait
    lda.w world_object_x_speed,x
    bpl .L1
    inc.b world_look_y_or_script_wait
    clc
    lda.w world_object_x_speed_fraction,x
    eor.w #$FFFF
    adc.w #$0001
    lda.w world_object_x_speed,x
    eor.w #$FFFF
    adc.w #$0000
.L1:
    sta.b world_look_x
    sec
    lda.w world_object_target_x,x
    sbc.w world_object_x,x
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.w #$0300
    bcc .L3
    sec
    sbc.w #$0400
    eor.w #$FFFF
    inc a
.L3:
    cmp.b world_look_x
    bcs .L4
    sta.w world_object_x_speed,x
    stz.w world_object_x_speed_fraction,x
    lda.b world_look_y_or_script_wait
    beq .L4
    jsr.w WorldTurnSpeedAcross
.L4:
    stz.b world_look_y_or_script_wait
    lda.w world_object_y_speed,x
    bpl .L5
    inc.b world_look_y_or_script_wait
    clc
    lda.w world_object_y_speed_fraction,x
    eor.w #$FFFF
    adc.w #$0001
    lda.w world_object_y_speed,x
    eor.w #$FFFF
    adc.w #$0000
.L5:
    sta.b world_look_x
    sec
    lda.w world_object_target_y,x
    sbc.w world_object_y,x
    bpl .L6
    eor.w #$FFFF
    inc a
.L6:
    cmp.w #$0200
    bcc .L7
    sec
    sbc.w #$0400
    eor.w #$FFFF
    inc a
.L7:
    cmp.b world_look_x
    bcs .L8
    sta.w world_object_y_speed,x
    stz.w world_object_y_speed_fraction,x
    lda.b world_look_y_or_script_wait
    beq .L8
    jsr.w WorldTurnSpeedDown
.L8:
    rts

; @routine C2:531D WorldWingDactylTarget
; WHAT IT DOES: The target of a follower's Dactyl is its place behind and beside the leader's.
; HOW: A list gives the two distances for each way the party looks and each of the two Dactyls, 24
; pixels to either side. The target is on a whole tile and goes round the map's edges.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: nothing.
    %at($C2531D, $C2531D)
WorldWingDactylTarget:
    ldy.b world_current_object
    lda.w party_way
    and.b #$03
    asl a
    sta.b world_argument_1
    lda.w world_object_member_or_tiles,y
    dec a
    ora.b world_argument_1
    asl a
    asl a
    tax
    rep #$20
    lda.l world_wing_places,x
    clc
    adc.w world_dactyl_x
    and.w #$FFF8
    bpl .L1
    clc
    adc.w #$0600
    bra .L2
.L1:
    cmp.w #$0600
    bcc .L2
    sbc.w #$0600
.L2:
    sta.w world_object_target_x,y
    lda.l world_wing_places+2,x
    clc
    adc.w world_dactyl_y
    and.w #$03F8
    sta.w world_object_target_y,y
    sep #$20
    rts

; @routine C2:5361 WorldWingDactylTargetLeader
; WHAT IT DOES: The target of a follower's Dactyl is the leader's Dactyl itself.
; HOW: Copies the place, x and y.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: nothing.
    %at($C25361, $C25361)
WorldWingDactylTargetLeader:
    rep #$20
    ldx.b world_current_object
    lda.w world_dactyl_x
    sta.w world_object_target_x,x
    lda.w world_dactyl_y
    sta.w world_object_target_y,x
    sep #$20
    rts

; @routine C2:5374 WorldWingDactylCourse
; WHAT IT DOES: Gives a follower's Dactyl the speed that leads straight to its target.
; HOW: The angle from place to target, 0 to 255, is kept. Its sine and cosine, 1 being 128, times 4
; are the fractions of the speed across and down, so that it flies 2 pixels a frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: a: only its high byte means anything, 0
; after a new course; carry clear if it is at its target.
    %at($C25374, $C25374)
WorldWingDactylCourse:
    rep #$20
    ldx.b world_current_object
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    lda.w world_object_target_x,x
    sta.b world_other_x
    lda.w world_object_target_y,x
    sta.b world_other_y_or_animation_wait
    jsr.w WorldDirectionBetween
    sta.b world_look_x
    txy
    bne .L1
    sep #$20
    clc
    rts
.L1:
    ldy.b world_current_object
    jsl WorldCosine
    asl a
    asl a
    sta.w world_work_1b,y
    lda.b world_look_x
    jsl WorldSine
    asl a
    asl a
    sta.w world_mosaic,y
    tdc
    sep #$20
    lda.w world_object_x_speed,y
    bpl .L2
    lda.b #$FF
    sta.w world_screen_blank,y
.L2:
    lda.w world_object_y_speed,y
    bpl .L3
    lda.b #$FF
    sta.w world_layer_1_x_high,y
.L3:
    sec
    rts

; @routine C2:53D3 WorldObjectSpeedFor48Frames
; WHAT IT DOES: Gives the running object the speed that brings it to its target in 48 frames.
; HOW: The sizes of the two distances are divided by the hardware, one while the other's result is
; put away; a negative distance makes the speed negative. A distance of 256 pixels or more comes out
; wrong. The two idle steps before the second result is read only wait for the hardware.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: nothing.
    %at($C253D3, $C253D3)
WorldObjectSpeedFor48Frames:
    rep #$20
    ldx.b world_current_object
    sec
    lda.w world_object_target_x,x
    sbc.w world_object_x,x
    sta.b world_look_x
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    xba
    sta.w WRDIVL
    sep #$20
    lda.b #$30
    sta.w WRDIVB
    rep #$20
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    lda.w RDDIVL
    sta.w world_work_1b,x
    sec
    lda.w world_object_target_y,x
    sbc.w world_object_y,x
    sta.b world_look_y_or_script_wait
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    xba
    sta.w WRDIVL
    sep #$20
    lda.b #$30
    sta.w WRDIVB
    rep #$20
    lda.b world_look_x
    bmi .L3
    nop
    nop
    bra .L4
.L3:
    jsr.w WorldTurnSpeedAcross
.L4:
    lda.w RDDIVL
    sta.w world_mosaic,x
    lda.b world_look_y_or_script_wait
    bpl .L5
    jsr.w WorldTurnSpeedDown
.L5:
    sep #$20
    rts

; @routine C2:545C WorldWingDactylLookAlong
; WHAT IT DOES: A follower's Dactyl looks the way its course goes.
; HOW: A list gives the nearest of the four ways for each of the 256 angles. The way it looked is
; kept beside the new one.
; WAITS: no.
; Entry: the angle at a scratch place. Exit: nothing.
    %at($C2545C, $C2545C)
WorldWingDactylLookAlong:
    stz.b world_object_script_bank
    ldy.b world_current_object
    lda.w world_object_way,y
    sta.w world_object_old_way,y
    ldx.b world_look_x
    lda.l facing_of_angle,x
    sta.w world_object_way,y
    rts

; @routine C2:5470 WorldWingDactylShowWay
; WHAT IT DOES: A follower's Dactyl gets the picture for the way it looks, if it has turned.
; HOW: A list of four for each of the two Dactyls.
; WAITS: no.
; Entry: a: only its high byte means anything, 0; x: goes back as it is when nothing changes.
; Exit: the slot, or x.
    %at($C25470, $C25470)
WorldWingDactylShowWay:
    ldy.b world_current_object
    lda.w world_object_way,y
    cmp.w world_object_old_way,y
    beq .L1
    lda.w world_object_member_or_tiles,y
    dec a
    asl a
    asl a
    adc.w world_object_way,y
    tax
    lda.l world_wing_pictures,x
    jmp.w WorldSetPicture
.L1:
    rts

; @routine C2:5605 WorldWingDactylNotePlace
; WHAT IT DOES: Notes where a follower's Dactyl is, for the object that goes along with it.
; HOW: Two places, x and y: one for the first Dactyl, one for the second.
; WAITS: no.
; Entry: x: the Dactyl's slot. Exit: nothing.
    %at($C25605, $C25605)
WorldWingDactylNotePlace:
    lda.w world_object_member_or_tiles,x
    bit.w #$0001
    beq .L1
    lda.w world_object_x,x
    sta.w world_first_wing_x
    lda.w world_object_y,x
    sta.w world_first_wing_y
    bra .L2
.L1:
    lda.w world_object_x,x
    sta.w world_second_wing_x
    lda.w world_object_y,x
    sta.w world_second_wing_y
.L2:
    rts

; The jump table of WorldWingDactylRun.
    %at($C250A0, $C250A0)
WorldWingDactylState:
    dw lo16(WorldWingDactylStart)
    dw lo16(WorldWingDactylStand)
    dw lo16(WorldWingDactylTakeOff)
    dw lo16(WorldWingDactylHead)
    dw lo16(WorldWingDactylFly)
    dw lo16(WorldWingDactylLand)
