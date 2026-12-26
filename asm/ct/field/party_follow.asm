; The party on the map: the leader's steps are recorded, and the second and third member walk them after the
; leader. The record is a ring of 128 steps: movement across and down, speeds held by the pad, sprite
; priorities, ground marks.

; @routine C0:9DC3 PartyTrailStart
; WHAT IT DOES: Sets the party up on a new map: an empty record of steps, and the height, sprite priorities
; and ground marks of the place where it comes in.
; HOW: The three places in the ring and the first movements in it are cleared. The ground is looked up at the
; entry tile, in the middle across and at its lowest line; a height of 0 there counts as 1. The followers get
; the lower part's priority for both of their parts.
; WAITS: no.
; Entry: the entry tile is stored; y = the caller's. Exit: y, or 0 if the entry tile has a slanting wall.
    %at($C09DC3, $C09DC3)
PartyTrailStart:
    stz.w trail_leader_place
    stz.w trail_second_place
    stz.w trail_third_place
    lda.b #$00
    sta.l trail_steps_x
    sta.l trail_steps_y
    sta.l trail_speeds_x
    sta.l trail_speeds_y
    phd
    rep #$20
    lda.w #$1D00
    tcd
    lda.w arrival_column
    sep #$20
    jsr.w MapGroundAt
    lda.b #$80
    sta.b spot_x
    lda.b #$FF
    sta.b spot_y
    jsr.w MapGroundAtSpot
    lda.b strip_third_or_spot_height
    bne .L1
    lda.b #$01
.L1:
    sta.w leader_height
    lda.b strip_second_or_spot_upper_depth
    ldx.w leader_object
    sta.w object_upper_depth,x
    lda.b spot_lower_depth
    sta.w object_lower_depth,x
    ldx.w second_member_object
    sta.w object_upper_depth,x
    sta.w object_lower_depth,x
    ldx.w third_member_object
    sta.w object_upper_depth,x
    sta.w object_lower_depth,x
    lda.b strip_rest_or_ground_marks
    sta.w leader_ground_marks
    pld
    rep #$10
    rts

; @routine C0:9E29 PartyLeaderStep
; WHAT IT DOES: The leader's frame: chooses its picture, moves it, and records the step for the others.
; HOW: If the leader does not move, its movement is cleared and nothing is recorded, so the others wait. Else
; the ring goes on by one and gets the movement, the pad's speeds, the sprite priorities and the ground
; marks.
; WAITS: no.
; Entry: the object handled is the leader; its movement has been worked out. Exit: the object's number.
    %at($C09E29, $C09E29)
PartyLeaderStep:
    jsr.w PartyLeaderPicture
    lda.w leader_step_x
    bne .L1
    lda.w leader_step_y
    bne .L2
    ldx.b current_object
    stz.w object_step_x,x
    stz.w object_step_y,x
    rts
.L1:
    lda.w leader_step_y
.L2:
    lda.b trail_leader_place
    inc a
    and.b #$7F
    sta.b trail_leader_place
    tax
    ldy.b current_object
    lda.w leader_step_x
    sta.l trail_steps_x,x
    sta.w object_step_x,y
    lda.w leader_step_y
    sta.l trail_steps_y,x
    sta.w object_step_y,y
    lda.w pad_speed_x
    sta.l trail_speeds_x,x
    lda.w pad_speed_y
    sta.l trail_speeds_y,x
    lda.w object_upper_depth,y
    sta.l trail_upper_depths,x
    lda.w object_lower_depth,y
    sta.l trail_lower_depths,x
    lda.w leader_ground_marks
    sta.l trail_ground_marks,x
    rts

; @routine C0:9E84 PartyLeaderPicture
; WHAT IT DOES: Chooses the leader's facing and picture by the speeds the pad asks for and the ground.
; HOW: On a ladder the climbing picture. On other marked ground, which is ground that pushes, a mark is set
; for the running picture. Else the two speeds together are the index of a table of 65 routines.
; WAITS: no.
; Entry: the object handled is the leader. Exit: its number.
    %at($C09E84, $C09E84)
PartyLeaderPicture:
    stz.b field_scratch_e5
    ldy.b current_object
    lda.w leader_ground_marks
    beq .L4
    bit.b #$04
    bne .L1
    inc.b field_scratch_e5
    bra .L4
.L1:
    lda.w pad_speed_y
    beq .L3
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    cmp.b #$18
    brl PartyPictureClimb
.L3:
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
    rts
.L4:
    lda.w pad_speed_x
    bpl .L5
    eor.b #$FF
    clc
    adc.b #$21
.L5:
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_count
    lda.w pad_speed_y
    bpl .L6
    eor.b #$FF
    clc
    adc.b #$21
.L6:
    ora.b field_scratch_count
    and.b #$7E
    tax
    jsr.w (PartyMoveBySpeeds,x)
    rts

; @routine C0:9ED1 PartySecondPicture
; WHAT IT DOES: Chooses the facing and picture of the second member, who has just walked a step of the
; record.
; HOW: As for the leader, with the speeds and ground marks of that step; ground that pushes is not marked.
; WAITS: no.
; Entry: x = the step's place in the record; the object handled is the member. Exit: the object's number.
    %at($C09ED1, $C09ED1)
PartySecondPicture:
    stz.b field_scratch_e5
    ldy.b current_object
    lda.l trail_ground_marks,x
    beq .L4
    bit.b #$04
    bne .L1
    bra .L4
.L1:
    lda.l trail_speeds_y,x
    beq .L3
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    cmp.b #$18
    brl PartyPictureClimb
.L3:
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
    rts
.L4:
    lda.l trail_speeds_x,x
    bpl .L5
    eor.b #$FF
    clc
    adc.b #$21
.L5:
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_count
    lda.l trail_speeds_y,x
    bpl .L6
    eor.b #$FF
    clc
    adc.b #$21
.L6:
    ora.b field_scratch_count
    and.b #$7E
    tax
    jsr.w (PartyMoveBySpeeds,x)
    rts

; @routine C0:9F20 PartyThirdPicture
; WHAT IT DOES: Chooses the facing and picture of the third member, who has just walked a step of the record.
; HOW: The same code as for the second member, a copy.
; WAITS: no.
; Entry: x = the step's place in the record; the object handled is the member. Exit: the object's number.
    %at($C09F20, $C09F20)
PartyThirdPicture:
    stz.b field_scratch_e5
    ldy.b current_object
    lda.l trail_ground_marks,x
    beq .L4
    bit.b #$04
    bne .L1
    bra .L4
.L1:
    lda.l trail_speeds_y,x
    beq .L3
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    cmp.b #$18
    brl PartyPictureClimb
.L3:
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
    rts
.L4:
    lda.l trail_speeds_x,x
    bpl .L5
    eor.b #$FF
    clc
    adc.b #$21
.L5:
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_count
    lda.l trail_speeds_y,x
    bpl .L6
    eor.b #$FF
    clc
    adc.b #$21
.L6:
    ora.b field_scratch_count
    and.b #$7E
    tax
    jsr.w (PartyMoveBySpeeds,x)
    rts

; @routine C0:9F6F PartyFollowerWaitPicture
; WHAT IT DOES: Chooses the picture of a follower who does not move this frame, being near enough to the one
; ahead.
; HOW: Where the step of the record has no ground marks it stands. On ground that pushes, the difference
; between the pad's speeds and the movement recorded chooses, so that a member who was carried stands and one
; who walked against the push goes on walking. On a ladder the climbing picture is held, unless the pad's
; speed down and the movement differ.
; WAITS: no.
; Entry: x = the step's place in the record, y = the object. Exit: nothing.
    %at($C09F6F, $C09F6F)
PartyFollowerWaitPicture:
    stz.b field_scratch_e5
    lda.l trail_ground_marks,x
    beq PartyMoveNone
    bit.b #$04
    bne .L7
    lda.l trail_steps_x,x
    bpl .L1
    bit.b #$08
    beq .L2
    sec
    sbc.b #$08
    bra .L2
.L1:
    bit.b #$08
    beq .L2
    clc
    adc.b #$08
.L2:
    eor.b #$FF
    inc a
    clc
    adc.l trail_speeds_x,x
    bpl .L3
    eor.b #$FF
    clc
    adc.b #$21
.L3:
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_count
    lda.l trail_steps_y,x
    bpl .L4
    bit.b #$08
    beq .L5
    sec
    sbc.b #$08
    bra .L5
.L4:
    bit.b #$08
    beq .L5
    clc
    adc.b #$08
.L5:
    eor.b #$FF
    inc a
    clc
    adc.l trail_speeds_y,x
    bpl .L6
    eor.b #$FF
    clc
    adc.b #$21
.L6:
    ora.b field_scratch_count
    and.b #$7E
    tax
    jsr.w (PartyMoveBySpeeds,x)
    rts
.L7:
    lda.l trail_speeds_y,x
    beq .L8
    lda.l trail_steps_y,x
    beq .L8
    sec
    sbc.l trail_speeds_y,x
    beq .L8
    rts
.L8:
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
    rts

; @routine C0:A26B PartySecondStep
; WHAT IT DOES: The second member's frame: walks the leader's steps after it, at a distance.
; HOW: The member waits while it is fewer than 24 recorded steps behind, or 16 once the leader stands, so it
; closes up then. Else it takes the next step of the ring.
; WAITS: no.
; Entry: the object handled is the second member. Exit: its number.
    %at($C0A26B, $C0A26B)
PartySecondStep:
    ldy.b second_member_object
    lda.b #$00
    sta.w object_step_x,y
    sta.w object_step_y,y
    lda.w leader_step_x
    ora.w leader_step_y
    beq .L1
    lda.b trail_leader_place
    sec
    sbc.b trail_second_place
    and.b #$7F
    cmp.b #$18
    bcs .L2
    ldx.b trail_second_place
    brl PartyFollowerWaitPicture
.L1:
    lda.b trail_leader_place
    sec
    sbc.b trail_second_place
    and.b #$7F
    cmp.b #$10
    bcs .L2
    ldx.b trail_second_place
    brl PartyFollowerWaitPicture
.L2:
    lda.b trail_second_place
    inc a
    and.b #$7F
    sta.b trail_second_place
    tax
    ldy.b second_member_object
    lda.l trail_steps_x,x
    beq .L3
    sta.w object_step_x,y
    lda.l trail_steps_y,x
    beq .L4
.L3:
    lda.l trail_steps_y,x
    sta.w object_step_y,y
.L4:
    lda.l trail_upper_depths,x
    sta.w object_upper_depth,y
    lda.l trail_lower_depths,x
    sta.w object_lower_depth,y
    brl PartySecondPicture

; @routine C0:A2CE PartyThirdStep
; WHAT IT DOES: The third member's frame: walks the same steps after the second member.
; HOW: As for the second member, with the distance measured to the second. While waiting for a leader who
; stands its movement is cleared a second time.
; WAITS: no.
; Entry: the object handled is the third member. Exit: its number.
    %at($C0A2CE, $C0A2CE)
PartyThirdStep:
    ldy.b third_member_object
    lda.b #$00
    sta.w object_step_x,y
    sta.w object_step_y,y
    lda.w leader_step_x
    ora.w leader_step_y
    beq .L1
    lda.b trail_second_place
    sec
    sbc.b trail_third_place
    and.b #$7F
    cmp.b #$18
    bcs .L2
    ldx.b trail_third_place
    brl PartyFollowerWaitPicture
.L1:
    lda.b trail_second_place
    sec
    sbc.b trail_third_place
    and.b #$7F
    cmp.b #$10
    bcs .L2
    ldy.b third_member_object
    lda.b #$00
    sta.w object_step_x,y
    sta.w object_step_y,y
    ldx.b trail_third_place
    brl PartyFollowerWaitPicture
.L2:
    lda.b trail_third_place
    inc a
    and.b #$7F
    sta.b trail_third_place
    tax
    ldy.b third_member_object
    lda.l trail_steps_x,x
    beq .L3
    sta.w object_step_x,y
    lda.l trail_steps_y,x
    beq .L4
.L3:
    lda.l trail_steps_y,x
    sta.w object_step_y,y
.L4:
    lda.l trail_upper_depths,x
    sta.w object_upper_depth,y
    lda.l trail_lower_depths,x
    sta.w object_lower_depth,y
    brl PartyThirdPicture

; The jump table of PartyLeaderPicture.
    %at($C09FF7, $C09FF7)
PartyMoveBySpeeds:
    dw lo16(PartyMoveNone)
    dw lo16(PartyWalkRight)
    dw lo16(PartyRunRight)
    dw lo16(PartyWalkLeft)
    dw lo16(PartyRunLeft)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyWalkDown)
    dw lo16(PartyWalkDownRight)
    dw lo16(PartyRunDownRight)
    dw lo16(PartyWalkDownLeft)
    dw lo16(PartyRunDownLeft)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyRunDown)
    dw lo16(PartyRunDownRight)
    dw lo16(PartyRunDownRight)
    dw lo16(PartyRunDownLeft)
    dw lo16(PartyRunDownLeft)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyWalkUp)
    dw lo16(PartyWalkUpRight)
    dw lo16(PartyRunUpRight)
    dw lo16(PartyWalkUpLeft)
    dw lo16(PartyRunUpLeft)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyRunUp)
    dw lo16(PartyRunUpRight)
    dw lo16(PartyRunUpRight)
    dw lo16(PartyRunUpLeft)
    dw lo16(PartyRunUpLeft)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
    dw lo16(PartyMoveNone)
