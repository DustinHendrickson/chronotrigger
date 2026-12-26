; echo_delay.asm: changing the length of the echo without a burst of noise.
;
; The DSP picks a new echo length up only when it has gone round the old
; one, and writes to the buffer all the while. So writes are switched off,
; the old length is waited out, then the new. Timer 1 ticks every 16 ms, as
; long as one unit of delay.

org !AT_WaitEchoTime

; @routine SPC:12F9 WaitEchoTime
; WHAT IT DOES: Waits until as much time has gone by as an echo delay takes to go round.
; HOW: The time gone by already is in zEchoWaited; from there timer 1's ticks are
; counted up to the delay. Of several ticks read at once only one counts. Commands that
; come in meanwhile are queued, and the queue is run at the end. It starts over at its
; first place, but what it holds stays: when the wait comes from a command in the queue,
; those before it in the queue run a second time here, and a new one takes the place of
; the first.
; WAITS: for timer 1.
; Entry: X the zero page address of the delay, 0 for no wait. Exit: nothing kept.
WaitEchoTime:
    mov !zQueueEnd,#$00
    mov a,(x)
    beq .done
    mov.b a,!zEchoWaited
    bra .compare
.wait_tick:
    mov.b y,!COUNTER1
    bne .one_tick
    push a
    call QueueCommand
    pop a
    bra .wait_tick
.one_tick:
    inc a
.compare:
    cmp a,(x)
    bcc .wait_tick
    call RunQueuedCommands
.done:
    ret

; @routine SPC:1316 StartEchoChange
; WHAT IT DOES: Begins a change of the echo's length whose waits are done later, so that
; the upload of a song can go on meanwhile.
; HOW: BeginEchoDelay, and the time counted from 0 on. An old length of 0 needs no wait:
; the change goes straight on to FinishEchoDelay, and the bit for the first wait is
; cleared.
; WAITS: no.
; Entry: zEchoDelay the length. Exit: X kept.
StartEchoChange:
    call BeginEchoDelay
    mov !zEchoWaited,#$00
    mov.b a,!zEchoDelayOld
    beq .no_old_delay
    ret
.no_old_delay:
    clr1 !zModeFlags.1
    jmp FinishEchoDelay

; @routine SPC:1326 CountEchoTime
; WHAT IT DOES: Counts the time that goes by during an upload towards the echo's wait.
; HOW: Adds timer 1's ticks since the last look to zEchoWaited; the timer counts to 15,
; so a block that takes longer than a quarter of a second counts for less.
; WAITS: no.
; Entry: nothing. Exit: X and Y kept.
CountEchoTime:
    mov.b a,!COUNTER1
    clrc
    adc.b a,!zEchoWaited
    mov.b !zEchoWaited,a
    ret

; @routine SPC:132E SetEchoDelay
; WHAT IT DOES: Command $FC, and part of the driver's start: sets the length of the
; echo.
; HOW: 0 to 15 units of 16 ms, each 2 KB of memory; the length it has already changes
; nothing. BeginEchoDelay sets it with writes off, the old length is waited out,
; FinishEchoDelay lets the echo sound again, and the new length is waited out. With no
; music the echo volume goes to 0.
; WAITS: for the echo to go round at the old and at the new length, and everything
; stands still meanwhile.
; Entry: zParam1 the delay. Exit: nothing kept.
SetEchoDelay:
    mov.b a,!zParam1
    and a,#$0F
    cmp.b a,!zEchoDelay
    beq .done
    mov !zEchoWaited,#$00
    mov.b !zEchoDelay,a
    call BeginEchoDelay
    mov x,#!zEchoDelayOld
    call WaitEchoTime
    call FinishEchoDelay
    mov x,#!zEchoDelay
    call WaitEchoTime
    mov.b a,!zMusicVoices
    bne .done
    mov.b !zEchoVolume+1,a
.done:
    ret

; @routine SPC:1352 BeginEchoDelay
; WHAT IT DOES: Silences the echo, switches its writes off and sets its new length and
; place.
; HOW: No voice has echo, feedback and volumes are 0 until the next tick writes them
; again. The old length is read back from the DSP. The buffer ends at $F100, just below
; the drum kit, and starts eight pages a unit before. Timer 1 starts to count.
; WAITS: no.
; Entry: zEchoDelay the length. Exit: X kept.
BeginEchoDelay:
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    or a,#$20
    mov.b !DSP_DATA,a
    mov a,#$00
    mov y,#!DSP_ECHO_ON
    call WriteDsp
    mov y,#!DSP_ECHO_FEEDBACK
    call WriteDsp
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    mov y,#$7D
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$0F
    mov.b !zEchoDelayOld,a
    mov.b a,!zEchoDelay
    call WriteDsp
    asl a
    asl a
    asl a
    eor a,#$FF
    inc a
    clrc
    adc a,#$F1
    mov y,#!DSP_ECHO_PAGE
    call WriteDsp
    mov !CONTROL,#$01
    mov.b y,!COUNTER1
    mov !CONTROL,#$03
    ret

; @routine SPC:1397 FinishEchoDelay
; WHAT IT DOES: Switches the echo's writes on again once the old length has been waited
; out.
; HOW: Timer 1 starts to count again, for the new length.
; WAITS: no.
; Entry: nothing. Exit: X kept.
FinishEchoDelay:
    mov !CONTROL,#$01
    mov.b y,!COUNTER1
    mov !CONTROL,#$03
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    and a,#$DF
    mov.b !DSP_DATA,a
    ret
