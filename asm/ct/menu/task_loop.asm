; The menus' tasks: eight of them take turns within a frame, each on a stack of its own.

; @routine C2:8190 MenuTasksBegin
; WHAT IT DOES: Sets the menus' tasks going.
; HOW: All eight slots are emptied. The main task, which runs the screens, gets slot 1, and the task of the
; pointing hand slot 3. Then the loop begins.
; WAITS: it does not come back.
; Entry: nothing. Exit: none.
    %at($C28190, $C28190)
MenuTasksBegin:
    rep #$30
    stz.w menu_tasks
    ldx.w #$00B0
    ldy.w #$00B2
    lda.w #$003D
    mvn $7E,$7E
    lda.w #lo16(MenuMainTask)
    ldx.w #$0008
    jsr.w MenuTaskStart
    lda.w #$3020
    sta.w cursor_tile
    lda.w #lo16(MenuSpriteTask)
    ldx.w #$0018
    jsr.w MenuTaskStart

; @routine C2:81B9 MenuTasksNextFrame
; WHAT IT DOES: Waits for the next frame and gives the tasks their turns.
; HOW: The loop has the stack at $09FF to itself. The mark the vertical blank sets is waited for, then the
; slots are gone through from the first.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: it does not come back to who jumped here.
    %at($C281B9, $C281B9)
MenuTasksNextFrame:
    rep #$10
    ldx.w #$09FF
    txs
    sep #$30
    pea.w $7E7E
    plb
    plb
    pea.w $0000
    pld
.L1:
    lda.w menu_frame_ready
    beq .L1
    ldx.b #$00

; @routine C2:81D1 MenuTaskTry
; WHAT IT DOES: Looks whether the task of a slot has its turn in this frame.
; HOW: A free slot is passed over. Otherwise its countdown goes down by one, and at 0 the task runs.
; WAITS: no.
; Entry: slot is its offset. Exit: it does not come back to who jumped here.
    %at($C281D1, $C281D1)
MenuTaskTry:
    ldy.b menu_tasks,x
    dey
    bmi MenuTaskNextSlot
    dec.b menu_tasks+1,x
    beq MenuTaskRun

; @routine C2:81DA MenuTaskNextSlot
; WHAT IT DOES: Goes on to the next slot, or ends the frame's work after the last.
; HOW: Eight bytes on. After the eighth slot the vertical blank's mark is cleared and the next frame waited
; for.
; WAITS: no.
; Entry: slot just done, as its offset. Exit: it does not come back to who jumped here.
    %at($C281DA, $C281DA)
MenuTaskNextSlot:
    txa
    clc
    adc.b #$08
    tax
    cmp.b #$40
    bcc MenuTaskTry
    stz.w menu_frame_ready
    bra MenuTasksNextFrame

; @routine C2:81E8 MenuTaskRun
; WHAT IT DOES: Starts a task, or has it go on where it gave up its turn.
; HOW: The slot is noted as the running one and marked so. A new task gets the $40 bytes of stack that go
; with its slot and is entered at its routine with step 0. One that was waiting gets back its stack pointer
; and its step; the registers and the way back lie on that stack.
; WAITS: no.
; Entry: slot is its offset; state is the task's, less one. Exit: it goes on in the task: where that gave up
; its turn, with the high byte of the stack pointer in the accumulator's.
    %at($C281E8, $C281E8)
MenuTaskRun:
    stx.b task_running
    lda.b #$03
    sta.b menu_tasks,x
    rep #$30
    dey
    beq .L1
    txa
    asl a
    asl a
    asl a
    adc.w #$0A3F
    tcs
    stz.b menu_tasks+6,x
    stz.b menu_step
    lda.b menu_tasks+2,x
    sta.b menu_work
    jmp.w (menu_work)
.L1:
    lda.b menu_tasks+4,x
    tcs
    sep #$30
    ldx.b task_running
    lda.b menu_tasks+6,x
    sta.b menu_step
    pld
    plp
    ply
    plx
    rts

; @routine C2:8216 MenuTaskEnd
; WHAT IT DOES: Ends the task that calls it.
; HOW: Its slot becomes free, and the loop goes on with the next one.
; WAITS: no.
; Entry: nothing. Exit: it does not come back.
    %at($C28216, $C28216)
MenuTaskEnd:
    sep #$30
    ldx.b task_running
    stz.b menu_tasks,x
    bra MenuTaskNextSlot

; @routine C2:821E MenuTaskPause
; WHAT IT DOES: A task gives up its turn until the next frame.
; HOW: State and countdown are made one word, waiting for one frame, and the registers stay on the task's own
; stack. Whichever widths it is called with, it does the same; the task gets its registers back.
; WAITS: one frame, in which the other tasks run.
; Entry: nothing. Exit: every register but A as before; the accumulator holds nothing of use.
    %at($C2821E, $C2821E)
MenuTaskPause:
    phx
    phy
    php
    phd
    rep #$20
    sep #$10
    lda.w #$0102
    bra MenuTaskStop

; @routine C2:822B MenuTaskPauseFrames
; WHAT IT DOES: A task gives up its turn for some frames.
; HOW: Like the pause for one frame, with the number given as the countdown.
; WAITS: that many frames, in which the other tasks run.
; Entry: frames; x is kept on the stack for the task. Exit: the index registers as before.
    %at($C2822B, $C2822B)
MenuTaskPauseFrames:
    phx
    phy
    php
    phd
    sep #$30
    xba
    lda.b #$02
    rep #$20

; @routine C2:8236 MenuTaskStop
; WHAT IT DOES: Puts the running task aside until its countdown is over.
; HOW: State and countdown, its stack pointer and its step go into its slot, and the loop goes on.
; WAITS: no; the task that called goes on when its turn comes.
; Entry: state in the low byte, frames in the high one; the two others are the registers the task left on its
; stack, which are taken off again when it goes on. Exit: it does not come back by itself.
    %at($C28236, $C28236)
MenuTaskStop:
    pea.w $0000
    pld
    ldx.b task_running
    sta.b menu_tasks,x
    tsc
    sta.b menu_tasks+4,x
    sep #$30
    lda.b menu_step
    sta.b menu_tasks+6,x
    bra MenuTaskNextSlot

; @routine C2:8249 MenuTaskStart
; WHAT IT DOES: Starts a task.
; HOW: Its routine goes into the slot, and the slot's state and countdown say that it begins at its next
; turn.
; WAITS: no.
; Entry: routine is its address in this bank; slot is the slot's offset. Exit: nothing.
    %at($C28249, $C28249)
MenuTaskStart:
    php
    rep #$20
    sta.b menu_tasks+2,x
    lda.w #$0101
    sta.b menu_tasks,x
    plp
    rts

; @routine C2:8255 MenuTasksStop
; WHAT IT DOES: Stops several tasks.
; HOW: The mask is shifted out bit by bit, the lowest for slot 0; each set bit frees its slot.
; WAITS: no.
; Entry: mask; x comes back if no bit is set. Exit: x the last slot freed; of y only the high byte counts, 0.
    %at($C28255, $C28255)
MenuTasksStop:
    php
    sep #$30
    sta.b menu_work
    lda.b #$00
.L1:
    lsr.b menu_work
    bcc .L2
    tax
    stz.b menu_tasks,x
.L2:
    clc
    adc.b #$08
    cmp.b #$40
    bcc .L1
    plp
    rts

; @routine C2:826C MenuMainTaskPause
; WHAT IT DOES: The end of the main task's loop: the other tasks have their turn before the screen's next
; step.
; HOW: A pause of one frame, then the loop's beginning. The steps of the screens come back to here.
; WAITS: one frame, in which the other tasks run.
; Entry: nothing. Exit: it does not come back.
    %at($C2826C, $C2826C)
MenuMainTaskPause:
    jsr.w MenuTaskPause

; @routine C2:826F MenuMainTask
; WHAT IT DOES: The main task: runs the current step of the current screen, once a frame.
; HOW: The screen's number picks one of sixteen step tables, the step's number a routine in it. The game puts
; the address of the pause above on the stack, so that a step that ends goes on there.
; WAITS: the pause does, one frame.
; Entry: nothing. Exit: it does not come back.
    %at($C2826F, $C2826F)
MenuMainTask:
    sep #$30
    lda.b #$C2
    sta.b screen_steps_bank
    lda.b menu_step
    asl a
    tay
    lda.b menu_screen
    asl a
    tax
    rep #$30
    lda.l screen_step_lists,x
    sta.b menu_work_pointer
    lda.b [menu_work_pointer],y
    sta.b menu_work
    per $FFDF
    sep #$20
    jmp.w (menu_work)
