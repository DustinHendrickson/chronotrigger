; The party members' facing and pictures on the map: one routine for each way of moving, chosen by the
; speeds, and the pictures of walking, running, standing, climbing and idling. A new picture starts from its
; beginning.

; @routine C0:9FF2 PartyMoveNone
; WHAT IT DOES: A member who does not move: the standing picture, or what goes in its place.
; HOW: The facing stays. The object's number is looked up for nothing.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C09FF2, $C09FF2)
PartyMoveNone:
    ldx.b current_object
    brl PartyPictureStand

; @routine C0:A079 PartyWalkLeft
; WHAT IT DOES: A member walks left.
; HOW: Turns it that way, then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A079, $C0A079)
PartyWalkLeft:
    ldx.b current_object
    lda.b #$02
    sta.w object_facing,x
    brl PartyPictureWalk

; @routine C0:A083 PartyWalkRight
; WHAT IT DOES: A member walks right.
; HOW: Turns it that way, then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A083, $C0A083)
PartyWalkRight:
    ldx.b current_object
    lda.b #$03
    sta.w object_facing,x
    brl PartyPictureWalk

; @routine C0:A08D PartyWalkUp
; WHAT IT DOES: A member walks up.
; HOW: Turns it that way, then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A08D, $C0A08D)
PartyWalkUp:
    ldx.b current_object
    lda.b #$00
    sta.w object_facing,x
    brl PartyPictureWalk

; @routine C0:A097 PartyWalkDown
; WHAT IT DOES: A member walks down.
; HOW: Turns it that way, then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A097, $C0A097)
PartyWalkDown:
    ldx.b current_object
    lda.b #$01
    sta.w object_facing,x
    brl PartyPictureWalk

; @routine C0:A0A1 PartyRunLeft
; WHAT IT DOES: A member runs left.
; HOW: Turns it that way, then the running picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0A1, $C0A0A1)
PartyRunLeft:
    ldx.b current_object
    lda.b #$02
    sta.w object_facing,x
    brl PartyPictureRun

; @routine C0:A0AB PartyRunRight
; WHAT IT DOES: A member runs right.
; HOW: Turns it that way, then the running picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0AB, $C0A0AB)
PartyRunRight:
    ldx.b current_object
    lda.b #$03
    sta.w object_facing,x
    brl PartyPictureRun

; @routine C0:A0B5 PartyRunUp
; WHAT IT DOES: A member runs up.
; HOW: Turns it that way, then the running picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0B5, $C0A0B5)
PartyRunUp:
    ldx.b current_object
    lda.b #$00
    sta.w object_facing,x
    brl PartyPictureRun

; @routine C0:A0BF PartyRunDown
; WHAT IT DOES: A member runs down.
; HOW: Turns it that way, then the running picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0BF, $C0A0BF)
PartyRunDown:
    ldx.b current_object
    lda.b #$01
    sta.w object_facing,x
    brl PartyPictureRun

; @routine C0:A0C9 PartyWalkDownLeft
; WHAT IT DOES: A member walks down and left.
; HOW: It turns left, unless it already faces left or down. Then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0C9, $C0A0C9)
PartyWalkDownLeft:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$02
    beq .L1
    cmp.b #$01
    beq .L1
    lda.b #$02
    sta.w object_facing,x
.L1:
    brl PartyPictureWalk

; @routine C0:A0DE PartyWalkDownRight
; WHAT IT DOES: A member walks down and right.
; HOW: It turns right, unless it already faces right or down. Then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0DE, $C0A0DE)
PartyWalkDownRight:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$03
    beq .L1
    cmp.b #$01
    beq .L1
    lda.b #$03
    sta.w object_facing,x
.L1:
    brl PartyPictureWalk

; @routine C0:A0F3 PartyWalkUpLeft
; WHAT IT DOES: A member walks up and left.
; HOW: It turns left, unless it already faces left or up. Then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A0F3, $C0A0F3)
PartyWalkUpLeft:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$02
    beq .L1
    cmp.b #$00
    beq .L1
    lda.b #$02
    sta.w object_facing,x
.L1:
    brl PartyPictureWalk

; @routine C0:A108 PartyWalkUpRight
; WHAT IT DOES: A member walks up and right.
; HOW: It turns right, unless it already faces right or up. Then the walking picture.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A108, $C0A108)
PartyWalkUpRight:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$03
    beq .L1
    cmp.b #$00
    beq .L1
    lda.b #$03
    sta.w object_facing,x
.L1:
    brl PartyPictureWalk

; @routine C0:A11D PartyRunDownLeft
; WHAT IT DOES: A member runs down and left.
; HOW: It turns left, unless it already faces left or down. Then the running picture. It also
; serves where one of the two speeds is that of walking.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A11D, $C0A11D)
PartyRunDownLeft:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$02
    beq .L1
    cmp.b #$01
    beq .L1
    lda.b #$02
    sta.w object_facing,x
.L1:
    brl PartyPictureRun

; @routine C0:A132 PartyRunDownRight
; WHAT IT DOES: A member runs down and right.
; HOW: It turns right, unless it already faces right or down. Then the running picture. It also
; serves where one of the two speeds is that of walking.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A132, $C0A132)
PartyRunDownRight:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$03
    beq .L1
    cmp.b #$01
    beq .L1
    lda.b #$03
    sta.w object_facing,x
.L1:
    brl PartyPictureRun

; @routine C0:A147 PartyRunUpLeft
; WHAT IT DOES: A member runs up and left.
; HOW: It turns left, unless it already faces left or up. Then the running picture. It also
; serves where one of the two speeds is that of walking.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A147, $C0A147)
PartyRunUpLeft:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$02
    beq .L1
    cmp.b #$00
    beq .L1
    lda.b #$02
    sta.w object_facing,x
.L1:
    brl PartyPictureRun

; @routine C0:A15C PartyRunUpRight
; WHAT IT DOES: A member runs up and right.
; HOW: It turns right, unless it already faces right or up. Then the running picture. It also
; serves where one of the two speeds is that of walking.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A15C, $C0A15C)
PartyRunUpRight:
    ldx.b current_object
    lda.w object_facing,x
    cmp.b #$03
    beq .L1
    cmp.b #$00
    beq .L1
    lda.b #$03
    sta.w object_facing,x
.L1:
    brl PartyPictureRun

; @routine C0:A171 PartyPictureWalk
; WHAT IT DOES: Gives a member the walking picture.
; HOW: The time without moving begins again.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A171, $C0A171)
PartyPictureWalk:
    stz.b still_frame_count
    stz.b still_frame_count+1
    lda.w object_animation,y
    cmp.b #$01
    beq .L1
    lda.b #$01
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L1:
    rts

; @routine C0:A18C PartyPictureRun
; WHAT IT DOES: Gives a member the running picture, or the leader another one when it runs without getting
; on.
; HOW: That other picture is for the leader alone, when it does not move at all this frame and the ground
; does not push it. The time without moving begins again.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A18C, $C0A18C)
PartyPictureRun:
    stz.b still_frame_count
    stz.b still_frame_count+1
    lda.w leader_step_x
    bne .L1
    lda.w leader_step_y
    bne .L1
    cpy.b leader_object
    bne .L1
    lda.b field_scratch_e5
    bne .L1
    bra .L3
.L1:
    lda.w object_animation,y
    cmp.b #$06
    beq .L2
    lda.b #$06
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L2:
    rts
.L3:
    lda.w object_animation,y
    cmp.b #$17
    beq .L4
    lda.b #$17
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L4:
    rts

; @routine C0:A1D2 PartyPictureChoosing
; WHAT IT DOES: Gives the leader the picture it has while the player chooses a line in the text window.
; HOW: From its beginning if it is new.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A1D2, $C0A1D2)
PartyPictureChoosing:
    lda.w object_animation,y
    cmp.b #$19
    beq .L1
    lda.b #$19
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L1:
    rts

; @routine C0:A1E9 PartyPictureStand
; WHAT IT DOES: Gives a member who does not move the standing picture, and now and then, after a long time
; without moving, a small idle one.
; HOW: While a choice is open the leader has a picture of its own. When the player has control and 767
; frames have gone by, and then each 128th frame, a random number is drawn: less than 8 of 256 gives the
; idle picture, others the standing one. The counter's top bit is set at a draw. Between two draws nothing
; changes, so the idle picture plays on.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A1E9, $C0A1E9)
PartyPictureStand:
    lda.b choice_state
    beq .L1
    cmp.b #$02
    bne .L1
    cpy.b leader_object
    bne .L1
    bra PartyPictureChoosing
.L1:
    lda.b player_control
    beq .L2
    rep #$20
    lda.b still_frame_count
    cmp.w #$02FF
    beq .L4
    bcc .L2
    and.w #$007F
    cmp.w #$007F
    beq .L4
    sep #$20
    rts
.L2:
    sep #$20
    lda.w object_animation,y
    cmp.b #$00
    beq .L3
    lda.b #$00
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L3:
    rts
.L4:
    lda.w #$8000
    tsb.b still_frame_count
    sep #$20
    inc.b field_random_index
    lda.b field_random_index
    tax
    lda.w random_numbers,x
    cmp.b #$08
    bcs .L2
    lda.w object_animation,y
    cmp.b #$21
    beq .L5
    lda.b #$21
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L5:
    rts

; @routine C0:A254 PartyPictureClimb
; WHAT IT DOES: Gives a member the climbing picture of a ladder.
; HOW: From its beginning if it is new.
; WAITS: no.
; Entry: y = the object. Exit: nothing.
    %at($C0A254, $C0A254)
PartyPictureClimb:
    lda.w object_animation,y
    cmp.b #$1B
    beq .L1
    lda.b #$1B
    sta.w object_animation,y
    lda.b #$00
    sta.w object_animation_step,y
    lda.b #$00
    sta.w object_pose_ticks,y
.L1:
    rts
