; Letting the menu's picture come up out of the dark and go back into it.

; @routine C2:83B2 MenuStartFadeIn
; WHAT IT DOES: Has a screen come up out of the dark while its steps already run.
; HOW: Starts the task below in slot 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C283B2, $C283B2)
MenuStartFadeIn:
    rep #$30
    lda.w #lo16(MenuFadeInTask)
    ldx.w #$0000
    jmp.w MenuTaskStart

; @routine C2:83BD MenuFadeInTask
; WHAT IT DOES: The task that makes the picture brighter.
; HOW: One frame's pause, then two steps of brightness a frame until it is full.
; WAITS: a frame for each step.
; Entry: x and y are only kept. Exit: it ends itself.
    %at($C283BD, $C283BD)
MenuFadeInTask:
    jsr.w MenuTaskPause
    sep #$20
    lda.b #$02
    jsr.w MenuFade
    jmp.w MenuTaskEnd

; @routine C2:83CA MenuFadeOut
; WHAT IT DOES: Lets the picture go dark.
; HOW: Two steps of brightness less a frame until there is none.
; WAITS: a frame for each step.
; Entry: x and y are only kept. Exit: nothing.
    %at($C283CA, $C283CA)
MenuFadeOut:
    sep #$20
    lda.b #$FE
    bra MenuFade

; @routine C2:83D0 MenuFade
; WHAT IT DOES: Changes the brightness step by step until it is full or gone.
; HOW: The step goes to $0D20 and the frames between two steps, one, to $0D21. The brightness bits of $0D10
; are taken out and put back changed. At 0 or below they stay 0 and one more frame passes; at 15 or above
; they are set to 15.
; WAITS: a frame for each step.
; Entry: the step, which may be negative; x and y are only kept. Exit: nothing.
    %at($C283D0, $C283D0)
MenuFade:
    sep #$20
    sta.w fade_step
    lda.b #$01
    sta.w fade_frames
.L1:
    lda.w menu_brightness
    and.b #$0F
    pha
    lda.b #$0F
    trb.w menu_brightness
    pla
    clc
    adc.w fade_step
    beq .L3
    bmi .L3
    cmp.b #$0F
    bcs .L2
    tsb.w menu_brightness
    lda.w fade_frames
    jsr.w MenuTaskPauseFrames
    bra .L1
.L2:
    lda.b #$0F
    tsb.w menu_brightness
    rts
.L3:
    jmp.w MenuTaskPause
