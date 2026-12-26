; Event commands that only let time pass: waits of a set length, the end of a turn, and the end of a
; script.

; @routine C0:2F96 EventWait
; WHAT IT DOES: Event command $AD: the object's script waits for a number of the object's turns.
; HOW: Counts one up each time the command is read, until the count is the number in the command.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02F96, $C02F96)
EventWait:
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
    cmp.l object_wait_turns,x
    beq .L1
    bcs .L2
    lda.b #$00
    sta.l object_wait_turns,x
    tyx
    sec
    rts
.L1:
    lda.b #$00
    sta.l object_wait_turns,x
    tyx
    inx
    inx
    sec
    rts
.L2:
    lda.l object_wait_turns,x
    inc a
    sta.l object_wait_turns,x
    tyx
    clc
    rts

; @routine C0:2FC6 EventWait4
; WHAT IT DOES: Event command $B9: waits for 4 turns.
; HOW: The common part with a set number.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02FC6, $C02FC6)
EventWait4:
    lda.b #$04
    bra EventWaitTurns

; @routine C0:2FCA EventWait8
; WHAT IT DOES: Event command $BA: waits for 8 turns.
; HOW: The common part with a set number.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02FCA, $C02FCA)
EventWait8:
    lda.b #$08
    bra EventWaitTurns

; @routine C0:2FCE EventWait32
; WHAT IT DOES: Event command $BD: waits for 32 turns.
; HOW: The common part with a set number.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02FCE, $C02FCE)
EventWait32:
    lda.b #$20
    bra EventWaitTurns

; @routine C0:2FD2 EventWait16
; WHAT IT DOES: Event command $BC: waits for 16 turns.
; HOW: The common part with a set number.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02FD2, $C02FD2)
EventWait16:
    lda.b #$10

; @routine C0:2FD4 EventWaitTurns
; WHAT IT DOES: The common part of the waits whose length is in the command's own number.
; HOW: Counts like the wait with a number, for a command of one byte.
; WAITS: by stopping the script for the frame.
; Entry: a = how many turns, y = the command. Exit: x = this command again, carry clear; or the next one,
; carry set.
    %at($C02FD4, $C02FD4)
EventWaitTurns:
    ldx.b current_object
    cmp.l object_wait_turns,x
    beq .L1
    bcs .L2
    lda.b #$00
    sta.l object_wait_turns,x
    tyx
    sec
    rts
.L1:
    lda.b #$00
    sta.l object_wait_turns,x
    tyx
    inx
    sec
    rts
.L2:
    lda.l object_wait_turns,x
    inc a
    sta.l object_wait_turns,x
    tyx
    clc
    rts

; @routine C0:353F EventEndTurn
; WHAT IT DOES: Event command $B1: the object is done for this frame and goes on after the command in the
; next.
; HOW: Only hands back where to go on.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = the next command, carry clear.
    %at($C0353F, $C0353F)
EventEndTurn:
    tyx
    inx
    clc
    rts

; @routine C0:3543 EventStayHere
; WHAT IT DOES: Event command $B2: the script stays at this command for ever; only another object, or the
; player, can start another of the object's functions.
; HOW: Hands back the command's own place.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear.
    %at($C03543, $C03543)
EventStayHere:
    tyx
    clc
    rts
