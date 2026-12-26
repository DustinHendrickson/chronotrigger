; Event commands for the brightness of the screen, for the colour mixed into it, and for shaking it.

; @routine C0:3CD0 EventScreenBrightness
; WHAT IT DOES: Event command $F0: makes the screen brighter or darker, over some time or at once.
; HOW: The high four bits are the brightness to reach, the low four the frames from step to step. With 0
; frames the brightness is set there and then; otherwise the frame loop is asked to do it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03CD0, $C03CD0)
EventScreenBrightness:
    tyx
    inx
    lda.l script_data,x
    inx
    sta.b field_scratch_word
    and.b #$0F
    beq .L1
    sta.b brightness_step_frames
    sta.b brightness_step_left
    lda.b field_scratch_word
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    sta.b brightness_target
    lda.b #$02
    tsb.b field_requests_done
    clc
    rts
.L1:
    lda.b field_scratch_word
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    sta.b field_brightness
    clc
    rts

; @routine C0:3CFD EventWaitBrightness
; WHAT IT DOES: Event command $F2: waits until the brightness has reached its goal.
; HOW: The frame loop clears the flag when it is done.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, carry clear.
    %at($C03CFD, $C03CFD)
EventWaitBrightness:
    tyx
    lda.b field_requests_done
    bit.b #$02
    bne .L1
    inx
.L1:
    clc
    rts

; @routine C0:3D07 EventTintScreen
; WHAT IT DOES: Event command $F1: mixes a colour into the whole screen, over some time or at once, or
; takes it away.
; HOW: The second byte is the colour to reach; 0 takes the colour away and ends the command after two
; bytes. The low seven bits of the third byte are the frames from step to step, its top bit makes the
; colour darken instead of lighten. With 0 frames the colour is set at once and the script goes on;
; otherwise the frame loop is asked to do it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command; carry clear if the change takes time: the object is
; done for this frame.
    %at($C03D07, $C03D07)
EventTintScreen:
    tyx
    inx
    lda.l script_data,x
    beq .L5
    inx
    sta.b fixed_colour_target
    and.b #$E0
    sta.b field_scratch_word
    lda.b field_fixed_colour
    and.b #$1F
    ora.b field_scratch_word
    sta.b field_fixed_colour
    lda.l script_data,x
    beq .L2
    bmi .L3
    sta.b fixed_colour_step_frames
    sta.b fixed_colour_step_left
    lda.b #$17
    sta.w field_colour_mixing
.L1:
    lda.b fixed_colour_target
    and.b #$E0
    sta.b field_scratch_word
    lda.b field_fixed_colour
    and.b #$1F
    ora.b field_scratch_word
    sta.b field_fixed_colour
    lda.b #$18
    tsb.b field_requests_done
    inx
    clc
    rts
.L2:
    lda.b fixed_colour_target
    sta.b field_fixed_colour
    lda.b #$17
    sta.w field_colour_mixing
    inx
    sec
    rts
.L3:
    and.b #$7F
    beq .L4
    sta.b fixed_colour_step_frames
    sta.b fixed_colour_step_left
    lda.b #$97
    sta.w field_colour_mixing
    bra .L1
.L4:
    lda.b fixed_colour_target
    sta.b field_fixed_colour
    lda.b #$97
    sta.w field_colour_mixing
    inx
    sec
    rts
.L5:
    lda.b #$E0
    sta.b fixed_colour_target
    sta.b field_fixed_colour
    lda.w place_colour_mixing
    sta.w field_colour_mixing
    inx
    sec
    rts

; @routine C0:3D7A EventWaitTint
; WHAT IT DOES: Event command $F3: waits until the colour mixed into the screen has reached its goal.
; HOW: The frame loop clears the flag when it is done.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, carry clear.
    %at($C03D7A, $C03D7A)
EventWaitTint:
    tyx
    lda.b field_requests_done
    bit.b #$08
    bne .L1
    inx
.L1:
    clc
    rts

; @routine C0:3D84 EventShakeScreen
; WHAT IT DOES: Event command $F4: starts or stops the shaking of the screen.
; HOW: The byte of the command is the switch. Stopping also puts the offset of the shaking back to 0.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03D84, $C03D84)
EventShakeScreen:
    tyx
    inx
    lda.l script_data,x
    sta.b map_shaking
    bne .L1
    sta.w shake_x
    sta.w shake_y
.L1:
    inx
    sec
    rts
