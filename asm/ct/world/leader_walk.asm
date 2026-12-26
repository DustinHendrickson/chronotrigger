; The party's leader on the world map: walking by the pad, standing still, and being led by a
; script. The leader is an object with a slot of its own; its state picks what is done each frame.

; @routine C2:3404 WorldLeaderRun
; WHAT IT DOES: The leader's object, once a frame: does what suits who has the pad now (the leader
; on foot, the Epoch, a Dactyl, or somebody getting on or off).
; HOW: Nothing without a leader in the party. When the means of travel or the kind of guidance has
; just changed, the state starts over at 0. The means of travel picks the handler.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23404, $C23404)
WorldLeaderRun:
    lda.l party_members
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
    tdc
    lda.w world_travel_by
    asl a
    tax
    jmp.w (WorldLeaderByTravel,x)

; @routine C2:3439 WorldLeaderOnFoot
; WHAT IT DOES: The leader on foot, by the pad or by a script.
; HOW: While the main loop is on its way elsewhere only the picture goes on. Otherwise eight handlers
; times the kind of guidance (0 the pad, 1 a script), plus the object's state, pick the handler.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23439, $C23439)
WorldLeaderOnFoot:
    lda.w world_main_state
    cmp.b #$01
    beq .L1
    cmp.b #$00
    beq .L1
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
    jmp.w (WorldLeaderFootState,x)

; @routine C2:346D WorldLeaderInEpoch
; WHAT IT DOES: The leader is in the Epoch: the party's place is the Epoch's place.
; HOW: Copies the place, x and y.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2346D, $C2346D)
WorldLeaderInEpoch:
    ldx.w world_epoch_x
    stx.w world_walker_places
    ldx.w world_epoch_y
    stx.w world_walker_places+2

; @routine C2:3479 WorldLeaderNothing
; WHAT IT DOES: Nothing this frame.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23479, $C23479)
WorldLeaderNothing:
    clc
    rts

; @routine C2:347B WorldLeaderOnDactyl
; WHAT IT DOES: The leader rides a Dactyl: the party's place is the Dactyl's place.
; HOW: Copies the place, x and y.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2347B, $C2347B)
WorldLeaderOnDactyl:
    ldx.w world_dactyl_x
    stx.w world_walker_places
    ldx.w world_dactyl_y
    stx.w world_walker_places+2
    clc
    rts

; @routine C2:34F8 WorldLeaderFootStart
; WHAT IT DOES: Puts the leader on the map, on foot, at the party's place.
; HOW: Sets the sprite's attributes (another set in one of the worlds), the place, no speed and the
; way to look, fills the trail the followers walk in with this one place, shows the standing
; picture and looks at the tiles underfoot. On a marked tile the search for exits and events is
; called for. Goes straight on to the standing state.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C234F8, $C234F8)
WorldLeaderFootStart:
    sep #$20
    ldx.b world_current_object
    inc.w world_object_state,x
    ldy.w place_number
    cpy.w #$01F5
    bne .L1
    lda.b #$B8
    bra .L2
.L1:
    lda.b #$A8
.L2:
    sta.w world_object_look,x
    rep #$20
    stz.w world_object_tiles,x
    lda.w world_walker_places
    sta.w world_object_x,x
    lda.w world_walker_places+2
    sta.w world_object_y,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    jsr.w WorldPartyTileFromPlace
    stz.w world_object_foot_or_limit,x
    lda.w party_way
    and.b #$03
    sta.w world_object_way,x
    stz.w world_trail_at
    rep #$20
    jsr.w WorldTrailFill
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowStanding
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTileIsMarked
    bcc WorldLeaderStand
    lda.b #$03
    tsb.w world_place_signs

; @routine C2:3567 WorldLeaderStand
; WHAT IT DOES: The leader stands on a tile and the pad is read: a direction sets out for the next
; tile, a button enters the place, opens a menu or shows the picture of the world.
; HOW: Entering needs an exit underfoot; the screen for changing members needs the story to have
; come far enough. For a step, the target is one tile of 8 pixels on, wrapped at the map's edges, and
; the four tiles there must be free: if not, the leader only turns that way. When no key is held a
; counter runs, and after 240 frames a waiting picture is shown. A free step runs on into the
; walking state in the same frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23567, $C23567)
WorldLeaderStand:
    lda.w world_main_state
    cmp.b #$01
    bne .L9
    rep #$20
    ldx.b world_current_object
    lda.w world_pad
    beq .L6
    bit.w #$0080
    bne .L10
.L1:
    lda.w world_pad
    bit.w #$0040
    bne .L11
    bit.w #$0001
    bne .L13
.L2:
    rep #$20
    lda.w world_pad
    bit.w #$0004
    bne .L12
    bit.w #$0800
    beq .L3
    jmp.w .L15
.L3:
    bit.w #$0400
    beq .L4
    jmp.w .L17
.L4:
    bit.w #$0200
    beq .L5
    jmp.w .L19
.L5:
    bit.w #$0100
    beq .L6
    jmp.w .L21
.L6:
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    sta.w world_object_way,x
    inc.w world_idle_frames
    lda.w world_idle_frames
    cmp.b #$F0
    bcc .L8
    cmp.b #$FF
    beq .L7
    lda.b #$A2
    jsr.w WorldSetPicture
.L7:
    lda.b #$FE
    sta.w world_idle_frames
    bra .L9
.L8:
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowStanding
.L9:
    jsr.w WorldPictureScript
    clc
    rts
.L10:
    lda.w world_exit_found
    bmi .L1
    sep #$20
    lda.b #$03
    sta.w world_main_state
    bra .L6
.L11:
    sep #$20
    lda.b #$05
    sta.w world_main_state
    bra .L6
.L12:
    sep #$20
    lda.b #$06
    sta.w world_main_state
    bra .L6
.L13:
    sep #$20
    lda.l story_progress
    cmp.b #$49
    bcs .L14
    jmp.w .L2
.L14:
    lda.b #$09
    sta.w world_main_state
    bra .L6
.L15:
    lda.w #$FFFF
    sta.w world_object_y_speed,x
    stz.w world_object_x_speed,x
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    cmp.b #$00
    bne .L16
    lda.w world_object_way,x
    bmi .L24
.L16:
    lda.b #$80
    bra .L23
.L17:
    lda.w #$0001
    sta.w world_object_y_speed,x
    stz.w world_object_x_speed,x
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    cmp.b #$01
    bne .L18
    lda.w world_object_way,x
    bmi .L24
.L18:
    lda.b #$81
    bra .L23
.L19:
    lda.w #$FFFF
    sta.w world_object_x_speed,x
    stz.w world_object_y_speed,x
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    cmp.b #$02
    bne .L20
    lda.w world_object_way,x
    bmi .L24
.L20:
    lda.b #$82
    bra .L23
.L21:
    lda.w #$0001
    sta.w world_object_x_speed,x
    stz.w world_object_y_speed,x
    sep #$20
    lda.w world_object_way,x
    and.b #$7F
    cmp.b #$03
    bne .L22
    lda.w world_object_way,x
    bmi .L24
.L22:
    lda.b #$83
.L23:
    sta.w world_object_way,x
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowWalking
.L24:
    stz.w world_idle_frames
    rep #$20
    ldx.b world_current_object
    jsr.w WorldTargetNextTile
    jsr.w WorldTargetWrap
    lda.w world_object_target_x,x
    sta.b world_look_x
    lda.w world_object_target_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTileBlocksWalking
    bcc .L25
    lda.w world_object_way,x
    and.b #$7F
    sta.w world_object_way,x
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
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowStanding
    jsr.w WorldPictureScript
    clc
    rts
.L25:
    stz.w world_step_flag
    inc.w world_object_state,x

; @routine C2:36ED WorldLeaderStep
; WHAT IT DOES: The leader walks towards the next tile, and the map scrolls along.
; HOW: Moves by the speed, scrolls the two layers across and down, and keeps the place for the party
; and for the followers. On the target tile the place goes into the trail and the leader stands
; again; on a marked tile the search for exits and events is called for, else the mark is off.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C236ED, $C236ED)
WorldLeaderStep:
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
    sta.w world_walker_places
    lda.w world_object_y,x
    sta.w world_walker_places+2
    jsr.w WorldPartyTileFromPlace
    rep #$20
    lda.w world_object_x,x
    cmp.w world_object_target_x,x
    bne .L2
    lda.w world_object_y,x
    cmp.w world_object_target_y,x
    bne .L2
    jsr.w WorldTrailAdd
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldTileIsMarked
    bcc .L1
    lda.b #$03
    tsb.w world_place_signs
    bra .L2
.L1:
    lda.b #$02
    trb.w world_place_signs
.L2:
    clc
    rts

; @routine C2:3772 WorldLeaderScriptStart
; WHAT IT DOES: A script leads the leader: once it has named the leader's own script, that starts.
; HOW: Until an address is given nothing happens. It then becomes the object's script, runs its first
; steps at once, and the tiles underfoot are looked at.
; WAITS: no; asks again each frame until there is an address.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23772, $C23772)
WorldLeaderScriptStart:
    rep #$20
    ldx.b world_current_object
    lda.w world_walker_scripts
    beq .L1
    sta.w world_object_script,x
    sep #$20
    lda.b #$7F
    sta.w world_object_script_bank,x
    stz.w world_look_y_or_script_wait,x
    inc.w world_object_state,x
    jsr.w WorldRunScript
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
.L1:
    clc
    rts

; @routine C2:37A1 WorldLeaderScriptRun
; WHAT IT DOES: The leader's script goes on, and the party's place goes with the leader.
; HOW: Runs the script for this frame; at its end the state goes on to one that does nothing.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C237A1, $C237A1)
WorldLeaderScriptRun:
    jsr.w WorldRunScript
    bcc .L1
    ldx.b world_current_object
    inc.w world_object_state,x
.L1:
    ldx.b world_current_object
    ldy.w world_object_x,x
    sty.w world_walker_places
    ldy.w world_object_y,x
    sty.w world_walker_places+2
    clc
    rts

; @routine C2:37BB WorldLeaderScriptDone
; WHAT IT DOES: The leader's script is over: nothing until the party is given back.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C237BB, $C237BB)
WorldLeaderScriptDone:
    clc
    rts

; The jump table of WorldLeaderRun.
    %at($C2342D, $C2342D)
WorldLeaderByTravel:
    dw lo16(WorldLeaderOnFoot)
    dw lo16(WorldLeaderNothing)
    dw lo16(WorldLeaderInEpoch)
    dw lo16(WorldLeaderOnDactyl)
    dw lo16(WorldLeaderBoards)
    dw lo16(WorldLeaderLeavesCraft)

; The jump table of WorldLeaderOnFoot.
    %at($C2345D, $C2345D)
WorldLeaderFootState:
    dw lo16(WorldLeaderFootStart)
    dw lo16(WorldLeaderStand)
    dw lo16(WorldLeaderStep)
    skip 2
    dw lo16(WorldLeaderScriptStart)
    dw lo16(WorldLeaderScriptRun)
    dw lo16(WorldLeaderScriptDone)
    skip 2
