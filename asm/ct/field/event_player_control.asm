; Event commands that hand a party member over to the player, and what happens to an object the player
; walks into.

; @routine C0:2FFD EventControlOnce
; WHAT IT DOES: Event command $AF: the player moves the party for one frame, and the script goes on after
; that.
; HOW: The same as the command that goes on for ever, one byte further.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = the next command, y's low byte as the moves leave it, carry clear.
    %at($C02FFD, $C02FFD)
EventControlOnce:
    jsr.w EventControl
    inx
    rts

; @routine C0:3002 EventControl
; WHAT IT DOES: Event command $B0: this member of the party is moved by the player from now on.
; HOW: Which of the three routines moves it goes by its place in the party: the leader follows the buttons,
; the two others follow the leader. If the leader has run into an object, that object's script for being
; touched is started. While the field's own switch forbids it nothing moves.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, y's low byte as the moves leave it, carry clear.
    %at($C03002, $C03002)
EventControl:
    lda.b view_align_step
    beq .L1
    tyx
    clc
    rts
.L1:
    sty.b script_position_kept
    sep #$10
    ldx.b current_object
    lda.w object_type,x
    beq .L4
    dec a
    beq .L3
    dec a
    beq .L2
    rep #$10
    ldx.b script_position_kept
    clc
    rts
.L2:
    lda.b #$01
    ldx.b current_object
    sta.w object_steps_left,x
    jsr.w PartyThirdStep
    rep #$10
    ldx.b script_position_kept
    clc
    rts
.L3:
    lda.b #$01
    ldx.b current_object
    sta.w object_steps_left,x
    jsr.w PartySecondStep
    rep #$10
    ldx.b script_position_kept
    clc
    rts
.L4:
    lda.b #$01
    ldx.b current_object
    sta.w object_steps_left,x
    jsr.w PartyLeaderStep
    ldx.b current_object
    lda.w object_facing,x
    jsr.w ObjectIsOneTouched
    bcc .L5
    jsr.w EventTouchObject
.L5:
    rep #$10
    ldx.b script_position_kept
    clc
    rts

; @routine C0:3154 EventTouchObject
; WHAT IT DOES: The leader has walked into an object: starts the script the object has for that, and may
; push it aside.
; HOW: Nothing happens if the object's functions are switched off, it is out of play, or its script is
; switched off. If it was at a level less urgent than touch its position is saved for that level and its
; third function starts at the level of touch. Pushing is tried in any case.
; WAITS: no.
; Entry: the object touched; y goes on. Exit: y as the pushing leaves it.
    %at($C03154, $C03154)
EventTouchObject:
    ldx.b talk_object
    lda.w object_functions_off,x
    bne .L2
    lda.w object_type,x
    bmi .L2
    lda.w object_script_delay,x
    bmi .L2
    lda.w object_script_level,x
    cmp.b #$03
    bcc .L1
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b talk_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    lda.b talk_object
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$0004
    tax
    lda.l script_data,x
    ldx.b talk_object
    sta.w object_script_position,x
    sep #$30
    lda.b #$02
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
.L1:
    jsr.w EventPushObject
.L2:
    rts

; @routine C0:31B1 EventPushObject
; WHAT IT DOES: Pushes an object that can be pushed one tile on, the way the leader faces.
; HOW: One push at a time, and none if the object's script is at the most urgent level. The tile next to
; the object's own is worked out; it must lie on the map and must not be closed to objects. Its position
; goes into the game's own little script for stepping to a tile, the object's script position is saved for
; its level, and the little script starts at the most urgent level. The level is given to the multiplier
; first and its other factor only when the push is sure.
; WAITS: no.
; Entry: x = the object, y goes on; the object in the word of the object touched too.
; Exit: y as it was, or the object if it could be pushed at all.
    %at($C031B1, $C031B1)
EventPushObject:
    lda.b field_state_switches
    bit.b #$02
    bne .L2
    bra .L3
.L1:
    sep #$10
.L2:
    rts
.L3:
    lda.w object_script_level,x
    beq .L2
    sta.w WRMPYA
    ldy.b talk_object
    lda.w object_solidity,y
    bit.b #$02
    beq .L2
    ldx.b leader_object
    lda.w object_facing,x
    beq .L5
    dec a
    beq .L6
    dec a
    beq .L4
    lda.w object_map_row,y
    xba
    lda.w object_map_column,y
    inc a
    rep #$10
    tax
    lda.l map_properties_second,x
    bmi .L1
    bra .L7
.L4:
    lda.w object_map_row,y
    xba
    lda.w object_map_column,y
    beq .L1
    dec a
    rep #$10
    tax
    lda.l map_properties_second,x
    bmi .L1
    bra .L7
.L5:
    lda.w object_map_row,y
    beq .L1
    dec a
    xba
    lda.w object_map_column,y
    rep #$10
    tax
    lda.l map_properties_second,x
    bmi .L1
    bra .L7
.L6:
    lda.w object_map_row,y
    inc a
    xba
    lda.w object_map_column,y
    rep #$10
    tax
    lda.l map_properties_second,x
    bmi .L1
.L7:
    rep #$20
    txa
    ldx.w #$1780
    sta.l script_data,x
    lda.w #$0080
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b talk_object
    sta.b field_scratch_word
    ldx.b talk_object
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    lda.w #$177F
    ldx.b talk_object
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    lda.b #$02
    tsb.b field_state_switches
    rts
