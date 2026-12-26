; Objects moving on the map: a step of the frame added to the place, for those of the map, for the party and
; for falling or jumping ones, and the place on the screen that comes of it. Places are in 256ths of a tile.

; @routine C0:AA07 ObjectMove
; WHAT IT DOES: Moves an object of the map by its step, as long as its walk lasts.
; HOW: An object that falls or jumps has its own routine. Without frames left nothing happens. The step is a
; byte with a sign for each direction. A mark says whether the object may leave its tile; if it is 0 a step
; over the tile's edge is left out and ends the walk. A mark of 1 to 127 allows one step and becomes 0; one
; of 128 or more stays.
; WAITS: no.
; Entry: the object handled; the high byte of a is only handed through. Exit: a.
    %at($C0AA07, $C0AA07)
ObjectMove:
    ldx.b current_object
    lda.w object_jumps,x
    beq .L1
    brl ObjectMoveInArc
.L1:
    lda.w object_steps_left,x
    bne .L2
    rts
.L2:
    dec a
    sta.w object_steps_left,x
    lda.l object_walk_state,x
    beq .L9
    bmi .L3
    lda.b #$00
    sta.l object_walk_state,x
.L3:
    lda.w object_step_x,x
    bpl .L5
    eor.b #$FF
    inc a
    sta.b field_scratch_word
    lda.w object_map_x,x
    sec
    sbc.b field_scratch_word
    bcs .L4
    sta.w object_map_x,x
    dec.w object_map_column,x
    bra .L6
.L4:
    sta.w object_map_x,x
    bra .L6
.L5:
    clc
    adc.w object_map_x,x
    bcc .L4
    sta.w object_map_x,x
    inc.w object_map_column,x
.L6:
    lda.w object_step_y,x
    bpl .L8
    eor.b #$FF
    inc a
    sta.b field_scratch_word
    lda.w object_map_y,x
    sec
    sbc.b field_scratch_word
    bcs .L7
    sta.w object_map_y,x
    dec.w object_map_row,x
    rts
.L7:
    sta.w object_map_y,x
    rts
.L8:
    clc
    adc.w object_map_y,x
    bcc .L7
    sta.w object_map_y,x
    inc.w object_map_row,x
    rts
.L9:
    lda.w object_step_x,x
    bpl .L11
    eor.b #$FF
    inc a
    sta.b field_scratch_word
    lda.w object_map_x,x
    sec
    sbc.b field_scratch_word
    bcs .L10
    stz.w object_steps_left,x
    bra .L12
.L10:
    sta.w object_map_x,x
    bra .L12
.L11:
    clc
    adc.w object_map_x,x
    bcc .L10
    stz.w object_steps_left,x
.L12:
    lda.w object_step_y,x
    bpl .L14
    eor.b #$FF
    inc a
    sta.b field_scratch_word
    lda.w object_map_y,x
    sec
    sbc.b field_scratch_word
    bcs .L13
    stz.w object_steps_left,x
    rts
.L13:
    sta.w object_map_y,x
    rts
.L14:
    clc
    adc.w object_map_y,x
    bcc .L13
    stz.w object_steps_left,x
    rts

; @routine C0:AAC7 ObjectMoveInArc
; WHAT IT DOES: Moves an object that falls or jumps: its step down grows every frame.
; HOW: The steps are words here. The one across is added to the place; the one down first gets the object's
; fall added, a byte without a sign, and is added then.
; WAITS: no.
; Entry: x = the object; the high byte of a is only handed through. Exit: a, or the place down if it moved.
    %at($C0AAC7, $C0AAC7)
ObjectMoveInArc:
    lda.w object_steps_left,x
    bne .L1
    rts
.L1:
    dec a
    sta.w object_steps_left,x
    rep #$20
    lda.w object_step_x,x
    clc
    adc.w object_map_x,x
    sta.w object_map_x,x
    sep #$20
    lda.w object_step_y,x
    clc
    adc.w object_fall,x
    bcc .L2
    inc.w object_step_y_high,x
.L2:
    sta.w object_step_y,x
    rep #$20
    lda.w object_step_y,x
    clc
    adc.w object_map_y,x
    sta.w object_map_y,x
    sep #$20
    rts

; @routine C0:AAFD ObjectMoveMember
; WHAT IT DOES: Moves one of the party's three by its step, as long as its walk lasts.
; HOW: As for the map's objects, but the step goes into the place as a word and no tile holds the member.
; WAITS: no.
; Entry: the object handled; the high byte of a is only handed through. Exit: a, or the place down if it
; moved.
    %at($C0AAFD, $C0AAFD)
ObjectMoveMember:
    ldx.b current_object
    lda.w object_jumps,x
    beq .L1
    bra ObjectMoveInArc
.L1:
    lda.w object_steps_left,x
    bne .L2
    rts
.L2:
    dec a
    sta.w object_steps_left,x
    lda.w object_step_x,x
    bpl .L3
    rep #$20
    ora.w #$FF00
    bra .L4
.L3:
    rep #$20
    and.w #$00FF
.L4:
    clc
    adc.w object_map_x,x
    sta.w object_map_x,x
    sep #$20
    lda.w object_step_y,x
    bpl .L5
    rep #$20
    ora.w #$FF00
    bra .L6
.L5:
    rep #$20
    and.w #$00FF
.L6:
    clc
    adc.w object_map_y,x
    sta.w object_map_y,x
    sep #$20
    rts

; @routine C0:AB45 ObjectScreenPlace
; WHAT IT DOES: Works out where on the screen an object stands.
; HOW: The view's left and upper edge in pixels come from its half tiles and the pixel in them. They are
; taken from the object's place in pixels.
; WAITS: no.
; Entry: the object handled. Exit: its place down the screen.
    %at($C0AB45, $C0AB45)
ObjectScreenPlace:
    rep #$20
    ldx.b current_object
    lda.w bg1_scroll_across
    and.w #$0007
    sta.b field_scratch_word
    lda.w bg1_scroll_down
    and.w #$0007
    sta.b field_scratch_count
    lda.w view_left
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_row
    lda.w view_top
    and.w #$00FF
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_count
    sta.b field_scratch_df
    lda.w object_map_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc.b field_scratch_row
    bcs .L1
    ora.w #$0100
.L1:
    and.w #$01FF
    sta.w object_screen_x,x
    lda.w object_map_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc.b field_scratch_df
    bcs .L2
    ora.w #$0100
.L2:
    and.w #$01FF
    sta.w object_screen_y,x
    sep #$20
    rts
