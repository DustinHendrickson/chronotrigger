; transfer.asm: taking songs, samples, tables and effects from the S-CPU while
; the driver runs.
;
; The S-CPU sends blocks. A block opens with a kind in port 1 and an address
; in ports 2 and 3; each step after it brings one to three bytes. Port 0
; counts the steps, always below $80, and the driver answers each with the
; same count. $E0 in port 0 ends a block and brings the next one's kind and
; address; $E0 in port 1 then ends the transfer.
;
; The routines that take data are quick because they store with fixed
; addresses that they write into their own instructions first. The C keeps
; such an address in a variable and writes the instructions as they do.

org !AT_ReceiveTransfer

; @routine SPC:100E ReceiveTransfer
; WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
; S-CPU into memory.
; HOW: Waits for the count that follows the last one; the last one itself is answered
; again, in case the S-CPU missed it. Port 1 is the block's kind, answered in port 1:
; $E0 ends the transfer, else its low three bits pick from TransferModes: 1 to 3 for
; that many bytes a step, 5 for three with the music playing on, 7 for moves within
; memory, the rest skip. An address below $1E00 is skipped too, to protect the driver.
; One in page $2F brings new effects, so those that play are stopped first. The kind's
; routine is entered by RET once the S-CPU has moved on, with the way back to the next
; block at $1029 pushed before it; port 1 then says $EE. While a song is being started
; the echo's time is counted between blocks.
; WAITS: for the S-CPU, at every step.
; Entry: X the last count, for a command its number. Exit: nothing kept; the ports
; cleared.
ReceiveTransfer:
    mov a,x
    inc a
    and a,#$7F
    mov.b !zTemp,a
.wait_count:
    mov.b a,!PORT0
    beq .wait_count
    cmp.b a,!PORT0
    bne .wait_count
    cmp.b x,!PORT0
    bne .compare
    mov.b !PORT0,x
    bra .wait_count
.compare:
    cmp.b a,!zTemp
    bne .wait_count
    mov x,a
    ; every kind's routine comes back here
.next_block:
    bbc !zModeFlags.0,.read_block
    call CountEchoTime
.read_block:
    movw ya,!PORT2
    movw !zTransferTo,ya
    mov.b a,!PORT1
    cmp a,#$E0
    beq .done
    mov.b !PORT1,a
    mov.b !PORT0,x
    and a,#$07
    asl a
    cmp y,#!SampleDirectory>>8
    bcc .protected
    cmp y,#!EffectTracks>>8
    bne .go
    push x
    push a
    call StopUpperEffects
    call StopLowerEffects
    pop a
    pop x
    bra .go
.protected:
    mov a,#$00
.go:
    mov y,a
    mov a,#.next_block>>8
    push a
    mov a,#.next_block&255
    push a
    mov.w a,TransferModes+1+y
    push a
    mov.w a,TransferModes+y
    push a
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    ; to the kind's routine
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,#$EE
    mov.b !PORT1,a
    ret
.done:
    mov !PORT1,#$00
    mov.b !PORT0,x
    jmp ClearPorts

; @routine SPC:107C ReceiveTriples
; WHAT IT DOES: Takes a block of three bytes a step: samples, songs and effects.
; HOW: Ports 1 to 3 are stored by three instructions whose addresses are written into
; them first and moved on every 128 bytes. The answer goes out after the first byte is
; safe, since the S-CPU writes port 1 last.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
; at $1029, X the block's end.
ReceiveTriples:
    movw ya,!zTransferTo
    mov.w .first+1,a
    mov.w .first+2,y
    mov.w .second+1,a
    mov.w .second+2,y
    mov.w .third+1,a
    mov.w .third+2,y
    mov y,#$00
    bra .store
.read_count:
    cmp.b x,!PORT0
    bne .read_again
.store:
    mov.b a,!PORT1
    ; the addresses in these three are written above
.first:
    mov.w !zTransferTo+y,a
    inc y
    mov.b !PORT0,x
    mov.b a,!PORT2
.second:
    mov.w !zTransferTo+y,a
    inc y
    mov.b a,!PORT3
.third:
    mov.w !zTransferTo+y,a
    inc y
    bmi .half_page
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    bpl .read_count
    cmp.b x,!PORT0
    bne .read_again
    cmp x,#$E0
    beq .done
    cmp x,#$FF
    bne .wait_change
    mov a,#$F0
    cbne !PORT1,.wait_change
    mov.b !zParam1,a
    jmp SetDriverMode
.half_page:
    mov a,y
    and a,#$7F
    mov y,a
    mov.w a,.first+1
    eor a,#$80
    bmi .store_low
    inc.w .first+2
    inc.w .second+2
    inc.w .third+2
.store_low:
    mov.w .first+1,a
    mov.w .second+1,a
    mov.w .third+1,a
    bra .wait_change
.done:
    ret

; @routine SPC:10EC ReceiveWhilePlaying
; WHAT IT DOES: Takes a block of three bytes a step without stopping the music: the game
; loads its other set of effects this way.
; HOW: ReceiveTriples again, but while it waits for the next step it looks at timer 0
; and gives every tick to TickInTransfer. Effects and commands stand still.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
; at $1029, X the block's end.
ReceiveWhilePlaying:
    movw ya,!zTransferTo
    mov.w .first+1,a
    mov.w .first+2,y
    mov.w .second+1,a
    mov.w .second+2,y
    mov.w .third+1,a
    mov.w .third+2,y
    mov y,#$00
    bra .store
.read_count:
    cmp.b x,!PORT0
    bne .read_again
.store:
    mov.b a,!PORT1
    ; the addresses in these three are written above
.first:
    mov.w !zTransferTo+y,a
    inc y
    mov.b !PORT0,x
    mov.b a,!PORT2
.second:
    mov.w !zTransferTo+y,a
    inc y
    mov.b a,!PORT3
.third:
    mov.w !zTransferTo+y,a
    inc y
    bmi .half_page
.look_at_timer:
    mov.b a,!COUNTER0
    beq .wait_change
    push x
    push y
    call TickInTransfer
    pop y
    pop x
.wait_change:
    cmp.b x,!PORT0
    beq .look_at_timer
.read_again:
    mov.b x,!PORT0
    bpl .read_count
    cmp.b x,!PORT0
    bne .read_again
    cmp x,#$E0
    beq .done
    cmp x,#$FF
    bne .look_at_timer
    mov a,#$F0
    cbne !PORT1,.look_at_timer
    mov.b !zParam1,a
    jmp SetDriverMode
.half_page:
    mov a,y
    and a,#$7F
    mov y,a
    mov.w a,.first+1
    eor a,#$80
    bmi .store_low
    inc.w .first+2
    inc.w .second+2
    inc.w .third+2
.store_low:
    mov.w .first+1,a
    mov.w .second+1,a
    mov.w .third+1,a
    bra .look_at_timer
.done:
    ret

; @routine SPC:1167 ReceiveWords
; WHAT IT DOES: Takes a block of two bytes a step: tables.
; HOW: As ReceiveTriples, from ports 1 and 2, with two stores whose page is moved on
; every 256 bytes. The answer goes out once both bytes have been read.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
; at $1029, X the block's end.
ReceiveWords:
    movw ya,!zTransferTo
    mov.w .first+1,a
    mov.w .first+2,y
    mov.w .second+1,a
    mov.w .second+2,y
    mov y,#$00
    bra .store
.read_count:
    cmp.b x,!PORT0
    bne .read_again
.store:
    mov.b a,!PORT1
    ; the addresses in these two are written above
.first:
    mov.w !zTransferTo+y,a
    inc y
    mov.b a,!PORT2
    mov.b !PORT0,x
.second:
    mov.w !zTransferTo+y,a
    inc y
    bne .wait_change
    inc.w .first+2
    inc.w .second+2
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    bpl .read_count
    cmp.b x,!PORT0
    bne .read_again
    cmp x,#$E0
    beq .done
    cmp x,#$FF
    bne .wait_change
    mov a,#$F0
    cbne !PORT1,.wait_change
    mov.b !zParam1,a
    jmp SetDriverMode
.done:
    ret

; @routine SPC:11B2 ReceiveBytes
; WHAT IT DOES: Takes a block of one byte a step.
; HOW: From port 1 through zTransferTo; the answer goes out before the port is read, so
; the S-CPU may already have changed it.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zTransferTo the address. Exit: to the next block
; at $1029, X the block's end.
ReceiveBytes:
    mov y,#$00
    bra .store
.read_count:
    cmp.b x,!PORT0
    bne .read_again
.store:
    mov.b !PORT0,x
    mov.b a,!PORT1
    mov (!zTransferTo)+y,a
    inc y
    bne .wait_change
    inc.b !zTransferTo+1
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    bpl .read_count
    cmp.b x,!PORT0
    bne .read_again
    cmp x,#$E0
    beq .done
    cmp x,#$FF
    bne .wait_change
    mov a,#$F0
    cbne !PORT1,.wait_change
    mov.b !zParam1,a
    jmp SetDriverMode
.done:
    ret

; @routine SPC:11E4 SkipTransfer
; WHAT IT DOES: Lets a block pass that must not be stored.
; HOW: Answers every count up to the block's end and stores nothing.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step. Exit: to the next block at $1029, X the block's
; end.
SkipTransfer:
    mov.b !PORT0,x
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
.read_again:
    mov.b x,!PORT0
    cmp.b x,!PORT0
    bne .read_again
    mov a,x
    bpl SkipTransfer
    cmp x,#$E0
    beq .done
    cmp x,#$FF
    bne SkipTransfer
    mov a,#$F0
    cbne !PORT1,SkipTransfer
    mov.b !zParam1,a
    jmp SetDriverMode
.done:
    ret

; @routine SPC:1206 MoveBlocks
; WHAT IT DOES: Moves blocks within the memory, to close the gaps between samples a new
; song does not need.
; HOW: Three steps a move: the address to move from (the block's own), the one to move
; to, and the length, each in ports 2 and 3. Whole pages are copied forwards, then the
; rest from its end backwards, with addresses one less, by instructions that are written
; first. The next move's address follows, or the block's end.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step; zTransferTo the address to move from. Exit: to
; the next block at $1029, X the last count.
MoveBlocks:
    movw ya,!PORT2
    movw !zMoveTo,ya
    mov.b !PORT0,x
    call NextTransferWord
    bcs .done
    movw ya,!PORT2
    movw !zTemp,ya
    mov.b !PORT0,x
    mov a,y
    beq .rest
    movw ya,!zTransferTo
    mov.w .page_from+1,a
    mov.w .page_from+2,y
    movw ya,!zMoveTo
    mov.w .page_to+1,a
    mov.w .page_to+2,y
    mov y,#$00
    ; whole pages forwards
.page_from:
    mov.w a,!zTransferTo+y
.page_to:
    mov.w !zTransferTo+y,a
    inc y
    bne .page_from
    inc.b !zTransferTo+1
    inc.b !zMoveTo+1
    inc.w .page_from+2
    inc.w .page_to+2
    dbnz !zTemp+1,.page_from
    ; then the rest backwards
.rest:
    decw !zTransferTo
    decw !zMoveTo
    movw ya,!zTransferTo
    mov.w .rest_from+1,a
    mov.w .rest_from+2,y
    movw ya,!zMoveTo
    mov.w .rest_to+1,a
    mov.w .rest_to+2,y
    mov.b y,!zTemp
    beq .next_move
.rest_from:
    mov.w a,!zTransferTo+y
.rest_to:
    mov.w !zTransferTo+y,a
    dbnz y,.rest_from
.next_move:
    call NextTransferWord
    bcs .done
    movw ya,!PORT2
    movw !zTransferTo,ya
    mov.b !PORT0,x
    call NextTransferWord
    bcs .done
    bra MoveBlocks
.done:
    ret

; @routine SPC:1275 NextTransferWord
; WHAT IT DOES: Waits for the next step of a move.
; HOW: The count changed and read twice the same; a count of data that has changed again
; in between is waited out like the one before it. The carry is set for the block's end;
; for a step it is cleared by a CLRC that hides in the operand of a MOV.
; WAITS: for the S-CPU.
; Entry: X the last count. Exit: X the count now, C set at the block's end.
NextTransferWord:
    cmp.b x,!PORT0
    beq NextTransferWord
.read_again:
    mov.b x,!PORT0
    bpl .data_step
    cmp.b x,!PORT0
    bne .read_again
    cmp x,#$E0
    beq .end_of_block
    cmp x,#$FF
    bne NextTransferWord
    mov a,#$F0
    cbne !PORT1,NextTransferWord
    mov.b !zParam1,a
    jmp SetDriverMode
.data_step:
    cmp.b x,!PORT0
    beq .step
    bra NextTransferWord
.end_of_block:
    setc
    db !MOV_Y_IMMEDIATE
    ; (hidden in the operand above)
.step:
    clrc
    ret
