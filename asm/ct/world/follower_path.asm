; How a follower on the world map gets to its target: a way of one or two straight legs, across
; first or up and down first, over tiles that can be walked on.

; @routine C2:3FBC WorldFollowerPlan
; WHAT IT DOES: Plans the follower's way to the party.
; HOW: The tiles of the follower and of the party's place are put side by side as four bytes, both
; ways of two legs are tried on the map, and what was found blocked picks the handler. The way is
; tried to where the party is, though the target may be a place on the trail.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C23FBC, $C23FBC)
WorldFollowerPlan:
    ldx.b world_current_object
    lda.w world_object_x,x
    lsr a
    lsr a
    lsr a
    sta.b world_look_x
    lda.w world_walker_places
    lsr a
    lsr a
    lsr a
    sta.b world_object_script_bank
    lda.w world_object_y,x
    lsr a
    lsr a
    lsr a
    sta.b world_look_y_or_script_wait
    lda.w world_walker_places+2
    lsr a
    lsr a
    lsr a
    sta.b world_object_animation
    sep #$20
    jsr.w WorldFollowerTryWays

; @routine C2:3FE3 WorldFollowerPlanPick
; WHAT IT DOES: Makes the plan that suits what is blocked.
; HOW: 0 neither way, 1 across first, 2 up and down first, 3 both.
; WAITS: no.
; Entry: a: what is blocked. Exit: the slot.
    %at($C23FE3, $C23FE3)
WorldFollowerPlanPick:
    asl a
    tax
    jmp.w (WorldFollowerPlanKind,x)

; @routine C2:3FF0 WorldFollowerPlanFree
; WHAT IT DOES: Both ways are free: the follower goes the longer leg first.
; HOW: With no distance across or none down there is one leg only.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C23FF0, $C23FF0)
WorldFollowerPlanFree:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x_distance_or_tiles,x
    beq WorldFollowerPlanVerticalOnly
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b world_look_x
    lda.w world_object_y_distance,x
    beq WorldFollowerPlanAcrossOnly
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.b world_look_x
    bcs WorldFollowerPlanVerticalThenAcross
    bra WorldFollowerPlanAcrossThenVertical

; @routine C2:4012 WorldFollowerPlanShortFirst
; WHAT IT DOES: Plans the shorter leg first. Nothing found in the game uses it.
; HOW: Like the plan with both ways free, with the two last choices changed about.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: nothing.
    %at($C24012, $C24012)
WorldFollowerPlanShortFirst:
    ldx.b world_current_object
    lda.w world_object_x_distance_or_tiles,x
    beq WorldFollowerPlanVerticalOnly
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b world_look_x
    lda.w world_object_y_distance,x
    beq WorldFollowerPlanAcrossOnly
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.b world_look_x
    bcs WorldFollowerPlanAcrossThenVertical
    bra WorldFollowerPlanVerticalThenAcross

; @routine C2:4032 WorldFollowerPlanVerticalOnly
; WHAT IT DOES: The plan is one leg, up or down.
; HOW: Hands the plan on to be kept.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24032, $C24032)
WorldFollowerPlanVerticalOnly:
    lda.w #$0021
    bra WorldFollowerPlanKeep

; @routine C2:4037 WorldFollowerPlanAcrossOnly
; WHAT IT DOES: The plan is one leg, left or right.
; HOW: Hands the plan on to be kept.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24037, $C24037)
WorldFollowerPlanAcrossOnly:
    lda.w #$0011
    bra WorldFollowerPlanKeep

; @routine C2:403C WorldFollowerPlanVerticalThenAcross
; WHAT IT DOES: The plan is two legs, the first up or down.
; HOW: Hands the plan on to be kept.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C2403C, $C2403C)
WorldFollowerPlanVerticalThenAcross:
    lda.w #$0022
    bra WorldFollowerPlanKeep

; @routine C2:4041 WorldFollowerPlanAcrossThenVertical
; WHAT IT DOES: The plan is two legs, the first left or right.
; HOW: Hands the plan on to be kept.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C24041, $C24041)
WorldFollowerPlanAcrossThenVertical:
    lda.w #$0012

; @routine C2:4044 WorldFollowerPlanKeep
; WHAT IT DOES: Keeps the follower's plan.
; HOW: One byte of the object: which way first, and how many legs.
; WAITS: no.
; Entry: a: the plan; x: the follower's slot. Exit: nothing.
    %at($C24044, $C24044)
WorldFollowerPlanKeep:
    sep #$20
    sta.w world_object_plan,x
    rep #$20
    rts

; @routine C2:404C WorldFollowerPlanAcrossBlocked
; WHAT IT DOES: Going across first is blocked: the plan is up or down first.
; HOW: Two legs in any case.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C2404C, $C2404C)
WorldFollowerPlanAcrossBlocked:
    ldx.b world_current_object
    lda.b #$22
    sta.w world_object_plan,x
    rep #$20
    rts

; @routine C2:4056 WorldFollowerPlanVerticalBlocked
; WHAT IT DOES: Going up or down first is blocked: the plan is across first.
; HOW: Two legs in any case.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C24056, $C24056)
WorldFollowerPlanVerticalBlocked:
    ldx.b world_current_object
    lda.b #$12
    sta.w world_object_plan,x
    rep #$20
    rts

; @routine C2:4060 WorldFollowerPlanAlongTrail
; WHAT IT DOES: Both ways to the party are blocked: the follower goes to a place on the leader's
; trail instead.
; HOW: From the newest of the sixteen places backwards, the first that can be reached with two legs
; becomes the target, on a whole tile. If none can, the usual place on the trail is the target and
; the plan is made as if the way were free.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C24060, $C24060)
WorldFollowerPlanAlongTrail:
    lda.b #$10
    sta.b world_object_y_fraction
    lda.w world_trail_at
    dec a
    dec a
    and.b #$1F
    sta.b world_trail_try
    stz.b world_object_x_speed_fraction
.L1:
    rep #$20
    ldx.b world_current_object
    ldy.b world_trail_try
    lda.w world_object_x,x
    lsr a
    lsr a
    lsr a
    sta.b world_look_x
    lda.w world_trail_x,y
    lsr a
    lsr a
    lsr a
    sta.b world_object_script_bank
    lda.w world_object_y,x
    lsr a
    lsr a
    lsr a
    sta.b world_look_y_or_script_wait
    lda.w world_trail_y,y
    lsr a
    lsr a
    lsr a
    sta.b world_object_animation
    sep #$20
    jsr.w WorldFollowerTryWays
    cmp.b #$03
    bne .L2
    rep #$20
    lda.b world_trail_try
    dec a
    dec a
    and.w #$001F
    sta.b world_trail_try
    sep #$20
    dec.b world_object_y_fraction
    bne .L1
    rep #$20
    ldx.b world_current_object
    jsr.w WorldFollowerTargetTrail
    jsr.w WorldFollowerDistance
    tdc
    sep #$20
    jmp.w WorldFollowerPlanPick
.L2:
    sta.b world_work_1b
    rep #$20
    ldy.b world_trail_try
    ldx.b world_current_object
    lda.w world_trail_x,y
    and.w #$FFF8
    sta.w world_object_target_x,x
    lda.w world_trail_y,y
    and.w #$FFF8
    sta.w world_object_target_y,x
    jsr.w WorldFollowerDistance
    tdc
    sep #$20
    lda.b world_work_1b
    jmp.w WorldFollowerPlanPick

; @routine C2:41B5 WorldFollowerTryWays
; WHAT IT DOES: Tries both ways of two legs from one tile to another, and says which are blocked.
; HOW: Across and then up or down; then up or down and then across. A leg that is blocked ends its
; try. The place of the walker goes on with it from the first leg to the second.
; WAITS: no.
; Entry: the tiles, from x, to x, from y, to y, in four scratch bytes. Exit: a: bit 0 across first is
; blocked, bit 1 up or down first is.
    %at($C241B5, $C241B5)
WorldFollowerTryWays:
    sep #$20
    stz.b world_other_y_or_animation_wait
    lda.b world_look_x
    sta.b world_try_x
    lda.b world_look_y_or_script_wait
    sta.b world_try_y
    lda.b world_object_script_bank
    sta.b world_object_script
    jsr.w WorldFollowerTryAcross
    bcc .L1
    lda.b #$01
    tsb.b world_other_y_or_animation_wait
    bra .L2
.L1:
    lda.b world_object_animation
    sta.b world_object_script
    jsr.w WorldFollowerTryVertical
    bcc .L2
    lda.b #$01
    tsb.b world_other_y_or_animation_wait
.L2:
    lda.b world_look_x
    sta.b world_try_x
    lda.b world_look_y_or_script_wait
    sta.b world_try_y
    lda.b world_object_animation
    sta.b world_object_script
    jsr.w WorldFollowerTryVertical
    bcc .L3
    lda.b #$02
    tsb.b world_other_y_or_animation_wait
    bra .L4
.L3:
    lda.b world_object_script_bank
    sta.b world_object_script
    jsr.w WorldFollowerTryAcross
    bcc .L4
    lda.b #$02
    tsb.b world_other_y_or_animation_wait
.L4:
    tdc
    lda.b world_other_y_or_animation_wait
    rts

; @routine C2:4205 WorldFollowerTryAcross
; WHAT IT DOES: Tries a leg to the left or right, tile by tile.
; HOW: Looks at the row above the walker's tile, from the next tile to the last. A tile with either
; of the bits 0 and 1 set blocks. The sign of the 8-bit difference gives the direction, so more than
; 127 tiles go the wrong way round.
; WAITS: no.
; Entry: x and y of the walker and the x to reach, in tiles, in scratch bytes. Exit: carry set if
; blocked; x is where the try ended.
    %at($C24205, $C24205)
WorldFollowerTryAcross:
    ldx.w #$5800
    stx.b world_object_tiles
    lda.b #$7E
    sta.b world_object_x_fraction
    ldx.w #$7000
    stx.b world_tile_kinds_pointer
    lda.b #$7E
    sta.b world_tile_kinds_bank
    dec.b world_try_y
    sec
    lda.b world_object_script
    sbc.b world_try_x
    beq .L3
    bmi .L2
.L1:
    inc.b world_try_x
    lda.b world_try_x
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    and.b #$03
    bne .L4
    lda.b world_try_x
    cmp.b world_object_script
    bne .L1
    bra .L3
.L2:
    dec.b world_try_x
    lda.b world_try_x
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    and.b #$03
    bne .L4
    lda.b world_try_x
    cmp.b world_object_script
    bne .L2
.L3:
    inc.b world_try_y
    clc
    rts
.L4:
    inc.b world_try_y
    sec
    rts

; @routine C2:425A WorldFollowerTryVertical
; WHAT IT DOES: Tries a leg up or down, tile by tile.
; HOW: Looks at two tiles in the row above the walker's, its own column and the one before, from the
; next tile to the last. A tile with either of the bits 0 and 1 set blocks. The first tile's
; properties are kept in the object meanwhile.
; WAITS: no.
; Entry: x and y of the walker and the y to reach, in tiles, in scratch bytes. Exit: carry set if
; blocked; y is where the try ended.
    %at($C2425A, $C2425A)
WorldFollowerTryVertical:
    ldx.w #$5800
    stx.b world_object_tiles
    lda.b #$7E
    sta.b world_object_x_fraction
    ldx.w #$7000
    stx.b world_tile_kinds_pointer
    lda.b #$7E
    sta.b world_tile_kinds_bank
    dec.b world_try_y
    dec.b world_object_script
    sec
    lda.b world_object_script
    sbc.b world_try_y
    beq .L3
    bmi .L2
.L1:
    inc.b world_try_y
    lda.b world_try_x
    dec a
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_object_tiles_above,x
    lda.b world_try_x
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    ora.w world_object_tiles_above,x
    and.b #$03
    bne .L4
    lda.b world_try_y
    cmp.b world_object_script
    bne .L1
    bra .L3
.L2:
    dec.b world_try_y
    lda.b world_try_x
    dec a
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_object_tiles_above,x
    lda.b world_try_x
    sta.b world_argument_1
    lda.b world_try_y
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    ora.w world_object_tiles_above,x
    and.b #$03
    bne .L4
    lda.b world_try_y
    cmp.b world_object_script
    bne .L2
.L3:
    inc.b world_try_y
    clc
    rts
.L4:
    inc.b world_try_y
    sec
    rts

; The jump table of WorldFollowerPlanPick.
    %at($C23FE8, $C23FE8)
WorldFollowerPlanKind:
    dw lo16(WorldFollowerPlanFree)
    dw lo16(WorldFollowerPlanAcrossBlocked)
    dw lo16(WorldFollowerPlanVerticalBlocked)
    dw lo16(WorldFollowerPlanAlongTrail)
