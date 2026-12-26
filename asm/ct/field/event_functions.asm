; Event commands that start another object's functions, and the one that ends a function. An object's
; script has up to 16 functions. Each runs at a level from 0 (most urgent) to 7 (nothing running); a
; function begun at a more urgent level interrupts the one under way, whose position is saved under its own
; level.

; @routine C0:5F74 EventReturn
; WHAT IT DOES: Event command $00: ends the function that is running. The object goes on with what the
; function had interrupted.
; HOW: The place saved for the level that ends is cleared; then the levels after it are looked through for
; the next one with a position saved. At level 7 there is nothing to go back to, and the command stays
; where it is as the object's rest. The start-up scripts never come here: they stop at the command itself.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; c = go on this frame.
    %at($C05F74, $C05F74)
EventReturn:
    ldx.b current_object
    lda.w object_script_level,x
    cmp.b #$07
    beq .L2
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$20
    clc
    lda.w RDMPYL
    adc.b current_object
    tax
    lda.w #$0000
    sta.l saved_script_positions,x
.L1:
    txa
    clc
    adc.w #$0080
    sep #$20
    ldx.b current_object
    inc.w object_script_level,x
    rep #$20
    tax
    lda.l saved_script_positions,x
    beq .L1
    ldx.b current_object
    tax
    sep #$20
    sec
    rts
.L2:
    tyx
    clc
    rts

; @routine C0:5FB6 EventCall
; WHAT IT DOES: Event command $02: has another object run one of its functions, and goes on without waiting.
; HOW: Reads the object and leaves the rest to the common part.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C05FB6, $C05FB6)
EventCall:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x

; @routine C0:5FBE EventCallObject
; WHAT IT DOES: Has an object run one of its functions at the level asked for, now or as soon as it can.
; HOW: Nothing happens if the object's functions are switched off, it is out of play, or its script is
; switched off. If the level is more urgent than what the object is at, it is interrupted at once. If it is
; the same, the call is lost. If it is less urgent, the function's start is saved as if it had been
; interrupted, so that it runs later, unless something is saved for that level already.
; WAITS: no.
; Entry: a = the object; y = the script position of that byte. Exit: x = the next command's; y = its low
; byte; c = true.
    %at($C05FBE, $C05FBE)
EventCallObject:
    sta.b field_scratch_count
    tax
    stz.b field_scratch_high
    lda.w object_functions_off,x
    bne .L1
    lda.w object_type,x
    bmi .L1
    lda.w object_script_delay,x
    bmi .L1
    lda.w object_script_level,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_row
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_df
    cmp.b field_scratch_word
    beq .L2
    bcs .L3
    lda.b field_scratch_word
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$20
    clc
    lda.w RDMPYL
    adc.b field_scratch_count
    sta.b field_scratch_e1
    ldx.b field_scratch_count
    lda.w object_script_position,x
    ldx.b field_scratch_e1
    sta.l saved_script_positions,x
    lda.b field_scratch_count
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_place_2
    lda.b field_scratch_row
    and.w #$000F
    asl a
    clc
    adc.b field_scratch_place_2
    tax
    lda.l script_data,x
    ldx.b field_scratch_count
    sta.w object_script_position,x
    sep #$20
    lda.b field_scratch_df
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    bra .L2
.L1:
    iny
.L2:
    iny
    tyx
    sec
    rts
.L3:
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$20
    clc
    lda.w RDMPYL
    adc.b field_scratch_count
    sta.b field_scratch_e1
    tax
    lda.l saved_script_positions,x
    bne .L4
    lda.b field_scratch_count
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_place_2
    lda.b field_scratch_row
    and.w #$000F
    asl a
    clc
    adc.b field_scratch_place_2
    tax
    lda.l script_data,x
    ldx.b field_scratch_e1
    sta.l saved_script_positions,x
.L4:
    sep #$20
    iny
    tyx
    sec
    rts

; @routine C0:607E EventCallWaitStart
; WHAT IT DOES: Event command $03: has another object run one of its functions, and waits until the function
; has begun.
; HOW: Reads the object and leaves the rest to the common part.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
    %at($C0607E, $C0607E)
EventCallWaitStart:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x

; @routine C0:6086 EventCallObjectWaitStart
; WHAT IT DOES: Has an object run one of its functions, and stays at the command until the object is free
; to begin.
; HOW: The function begins only if its level is more urgent than what the object is at; until then, and
; while the object's functions are switched off, the command comes up again. An object out of play or with
; its script switched off is not waited for.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: a = the object; y = the script position of the command. Exit: x = the next one, or the same; c =
; go on this frame.
    %at($C06086, $C06086)
EventCallObjectWaitStart:
    sta.b field_scratch_count
    tax
    stz.b field_scratch_high
    lda.w object_functions_off,x
    bne .L2
    lda.w object_type,x
    bmi .L1
    lda.w object_script_delay,x
    bmi .L1
    lda.w object_script_level,x
    sta.b field_scratch_word
    tyx
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_df
    cmp.b field_scratch_word
    beq .L2
    bcs .L2
    lda.b field_scratch_word
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$20
    clc
    lda.w RDMPYL
    adc.b field_scratch_count
    sta.b field_scratch_e1
    ldx.b field_scratch_count
    lda.w object_script_position,x
    ldx.b field_scratch_e1
    sta.l saved_script_positions,x
    lda.b field_scratch_count
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_place_2
    lda.b field_scratch_row
    and.w #$000F
    asl a
    clc
    adc.b field_scratch_place_2
    tax
    lda.l script_data,x
    ldx.b field_scratch_count
    sta.w object_script_position,x
    sep #$20
    lda.b field_scratch_df
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
.L1:
    tyx
    inx
    inx
    inx
    sec
    rts
.L2:
    tyx
    clc
    rts

; @routine C0:6109 EventCallWaitEnd
; WHAT IT DOES: Event command $04: has another object run one of its functions, and waits until the function
; is over.
; HOW: A flag of the calling object says which half it is in: first the function has to begin, then to end.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
    %at($C06109, $C06109)
EventCallWaitEnd:
    ldx.b current_object
    lda.l object_awaits_call,x
    beq EventCallWaitEndBegin
    brl EventCallWaitEndGoOn

; @routine C0:6114 EventSkipCall
; WHAT IT DOES: Goes on after a call to an object that cannot answer.
; HOW: The command is three bytes long.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C06114, $C06114)
EventSkipCall:
    tyx
    inx
    inx
    inx
    sec
    rts

; @routine C0:611A EventCallWaitEndBegin
; WHAT IT DOES: The first half of a call that waits for the end: reads which object is called.
; HOW: Leaves the rest to the common part.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
    %at($C0611A, $C0611A)
EventCallWaitEndBegin:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x

; @routine C0:6122 EventCallObjectWaitEnd
; WHAT IT DOES: Begins a function of another object for a caller that will wait until it is over.
; HOW: As when only the beginning is waited for; but once the function has begun, the calling object's flag
; is set and the command stays where it is, to wait for the end from the next turn on.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: a = the object; y = the script position of the command. Exit: x = the same one and c = false, or
; the next one and c = true if the object is out of play or its script is switched off.
    %at($C06122, $C06122)
EventCallObjectWaitEnd:
    sta.b field_scratch_count
    stz.b field_scratch_high
    tax
    lda.w object_functions_off,x
    bne .L1
    lda.w object_type,x
    bmi EventSkipCall
    lda.w object_script_delay,x
    bmi EventSkipCall
    lda.w object_script_level,x
    sta.b field_scratch_word
    tyx
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_df
    cmp.b field_scratch_word
    beq .L1
    bcs .L1
    lda.b field_scratch_word
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$20
    clc
    lda.w RDMPYL
    adc.b field_scratch_count
    sta.b field_scratch_e1
    ldx.b field_scratch_count
    lda.w object_script_position,x
    ldx.b field_scratch_e1
    sta.l saved_script_positions,x
    lda.b field_scratch_count
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_place_2
    lda.b field_scratch_row
    and.w #$000F
    asl a
    clc
    adc.b field_scratch_place_2
    tax
    lda.l script_data,x
    ldx.b field_scratch_count
    sta.w object_script_position,x
    sep #$20
    lda.b field_scratch_df
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    lda.b #$01
    ldx.b current_object
    sta.l object_awaits_call,x
.L1:
    tyx
    clc
    rts

; @routine C0:61A7 EventCallWaitEndGoOn
; WHAT IT DOES: The second half of a call that waits for the end: reads which object is called.
; HOW: Leaves the rest to the common part.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; c = go on this frame.
    %at($C061A7, $C061A7)
EventCallWaitEndGoOn:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x

; @routine C0:61AF EventAwaitObject
; WHAT IT DOES: Waits until an object is through with the function it was called for.
; HOW: It is through when it is at a less urgent level than the call's. It is not waited for either when it
; is out of play or its script is switched off. Then the calling object's flag is cleared.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: a = the object; y = the script position of the command. Exit: x = the next one, or the same; c =
; go on this frame.
    %at($C061AF, $C061AF)
EventAwaitObject:
    sta.b field_scratch_count
    stz.b field_scratch_high
    tax
    lda.w object_type,x
    bmi .L1
    lda.w object_script_delay,x
    bmi .L1
    lda.w object_script_level,x
    sta.b field_scratch_word
    tyx
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_df
    cmp.b field_scratch_word
    beq .L2
    bcs .L2
.L1:
    lda.b #$00
    ldx.b current_object
    sta.l object_awaits_call,x
    tyx
    inx
    inx
    inx
    sec
    rts
.L2:
    tyx
    clc
    rts

; @routine C0:61E9 EventCallMember
; WHAT IT DOES: Event command $05: as $02, but the object is the party's first, second or third member.
; HOW: The byte is twice the member's place in the party; a table gives his object. A place with nobody in
; it is passed over.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C061E9, $C061E9)
EventCallMember:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    bmi .L1
    brl EventCallObject
.L1:
    iny
    iny
    tyx
    sec
    rts

; @routine C0:61FE EventCallMemberWaitStart
; WHAT IT DOES: Event command $06: as $03, but the object is the party's first, second or third member.
; HOW: The byte is twice the member's place in the party. A place with nobody in it is passed over.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; y = the low byte it
; was read with; c = go on this frame.
    %at($C061FE, $C061FE)
EventCallMemberWaitStart:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    bmi .L1
    brl EventCallObjectWaitStart
.L1:
    iny
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6214 EventCallMemberWaitEnd
; WHAT IT DOES: Event command $07: as $04, but the object is the party's first, second or third member.
; HOW: The byte is twice the member's place in the party. A place with nobody in it is passed over, but
; only in the first half: once the function has begun, the place is taken as it is.
; WAITS: no; the command is tried again in the object's next turn.
; Entry: y = the script position of the command. Exit: x = the next one, or the same; y = the low byte it
; was read with; c = go on this frame.
    %at($C06214, $C06214)
EventCallMemberWaitEnd:
    ldx.b current_object
    lda.l object_awaits_call,x
    bne .L2
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    bmi .L1
    brl EventCallObjectWaitEnd
.L1:
    iny
    iny
    iny
    tyx
    sec
    rts
.L2:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    brl EventAwaitObject
