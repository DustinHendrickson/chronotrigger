; The scenes' two lists of tasks, one for each frame and one for each vertical blank, and the tasks that run
; the object scripts.

; @routine 7E:3749 SceneObjectA
; WHAT IT DOES: A frame task: runs the first object's script.
; HOW: Sets the direct page to the object's own and calls the interpreter in the ROM.
; WAITS: no.
; Entry: list carried through. Exit: what the script's last command left.
    %ram_at($7E3749, $7E3749)
SceneObjectA:
    lda.w #$0A00
    tcd
    phk
    plb
    jsl SceneScriptRun
    rts

; @routine 7E:3754 SceneObjectB
; WHAT IT DOES: A frame task: runs the second object's script.
; HOW: Sets the direct page to the object's own and calls the interpreter in the ROM.
; WAITS: no.
; Entry: list carried through. Exit: the same, as the script's last command left it.
    %ram_at($7E3754, $7E3754)
SceneObjectB:
    lda.w #$0B00
    tcd
    phk
    plb
    jsl SceneScriptRun
    rts

; @routine 7E:37F3 SceneRunForScript
; WHAT IT DOES: Runs a routine of this program for an object's script.
; HOW: A call through the address the interpreter has put into work RAM.
; WAITS: whatever the routine waits for.
; Entry: list and carry handed to it; page the object's page. Exit: list as it left it.
    %ram_at($7E37F3, $7E37F3)
SceneRunForScript:
    ldx.w #$0000
    jsr.w (scene_scratch,x)
    rtl

; @routine 7E:37FA SceneRunSoundSystem
; WHAT IT DOES: A frame task: lets the sound system of the field do its work of a frame.
; HOW: Calls it through the jump table of its bank, and puts what stands at the multiplier's registers back
; after it. Those registers cannot really be read, so what is put back is what the bus held; and a caller
; whose data bank is work RAM only keeps the word that lies there at the same address.
; WAITS: no.
; Entry: bank and page the data bank and direct page of the task or script that calls. Exit: the last index
; the sound system used.
    %ram_at($7E37FA, $7E37FA)
SceneRunSoundSystem:
    sep #$20
    ldx.w WRMPYA
    stx.b scene_scratch
    jsl FieldMoveColoursEntry
    ldx.b scene_scratch
    stx.w WRMPYA
    rts

; @routine 7E:3934 SceneRemoveFrameTask
; WHAT IT DOES: Takes a routine out of the list of those that run every frame.
; HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %ram_at($7E3934, $7E3934)
SceneRemoveFrameTask:
    php
    rep #$20
    txa
    ldx.w #$0000
.L1:
    cmp.w frame_tasks,x
    beq .L2
    inx
    inx
    bra .L1
.L2:
    stz.w frame_tasks,x
    plp
    rts

; @routine 7E:3949 SceneRemoveBlankTask
; WHAT IT DOES: Takes a routine out of the list of those that run in every vertical blank.
; HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %ram_at($7E3949, $7E3949)
SceneRemoveBlankTask:
    php
    rep #$20
    txa
    ldx.w #$0000
.L1:
    cmp.w vblank_tasks,x
    beq .L2
    inx
    inx
    bra .L1
.L2:
    stz.w vblank_tasks,x
    plp
    rts

; @routine 7E:395E SceneAddFrameTask
; WHAT IT DOES: Puts a routine into the list of those that run every frame.
; HOW: Takes the first free word; a full list is not looked for.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %ram_at($7E395E, $7E395E)
SceneAddFrameTask:
    php
    phx
    ldx.w #$0000
    rep #$20
.L1:
    lda.w frame_tasks,x
    beq .L2
    inx
    inx
    bra .L1
.L2:
    pla
    sta.w frame_tasks,x
    plp
    rts

; @routine 7E:3974 SceneAddBlankTask
; WHAT IT DOES: Puts a routine into the list of those that run in every vertical blank.
; HOW: Takes the first free word; a full list is not looked for.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %ram_at($7E3974, $7E3974)
SceneAddBlankTask:
    php
    phx
    ldx.w #$0000
    rep #$20
.L1:
    lda.w vblank_tasks,x
    beq .L2
    inx
    inx
    bra .L1
.L2:
    pla
    sta.w vblank_tasks,x
    plp
    rts

; @routine 7E:398A SceneRunFrameTasks
; WHAT IT DOES: Runs the frame's tasks, one after the other.
; HOW: Begins the loop below at the list's start.
; WAITS: no.
; Entry: list handed to the first task; carry the last one. Exit: the last carry.
    %ram_at($7E398A, $7E398A)
SceneRunFrameTasks:
    rep #$20
    ldx.w #$0000

; @routine 7E:398F SceneRunFrameTask
; WHAT IT DOES: Runs one of the frame's tasks and goes on with the rest.
; HOW: The list looked at is the copy made at the start of the frame. The original puts its registers on the
; stack around the call; a task that ends itself takes them from there and goes on with the loop on its own,
; so there is nothing left to do here after it.
; WAITS: no.
; Entry: task the place in the list; list handed to the task; carry the last one. Exit: list as the last task
; left it, and the last carry.
    %ram_at($7E398F, $7E398F)
SceneRunFrameTask:
    lda.w frame_tasks_running,x
    beq SceneNextFrameTask
    phb
    phx
    php
    phd
    jsr.w (frame_tasks_running,x)
    pld
    plp
    plx
    plb

; @routine 7E:399F SceneNextFrameTask
; WHAT IT DOES: Goes on to the next of the frame's tasks, or ends after the sixteenth.
; HOW: The place in the list goes on by a word.
; WAITS: no.
; Entry: task the place in the list; list handed to the next task. Exit: list as the last task left it, carry
; set.
    %ram_at($7E399F, $7E399F)
SceneNextFrameTask:
    inx
    inx
    cpx.w #$0020
    bne SceneRunFrameTask
    rtl

; @routine 7E:39A7 SceneEndFrameTask
; WHAT IT DOES: The way out for a frame task that is done for good: it is taken off the list.
; HOW: Clears its word and goes on with the tasks after it.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: list as the last task left it.
    %ram_at($7E39A7, $7E39A7)
SceneEndFrameTask:
    plx
    pld
    plp
    plx
    plb
    stz.w frame_tasks,x
    bra SceneNextFrameTask

; @routine 7E:39B1 SceneReplaceFrameTask
; WHAT IT DOES: The way out for a frame task that leaves its place to another, from the next frame on.
; HOW: Writes the other's address over its own and goes on with the tasks after it.
; WAITS: no.
; Entry: next the other routine; list carried through; task the place in the list. Exit: list as the last
; task left it.
    %ram_at($7E39B1, $7E39B1)
SceneReplaceFrameTask:
    rep #$20
    txa
    plx
    pld
    plp
    plx
    plb
    sta.w frame_tasks,x
    bra SceneNextFrameTask

; @routine 7E:39BE SceneRunBlankTasks
; WHAT IT DOES: Runs the tasks of the vertical blank, one after the other.
; HOW: Begins the loop below at the list's start.
; WAITS: no.
; Entry: carry the last one, handed to the first task. Exit: nothing.
    %ram_at($7E39BE, $7E39BE)
SceneRunBlankTasks:
    rep #$20
    ldx.w #$0000

; @routine 7E:39C3 SceneRunBlankTask
; WHAT IT DOES: Runs one task of the vertical blank and goes on with the rest.
; HOW: The list is the living one, so a task put into it further on runs in the same blank. A task that ends
; itself goes on with the loop on its own.
; WAITS: no.
; Entry: task the place in the list; carry the last one. Exit: nothing.
    %ram_at($7E39C3, $7E39C3)
SceneRunBlankTask:
    lda.w vblank_tasks,x
    beq SceneNextBlankTask
    phb
    phx
    php
    phd
    tdc
    sep #$20
    jsr.w (vblank_tasks,x)
    pld
    plp
    plx
    plb

; @routine 7E:39D6 SceneNextBlankTask
; WHAT IT DOES: Goes on to the next task of the vertical blank, or ends after the eighth.
; HOW: The place in the list goes on by a word.
; WAITS: no.
; Entry: task the place in the list. Exit: nothing.
    %ram_at($7E39D6, $7E39D6)
SceneNextBlankTask:
    inx
    inx
    cpx.w #$0010
    bne SceneRunBlankTask
    rtl

; @routine 7E:39DE SceneEndBlankTask
; WHAT IT DOES: The way out for a blank task that is done for good: it is taken off the list.
; HOW: Clears its word and goes on with the tasks after it.
; WAITS: no.
; Entry: task its place in the list. Exit: nothing.
    %ram_at($7E39DE, $7E39DE)
SceneEndBlankTask:
    plx
    pld
    plp
    plx
    plb
    stz.w vblank_tasks,x
    bra SceneNextBlankTask

; @routine 7E:39E8 SceneReplaceBlankTask
; WHAT IT DOES: The way out for a blank task that leaves its place to another. Nothing found calls it.
; HOW: Writes the other's address over its own, but then goes on in the loop of the frame's tasks instead of
; its own: an original slip that would have run those in the vertical blank.
; WAITS: no.
; Entry: next the other routine; list carried through; task the place in the list. Exit: nothing.
    %ram_at($7E39E8, $7E39E8)
SceneReplaceBlankTask:
    rep #$20
    txa
    plx
    pld
    plp
    plx
    plb
    sta.w vblank_tasks,x
    bra SceneNextFrameTask
