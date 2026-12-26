; Changing 16 colours of the world map, at once or fading over from the old ones.

; @routine C2:10CD WorldScriptColours
; WHAT IT DOES: World script command 4: changes 16 colours, at once or slowly.
; HOW: The command holds the address of the colours, which line of 16 they replace, and the
; frames for each of the 32 steps, 0 for at once. They go into the slot, from where the new
; object gets them as it starts as a copy.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 6 bytes on; x and carry as starting an
; object leaves them; zero clear.
    %at($C210CD, $C210CD)
WorldScriptColours:
    ldx.b world_current_object
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_object_new_colours,x
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    sta.w world_object_new_colours_bank,x
    ldy.w #$0004
    lda.b [world_script],y
    sta.w world_matrix_d_or_command_state,x
    stz.w world_matrix_d_high,x
    ldy.w #$0005
    lda.b [world_script],y
    sta.w world_middle_x_or_object_goal,x
    ldx.w #lo16(WorldColoursRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0006
    rts

; @routine C2:1DB5 WorldClearColours
; WHAT IT DOES: Makes all 256 colours black and says that no object works on them.
; HOW: Clears the copy of the palette in work RAM and the 16 counts behind it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C21DB5, $C21DB5)
WorldClearColours:
    rep #$20
    ldx.w #$0000
.L1:
    stz.w world_colours,x
    inx
    inx
    cpx.w #$0200
    bne .L1
    ldx.w #$0000
.L2:
    stz.w world_colour_fades,x
    inx
    inx
    cpx.w #$0010
    bne .L2
    sep #$20
    rts

; @routine C2:1DD4 WorldColoursRun
; WHAT IT DOES: The routine of the object that changes 16 colours: at once, or it starts one
; that fades.
; HOW: If the command asked for frames, a fading object is started and this one is over.
; Otherwise the colours are copied through the port to work RAM and sent in the next vertical
; blank; the object stays one frame more, counted as working on that line, so that a fade of
; the same line sees it and gives up.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when it is over.
    %at($C21DD4, $C21DD4)
WorldColoursRun:
    tdc
    lda.w world_object_state,x
    bne .L3
    lda.w world_middle_x_or_object_goal,x
    beq .L1
    ldx.w #lo16(WorldFadeRun)
    jsr.w WorldStartObject
    sec
    rts
.L1:
    txy
    inc.w world_object_state,x
    ldx.w world_matrix_d_or_command_state,y
    inc.w world_colour_fades,x
    tyx
    lda.w world_matrix_d_or_command_state,x
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$0920
    sta.w WMADDL
    lda.w world_object_new_colours,x
    sta.b world_object_tiles
    tdc
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.w world_object_new_colours_bank,x
    sta.b world_object_x_fraction
    ldy.w #$0000
    ldx.w #$0010
.L2:
    lda.b [world_object_tiles],y
    sta.w WMDATA
    iny
    lda.b [world_object_tiles],y
    sta.w WMDATA
    iny
    dex
    bne .L2
    lda.b #$02
    tsb.b world_picture_flags
    clc
    rts
.L3:
    lda.w world_matrix_d_or_command_state,x
    tax
    dec.w world_colour_fades,x
    sec
    rts

; @routine C2:1E38 WorldFadeRun
; WHAT IT DOES: The routine of the object that fades 16 colours into others.
; HOW: Its state picks one of three routines: start, a step, the end.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when it is over.
    %at($C21E38, $C21E38)
WorldFadeRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldColourFadeState,x)

; @routine C2:1E47 WorldFadeStart
; WHAT IT DOES: Starts a fade: works out how far each colour has to go.
; HOW: What the command left is moved to the front of the slot first, because the counts for
; the 16 colours fill the rest of it. The line is counted as worked on.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry clear: the object stays.
    %at($C21E47, $C21E47)
WorldFadeStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    ldy.w world_matrix_d_or_command_state,x
    tyx
    inc.w world_colour_fades,x
    ldx.b world_current_object
    lda.w world_middle_x_or_object_goal,x
    sta.w world_object_script_bank,x
    lda.w world_object_new_colours_bank,x
    sta.w world_object_animation_bank,x
    rep #$20
    tya
    sta.w world_object_script,x
    lda.w world_object_new_colours,x
    sta.w world_object_animation,x
    stz.w world_object_frames,x
    stz.w world_try_x,x
    lda.w world_object_script,x
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$0920
    sta.w world_other_y_or_animation_wait,x
    jsr.w WorldFadeCounts
    clc
    rts

; @routine C2:1E86 WorldFadeStep
; WHAT IT DOES: One frame of a fade: after the frames asked for, all 16 colours take a step.
; HOW: If another object has begun to work on the same colours this one is over. After 32
; steps the state moves on to the end.
; WAITS: no.
; Entry: a, whose high byte goes on to the end's routine; the slot at $4E. Exit: carry set
; when it is over.
    %at($C21E86, $C21E86)
WorldFadeStep:
    ldx.b world_current_object
    ldy.w world_object_script,x
    lda.w world_colour_fades,y
    cmp.b #$01
    bne WorldFadeEnd
    lda.w world_object_frames,x
    cmp.w world_object_script_bank,x
    bcc .L1
    jsr.w WorldFadeColours
    ldx.b world_current_object
    stz.w world_object_frames,x
    lda.b #$02
    tsb.b world_picture_flags
    inc.w world_try_x,x
    lda.w world_try_x,x
    cmp.b #$20
    bne .L1
    inc.w world_object_state,x
.L1:
    clc
    rts

; @routine C2:1EB5 WorldFadeEnd
; WHAT IT DOES: The end of a fade: the object no longer counts as working on its colours.
; HOW: Takes 1 from the count of the line.
; WAITS: no.
; Entry: a, whose high byte (0 in the game) joins the line's number; the slot at $4E.
; Exit: carry set: the object is over.
    %at($C21EB5, $C21EB5)
WorldFadeEnd:
    ldx.b world_current_object
    lda.w world_object_script,x
    tax
    dec.w world_colour_fades,x
    sec
    rts

; @routine C2:1EC0 WorldFadeCounts
; WHAT IT DOES: Fills the slot's 48 counts: how each part of the 16 colours has to change.
; HOW: Goes through the colours that are there now and the ones wanted, side by side.
; WAITS: no.
; Entry: x, the slot, also at $4E. Exit: nothing.
    %at($C21EC0, $C21EC0)
WorldFadeCounts:
    rep #$20
    lda.b world_current_object
    clc
    adc.w #$0010
    sta.b world_object_tiles
    clc
    adc.w #$0010
    sta.b world_tile_kinds_pointer
    clc
    adc.w #$0010
    sta.b world_object_y_fraction
    lda.w world_other_y_or_animation_wait,x
    sta.b world_other_y_or_animation_wait
    lda.w world_object_animation,x
    sta.b world_trail_try
    sep #$20
    lda.w world_object_animation_bank,x
    sta.b world_work_1b
    lda.b #$10
    sta.b world_argument_1
.L1:
    rep #$20
    lda.b (world_other_y_or_animation_wait)
    sta.b world_look_x
    lda.b [world_trail_try]
    sta.b world_look_y_or_script_wait
    sep #$20
    jsr.w WorldFadeCountColour
    rep #$20
    inc.b world_object_tiles
    inc.b world_tile_kinds_pointer
    inc.b world_object_y_fraction
    inc.b world_other_y_or_animation_wait
    inc.b world_other_y_or_animation_wait
    inc.b world_trail_try
    inc.b world_trail_try
    sep #$20
    dec.b world_argument_1
    bne .L1
    rts

; @routine C2:1F11 WorldFadeCountColour
; WHAT IT DOES: Works out the three counts of one colour of a fade.
; HOW: Red, green and blue are five bits each. A distance up is the count itself; one down
; is 31 more and has the top bit set. The steps then count towards the table that says when a
; part changes.
; WAITS: no.
; Entry: the colour there is at $08, the one wanted at $0A; where the counts go at $10, $13
; and $16. Exit: nothing.
    %at($C21F11, $C21F11)
WorldFadeCountColour:
    lda.b world_look_x
    and.b #$1F
    sta.b world_other_x
    lda.b world_look_y_or_script_wait
    and.b #$1F
    sec
    sbc.b world_other_x
    beq .L1
    bcs .L2
    eor.b #$FF
    inc a
    clc
    adc.b #$1F
    ora.b #$80
    bra .L2
.L1:
    tdc
.L2:
    ldx.b world_object_tiles
    sta.w world_argument_1,x
    rep #$20
    lda.b world_look_x
    and.w #$03E0
    sta.b world_other_x
    lda.b world_look_y_or_script_wait
    and.w #$03E0
    sec
    sbc.b world_other_x
    php
    asl a
    asl a
    asl a
    xba
    plp
    sep #$20
    beq .L3
    bcs .L4
    eor.b #$FF
    inc a
    clc
    adc.b #$1F
    ora.b #$80
    bra .L4
.L3:
    tdc
.L4:
    ldx.b world_tile_kinds_pointer
    sta.w world_argument_1,x
    lda.b world_object_script_bank
    and.b #$7C
    lsr a
    lsr a
    sta.b world_other_x
    lda.b world_object_animation
    and.b #$7C
    lsr a
    lsr a
    sec
    sbc.b world_other_x
    beq .L5
    bcs .L6
    eor.b #$FF
    inc a
    clc
    adc.b #$1F
    ora.b #$80
    bra .L6
.L5:
    tdc
.L6:
    ldx.b world_object_y_fraction
    sta.w world_argument_1,x
    rts

; @routine C2:1F85 WorldFadeColours
; WHAT IT DOES: Takes all 16 colours of a fade one step on.
; HOW: Each colour is changed at $08 by its three counts and put back.
; WAITS: no.
; Entry: x, the slot, also at $4E. Exit: nothing.
    %at($C21F85, $C21F85)
WorldFadeColours:
    rep #$20
    lda.b world_current_object
    clc
    adc.w #$0010
    sta.b world_object_tiles
    clc
    adc.w #$0010
    sta.b world_tile_kinds_pointer
    clc
    adc.w #$0010
    sta.b world_object_y_fraction
    lda.w world_other_y_or_animation_wait,x
    sta.b world_trail_try
    sep #$20
    lda.b #$10
    sta.b world_argument_1
.L1:
    rep #$20
    lda.b (world_trail_try)
    sta.b world_look_x
    tdc
    sep #$20
    jsr.w WorldFadeColour
    rep #$20
    ldx.b world_trail_try
    lda.b world_look_x
    sta.w world_argument_1,x
    inc.b world_object_tiles
    inc.b world_tile_kinds_pointer
    inc.b world_object_y_fraction
    inc.b world_trail_try
    inc.b world_trail_try
    sep #$20
    dec.b world_argument_1
    bne .L1
    rts

; @routine C2:1FCC WorldFadeColour
; WHAT IT DOES: One step of a fade for one colour.
; HOW: Each part has a count that moves by 1 every step, up from the distance or down from
; the distance and 31. A table of 64 bytes says for each number whether the part changes by 1:
; it does from 32 on. So a part that gets brighter changes in the last steps of the 32 and
; one that gets darker in the first ones, each as many times as it has to.
; WAITS: no.
; Entry: a, whose high byte (0 in the game) joins the table's index until green has changed;
; the colour at $08; the three counts' places at $10, $13 and $16. Exit: the colour at $08.
    %at($C21FCC, $C21FCC)
WorldFadeColour:
    ldy.b world_object_tiles
    lda.w world_argument_1,y
    beq .L4
    bmi .L2
    tax
    lda.l world_fade_from_half,x
    beq .L1
    inc.b world_look_x
.L1:
    tyx
    inc.w world_argument_1,x
    bra .L4
.L2:
    and.b #$3F
    tax
    lda.l world_fade_from_half,x
    beq .L3
    dec.b world_look_x
.L3:
    tyx
    dec.w world_argument_1,x
.L4:
    ldy.b world_tile_kinds_pointer
    lda.w world_argument_1,y
    beq .L8
    bmi .L6
    tax
    lda.l world_fade_from_half,x
    beq .L5
    rep #$20
    lda.b world_look_x
    clc
    adc.w #$0020
    sta.b world_look_x
    tdc
    sep #$20
.L5:
    tyx
    inc.w world_argument_1,x
    bra .L8
.L6:
    and.b #$3F
    tax
    lda.l world_fade_from_half,x
    beq .L7
    rep #$20
    lda.b world_look_x
    sec
    sbc.w #$0020
    sta.b world_look_x
    tdc
    sep #$20
.L7:
    tyx
    dec.w world_argument_1,x
.L8:
    ldy.b world_object_y_fraction
    lda.w world_argument_1,y
    beq .L12
    bmi .L10
    tax
    lda.l world_fade_from_half,x
    beq .L9
    lda.b world_object_script_bank
    clc
    adc.b #$04
    sta.b world_object_script_bank
.L9:
    tyx
    inc.w world_argument_1,x
    bra .L12
.L10:
    and.b #$3F
    tax
    lda.l world_fade_from_half,x
    beq .L11
    lda.b world_object_script_bank
    sec
    sbc.b #$04
    sta.b world_object_script_bank
.L11:
    tyx
    dec.w world_argument_1,x
.L12:
    rts

; The jump table of WorldFadeRun.
    %at($C21E41, $C21E41)
WorldColourFadeState:
    dw lo16(WorldFadeStart)
    dw lo16(WorldFadeStep)
    dw lo16(WorldFadeEnd)
