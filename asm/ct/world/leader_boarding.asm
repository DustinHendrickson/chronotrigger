; The leader getting on and off a craft on the world map: the walk to the Epoch or the Dactyls,
; down or up first and then across, and stepping out again where the craft stands.

; @routine C2:3489 WorldLeaderBoards
; WHAT IT DOES: The leader is on the way to a craft to get on.
; HOW: The object's state picks the handler: start, walk up or down, walk across, on board.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23489, $C23489)
WorldLeaderBoards:
    ldx.b world_current_object
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldLeaderBoardState,x)

; @routine C2:349B WorldLeaderLeavesCraft
; WHAT IT DOES: The leader gets off the craft.
; HOW: The kind of craft picks the handler.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C2349B, $C2349B)
WorldLeaderLeavesCraft:
    lda.w world_craft_kind
    asl a
    tax
    jmp.w (WorldLeaderLeaveKind,x)

; @routine C2:34AB WorldLeaderLeavesNothing
; WHAT IT DOES: Nothing: there is no such craft to get off.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C234AB, $C234AB)
WorldLeaderLeavesNothing:
    clc
    rts

; @routine C2:34AD WorldLeaderLeavesEpoch
; WHAT IT DOES: The leader steps out of the Epoch, right where it stands.
; HOW: The state starts over, leader and party get the Epoch's place, and there is one aboard less.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C234AD, $C234AD)
WorldLeaderLeavesEpoch:
    ldx.b world_current_object
    stz.w world_object_state,x
    rep #$20
    lda.w world_epoch_x
    sta.w world_object_x,x
    sta.w world_walker_places
    lda.w world_epoch_y
    sta.w world_object_y,x
    sta.w world_walker_places+2
    sep #$20
    dec.w world_epoch_status
    bra WorldLeaderOnGround

; @routine C2:34CD WorldLeaderLeavesDactyl
; WHAT IT DOES: The leader steps down from the Dactyl, right where it stands.
; HOW: The state starts over, leader and party get the Dactyl's place, and there is one aboard less.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C234CD, $C234CD)
WorldLeaderLeavesDactyl:
    ldx.b world_current_object
    stz.w world_object_state,x
    rep #$20
    lda.w world_dactyl_x
    sta.w world_object_x,x
    sta.w world_walker_places
    lda.w world_dactyl_y
    sta.w world_object_y,x
    sta.w world_walker_places+2
    sep #$20
    dec.w world_dactyl_status

; @routine C2:34EB WorldLeaderOnGround
; WHAT IT DOES: The leader, just off a craft, looks down and is on the tile where it stands.
; HOW: Clears the step of the walk, sets the way to look and works out the party's tile.
; WAITS: no.
; Entry: x: the leader's slot. Exit: carry clear: the object stays.
    %at($C234EB, $C234EB)
WorldLeaderOnGround:
    stz.w world_object_foot_or_limit,x
    lda.b #$01
    sta.w party_way
    jsr.w WorldPartyTileFromPlace
    clc
    rts

; @routine C2:37BD WorldLeaderBoardStart
; WHAT IT DOES: The walk to the craft begins: where to is the craft's business.
; HOW: The kind of craft picks the handler that sets the target.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C237BD, $C237BD)
WorldLeaderBoardStart:
    rep #$20
    lda.w world_craft_kind
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldLeaderBoardKind,x)

; @routine C2:37D2 WorldLeaderBoardNoCraft
; WHAT IT DOES: There is no craft: the walk goes to whatever target the leader had.
; HOW: Sets out with the leader's own slot.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C237D2, $C237D2)
WorldLeaderBoardNoCraft:
    ldx.b world_current_object
    bra WorldLeaderBoardSetOut

; @routine C2:37D6 WorldLeaderBoardCraftOne
; WHAT IT DOES: Sets out for a craft of kind 1, which no code found ever makes the current one.
; HOW: The leader's slot is not fetched here, so the table offset it comes with stands in for the
; slot and the walk would be written into the wrong memory.
; WAITS: no.
; Entry: x: what the jump left there. Exit: carry clear: the object stays.
    %at($C237D6, $C237D6)
WorldLeaderBoardCraftOne:
    bra WorldLeaderBoardSetOut

; @routine C2:37D8 WorldLeaderBoardEpoch
; WHAT IT DOES: The leader sets out for the Epoch.
; HOW: The Epoch's place is the target.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C237D8, $C237D8)
WorldLeaderBoardEpoch:
    ldx.b world_current_object
    lda.w world_epoch_x
    sta.w world_object_target_x,x
    lda.w world_epoch_y
    sta.w world_object_target_y,x
    bra WorldLeaderBoardSetOut

; @routine C2:37E8 WorldLeaderBoardDactyl
; WHAT IT DOES: The leader sets out for the Dactyl.
; HOW: The Dactyl's place is the target.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C237E8, $C237E8)
WorldLeaderBoardDactyl:
    ldx.b world_current_object
    lda.w world_dactyl_x
    sta.w world_object_target_x,x
    lda.w world_dactyl_y
    sta.w world_object_target_y,x

; @routine C2:37F6 WorldLeaderBoardSetOut
; WHAT IT DOES: The leader begins to walk up or down towards the craft.
; HOW: The sign of the way to go gives one pixel a frame up or down and the way to look; on the same
; line there is no speed. The walking picture comes on and the first step is done at once.
; WAITS: no.
; Entry: x: the leader's slot. Exit: carry clear: the object stays.
    %at($C237F6, $C237F6)
WorldLeaderBoardSetOut:
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    sec
    lda.w world_object_target_y,x
    sbc.w world_object_y,x
    sep #$20
    beq .L2
    bpl .L1
    lda.b #$FF
    sta.w world_object_y_speed,x
    sta.w world_layer_1_x_high,x
    lda.b #$00
    sta.w world_object_way,x
    bra .L2
.L1:
    lda.b #$01
    sta.w world_object_y_speed,x
    stz.w world_layer_1_x_high,x
    lda.b #$01
    sta.w world_object_way,x
.L2:
    inc.w world_object_state,x
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowWalking

; @routine C2:3837 WorldLeaderBoardVertical
; WHAT IT DOES: The leader walks up or down until level with the craft, then turns towards it.
; HOW: Moves, keeps the party's place, scrolls the two layers down along. On the target line the
; sign of the way across gives the speed and the way to look for the second leg.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23837, $C23837)
WorldLeaderBoardVertical:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    ldx.b world_current_object
    ldy.w world_object_x,x
    sty.w world_walker_places
    ldy.w world_object_y,x
    sty.w world_walker_places+2
    jsr.w WorldPartyTileFromPlace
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
    ldx.b world_current_object
    lda.w world_object_y,x
    cmp.w world_object_target_y,x
    bne .L3
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    sec
    lda.w world_object_target_x,x
    sbc.w world_object_x,x
    sep #$20
    beq .L2
    bpl .L1
    lda.b #$FF
    sta.w world_object_x_speed,x
    sta.w world_screen_blank,x
    lda.b #$02
    sta.w world_object_way,x
    bra .L2
.L1:
    lda.b #$01
    sta.w world_object_x_speed,x
    stz.w world_screen_blank,x
    lda.b #$03
    sta.w world_object_way,x
.L2:
    inc.w world_object_state,x
    lda.l party_members
    sta.b world_argument_1
    jsr.w WorldWalkerShowWalking
.L3:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:38C5 WorldLeaderBoardAcross
; WHAT IT DOES: The leader walks across to the craft and gets on.
; HOW: Moves; at the craft's place the state goes on and one more is counted aboard. Keeps the
; party's place and scrolls the two layers across along.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C238C5, $C238C5)
WorldLeaderBoardAcross:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    lda.w world_object_x,x
    cmp.w world_object_target_x,x
    bne .L1
    sep #$20
    inc.w world_object_state,x
    jsr.w WorldCraftCountBoarder
.L1:
    rep #$20
    ldx.b world_current_object
    ldy.w world_object_x,x
    sty.w world_walker_places
    ldy.w world_object_y,x
    sty.w world_walker_places+2
    jsr.w WorldPartyTileFromPlace
    lda.w world_object_x_speed,x
    sta.b world_argument_2
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x_speed,x
    sta.w world_moved_x
    lda.w world_object_y_speed,x
    sta.w world_moved_y
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:391A WorldLeaderAboard
; WHAT IT DOES: The leader is on board and waits for the followers.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2391A, $C2391A)
WorldLeaderAboard:
    clc
    rts

; @routine C2:3AB1 WorldCraftCountBoarder
; WHAT IT DOES: One more member of the party is aboard the craft.
; HOW: The kind of craft picks the counter.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23AB1, $C23AB1)
WorldCraftCountBoarder:
    tdc
    lda.w world_craft_kind
    asl a
    tax
    jmp.w (WorldCraftCountKind,x)

; @routine C2:3AC2 WorldCraftCountNone
; WHAT IT DOES: Nothing: there is no such craft.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23AC2, $C23AC2)
WorldCraftCountNone:
    rts

; @routine C2:3AC3 WorldEpochCountBoarder
; WHAT IT DOES: One more is aboard the Epoch.
; HOW: The low two bits of the Epoch's status count them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23AC3, $C23AC3)
WorldEpochCountBoarder:
    inc.w world_epoch_status
    rts

; @routine C2:3AC7 WorldDactylCountBoarder
; WHAT IT DOES: One more is up on the Dactyls.
; HOW: The low two bits of the Dactyls' status count them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23AC7, $C23AC7)
WorldDactylCountBoarder:
    inc.w world_dactyl_status
    rts

; The jump table of WorldLeaderBoards.
    %at($C23493, $C23493)
WorldLeaderBoardState:
    dw lo16(WorldLeaderBoardStart)
    dw lo16(WorldLeaderBoardVertical)
    dw lo16(WorldLeaderBoardAcross)
    dw lo16(WorldLeaderAboard)

; The jump table of WorldLeaderLeavesCraft.
    %at($C234A3, $C234A3)
WorldLeaderLeaveKind:
    dw lo16(WorldLeaderLeavesNothing)
    dw lo16(WorldLeaderLeavesNothing)
    dw lo16(WorldLeaderLeavesEpoch)
    dw lo16(WorldLeaderLeavesDactyl)

; The jump table of WorldLeaderBoardStart.
    %at($C237CA, $C237CA)
WorldLeaderBoardKind:
    dw lo16(WorldLeaderBoardNoCraft)
    dw lo16(WorldLeaderBoardCraftOne)
    dw lo16(WorldLeaderBoardEpoch)
    dw lo16(WorldLeaderBoardDactyl)

; The jump table of WorldCraftCountBoarder.
    %at($C23ABA, $C23ABA)
WorldCraftCountKind:
    dw lo16(WorldCraftCountNone)
    dw lo16(WorldCraftCountNone)
    dw lo16(WorldEpochCountBoarder)
    dw lo16(WorldDactylCountBoarder)
