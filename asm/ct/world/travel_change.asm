; Getting on and off the Epoch and the Dactyls: the object that watches for it and counts who is aboard.

; @routine C2:309E WorldTravelRun
; WHAT IT DOES: The routine of the object that watches for getting on and off, once a frame.
; HOW: Only in the main loop's two walking states, and while no script leads the party. How the
; party travels is noted, so the others can see it change, and picks one of six routines.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2309E, $C2309E)
WorldTravelRun:
    lda.w world_main_state
    cmp.b #$01
    beq .L1
    cmp.b #$00
    beq .L1
    clc
    rts
.L1:
    lda.w world_guidance
    beq .L2
    clc
    rts
.L2:
    lda.w world_travel_by
    sta.w world_travel_by_before
    tdc
    lda.w world_travel_by
    asl a
    tax
    jmp.w (WorldTravelBy,x)

; @routine C2:30CD WorldTravelOnFoot
; WHAT IT DOES: On foot: if the button is pressed beside the Epoch or the Dactyls, the party gets
; on.
; HOW: The Epoch has to be in this world, and the leader's box has to touch it. At one point
; of the story ($D2) a script is started instead. The Dactyls are looked at after that, only in
; their own world.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C230CD, $C230CD)
WorldTravelOnFoot:
    rep #$20
    lda.w world_pad
    bit.w #$0080
    bne .L1
    jmp.w .L4
.L1:
    sep #$20
    ldx.w world_walker_places
    stx.b world_look_x
    ldx.w world_walker_places+2
    stx.b world_look_y_or_script_wait
    ldx.w #$324C
    stx.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    lda.w world_epoch_status
    bpl .L3
    rep #$20
    lda.w place_number
    and.w #$01FF
    cmp.w world_of_epoch
    sep #$20
    bne .L3
    ldx.w world_epoch_x
    stx.b world_other_x
    ldx.w world_epoch_y
    stx.b world_other_y_or_animation_wait
    ldx.w #$3254
    stx.b world_tile_kinds_pointer
    lda.b #$C2
    sta.b world_tile_kinds_bank
    rep #$20
    jsr.w WorldThingsTouch
    sep #$20
    bcc .L3
    lda.w world_story_point
    cmp.b #$D2
    beq .L2
    lda.b #$02
    sta.w world_craft_kind
    lda.b #$04
    sta.w world_travel_by
    stz.w world_place_name
    stz.w world_place_name_again
    ldx.w #$FFFF
    stx.w world_exit_found
    stx.w world_event_found
    stx.w world_mark_found
    stz.w world_found_signs
    stz.w world_place_signs
    bra .L4
.L2:
    lda.b #$07
    sta.w world_main_state
    lda.b #$C2
    ldx.w #$31A8
    jsr.w WorldStartScript
    clc
    rts
.L3:
    lda.w world_dactyl_status
    bpl .L4
    ldx.w place_number
    and.b #$FF
    cpx.w #$01F3
    bne .L4
    ldx.w world_dactyl_x
    stx.b world_other_x
    ldx.w world_dactyl_y
    stx.b world_other_y_or_animation_wait
    ldx.w #$325C
    stx.b world_tile_kinds_pointer
    lda.b #$C2
    sta.b world_tile_kinds_bank
    rep #$20
    jsr.w WorldThingsTouch
    sep #$20
    bcc .L4
    stz.w world_place_name
    stz.w world_place_name_again
    ldx.w #$FFFF
    stx.w world_exit_found
    stx.w world_event_found
    stx.w world_mark_found
    stz.w world_found_signs
    stz.w world_place_signs
    lda.b #$03
    sta.w world_craft_kind
    lda.b #$04
    sta.w world_travel_by
.L4:
    clc
    rts

; @routine C2:31B2 WorldTravelNothing
; WHAT IT DOES: A way to travel (1) that nothing has to be done for.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C231B2, $C231B2)
WorldTravelNothing:
    clc
    rts

; @routine C2:31B4 WorldTravelInEpoch
; WHAT IT DOES: In the Epoch: once it no longer carries the party, everybody gets off.
; HOW: Looks at the flag in the Epoch's own byte.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C231B4, $C231B4)
WorldTravelInEpoch:
    lda.w world_epoch_status
    bit.b #$40
    bne .L1
    lda.b #$05
    sta.w world_travel_by
.L1:
    clc
    rts

; @routine C2:31C2 WorldTravelOnDactyls
; WHAT IT DOES: On the Dactyls: once they no longer carry the party, everybody gets off.
; HOW: Looks at the flag in the Dactyls' own byte.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C231C2, $C231C2)
WorldTravelOnDactyls:
    lda.w world_dactyl_status
    bit.b #$40
    bne .L1
    lda.b #$05
    sta.w world_travel_by
.L1:
    clc
    rts

; @routine C2:31D0 WorldTravelGettingOn
; WHAT IT DOES: While the party gets on: counts its members and goes on by the craft.
; HOW: An empty place in the party has the top bit set. The number goes to $00.
; WAITS: no.
; Entry: a, whose high byte (0 in the game) joins the index. Exit: carry clear: the object
; stays.
    %at($C231D0, $C231D0)
WorldTravelGettingOn:
    stz.b world_argument_1
    lda.l party_members
    bmi .L1
    inc.b world_argument_1
.L1:
    lda.l party_members+1
    bmi .L2
    inc.b world_argument_1
.L2:
    lda.l party_members+2
    bmi .L3
    inc.b world_argument_1
.L3:
    lda.w world_craft_kind
    asl a
    tax
    jmp.w (WorldGettingOnKind,x)

; @routine C2:31FA WorldGettingOnNothing
; WHAT IT DOES: Getting on with no craft named: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C231FA, $C231FA)
WorldGettingOnNothing:
    clc
    rts

; @routine C2:31FC WorldGettingOnEpoch
; WHAT IT DOES: Once all members have reached the Epoch, the party travels in it.
; HOW: The Epoch's byte holds how many are aboard.
; WAITS: no.
; Entry: the party's number at $00. Exit: carry clear: the object stays.
    %at($C231FC, $C231FC)
WorldGettingOnEpoch:
    lda.w world_epoch_status
    and.b #$03
    cmp.b world_argument_1
    bne .L1
    lda.b #$02
    sta.w world_travel_by
.L1:
    clc
    rts

; @routine C2:320C WorldGettingOnDactyls
; WHAT IT DOES: Once all members have reached the Dactyls, the party travels on them.
; HOW: The Dactyls' byte holds how many are aboard.
; WAITS: no.
; Entry: the party's number at $00. Exit: carry clear: the object stays.
    %at($C2320C, $C2320C)
WorldGettingOnDactyls:
    lda.w world_dactyl_status
    and.b #$03
    cmp.b world_argument_1
    bne .L1
    lda.b #$03
    sta.w world_travel_by
.L1:
    clc
    rts

; @routine C2:321C WorldTravelGettingOff
; WHAT IT DOES: While the party gets off: goes on by the craft.
; HOW: The craft picks one of four routines.
; WAITS: no.
; Entry: a, whose high byte (0 in the game) joins the index. Exit: carry clear: the object
; stays.
    %at($C2321C, $C2321C)
WorldTravelGettingOff:
    lda.w world_craft_kind
    asl a
    tax
    jmp.w (WorldGettingOffKind,x)

; @routine C2:322C WorldGettingOffNothing
; WHAT IT DOES: Getting off with no craft named: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2322C, $C2322C)
WorldGettingOffNothing:
    clc
    rts

; @routine C2:322E WorldGettingOffEpoch
; WHAT IT DOES: Once all members have left the Epoch, the party is on foot again.
; HOW: The Epoch's byte holds how many are aboard.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2322E, $C2322E)
WorldGettingOffEpoch:
    lda.w world_epoch_status
    and.b #$03
    bne .L1
    stz.w world_travel_by
    stz.w world_craft_kind
.L1:
    clc
    rts

; @routine C2:323D WorldGettingOffDactyls
; WHAT IT DOES: Once all members have left the Dactyls, the party is on foot again.
; HOW: The Dactyls' byte holds how many are aboard.
; WAITS: no.
; Entry: nothing. Exit: carry clear: the object stays.
    %at($C2323D, $C2323D)
WorldGettingOffDactyls:
    lda.w world_dactyl_status
    and.b #$03
    bne .L1
    stz.w world_travel_by
    stz.w world_craft_kind
.L1:
    clc
    rts

; The jump table of WorldTravelRun.
    %at($C230C1, $C230C1)
WorldTravelBy:
    dw lo16(WorldTravelOnFoot)
    dw lo16(WorldTravelNothing)
    dw lo16(WorldTravelInEpoch)
    dw lo16(WorldTravelOnDactyls)
    dw lo16(WorldTravelGettingOn)
    dw lo16(WorldTravelGettingOff)

; The jump table of WorldTravelGettingOn.
    %at($C231F2, $C231F2)
WorldGettingOnKind:
    dw lo16(WorldGettingOnNothing)
    dw lo16(WorldGettingOnNothing)
    dw lo16(WorldGettingOnEpoch)
    dw lo16(WorldGettingOnDactyls)

; The jump table of WorldTravelGettingOff.
    %at($C23224, $C23224)
WorldGettingOffKind:
    dw lo16(WorldGettingOffNothing)
    dw lo16(WorldGettingOffNothing)
    dw lo16(WorldGettingOffEpoch)
    dw lo16(WorldGettingOffDactyls)
