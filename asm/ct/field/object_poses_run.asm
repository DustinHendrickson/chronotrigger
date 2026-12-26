; object_poses_run.c: when an object needs a new picture. Animations count
; down here, objects whose picture is due wait in a queue, and the queue is
; worked off while the frame has time.

; @routine C0:C98A ObjectAnimationTick
; WHAT IT DOES: One frame of the current object's animation. When the picture has been
; shown long enough the animation goes one step on and the object is put in the queue for
; a new picture.
; HOW: The object type decides the place in the queue: type 0 goes to the front, all
; others to the end; types 1 and 2 go to the front once when the flag for party members
; just put in place stands at 2 (it is cleared here). Hidden types, and an object that is
; in the queue already, stop here. The time of the new step comes from the animation's
; list of times, four steps to an animation; a time of 0 is the end, and the first step's
; time is taken. Most animations then start over. One played a number of times takes 2 off
; its count and starts over; with 2 left the count becomes 1, and with 1 or 2 left the
; animation stays on its last step.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0C98A, $C0C98A)
ObjectAnimationTick:
    ldx.b current_object
    lda.w object_pose_ticks,x
    beq .L2
    dec.w object_pose_ticks,x
    beq .L2
.L1:
    rts
.L2:
    lda.w object_type,x
    beq .L6
    bmi .L1
    cmp.b #$01
    beq .L7
    cmp.b #$02
    beq .L7
    cpx.b pose_queue_last
    beq .L1
    lda.b pose_queue_last
    bmi .L3
    lda.w object_queue_next,x
    bpl .L1
.L3:
    txa
    ldx.b pose_queue_last
    cpx.b #$80
    bpl .L5
    sta.w object_queue_next,x
    sta.b pose_queue_last
    tax
    inc.w object_animation_step,x
    bra .L10
.L4:
    txa
.L5:
    sta.b pose_queue_last
    sta.b pose_queue_first
    tax
    inc.w object_animation_step,x
    bra .L10
.L6:
    cpx.b pose_queue_first
    beq .L1
    lda.b pose_queue_first
    bmi .L4
    sta.w object_queue_next,x
    stx.b pose_queue_first
    inc.w object_animation_step,x
    bra .L10
.L7:
    lda.b party_placed_flag
    cmp.b #$02
    bne .L8
    stz.b party_placed_flag
    bra .L6
.L8:
    cpx.b pose_queue_last
    beq .L1
    lda.b pose_queue_last
    bmi .L9
    lda.w object_queue_next,x
    bpl .L1
.L9:
    txa
    ldx.b pose_queue_last
    cpx.b #$80
    bpl .L5
    sta.w object_queue_next,x
    sta.b pose_queue_last
    tax
    inc.w object_animation_step,x
.L10:
    ldx.b current_object
    lda.w object_animation_kind,x
    beq .L11
    dec a
    beq .L11
    lda.w object_counted_animation,x
    bra .L12
.L11:
    lda.w object_animation,x
.L12:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w object_pose_times,x
    sta.b field_scratch_c1
    lda.w object_animation_step,x
    and.w #$00FF
    adc.b field_scratch_c1
    rep #$10
    tax
    sep #$20
    lda.l pose_data,x
    bne .L16
    ldx.b field_scratch_c1
    lda.l pose_data,x
    sep #$10
    ldx.b current_object
    sta.w object_pose_ticks,x
    lda.w object_animation_kind,x
    cmp.b #$02
    bne .L15
    lda.l object_animation_turns,x
    dec a
    beq .L14
    dec a
    beq .L13
    sta.l object_animation_turns,x
    stz.w object_animation_step,x
    rts
.L13:
    inc a
    sta.l object_animation_turns,x
.L14:
    dec.w object_animation_step,x
    rts
.L15:
    stz.w object_animation_step,x
    rts
.L16:
    sep #$10
    ldx.b current_object
    sta.w object_pose_ticks,x
    rts

; @routine C0:CA76 ObjectPosesRun
; WHAT IT DOES: Makes new pictures for the objects in the queue until the beam has come
; too far down the screen.
; HOW: Nothing is done while the last pictures still wait to be sent to video RAM. Before
; each piece of work the screen line is read: from the line limit to line 239 it stops.
; An object whose picture is made in parts stays first in the queue until the last part
; is done; then its successor takes the first place.
; WAITS: no. It works until the line limit when an object asks to be called again.
; Entry: nothing. Exit: nothing.
    %at($C0CA76, $C0CA76)
ObjectPosesRun:
    lda.w object_upload_waiting
    beq .L1
    rts
.L1:
    rep #$10
    sep #$10
    stz.b object_upload_slot
    lda.w STAT78
.L2:
    lda.w SLHV
    lda.w OPVCT
    xba
    lda.w OPVCT
    and.b #$01
    xba
    rep #$20
    cmp.w #$00F0
    bpl .L3
    cmp.b pose_line_limit
    bcs .L6
.L3:
    lda.w #$0000
    sep #$20
    lda.b pose_queue_first
    bmi .L5
    sta.b current_object
    lda.b pose_queue_first
    cmp.b pose_queue_last
    beq .L4
    jsr.w ObjectPoseMake
    bcs .L2
    lda.b pose_queue_first
    tax
    lda.w object_queue_next,x
    sta.b pose_queue_first
    lda.b #$80
    sta.w object_queue_next,x
    bra .L2
.L4:
    jsr.w ObjectPoseMake
    bcs .L2
    lda.b pose_queue_first
    tax
    lda.b #$80
    sta.w object_queue_next,x
    sta.b pose_queue_first
    sta.b pose_queue_last
    bra .L2
.L5:
    rts
.L6:
    sep #$20
    rts

; @routine C0:CAD9 ObjectPoseMake
; WHAT IT DOES: Makes the current object's next picture ready, or a part of it.
; HOW: Objects that are not drawn have none. The size says which routine makes it; the
; largest size, 24 sprites, has one picture made when the map starts.
; WAITS: no.
; Entry: the current object. Exit: carry set: call again, there is more to do.
    %at($C0CAD9, $C0CAD9)
ObjectPoseMake:
    ldx.b current_object
    lda.w object_type,x
    bpl .L2
.L1:
    clc
    rts
.L2:
    lda.w object_drawing_state,x
    beq .L1
    bmi .L1
    lda.w object_on_screen,x
    beq .L1
    lda.w object_size,x
    and.b #$03
    beq .L4
    cmp.b #$01
    bne .L3
    bra .L5
.L3:
    cmp.b #$02
    beq .L6
    clc
    rts
.L4:
    brl ObjectPoseMake4
.L5:
    brl ObjectPoseMake8
.L6:
    brl ObjectPoseMake12

; @routine C0:CB0A ObjectPoseRestore
; WHAT IT DOES: Builds the current object's list of sprites again from the pose it has,
; without touching its tiles.
; HOW: Chooses by size, as ObjectPoseMake does; the list goes straight to the shown one.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0CB0A, $C0CB0A)
ObjectPoseRestore:
    ldx.b current_object
    lda.w object_type,x
    bpl .L2
.L1:
    rts
.L2:
    lda.w object_drawing_state,x
    beq .L1
    bmi .L1
    lda.w object_on_screen,x
    beq .L1
    lda.w object_size,x
    and.b #$03
    beq .L4
    cmp.b #$01
    bne .L3
    bra .L5
.L3:
    cmp.b #$02
    beq .L6
    clc
    rts
.L4:
    brl ObjectPoseRestore4
.L5:
    brl ObjectPoseRestore8
.L6:
    brl ObjectPoseRestore12

; @routine C0:CB3A ObjectPoseLookUp
; WHAT IT DOES: Finds the number of the pose an object's animation shows at its present
; step.
; HOW: The poses lie in one block for each of the four ways an object can face, four
; steps to an animation. $FF is the end of the list. In an animation played a number of
; times the end counts one turn off, unless one is left, and the pose stays as it is. In
; the others the first step's pose is taken, and the step set to $FF so that the next
; tick makes it 0.
; WAITS: no.
; Entry: X the object; the bank of the pose lists is in the pointer's third byte.
; Exit: carry set: A the pose. Carry clear: no new pose.
    %at($C0CB3A, $C0CB3A)
ObjectPoseLookUp:
    lda.w object_facing,x
    beq .L1
    cmp.b #$02
    beq .L3
    bpl .L2
    rep #$20
    lda.w object_facing_list_size,x
    clc
    adc.w object_pose_lists,x
    sta.b field_list_pointer
    bra .L4
.L1:
    rep #$20
    lda.w object_pose_lists,x
    sta.b field_list_pointer
    bra .L4
.L2:
    rep #$20
    lda.w object_facing_list_size,x
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    adc.w object_pose_lists,x
    sta.b field_list_pointer
    bra .L4
.L3:
    rep #$20
    lda.w object_facing_list_size,x
    asl a
    clc
    adc.w object_pose_lists,x
    sta.b field_list_pointer
.L4:
    lda.w object_animation_step,x
    and.w #$00FF
    sta.b field_scratch_word
    lda.w object_animation_kind,x
    and.w #$00FF
    cmp.w #$0002
    bne .L6
    lda.w object_counted_animation,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b field_scratch_word
    adc.b field_list_pointer
    sta.b field_list_pointer
    sep #$20
    lda.b [field_list_pointer]
    cmp.b #$FF
    bne .L7
    lda.l object_animation_turns,x
    dec a
    beq .L5
    sta.l object_animation_turns,x
.L5:
    clc
    rts
.L6:
    lda.w object_animation,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b field_scratch_word
    adc.b field_list_pointer
    sta.b field_list_pointer
    sep #$20
    lda.b [field_list_pointer]
    cmp.b #$FF
    bne .L7
    rep #$20
    lda.b field_list_pointer
    sec
    sbc.b field_scratch_word
    sta.b field_list_pointer
    sep #$20
    lda.b #$FF
    sta.w object_animation_step,x
    lda.b [field_list_pointer]
.L7:
    sec
    rts
