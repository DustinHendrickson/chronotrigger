; The world map's objects: 64 slots of 64 bytes, each with a routine that runs once a frame.

; @routine C2:0471 WorldClearObjects
; WHAT IT DOES: Frees all 64 object slots.
; HOW: Clears each slot's routine, and makes the first slot the current one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20471, $C20471)
WorldClearObjects:
    ldx.w #$0B30
    stx.b world_current_object
    ldy.w #$0040
    rep #$20
.L1:
    stz.w world_argument_1,x
    txa
    clc
    adc.w #$0040
    tax
    dey
    bne .L1
    sep #$20
    rts

; @routine C2:048A WorldStartObject
; WHAT IT DOES: Starts an object in the first free slot after the four kept ones.
; HOW: Goes on into the search, with 60 slots to look at.
; WAITS: no.
; Entry: x, the object's routine. Exit: x, the end of the slot (its address and 64); if
; none was free, the end of the last slot. Carry as the last sum left it: clear.
    %at($C2048A, $C2048A)
WorldStartObject:
    stx.b world_look_x
    rep #$20
    ldx.w #$0C30
    ldy.w #$003C

; @routine C2:0494 WorldFillFreeSlot
; WHAT IT DOES: Finds a free slot and puts an object into it.
; HOW: The new object starts with no frames counted and in state 0. The rest of its slot,
; from the return address of scripts on, is copied from the object that runs now, so it
; starts at the same place with the same picture and script. The routine wanted waits at $08.
; If no slot is free nothing is started, and the caller is not told: one that goes on
; writing to "its" slot writes to the last one.
; WAITS: no.
; Entry: x, the first slot to look at; y, how many. Exit: x, the end of the slot filled, or
; the end of the last one looked at; the carry of the last address sum, clear in practice.
    %at($C20494, $C20494)
WorldFillFreeSlot:
    lda.w world_argument_1,x
    beq .L1
    txa
    clc
    adc.w #$0040
    tax
    dey
    bne WorldFillFreeSlot
    sep #$20
    rts
.L1:
    lda.b world_look_x
    sta.w world_argument_1,x
    stz.w world_object_frames,x
    sep #$20
    stz.w world_object_state,x
    phb
    rep #$20
    clc
    txa
    adc.w #$0005
    tay
    clc
    lda.b world_current_object
    adc.w #$0005
    tax
    lda.w #$003A
    mvn $00,$00
    tyx
    sep #$20
    plb
    rts

; @routine C2:04CD WorldStartObjectInKeptSlot
; WHAT IT DOES: Starts an object in one of the first four slots, which are kept for the
; objects that have to run before the others.
; HOW: The same search as for any object, over those four.
; WAITS: no.
; Entry: x, the object's routine. Exit: x, the end of the slot, and the carry, as the search
; leaves them.
    %at($C204CD, $C204CD)
WorldStartObjectInKeptSlot:
    stx.b world_look_x
    rep #$20
    ldx.w #$0B30
    ldy.w #$0004
    bra WorldFillFreeSlot

; @routine C2:04D9 WorldStartScript
; WHAT IT DOES: Starts an object that runs a script.
; HOW: Its routine is the script interpreter; the script's address goes into the slot. If no
; slot was free the script lands in the last slot, whatever runs there.
; WAITS: no.
; Entry: a, the script's bank; x, its address. Exit: x, the slot; carry set.
    %at($C204D9, $C204D9)
WorldStartScript:
    sta.b world_argument_2
    stx.b world_look_y_or_script_wait
    ldx.w #lo16(WorldRunScript)
    jsr.w WorldStartObject
    rep #$20
    txa
    sec
    sbc.w #$0040
    tax
    lda.b world_look_y_or_script_wait
    sta.w world_object_script,x
    sep #$20
    lda.b world_argument_2
    sta.w world_object_script_bank,x
    stz.w world_look_y_or_script_wait,x
    rts

; @routine C2:04FB WorldStartScriptInKeptSlot
; WHAT IT DOES: Starts a script in one of the four kept slots.
; HOW: As for any script, with the search over those four.
; WAITS: no.
; Entry: a, the script's bank; x, its address. Exit: x, the slot; carry set.
    %at($C204FB, $C204FB)
WorldStartScriptInKeptSlot:
    sta.b world_argument_2
    stx.b world_look_y_or_script_wait
    ldx.w #lo16(WorldRunScript)
    jsr.w WorldStartObjectInKeptSlot
    rep #$20
    txa
    sec
    sbc.w #$0040
    tax
    lda.b world_look_y_or_script_wait
    sta.w world_object_script,x
    sep #$20
    lda.b world_argument_2
    sta.w world_object_script_bank,x
    stz.w world_look_y_or_script_wait,x
    rts

; @routine C2:051D WorldRunObjects
; WHAT IT DOES: Runs every object of the world map once: the leader, the followers, the
; Epoch, the scripts, the fades.
; HOW: Slot by slot. An object's routine is called through a pointer in work RAM. If it
; comes back with carry set the object is over and its slot free; otherwise its frame
; counter goes up. A slot filled during the pass runs in the same pass if it lies ahead.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2051D, $C2051D)
WorldRunObjects:
    ldx.w #$0B30
.L1:
    rep #$20
    lda.w world_argument_1,x
    bne .L3
.L2:
    txa
    clc
    adc.w #$0040
    tax
    cpx.w #$1B30
    bne .L1
    sep #$20
    rts
.L3:
    lda.w world_argument_1,x
    sta.b world_object_routine
    sep #$20
    stx.b world_current_object
    jsr.w WorldCallObject
    ldx.b world_current_object
    bcc .L4
    rep #$20
    stz.w world_argument_1,x
    bra .L2
.L4:
    rep #$20
    inc.w world_object_frames,x
    bra .L2

; @routine C2:0553 WorldCallObject
; WHAT IT DOES: Calls the routine of the object whose turn it is.
; HOW: Jumps through the pointer at $50.
; WAITS: no.
; Entry: x, the object's slot, also at $4E. Exit: carry set if the object is over.
    %at($C20553, $C20553)
WorldCallObject:
    jmp.w (world_object_routine)
