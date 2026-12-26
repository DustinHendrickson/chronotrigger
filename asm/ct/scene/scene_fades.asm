; The scenes' fades: tasks that take the light up or down a step at a time and then end themselves.

; @routine 7E:347A SceneFadeIn
; WHAT IT DOES: A frame task: brings the light up from black to full.
; HOW: One step every few frames; at full light it takes itself off the list.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
    %ram_at($7E347A, $7E347A)
SceneFadeIn:
    sep #$20
    dec.w scene_fade_frames+1
    bne .L1
    lda.w scene_fade_frames
    sta.w scene_fade_frames+1
    inc.w screen_brightness
    lda.w screen_brightness
    cmp.b #$0F
    beq .L2
.L1:
    rts
.L2:
    jmp.w SceneEndFrameTask

; @routine 7E:3495 SceneFadeOut
; WHAT IT DOES: A frame task: takes the light down to black.
; HOW: One step every few frames; at black it takes itself off the list.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
    %ram_at($7E3495, $7E3495)
SceneFadeOut:
    sep #$20
    dec.w scene_fade_frames+1
    bne .L1
    lda.w scene_fade_frames
    sta.w scene_fade_frames+1
    dec.w screen_brightness
    beq .L2
.L1:
    rts
.L2:
    jmp.w SceneEndFrameTask

; @routine 7E:34AB SceneFadeOutWithSound
; WHAT IT DOES: A frame task: begins the last fade of a scene, picture and music together.
; HOW: Tells the sound system to take the volume down and puts the task below in its own place.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: the same, and that the task ended itself.
    %ram_at($7E34AB, $7E34AB)
SceneFadeOutWithSound:
    sep #$20
    ldx.w #$0040
    stx.w sound_value_1
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    ldx.w #$34C2
    jmp.w SceneReplaceFrameTask

; @routine 7E:34C2 SceneFadeOutSilence
; WHAT IT DOES: A frame task: takes the light down to black, stops the music and ends the scene.
; HOW: One step every few frames; at black it gives the sound command, sets the end mark and takes itself off
; the list.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
    %ram_at($7E34C2, $7E34C2)
SceneFadeOutSilence:
    sep #$20
    dec.w scene_fade_frames+1
    bne .L1
    lda.w scene_fade_frames
    sta.w scene_fade_frames+1
    dec.w screen_brightness
    beq .L2
.L1:
    rts
.L2:
    lda.b #$F0
    sta.w sound_command
    jsl SoundDoorRequest
    inc.b scene_over_or_bank_start
    jmp.w SceneEndFrameTask

; @routine 7E:34E3 SceneFadeOutAndEnd
; WHAT IT DOES: A frame task: takes the light down to black and ends the scene; the music goes on.
; HOW: One step every few frames; at black it sets the end mark and takes itself off the list.
; WAITS: no.
; Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
    %ram_at($7E34E3, $7E34E3)
SceneFadeOutAndEnd:
    sep #$20
    dec.w scene_fade_frames+1
    bne .L1
    lda.w scene_fade_frames
    sta.w scene_fade_frames+1
    dec.w screen_brightness
    beq .L2
.L1:
    rts
.L2:
    inc.b scene_over_or_bank_start
    jmp.w SceneEndFrameTask
