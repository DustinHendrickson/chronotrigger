; The followers getting on and off a craft on the world map: the walk to where the leader got on,
; by a planned way of two legs, and stepping out again where the craft stands.

; @routine C2:3B6A WorldFollowerBoards
; WHAT IT DOES: A follower is on the way to a craft to get on.
; HOW: The object's state picks the handler: start, walk across, walk up or down, on board.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23B6A, $C23B6A)
WorldFollowerBoards:
    ldx.b world_current_object
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldFollowerBoardState,x)

; @routine C2:3B7C WorldFollowerLeavesCraft
; WHAT IT DOES: A follower gets off the craft.
; HOW: The kind of craft picks the handler.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
    %at($C23B7C, $C23B7C)
WorldFollowerLeavesCraft:
    lda.w world_craft_kind
    asl a
    tax
    jmp.w (WorldFollowerLeaveKind,x)

; @routine C2:3B8C WorldFollowerLeavesNothing
; WHAT IT DOES: Nothing: there is no craft to get off.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23B8C, $C23B8C)
WorldFollowerLeavesNothing:
    clc
    rts

; @routine C2:3B8E WorldFollowerLeavesEpoch
; WHAT IT DOES: A follower steps out of the Epoch, right where it stands.
; HOW: The state starts over, the follower gets the Epoch's place, and there is one aboard less.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23B8E, $C23B8E)
WorldFollowerLeavesEpoch:
    ldx.b world_current_object
    stz.w world_object_state,x
    rep #$20
    lda.w world_epoch_x
    sta.w world_object_x,x
    lda.w world_epoch_y
    sta.w world_object_y,x
    sep #$20
    dec.w world_epoch_status
    clc
    rts

; @routine C2:3BA8 WorldFollowerLeavesDactyl
; WHAT IT DOES: A follower steps down from a Dactyl, where the leader's Dactyl stands.
; HOW: The state starts over, the follower gets that Dactyl's place, and there is one aboard less.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23BA8, $C23BA8)
WorldFollowerLeavesDactyl:
    ldx.b world_current_object
    stz.w world_object_state,x
    rep #$20
    lda.w world_dactyl_x
    sta.w world_object_x,x
    lda.w world_dactyl_y
    sta.w world_object_y,x
    sep #$20
    dec.w world_dactyl_status
    clc
    rts

; @routine C2:3DE5 WorldFollowerBoardStart
; WHAT IT DOES: A follower sets out for the craft.
; HOW: The party's place on whole tiles is the target; the way there is planned, turned to and shown
; as when following the leader, and the first leg begins in the same frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23DE5, $C23DE5)
WorldFollowerBoardStart:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldFollowerTargetParty
    jsr.w WorldFollowerDistance
    jsr.w WorldFollowerPlan
    jsr.w WorldFollowerFirstLeg
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    stz.w world_object_frames,x
    stz.w world_sprite_x_or_work_word,x
    lda.w world_object_plan,x
    bit.b #$10
    beq .L1
    lda.b #$01
    sta.w world_object_state,x
    bra WorldFollowerBoardAcross
.L1:
    lda.b #$02
    sta.w world_object_state,x
    jmp.w WorldFollowerBoardVertical

; @routine C2:3E17 WorldFollowerBoardAcross
; WHAT IT DOES: A follower walks a leg to the left or right on its way to the craft.
; HOW: At the end of the leg the second leg begins, if there is one. When the way is done and the
; follower stands where the party does, it is on board; if not, it plans again.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23E17, $C23E17)
WorldFollowerBoardAcross:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    cmp.w world_object_target_x,x
    beq .L1
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jmp.w .L4
.L1:
    lda.w world_object_plan,x
    and.w #$000F
    dec a
    beq .L2
    sep #$20
    sta.w world_object_plan,x
    lda.b #$02
    sta.w world_object_state,x
    rep #$20
    jsr.w WorldFollowerGoVertical
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    bra .L4
.L2:
    lda.w world_object_x,x
    cmp.w world_walker_places
    bne .L3
    lda.w world_object_y,x
    cmp.w world_walker_places+2
    bne .L3
    sep #$20
    jsr.w WorldCraftCountBoarder
    ldx.b world_current_object
    lda.b #$03
    sta.w world_object_state,x
    rep #$20
    bra .L4
.L3:
    sep #$20
    stz.w world_object_state,x
    jsr.w WorldFollowerShowStanding
    rep #$20
.L4:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:3E7B WorldFollowerBoardVertical
; WHAT IT DOES: A follower walks a leg up or down on its way to the craft.
; HOW: Like the leg across, with the other coordinate; a second leg goes left or right.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C23E7B, $C23E7B)
WorldFollowerBoardVertical:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_y,x
    cmp.w world_object_target_y,x
    beq .L1
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jmp.w .L4
.L1:
    lda.w world_object_plan,x
    and.w #$000F
    dec a
    beq .L2
    sep #$20
    sta.w world_object_plan,x
    lda.b #$01
    sta.w world_object_state,x
    rep #$20
    jsr.w WorldFollowerGoAcross
    jsr.w WorldFollowerTurn
    jsr.w WorldFollowerShowWalking
    bra .L4
.L2:
    lda.w world_object_x,x
    cmp.w world_walker_places
    bne .L3
    lda.w world_object_y,x
    cmp.w world_walker_places+2
    bne .L3
    sep #$20
    jsr.w WorldCraftCountBoarder
    ldx.b world_current_object
    lda.b #$03
    sta.w world_object_state,x
    rep #$20
    bra .L4
.L3:
    sep #$20
    stz.w world_object_state,x
    jsr.w WorldFollowerShowStanding
    rep #$20
.L4:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:3EDF WorldFollowerAboard
; WHAT IT DOES: The follower is on board.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23EDF, $C23EDF)
WorldFollowerAboard:
    clc
    rts

; @routine C2:3F94 WorldFollowerTargetParty
; WHAT IT DOES: The follower's target becomes the party's place, on a whole tile.
; HOW: Drops the low three bits of x and y.
; WAITS: no.
; Entry: x: the follower's slot. Exit: nothing.
    %at($C23F94, $C23F94)
WorldFollowerTargetParty:
    lda.w world_walker_places
    and.w #$FFF8
    sta.w world_object_target_x,x
    lda.w world_walker_places+2
    and.w #$FFF8
    sta.w world_object_target_y,x
    rts

; The jump table of WorldFollowerBoards.
    %at($C23B74, $C23B74)
WorldFollowerBoardState:
    dw lo16(WorldFollowerBoardStart)
    dw lo16(WorldFollowerBoardAcross)
    dw lo16(WorldFollowerBoardVertical)
    dw lo16(WorldFollowerAboard)

; The jump table of WorldFollowerLeavesCraft.
    %at($C23B84, $C23B84)
WorldFollowerLeaveKind:
    dw lo16(WorldFollowerLeavesNothing)
    dw lo16(WorldFollowerLeavesEpoch)
    dw lo16(WorldFollowerLeavesEpoch)
    dw lo16(WorldFollowerLeavesDactyl)
