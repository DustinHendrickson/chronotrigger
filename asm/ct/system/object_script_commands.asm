; The object scripts' commands that act on the scene: tasks, sounds, places in work RAM, registers and calls.

; @routine C3:0BAB SceneScriptAddFrameTask
; WHAT IT DOES: Script command $FA: from now on a routine of the scene program runs every frame.
; HOW: The word that follows is the routine; it is put into the list of frame tasks.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BAB, $C30BEC)
SceneScriptAddFrameTask:
    lda.b (object_script_at)
    tax
    jsr.w ScenePutInFrameTask

; @routine C3:0BBC SceneScriptRemoveFrameTask
; WHAT IT DOES: Script command $F9: a routine of the scene program no longer runs every frame.
; HOW: The word that follows is the routine; it is taken out of the list of frame tasks.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BBC, $C30BFD)
SceneScriptRemoveFrameTask:
    lda.b (object_script_at)
    tax
    jsr.w SceneTakeOutFrameTask
    bra SceneScriptSkipWord

; @routine C3:0BC4 SceneScriptAddBlankTask
; WHAT IT DOES: Script command $F8: from now on a routine of the scene program runs in every vertical blank.
; HOW: The word that follows is the routine; it is put into the list of vertical blank tasks.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BC4, $C30C05)
SceneScriptAddBlankTask:
    lda.b (object_script_at)
    tax
    jsr.w ScenePutInBlankTask
    bra SceneScriptSkipWord

; @routine C3:0BCC SceneScriptRemoveBlankTask
; WHAT IT DOES: Script command $F7: a routine of the scene program no longer runs in the vertical blank.
; HOW: The word that follows is the routine; it is taken out of the list of vertical blank tasks.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BCC, $C30C0D)
SceneScriptRemoveBlankTask:
    lda.b (object_script_at)
    tax
    jsr.w SceneTakeOutBlankTask
    bra SceneScriptSkipWord

; @routine C3:0BD4 SceneScriptSound
; WHAT IT DOES: Script command $F6: gives a command to the sound system.
; HOW: The four bytes that follow are the command. If another is under way it is dropped, though its bytes
; have been put in place.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BD4, $C30C15)
SceneScriptSound:
    lda.b (object_script_at)
    sta.w sound_command
    inc.b object_script_at
    inc.b object_script_at
    lda.b (object_script_at)
    sta.w sound_value_2
    sep #$20
    lda.w scene_without_sound
    bne SceneScriptSkipWord
    jsl SoundDoorRequest
    bra SceneScriptSkipWord

; @routine C3:0BEF SceneScriptSoundDirect
; WHAT IT DOES: An older way to give a sound command, straight to the sound program. Nothing found calls it.
; HOW: Puts the four bytes on the ports and waits until the first comes back; after 512 looks it puts them
; there again. Then it would go on with the script. The page here stands for the one it was meant to run
; with.
; WAITS: for the sound program's answer.
; Entry: the command in work RAM. Exit: nothing.
    %at($C30BEF, $C30C30)
SceneScriptSoundDirect:
    ldx.w #$0200
    lda.w sound_value_3
    sta.l APUIO3
    lda.w sound_value_2
    sta.l APUIO2
    lda.w sound_value_1
    sta.l APUIO1
    lda.w sound_command
    sta.l APUIO0
.L1:
    cmp.l APUIO0
    beq SceneScriptSkipWord
    dex
    bne .L1
    bra SceneScriptSoundDirect

; @routine C3:0C19 SceneScriptPutByte
; WHAT IT DOES: Script command $F1: writes a byte into low work RAM or a register.
; HOW: A word with the place, then the byte. The place is one of bank 0.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C19, $C30C5A)
SceneScriptPutByte:
    lda.b (object_script_at)
    tax
    inc.b object_script_at
    inc.b object_script_at
    sep #$20
    lda.b (object_script_at)
    sta.l bank0(scene_over),x

; @routine C3:0C2A SceneScriptWaitForMusic
; WHAT IT DOES: Script command $F5: the script goes on once the music has reached a mark.
; HOW: The sound program shows a counter on its third port, read until two looks agree. While its low four
; bits are below the byte that follows, the script steps back to the command and the frame ends.
; WAITS: only for two equal looks at the port.
; Entry: list carried through; page the object's page. Exit: the counter and the last carry, or what the last
; command left.
    %at($C30C2A, $C30C6B)
SceneScriptWaitForMusic:
    sep #$20
    lda.l APUIO2
    cmp.l APUIO2
    bne SceneScriptWaitForMusic
    and.b #$0F
    cmp.b (object_script_at)
    bpl SceneScriptSkipByteFar
    rep #$20
    dec.b object_script_at
    rts

; @routine C3:0C41 SceneScriptPutWord
; WHAT IT DOES: Script command $F2: writes a word into low work RAM or a pair of registers.
; HOW: A word with the place, then the word to write. The place is one of bank 0. Written to an object's
; place in its script, it sets that object to another script.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C41, $C30C82)
SceneScriptPutWord:
    lda.b (object_script_at)
    tax
    inc.b object_script_at
    inc.b object_script_at
    lda.b (object_script_at)
    sta.l bank0(scene_over),x
    jmp.w SceneScriptSkipWord

; @routine C3:0C51 SceneScriptRunRoutine
; WHAT IT DOES: Script command $F0: runs a routine of the scene program once.
; HOW: The word that follows is its address, kept in work RAM for the jump. A routine that sets the script's
; place itself has 2 added to it here.
; WAITS: whatever the routine waits for.
; Entry: list handed to the routine; carry the last one; page the object's page. Exit: what the last command
; left.
    %at($C30C51, $C30C92)
SceneScriptRunRoutine:
    rep #$20
    lda.b (object_script_at)
    sta.w system_scene_scratch
    jsl SceneRunForScript
    jmp.w SceneScriptSkipWord

; @routine C3:0C5F SceneScriptPutRegister
; WHAT IT DOES: Script command $FB: writes a byte into one of the picture unit's registers.
; HOW: The byte, then the register's low byte.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C5F, $C30CA0)
SceneScriptPutRegister:
    sep #$20
    lda.b (object_script_at)
    pha
    rep #$20
    inc.b object_script_at
    lda.b (object_script_at)
    and.w #$00FF
    clc
    adc.w #$2100
    tax
    sep #$20
    pla
    sta.l bank0(scene_over),x
    jmp.w SceneScriptSkipByte

; @routine C3:0CB8 SceneTakeOutFrameTask
; WHAT IT DOES: Takes a routine out of the list of those that run every frame.
; HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %at($C30CB8, $C30CF9)
SceneTakeOutFrameTask:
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

; @routine C3:0CCD SceneTakeOutBlankTask
; WHAT IT DOES: Takes a routine out of the list of those that run in every vertical blank.
; HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %at($C30CCD, $C30D0E)
SceneTakeOutBlankTask:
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

; @routine C3:0CE2 ScenePutInFrameTask
; WHAT IT DOES: Puts a routine into the list of those that run every frame.
; HOW: Takes the first free word; a full list is not looked for.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %at($C30CE2, $C30D23)
ScenePutInFrameTask:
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

; @routine C3:0CF8 ScenePutInBlankTask
; WHAT IT DOES: Puts a routine into the list of those that run in every vertical blank.
; HOW: Takes the first free word; a full list is not looked for.
; WAITS: no.
; Entry: task the routine. Exit: nothing.
    %at($C30CF8, $C30D39)
ScenePutInBlankTask:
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
