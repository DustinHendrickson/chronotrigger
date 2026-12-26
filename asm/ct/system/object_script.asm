; The scenes' object scripts: how a script is read, and the commands that decide where it goes on. Two
; objects take turns, each with a page of low work RAM for its own: sixteen words it counts with, the place
; in its script, seven loop counters and a place to return to. The parameter page says which.

; @routine C3:0AFF SceneScriptRun
; WHAT IT DOES: Runs one object's script for a frame; the door for the scene program.
; HOW: A call to the interpreter in this bank.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30AFF, $C30B40)
SceneScriptRun:
    jsr.w SceneScriptNext
    rtl

; @routine C3:0B03 SceneScriptNext
; WHAT IT DOES: Reads and does the script's commands, one after the other, until one of them ends the frame.
; HOW: Commands below $80 set one of the object's sixteen words (low four bits) or add to it: with bit 5
; clear a number that follows, with bit 5 set another of the sixteen words. $8n and $9n are loops. The rest
; go by the low four bits through a table of sixteen; only $F0 to $FF are used.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30B03, $C30B44)
SceneScriptNext:
    lda.b (object_script_at)
    inc.b object_script_at
    bit.w #$0080
    bne .L6
    pha
    and.w #$000F
    asl a
    sta.b object_script_command
    tdc
    adc.b object_script_command
    sta.b object_script_command
    pla
    and.w #$00F0
    bit.w #$0020
    bne .L2
    cmp.w #$0000
    bne .L1
    lda.b (object_script_at)
    bra .L4
.L1:
    lda.b (object_script_command)
    clc
    adc.b (object_script_at)
    bra .L4
.L2:
    cmp.w #$0020
    bne .L3
    lda.b (object_script_at)
    and.w #$001E
    tax
    lda.b object_script_words,x
    bra .L5
.L3:
    lda.b (object_script_at)
    and.w #$001E
    tax
    lda.b (object_script_command)
    clc
    adc.b object_script_words,x
    bra .L5
.L4:
    inc.b object_script_at
.L5:
    inc.b object_script_at
    sta.b (object_script_command)
    bra SceneScriptNext
.L6:
    sta.b object_script_command
    and.w #$00F0
    cmp.w #$0080
    bne .L7
    jmp.w SceneScriptLoop
.L7:
    cmp.w #$0090
    bne .L8
    jmp.w SceneScriptLoopCount
.L8:
    lda.b object_script_command
    and.w #$000F
    asl a
    tax
    jmp.w (SceneScriptCommands,x)

; @routine C3:0B95 SceneScriptEndScene
; WHAT IT DOES: Script command $FF: ends the scene.
; HOW: Sets the mark the scene's main loop looks at and stays on the command.
; WAITS: no.
; Entry: page the object's page. Exit: 1.
    %at($C30B95, $C30BD6)
SceneScriptEndScene:
    dec.b object_script_at
    lda.w #$0001
    sta.l bank0(scene_over)
    rts

; @routine C3:0B9F SceneScriptGoTo
; WHAT IT DOES: Script command $FE: goes on at another place at once.
; HOW: The word that follows is the new place.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30B9F, $C30BE0)
SceneScriptGoTo:
    lda.b (object_script_at)
    sta.b object_script_at
    jmp.w SceneScriptNext

; @routine C3:0BA6 SceneScriptGoToNextFrame
; WHAT IT DOES: Script command $FD: ends the frame and goes on at another place in the next.
; HOW: The word that follows is the new place.
; WAITS: no.
; Entry: page the object's page. Exit: the low byte of the new place.
    %at($C30BA6, $C30BE7)
SceneScriptGoToNextFrame:
    lda.b (object_script_at)
    sta.b object_script_at

; @routine C3:0BAA SceneScriptEndFrame
; WHAT IT DOES: Script command $FC: ends the frame; the script goes on after it in the next.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30BAA, $C30BEB)
SceneScriptEndFrame:
    rts

; @routine C3:0BB1 SceneScriptSkipWord
; WHAT IT DOES: Goes on with the script after a command's last word.
; HOW: Steps over one byte here and one in the routine it goes on with.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BB1, $C30BF2)
SceneScriptSkipWord:
    rep #$20
    inc.b object_script_at

; @routine C3:0BB5 SceneScriptSkipByte
; WHAT IT DOES: Goes on with the script after a command's last byte.
; HOW: Steps over it.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30BB5, $C30BF6)
SceneScriptSkipByte:
    rep #$20
    inc.b object_script_at
    jmp.w SceneScriptNext

; @routine C3:0C28 SceneScriptSkipByteFar
; WHAT IT DOES: Goes on with the script after a command's last byte.
; HOW: A stepping stone: a short branch on to the routine above, which the commands near it use too.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C28, $C30C69)
SceneScriptSkipByteFar:
    bra SceneScriptSkipByte

; @routine C3:0C7C SceneScriptCall
; WHAT IT DOES: Script command $F3: runs another piece of script and comes back.
; HOW: Notes the place after its word, then goes there. There is room for one return place only.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C7C, $C30CBD)
SceneScriptCall:
    lda.b object_script_at
    inc a
    inc a
    sta.b object_script_return
    jmp.w SceneScriptGoTo

; @routine C3:0C85 SceneScriptReturn
; WHAT IT DOES: Script command $F4: goes back to where the script was called from.
; HOW: Takes the place noted by the call.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C85, $C30CC6)
SceneScriptReturn:
    lda.b object_script_return
    sta.b object_script_at
    jmp.w SceneScriptNext

; @routine C3:0C8C SceneScriptLoop
; WHAT IT DOES: Script commands $80 to $8F: a loop, all of whose turns come in the same frame.
; HOW: Does the loop command below and goes on with the script.
; WAITS: no.
; Entry: list carried through; page the object's page. Exit: what the last command left.
    %at($C30C8C, $C30CCD)
SceneScriptLoop:
    jsr.w SceneScriptLoopCount
    jmp.w SceneScriptNext

; @routine C3:0C92 SceneScriptLoopCount
; WHAT IT DOES: Script commands $90 to $9F: a loop, one turn a frame.
; HOW: The low bits choose one of the loop counters. While it is 0 or below the count that follows, it goes
; up and the script goes back to the place in the second word; then it is cleared and both words are stepped
; over. The loop's body so runs once more than the count says. There are seven counters before the return
; place, so a loop numbered 7 would use that instead.
; WAITS: no.
; Entry: page the object's page. Exit: the low byte of the new place, and the last carry.
    %at($C30C92, $C30CD3)
SceneScriptLoopCount:
    lda.b object_script_command
    and.w #$000F
    asl a
    tax
    lda.b object_script_counters,x
    beq .L1
    cmp.b (object_script_at)
    bmi .L1
    stz.b object_script_counters,x
    lda.b object_script_at
    clc
    adc.w #$0004
    sta.b object_script_at
    rts
.L1:
    inc a
    sta.b object_script_counters,x
    inc.b object_script_at
    inc.b object_script_at
    lda.b (object_script_at)
    sta.b object_script_at
    rts

; The jump table of SceneScriptNext.
    %at($C30B74, $C30BB5)
SceneScriptCommands:
    dw lo16(SceneScriptRunRoutine)
    dw lo16(SceneScriptPutByte)
    dw lo16(SceneScriptPutWord)
    dw lo16(SceneScriptCall)
    dw lo16(SceneScriptReturn)
    dw lo16(SceneScriptWaitForMusic)
    dw lo16(SceneScriptSound)
    dw lo16(SceneScriptRemoveBlankTask)
    dw lo16(SceneScriptAddBlankTask)
    dw lo16(SceneScriptRemoveFrameTask)
    dw lo16(SceneScriptAddFrameTask)
    dw lo16(SceneScriptPutRegister)
    dw lo16(SceneScriptEndFrame)
    dw lo16(SceneScriptGoToNextFrame)
    dw lo16(SceneScriptGoTo)
    dw lo16(SceneScriptEndScene)
