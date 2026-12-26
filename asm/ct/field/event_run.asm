; Running the objects' scripts: whose turn it is, how long each may run in a frame, and the two ways the
; game itself starts one of an object's functions.

; @routine C0:595C EventRunPlaceScript
; WHAT IT DOES: Runs the script of the place itself, object 0, from its second function up to the first 0
; command.
; HOW: Object 0 becomes the one at work. Commands run one after the other in one go; those that ask to wait
; are not heeded.
; WAITS: no.
; Entry: y goes on to the caller if the script is empty. Exit: x and y, the low bytes of the script
; position after the last command and of the register the commands read it from.
    %at($C0595C, $C0595C)
EventRunPlaceScript:
    rep #$20
    stz.b current_object
    lda.l script_place_function
    tax
    sep #$20
.L1:
    lda.l script_data,x
    beq .L2
    txy
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    jsr.w (EventCommand,x)
    bra .L1
.L2:
    rts

; @routine C0:597D EventRestartObject
; WHAT IT DOES: Runs an object's start-up script again and forgets whatever else its script was doing. The
; field does it for the characters when the party has changed.
; HOW: Runs the first of the object's functions in one go up to its 0 command. The position after it
; becomes the object's own, the positions saved for the eight levels become 0, and the level is 7: nothing
; running.
; WAITS: no.
; Entry: the object, in work RAM. Exit: nothing.
    %at($C0597D, $C0597D)
EventRestartObject:
    lda.b current_object
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    tax
    lda.l script_data,x
    tax
    sep #$20
.L1:
    lda.l script_data,x
    beq .L2
    txy
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    jsr.w (EventCommand,x)
    bra .L1
.L2:
    rep #$20
    inx
    txa
    ldx.b current_object
    sta.w object_script_position,x
    lda.w #$0000
    sta.l saved_script_positions,x
    sta.l saved_script_positions+128,x
    sta.l saved_script_positions+256,x
    sta.l saved_script_positions+384,x
    sta.l saved_script_positions+512,x
    sta.l saved_script_positions+640,x
    sta.l saved_script_positions+768,x
    sta.l saved_script_positions+896,x
    sep #$20
    lda.b #$07
    sta.w object_script_level,x
    rts

; @routine C0:59D9 EventQueueObjects
; WHAT IT DOES: Decides each frame which objects' scripts are due for a turn and queues them.
; HOW: Every object has a number of frames between its turns and a count that goes down; an object whose
; top bit is set there has its script switched off. When the count is at 0 the object joins the queue, a
; list linked by one byte for each object: the leading character goes in front, all others at the back, and
; those already in it are left alone. The leading character is only looked for at the front: were he
; further back, he would be linked in a second time. Objects taken out of play are passed over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C059D9, $C059D9)
EventQueueObjects:
    phd
    rep #$20
    lda.w #$1000
    tcd
    sep #$20
    lda.l script_object_count
    asl a
    sta.w object_loop_end
    ldx.b #$00
.L1:
    lda.b object_script_delay,x
    bmi .L2
    lda.b object_script_countdown,x
    beq .L3
    dec.b object_script_countdown,x
    beq .L3
.L2:
    inx
    inx
    cpx.w object_loop_end
    bne .L1
    pld
    rts
.L3:
    lda.w object_type,x
    beq .L5
    bmi .L2
    cpx.w script_queue_last
    beq .L2
    lda.b object_script_next,x
    bpl .L2
    lda.w script_queue_last
    bmi .L4
    txy
    tax
    tya
    sta.b object_script_next,x
    sta.w script_queue_last
    tax
    lda.b object_script_delay,x
    sta.b object_script_countdown,x
    bra .L2
.L4:
    stx.w script_queue_first
    stx.w script_queue_last
    lda.b object_script_delay,x
    sta.b object_script_countdown,x
    bra .L2
.L5:
    cpx.w script_queue_first
    beq .L2
    lda.w script_queue_first
    bmi .L4
    sta.b object_script_next,x
    stx.w script_queue_first
    lda.b object_script_delay,x
    sta.b object_script_countdown,x
    bra .L2

; @routine C0:5A46 EventRunQueue
; WHAT IT DOES: Gives the queued objects their turns, as many as there is time for in this frame.
; HOW: Before each turn the screen's current line is read; past the line allowed, and not yet below the
; picture, the rest stay queued for the next frame. The object is taken off the front of the queue before
; its script runs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05A46, $C05A46)
EventRunQueue:
    lda.w STAT78
.L1:
    lda.w SLHV
    lda.w OPVCT
    xba
    lda.w OPVCT
    and.b #$01
    xba
    rep #$20
    cmp.w #$00F0
    bpl .L2
    cmp.b script_line_limit
    bcs .L4
.L2:
    lda.w #$0000
    sep #$20
    lda.b script_queue_first
    bmi .L4
    tax
    lda.b script_queue_first
    cmp.b script_queue_last
    beq .L3
    tax
    lda.w object_script_next,x
    sta.b script_queue_first
    lda.b #$80
    sta.w object_script_next,x
    jsr.w EventRunObject
    bra .L1
.L3:
    tax
    lda.b #$80
    sta.w object_script_next,x
    sta.b script_queue_first
    sta.b script_queue_last
    jsr.w EventRunObject
    bra .L1
.L4:
    sep #$20
    rts

; @routine C0:5A93 EventRunObject
; WHAT IT DOES: One object's turn: runs its script until a command says that the object is done for now.
; HOW: At most as many commands as the field allows (5 as it is set up). The position reached is kept
; for the next turn.
; WAITS: no.
; Entry: x = the object, twice its number. Exit: nothing.
    %at($C05A93, $C05A93)
EventRunObject:
    lda.b script_commands_a_turn
    sta.b script_commands_left
    rep #$20
    lda.w object_script_position,x
    stx.b current_object
    rep #$10
    tax
    sep #$20
.L1:
    lda.l script_data,x
    txy
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    jsr.w (EventCommand,x)
    bcc .L2
    dec.b script_commands_left
    bne .L1
.L2:
    rep #$20
    txa
    ldx.b current_object
    sta.w object_script_position,x
    sep #$30
    rts

; @routine C0:5AC5 EventTalkToObject
; WHAT IT DOES: Starts the script an object has for being talked to or looked at.
; HOW: Nothing happens if the object's functions are switched off, it is out of play, its script is
; switched off, or it is busy at level 0 or 1, which are more urgent than talk or talk itself. Otherwise
; its position is saved for the level it was at, and it goes on at the second of its function pointers at
; level 1.
; WAITS: no.
; Entry: the object the player faces, in work RAM. Exit: nothing.
    %at($C05AC5, $C05AC5)
EventTalkToObject:
    ldx.b talk_object
    lda.w object_functions_off,x
    bne .L1
    lda.w object_type,x
    bmi .L1
    lda.w object_script_delay,x
    bmi .L1
    lda.w object_script_level,x
    cmp.b #$02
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
    adc.w #$0002
    tax
    lda.l script_data,x
    ldx.b talk_object
    sta.w object_script_position,x
    sep #$30
    lda.b #$01
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
.L1:
    rts

; @routine C0:5B1F EventStartGathering
; WHAT IT DOES: Makes one of the party's followers run the first of the game's own little scripts, which
; comes before everything else he may be doing. Used just before the field is left.
; HOW: As when an object is talked to, but at level 0, the most urgent, and with a fixed script position.
; Nothing happens if the object is out of play or already at level 0.
; WAITS: no.
; Entry: the object, in work RAM. Exit: nothing.
    %at($C05B1F, $C05B1F)
EventStartGathering:
    ldx.b talk_object
    lda.w object_type,x
    bmi .L1
    lda.w object_script_level,x
    cmp.b #$01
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
    ldx.b talk_object
    lda.w #$16FF
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
.L1:
    rts

; @routine C0:5F6E EventUnusedCommand
; WHAT IT DOES: Stands in the command tables for every number that is no command: the game stops
; with the error screen.
; HOW: Error number $1639.
; WAITS: for ever, in the error screen.
; Entry: nothing. Exit: does not come back.
    %at($C05F6E, $C05F6E)
EventUnusedCommand:
    ldx.w #$1639
    brl FieldErrorScreen
