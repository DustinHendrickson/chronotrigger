; Event commands that choose an object's animation, and the choice the game makes itself when an object
; walks.

; @routine C0:2E67 EventLoopAnimation
; WHAT IT DOES: Event command $AA: the object goes on repeating an animation.
; HOW: The number of the animation is in the command; the common part does the rest.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = the command's second byte, carry set: the script
; goes on.
    %at($C02E67, $C02E67)
EventLoopAnimation:
    iny
    tyx
    lda.l script_data,x

; @routine C0:2E6D EventSetLoopedAnimation
; WHAT IT DOES: Gives the object an animation to repeat.
; HOW: Sets the number and goes on to the part that says how it is played.
; WAITS: no.
; Entry: a = the animation, y = the command's last byte. Exit: x = the next command, carry set.
    %at($C02E6D, $C02E6D)
EventSetLoopedAnimation:
    ldx.b current_object
    sta.w object_animation,x
    lda.b #$01

; @routine C0:2E74 EventSetAnimationMode
; WHAT IT DOES: Says how the object is animated from now on, and starts the animation at its beginning.
; HOW: Any play that was under way is forgotten, and picture and countdown start again.
; WAITS: no.
; Entry: a = the way of animating, x = the object, y = the command's last byte. Exit: x = the next command,
; carry set.
    %at($C02E74, $C02E74)
EventSetAnimationMode:
    sta.w object_animation_kind,x
    stz.w object_pose_ticks,x
    lda.b #$00
    sta.l object_animation_turns,x
    stz.w object_animation_step,x
    tyx
    inx
    sec
    rts

; @routine C0:2E87 EventLoopStanding
; WHAT IT DOES: Event command $B3: the object goes on repeating its first animation, standing.
; HOW: The same as the command with a number, with the number 0.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C02E87, $C02E87)
EventLoopStanding:
    lda.b #$00
    bra EventSetLoopedAnimation

; @routine C0:2E8B EventLoopWalking
; WHAT IT DOES: Event command $B4: the object goes on repeating its second animation, walking.
; HOW: The same as the command with a number, with the number 1.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C02E8B, $C02E8B)
EventLoopWalking:
    lda.b #$01
    bra EventSetLoopedAnimation

; @routine C0:2E8F EventResetAnimation
; WHAT IT DOES: Event command $AE: the object stands, and its animation follows its movement again.
; HOW: Animation 0, and the way of animating that is the normal one.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C02E8F, $C02E8F)
EventResetAnimation:
    ldx.b current_object
    lda.b #$00
    sta.w object_animation,x
    lda.b #$00
    bra EventSetAnimationMode

; @routine C0:2E9A EventPlayAnimation
; WHAT IT DOES: Event command $AB: plays an animation once and waits until it is over.
; HOW: The first time it sets the animation going, and the same command is read again each frame until the
; animation's part of the game says that it is done; then the object goes back to what it did before.
; If another animation than the command's is under way, the command's is started afresh.
; WAITS: for the animation, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02E9A, $C02E9A)
EventPlayAnimation:
    ldx.b current_object
    lda.l object_animation_turns,x
    beq .L4
    dec a
    beq .L1
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
    cmp.w object_counted_animation,x
    bne .L5
    bra .L7
.L1:
    lda.b #$00
    sta.l object_animation_turns,x
    sta.w object_pose_ticks,x
    stz.w object_animation_step,x
    lda.w object_animation,x
    cmp.b #$FF
    beq .L2
    lda.b #$01
    bra .L3
.L2:
    stz.w object_animation,x
    lda.b #$00
.L3:
    sta.w object_animation_kind,x
    tyx
    inx
    inx
    sec
    rts
.L4:
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
.L5:
    sta.w object_counted_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
    lda.w object_animation_kind,x
    bne .L6
    lda.b #$FF
    sta.w object_animation,x
.L6:
    lda.b #$02
    sta.w object_animation_kind,x
    lda.b #$02
    sta.l object_animation_turns,x
.L7:
    tyx
    clc
    rts

; @routine C0:2F01 EventPlayAnimationTimes
; WHAT IT DOES: Event command $B7: plays an animation a number of times and waits until it is over.
; HOW: The same as the command that plays it once, but the number of times is the command's third byte.
; WAITS: for the animation, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C02F01, $C02F01)
EventPlayAnimationTimes:
    ldx.b current_object
    lda.l object_animation_turns,x
    beq .L4
    dec a
    beq .L1
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
    cmp.w object_counted_animation,x
    bne .L5
    bra .L7
.L1:
    lda.b #$00
    sta.l object_animation_turns,x
    sta.w object_pose_ticks,x
    stz.w object_animation_step,x
    lda.w object_animation,x
    cmp.b #$FF
    beq .L2
    lda.b #$01
    bra .L3
.L2:
    stz.w object_animation,x
    lda.b #$00
.L3:
    sta.w object_animation_kind,x
    tyx
    inx
    inx
    inx
    sec
    rts
.L4:
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
.L5:
    sta.w object_counted_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
    lda.w object_animation_kind,x
    bne .L6
    lda.b #$FF
    sta.w object_animation,x
.L6:
    lda.b #$02
    sta.w object_animation_kind,x
    tyx
    inx
    inx
    lda.l script_data,x
    inc a
    ldx.b current_object
    sta.l object_animation_turns,x
.L7:
    tyx
    clc
    rts

; @routine C0:2F71 EventShowStillPicture
; WHAT IT DOES: Event command $AC: the object stands in one fixed picture.
; HOW: Notes the picture's number and stops the animation.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C02F71, $C02F71)
EventShowStillPicture:
    tyx
    inx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_fixed_pose,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
    lda.w object_animation_kind,x
    bne .L1
    lda.b #$FF
    sta.w object_animation,x
.L1:
    lda.b #$03
    sta.w object_animation_kind,x
    tyx
    inx
    inx
    clc
    rts

; @routine C0:5614 ObjectAnimateWalk
; WHAT IT DOES: Picks the animation that goes with an object's movement: standing, walking or running.
; HOW: The two speeds are added up; from $20 on the party's members, and everyone of a type under 4, run,
; and all others walk. An object that a command has given an animation is left alone, except that one in a
; fixed picture goes back to its looped animation, or to following its movement if it has none. The
; original reads the object's number and its scratch byte through the direct page, which is the field's in
; every call that is known.
; WAITS: no.
; Entry: the object at work and its speeds. Exit: nothing.
    %at($C05614, $C05614)
ObjectAnimateWalk:
    ldx.b current_object
    lda.w object_animation_kind,x
    beq .L3
    cmp.b #$03
    beq .L1
    rts
.L1:
    lda.w object_animation,x
    cmp.b #$FF
    beq .L2
    lda.b #$01
    sta.w object_animation_kind,x
    rts
.L2:
    stz.w object_animation_kind,x
.L3:
    lda.w object_step_x,x
    bpl .L4
    eor.b #$FF
    inc a
.L4:
    sta.b field_scratch_word
    lda.w object_step_y,x
    bpl .L5
    eor.b #$FF
    inc a
.L5:
    clc
    adc.b field_scratch_word
    beq .L7
    cmp.b #$20
    bcs .L9
.L6:
    lda.w object_animation,x
    cmp.b #$01
    beq .L8
    lda.b #$01
    sta.w object_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
    rts
.L7:
    lda.w object_animation,x
    cmp.b #$00
    beq .L8
    lda.b #$00
    sta.w object_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
.L8:
    rts
.L9:
    lda.w object_type,x
    cmp.b #$04
    bcs .L6
    lda.w object_animation,x
    cmp.b #$06
    beq .L8
    lda.b #$06
    sta.w object_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
    rts

; @routine C0:568B ObjectAnimateStand
; WHAT IT DOES: Lets an object that has arrived stand still.
; HOW: Only if its animation follows its movement; one that a command chose stays.
; WAITS: no.
; Entry: the object at work. Exit: nothing.
    %at($C0568B, $C0568B)
ObjectAnimateStand:
    ldx.b current_object
    lda.w object_animation_kind,x
    beq .L1
    rts
.L1:
    lda.w object_animation,x
    cmp.b #$00
    beq .L2
    lda.b #$00
    sta.w object_animation,x
    stz.w object_animation_step,x
    stz.w object_pose_ticks,x
.L2:
    rts
