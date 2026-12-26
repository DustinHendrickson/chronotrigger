; processor_entries.c: where the processor itself enters the game: the start
; after power on or reset, the two interrupts, and the trap for software
; breaks. The interrupts go through a jump in work RAM, so that every part of
; the game can have its own handlers.

; @routine C0:FF00 SystemReset
; WHAT IT DOES: Where the game starts after power on or reset, and where the parts of the
; game go to start it again.
; HOW: Shuts interrupts out, leaves the old processor's mode and goes on with the setting
; up of the machine, which does not come back.
; WAITS: no.
; Entry: Y, handed on; after power on it means nothing. Exit: never.
    %at($C0FF00, $C0FF00)
SystemReset:
    sei
    clc
    xce
    jml SystemPowerOnRegisters

; @routine C0:FF10 SystemVerticalBlank
; WHAT IT DOES: The vertical blank interrupt: goes to the handler of the part of the game
; that runs.
; HOW: Jumps into work RAM, where four bytes hold a long jump to the handler. While an
; error is shown the first byte is a return instead, and nothing happens. The handlers are
; those the game writes there.
; WAITS: no.
; Entry: A, X, Y: whatever the interrupted code had, handed on. Exit: nothing.
    %at($C0FF10, $C0FF10)
SystemVerticalBlank:
    jml bank0(blank_interrupt_jump)

; @routine C0:FF14 SystemLineInterrupt
; WHAT IT DOES: The line interrupt: goes to the handler of the part of the game that runs.
; HOW: As for the vertical blank, through a second jump in work RAM beside the first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0FF14, $C0FF14)
SystemLineInterrupt:
    jml bank0(line_interrupt_jump)

; @routine C0:FF18 SystemBreakTrap
; WHAT IT DOES: Where a software break leads: the game stands still.
; HOW: Reads one byte of the ROM over and over, for ever. The place, $EB:CDEF, is likely
; one that is easy to watch for on a test machine; nothing is done with the byte.
; WAITS: for ever.
; Entry: nothing. Exit: never.
    %at($C0FF18, $C0FF18)
SystemBreakTrap:
    lda.l mirror(break_trap_mark,171)
    bra SystemBreakTrap
