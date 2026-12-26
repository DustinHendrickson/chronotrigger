; Slow changes of the whole picture that scripts start: brightness, and the fixed colour that is added to
; or taken from it.

; @routine C0:1F24 FieldFadeBrightness
; WHAT IT DOES: Moves the picture's brightness one step towards the one a script has asked for.
; HOW: Each step waits for a count of frames to run out. The fade is over when the brightness is there,
; or when it comes down to 0.
; WAITS: no; one call a frame.
; Entry: nothing. Exit: nothing.
    %at($C01F24, $C01F24)
FieldFadeBrightness:
    lda.b field_brightness
    and.b #$0F
    cmp.b brightness_target
    beq .L5
    bcs .L2
    lda.b brightness_step_left
    beq .L1
    dec.b brightness_step_left
    rts
.L1:
    lda.b brightness_step_frames
    sta.b brightness_step_left
    lda.b field_brightness
    and.b #$0F
    inc.b field_brightness
    rts
.L2:
    lda.b brightness_step_left
    beq .L3
    dec.b brightness_step_left
    rts
.L3:
    lda.b brightness_step_frames
    sta.b brightness_step_left
    lda.b field_brightness
    dec a
    beq .L4
    sta.b field_brightness
    rts
.L4:
    sta.b field_brightness
.L5:
    lda.b #$02
    trb.b field_requests_done
    rts

; @routine C0:1F5A FieldFadeColour
; WHAT IT DOES: Moves the strength of the fixed colour one step towards the one a script has asked for.
; HOW: Each step waits for a count of frames to run out. The bits above the strength say which of red,
; green and blue it is; they are the same in both values, so the compare works on the whole byte.
; WAITS: no; one call a frame.
; Entry: nothing. Exit: nothing.
    %at($C01F5A, $C01F5A)
FieldFadeColour:
    lda.b field_fixed_colour
    cmp.b fixed_colour_target
    beq .L4
    bcs .L2
    lda.b fixed_colour_step_left
    beq .L1
    dec.b fixed_colour_step_left
    rts
.L1:
    lda.b fixed_colour_step_frames
    sta.b fixed_colour_step_left
    lda.b field_fixed_colour
    inc.b field_fixed_colour
    rts
.L2:
    lda.b fixed_colour_step_left
    beq .L3
    dec.b fixed_colour_step_left
    rts
.L3:
    lda.b fixed_colour_step_frames
    sta.b fixed_colour_step_left
    lda.b field_fixed_colour
    dec.b field_fixed_colour
    rts
.L4:
    lda.b #$08
    trb.b field_requests_done
    rts
