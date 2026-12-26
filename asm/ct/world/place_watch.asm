; Watching whether the leader stands on an exit or on a place that starts something.

; @routine C2:3264 WorldPlaceWatchRun
; WHAT IT DOES: The routine of the object that watches for exits and places, once a frame.
; HOW: Who leads the party (0 the pad, 1 a script) is noted, so the others can see it change,
; and picks one of two routines.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23264, $C23264)
WorldPlaceWatchRun:
    sep #$20
    lda.w world_guidance
    sta.w world_guidance_before
    tdc
    lda.w world_guidance
    asl a
    tax
    jmp.w (WorldPlaceWatchBy,x)

; @routine C2:3279 WorldPlaceWatchWalking
; WHAT IT DOES: While the player walks: when the leader has reached a new tile, looks which exit
; and places are there and does what they say.
; HOW: The leader's object sets a flag for it, which is taken away. The place is made into
; big tiles. While the leader does not stand on a tile, nothing counts and no name is shown.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C23279, $C23279)
WorldPlaceWatchWalking:
    lda.w world_place_signs
    bit.b #$01
    beq .L1
    lda.b #$01
    trb.w world_place_signs
    rep #$20
    lda.w world_walker_places
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_argument_1
    lda.w world_walker_places+2
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_argument_2
    jsr.w WorldFindPlacesAtTile
    jsr.w WorldPlaceTriggersRun
.L1:
    lda.w world_place_signs
    bit.b #$02
    bne .L2
    stz.w world_place_name
    ldx.w #$FFFF
    stx.w world_exit_found
    stx.w world_event_found
    stx.w world_mark_found
.L2:
    clc
    rts

; @routine C2:32B7 WorldPlaceWatchScript
; WHAT IT DOES: While a script leads the party: gives the pad back once the script is done.
; HOW: The byte at $1B43 says so.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C232B7, $C232B7)
WorldPlaceWatchScript:
    lda.w world_event_over
    beq .L1
    stz.w world_guidance
    ldx.w #$FFFF
    stx.w world_exit_found
    stx.w world_event_found
    stx.w world_mark_found
.L1:
    clc
    rts

; @routine C2:32CD WorldFindPlacesAtTile
; WHAT IT DOES: Looks which exit and which two kinds of places are at a tile.
; HOW: Goes through the three lists. The offsets of the records found are kept, $FFFF for none.
; An empty list would be gone through as if it had 65536 records.
; WAITS: no.
; Entry: the tile at $00 and $01. Exit: nothing.
    %at($C232CD, $C232CD)
WorldFindPlacesAtTile:
    lda.w world_exit_count
    and.w #$00FF
    tay
    ldx.w #$0000
.L1:
    lda.l world_exits,x
    bit.w #$0080
    beq .L2
    and.w #$3F7F
    cmp.b world_argument_1
    beq .L3
.L2:
    txa
    clc
    adc.w #$0007
    tax
    dey
    bne .L1
    ldx.w #$FFFF
.L3:
    stx.w world_exit_found
    lda.w world_event_count
    and.w #$00FF
    tay
    ldx.w #$0000
.L4:
    lda.l world_events,x
    bit.w #$0080
    beq .L5
    and.w #$3F7F
    cmp.b world_argument_1
    beq .L6
.L5:
    txa
    clc
    adc.w #$0003
    tax
    dey
    bne .L4
    ldx.w #$FFFF
.L6:
    stx.w world_event_found
    lda.w world_mark_count
    and.w #$00FF
    tay
    ldx.w #$0000
.L7:
    lda.l world_marks,x
    bit.w #$0080
    beq .L8
    and.w #$3F7F
    cmp.b world_argument_1
    beq .L9
.L8:
    txa
    clc
    adc.w #$0003
    tax
    dey
    bne .L7
    ldx.w #$FFFF
.L9:
    stx.w world_mark_found
    rts

; The jump table of WorldPlaceWatchRun.
    %at($C23275, $C23275)
WorldPlaceWatchBy:
    dw lo16(WorldPlaceWatchWalking)
    dw lo16(WorldPlaceWatchScript)
