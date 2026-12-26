; The menus' own sound effects: a beep for a choice, never more often than every few frames.

; @routine C2:EACC MenuSoundOne
; WHAT IT DOES: Plays the menus' effect number 1.
; HOW: Goes through the common way for the upper pair of voices.
; WAITS: for the sound program to take the command, if one is sent.
; Entry: nothing. Exit: nothing.
    %at($C2EACC, $C2EBFE)
MenuSoundOne:
    php
    sep #$30
    lda.b #$01
    jsr.w MenuSoundPlay
    plp
    rts

; @routine C2:EAD6 MenuSoundAsked
; WHAT IT DOES: Plays the effect that a byte of requests asks for: number 6 for bit 1, number 7 for bit 0.
; HOW: Bit 1 goes first; one request is answered at a time and its bit is cleared. The pause between two
; effects is cut short. Nothing found calls it.
; WAITS: for the sound program to take the command, if one is sent.
; Entry: the request byte. Exit: the answered bit is clear.
    %at($C2EAD6, $C2EC08)
MenuSoundAsked:
    php
    sep #$30
    stz.w effect_pause
    lda.w target_can_use
    and.b #$02
    beq .L1
    ldx.b #$06
    bra .L2
.L1:
    lda.w target_can_use
    and.b #$01
    beq .L3
    ldx.b #$07
.L2:
    trb.w target_can_use
    txa
    jsr.w MenuSoundPlay
.L3:
    plp
    rts

; @routine C2:EAF9 MenuSoundLowerVoices
; WHAT IT DOES: Plays an effect at once on the lower pair of effect voices, beside one on the upper pair.
; HOW: Sets the command for the lower pair and cuts the pause short, then goes the common way.
; WAITS: for the sound program to take the command.
; Entry: the effect's number. Exit: nothing.
    %at($C2EAF9, $C2EC2B)
MenuSoundLowerVoices:
    ldx.b #$19
    stx.w sound_command
    stz.w effect_pause
    bra MenuSoundRequest

; @routine C2:EB03 MenuSoundPlay
; WHAT IT DOES: Plays an effect on the upper pair of effect voices, unless one was just played.
; HOW: Sets the command and goes on into the common part.
; WAITS: for the sound program to take the command, if one is sent.
; Entry: the effect's number in the low byte. Exit: as the common part.
    %at($C2EB03, $C2EC35)
MenuSoundPlay:
    ldx.b #$18
    stx.w sound_command

; @routine C2:EB08 MenuSoundRequest
; WHAT IT DOES: Hands the effect to the sound program, but only when three frames have passed since the last.
; HOW: The countdown that holds effects back is set to 3 with each one played; while it runs the number is
; still written down but not sent. The effect sounds in the middle.
; WAITS: for the sound program to take the command, if one is sent.
; Entry: the effect's number in the low byte; the command is set. Exit: the frames left of the pause, or the
; pan $80 when the effect was sent.
    %at($C2EB08, $C2EC3A)
MenuSoundRequest:
    sta.w sound_value_1
    lda.w effect_pause
    bne .L1
    lda.b #$03
    sta.w effect_pause
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
.L1:
    rts
