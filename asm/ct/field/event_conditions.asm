; Event commands that go on or jump by what is so at the moment: whether an object shows, whether it is on
; the screen, and which buttons are down or have been pressed. A jump's distance is one byte, counted from
; that byte itself.

; @routine C0:662C EventIfShown
; WHAT IT DOES: Event command $27: goes on if an object shows; jumps if not.
; HOW: Object, distance.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C0662C, $C0662C)
EventIfShown:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w object_on_screen,x
    beq .L1
    tyx
    inx
    inx
    sec
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:6655 EventIfOnScreen
; WHAT IT DOES: Event command $28: goes on if an object stands well inside the picture, where a battle
; could be fought with it; jumps if not.
; HOW: Object, distance. The picture's first tile is half the scrolling's count of 8-dot units. The object
; must be 2 to 13 columns and 2 to 12 rows from it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C06655, $C06655)
EventIfOnScreen:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w view_left
    lsr a
    sta.b field_scratch_count
    lda.w view_top
    lsr a
    sta.b field_scratch_row
    lda.w object_map_column,x
    sec
    sbc.b field_scratch_count
    beq .L1
    cmp.b #$01
    beq .L1
    cmp.b #$0E
    bcs .L1
    lda.w object_map_row,x
    sec
    sbc.b field_scratch_row
    beq .L1
    cmp.b #$01
    beq .L1
    cmp.b #$0D
    bcs .L1
    tyx
    inx
    inx
    sec
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:66A5 EventIfAnyButton
; WHAT IT DOES: Event command $2D: goes on if any button is held down; jumps if none is.
; HOW: Both bytes of the pad as the player has set it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066A5, $C066A5)
EventIfAnyButton:
    iny
    lda.w action_held
    bne EventSkipJump
    lda.w action_held_low
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66B2 EventIfDashHeld
; WHAT IT DOES: Event command $30: goes on if the dash button is held down; jumps if not.
; HOW: One bit of the pad as the player has set it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066B2, $C066B2)
EventIfDashHeld:
    iny
    lda.w action_held
    bit.b #$02
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66BC EventIfConfirmHeld
; WHAT IT DOES: Event command $31: goes on if the confirm button is held down; jumps if not.
; HOW: One bit of the pad as the player has set it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066BC, $C066BC)
EventIfConfirmHeld:
    iny
    lda.w action_held
    bit.b #$80
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66C6 EventIfAHeld
; WHAT IT DOES: Event command $34: goes on if the A button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066C6, $C066C6)
EventIfAHeld:
    iny
    lda.w pad_held
    bit.b #$80
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66D0 EventJumpFrom
; WHAT IT DOES: Takes the jump of a condition that is not so.
; HOW: The distance is counted from the byte that holds it.
; WAITS: no.
; Entry: y = the script position of the distance. Exit: x = the position to go on at; c = true.
    %at($C066D0, $C066D0)
EventJumpFrom:
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:66E5 EventIfBHeld
; WHAT IT DOES: Event command $35: goes on if the B button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066E5, $C066E5)
EventIfBHeld:
    iny
    lda.w pad_held
    bit.b #$08
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66EF EventIfXHeld
; WHAT IT DOES: Event command $36: goes on if the X button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066EF, $C066EF)
EventIfXHeld:
    iny
    lda.w pad_held
    bit.b #$40
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:66F9 EventIfYHeld
; WHAT IT DOES: Event command $37: goes on if the Y button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C066F9, $C066F9)
EventIfYHeld:
    iny
    lda.w pad_held
    bit.b #$04
    beq EventJumpFrom

; @routine C0:6701 EventSkipJump
; WHAT IT DOES: Goes on with the script after a jump that is not taken.
; HOW: The distance is one byte.
; WAITS: no.
; Entry: y = the script position of the distance. Exit: x = the next one; y = its low byte; c = true.
    %at($C06701, $C06701)
EventSkipJump:
    iny
    tyx
    sec
    rts

; @routine C0:6705 EventIfLHeld
; WHAT IT DOES: Event command $38: goes on if the L button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06705, $C06705)
EventIfLHeld:
    iny
    lda.w pad_held
    bit.b #$20
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:670F EventIfRHeld
; WHAT IT DOES: Event command $39: goes on if the R button is held down; jumps if not.
; HOW: One bit of the pad as it is.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C0670F, $C0670F)
EventIfRHeld:
    iny
    lda.w pad_held
    bit.b #$10
    beq EventJumpFrom
    bra EventSkipJump

; @routine C0:6719 EventIfDashPressed
; WHAT IT DOES: Event command $3B: goes on if the dash button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as the player has set it, until a script asks for them; the bit
; found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06719, $C06719)
EventIfDashPressed:
    iny
    lda.b script_action_pressed
    and.b #$02
    beq EventJumpFrom
    trb.b script_action_pressed
    bra EventSkipJump

; @routine C0:6724 EventIfConfirmPressed
; WHAT IT DOES: Event command $3C: goes on if the confirm button has been pressed since a script last
; asked; jumps if not.
; HOW: Presses are gathered, for the pad as the player has set it, until a script asks for them; the bit
; found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06724, $C06724)
EventIfConfirmPressed:
    iny
    lda.b script_action_pressed
    and.b #$80
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_action_pressed
    bra EventSkipJump

; @routine C0:6732 EventIfAPressed
; WHAT IT DOES: Event command $3F: goes on if the A button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06732, $C06732)
EventIfAPressed:
    iny
    lda.b script_pad_pressed
    and.b #$80
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed
    bra EventSkipJump

; @routine C0:6740 EventIfBPressed
; WHAT IT DOES: Event command $40: goes on if the B button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06740, $C06740)
EventIfBPressed:
    iny
    lda.b script_pad_pressed
    and.b #$08
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed
    bra EventSkipJumpAfterPress

; @routine C0:674E EventIfXPressed
; WHAT IT DOES: Event command $41: goes on if the X button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C0674E, $C0674E)
EventIfXPressed:
    iny
    lda.b script_pad_pressed
    and.b #$40
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed
    bra EventSkipJumpAfterPress

; @routine C0:675C EventIfYPressed
; WHAT IT DOES: Event command $42: goes on if the Y button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C0675C, $C0675C)
EventIfYPressed:
    iny
    lda.b script_pad_pressed
    and.b #$04
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed
    bra EventSkipJumpAfterPress

; @routine C0:676A EventIfLPressed
; WHAT IT DOES: Event command $43: goes on if the L button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C0676A, $C0676A)
EventIfLPressed:
    iny
    lda.b script_pad_pressed
    and.b #$20
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed
    bra EventSkipJumpAfterPress

; @routine C0:6778 EventIfRPressed
; WHAT IT DOES: Event command $44: goes on if the R button has been pressed since a script last asked;
; jumps if not.
; HOW: Presses are gathered, for the pad as it is, until a script asks for them; the bit found is cleared.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06778, $C06778)
EventIfRPressed:
    iny
    lda.b script_pad_pressed
    and.b #$10
    bne .L1
    brl EventJumpFrom
.L1:
    trb.b script_pad_pressed

; @routine C0:6784 EventSkipJumpAfterPress
; WHAT IT DOES: Goes on with the script after a jump that is not taken.
; HOW: A second copy of the routine that does this for the other conditions.
; WAITS: no.
; Entry: y = the script position of the last byte used. Exit: x = the next one; y = its low byte; c = true.
    %at($C06784, $C06784)
EventSkipJumpAfterPress:
    iny
    tyx
    sec
    rts
