; Event commands that switch an object, its script or its functions on and off, and set how it moves.

; @routine C0:6240 EventFunctionsOff
; WHAT IT DOES: Event command $08: the object no longer answers: it can neither be talked to nor called.
; HOW: Sets a switch of the object at work.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C06240, $C06240)
EventFunctionsOff:
    ldx.b current_object
    lda.b #$01
    sta.w object_functions_off,x

; @routine C0:6247 EventNextCommand
; WHAT IT DOES: Goes on with the next byte of the script.
; HOW: Shared end of several commands.
; WAITS: no.
; Entry: y = the script position of the last byte used. Exit: x = the one after it; c = true.
    %at($C06247, $C06247)
EventNextCommand:
    tyx
    inx
    sec
    rts

; @routine C0:624B EventFunctionsOn
; WHAT IT DOES: Event command $09: the object answers again when it is talked to or called.
; HOW: Clears the switch that $08 sets.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C0624B, $C0624B)
EventFunctionsOn:
    ldx.b current_object
    lda.b #$00
    sta.w object_functions_off,x
    bra EventNextCommand

; @routine C0:6254 EventRemoveObject
; WHAT IT DOES: Event command $0A: takes an object out of play for good.
; HOW: Its type becomes $80, which every part of the field passes over, and it is no longer drawn.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C06254, $C06254)
EventRemoveObject:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$80
    sta.w object_type,x
    lda.b #$00
    sta.w object_drawing_state,x
    bra EventNextCommand

; @routine C0:6269 EventScriptOff
; WHAT IT DOES: Event command $0B: switches an object's script off.
; HOW: Sets the top bit of the frames between its turns. An object that switches itself off is done at
; once.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = go on this frame.
    %at($C06269, $C06269)
EventScriptOff:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w object_script_delay,x
    ora.b #$80
    sta.w object_script_delay,x
    cpx.b current_object
    bne EventNextCommand
    tyx
    inx
    clc
    rts

; @routine C0:6282 EventScriptOn
; WHAT IT DOES: Event command $0C: switches an object's script on again.
; HOW: Clears the top bit of the frames between its turns.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C06282, $C06282)
EventScriptOn:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w object_script_delay,x
    and.b #$7F
    sta.w object_script_delay,x
    bra EventNextCommandAfterSwitch

; @routine C0:6295 EventSetMoveSwitches
; WHAT IT DOES: Event command $0D: sets what may stop the object when it walks.
; HOW: The byte goes to the object's movement switches; bit 1 makes other solid objects stop it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C06295, $C06295)
EventSetMoveSwitches:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    ldx.b current_object
    sta.w object_move_switches,x
    bra EventNextCommandAfterSwitch

; @routine C0:62A4 EventSetArrival
; WHAT IT DOES: Event command $0E: sets how exactly the object's walks end.
; HOW: The byte goes to a place of the object that the walking commands ask when it nears its goal.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C062A4, $C062A4)
EventSetArrival:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    ldx.b current_object
    sta.w object_arrival_switches,x

; @routine C0:62B1 EventNextCommandAfterSwitch
; WHAT IT DOES: Goes on with the next byte of the script.
; HOW: Shared end of the three commands before it.
; WAITS: no.
; Entry: y = the script position of the last byte used. Exit: x = the one after it; c = true.
    %at($C062B1, $C062B1)
EventNextCommandAfterSwitch:
    tyx
    inx
    sec
    rts
