; Event commands for the map's layers: pieces of the map that change, scrolling, and the staff's names on
; the third layer.

; @routine C0:3D97 EventCopyMapPiece
; WHAT IT DOES: Event command $E4: copies a rectangle of the map over another part of it, such as an open
; door over a shut one.
; HOW: Keeps the corners of the rectangle, the tile it goes to and the byte that says which layers are
; copied, and has the copy made at once.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the copy leaves it, carry clear:
; the object is done for this frame.
    %at($C03D97, $C03D97)
EventCopyMapPiece:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b map_copy_first_column
    inx
    inx
    lda.l script_data,x
    sta.b map_copy_last_column
    inx
    inx
    lda.l script_data,x
    sta.b map_copy_target
    inx
    inx
    sep #$20
    lda.l script_data,x
    sta.b map_copy_layers
    stx.b script_position_kept
    jsr.w MapCopyBlock
    ldx.b script_position_kept
    inx
    clc
    rts

; @routine C0:3DC5 EventCopyMapPieceLater
; WHAT IT DOES: Event command $E5: like $E4, but the main loop makes the copy.
; HOW: Keeps the same values, and those of the layers once more, and sets the flag that asks for the
; copy.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03DC5, $C03DC5)
EventCopyMapPieceLater:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b map_copy_first_column
    inx
    inx
    lda.l script_data,x
    sta.b map_copy_last_column
    inx
    inx
    lda.l script_data,x
    sta.b map_copy_target
    inx
    inx
    sep #$20
    lda.l script_data,x
    sta.b map_copy_layers
    and.b #$07
    sta.b layers_to_redraw
    lda.b #$20
    tsb.b field_requests
    inx
    clc
    rts

; @routine C0:3DF4 EventScrollLayers
; WHAT IT DOES: Event command $E6: makes some of the three layers scroll by a value of its own.
; HOW: The value is a word and goes to the place of every layer whose bit is set in the command's fourth
; byte. The fifth byte says for how many frames, 0 for no end.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte is the value's if any layer was named,
; carry set.
    %at($C03DF4, $C03DF4)
EventScrollLayers:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_count
    inx
    inx
    sep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    sta.w event_scroll_frames
    lda.b field_scratch_word
    bit.b #$01
    beq .L1
    ldy.b field_scratch_count
    sty.w event_scroll_1_x
.L1:
    bit.b #$02
    beq .L2
    ldy.b field_scratch_count
    sty.w event_scroll_2_x
.L2:
    bit.b #$04
    beq .L3
    ldy.b field_scratch_count
    sty.w event_scroll_3_x
.L3:
    inx
    sec
    rts

; @routine C0:3E30 EventScrollTo
; WHAT IT DOES: Event command $E7: scrolls the view until a tile of the map is at its corner, and waits
; until it is there.
; HOW: A state says how far that is: the first time the goal is kept, in half tiles, and the state counts
; up. The part that scrolls sets it on when the goal is reached; then this command clears it.
; WAITS: for the scrolling, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C03E30, $C03E30)
EventScrollTo:
    lda.w scroll_command_state
    beq .L1
    dec a
    beq .L2
    stz.w scroll_command_state
    tyx
    inx
    inx
    inx
    sec
    rts
.L1:
    tyx
    inx
    lda.l script_data,x
    asl a
    sta.w scroll_goal_column
    inx
    lda.l script_data,x
    asl a
    sta.w scroll_goal_row
    inc.w scroll_command_state
    stz.b player_control
.L2:
    tyx
    clc
    rts

; @routine C0:3E84 EventBeginCredits
; WHAT IT DOES: Event command $29: gets the third layer ready for the staff's names and chooses the first
; line.
; HOW: Takes the third layer out of the map's scrolling, stops its movement, and loads what the names
; need. The low seven bits are the line's number; its top bit chooses one of two shapes of the layer. The
; lines lie one after another, each ended by a byte with its top bit set, and are counted through to the
; one wanted.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03E84, $C03E84)
EventBeginCredits:
    phy
    lda.b #$04
    tsb.w layers_on_their_own
    tsb.w layers_drawn_whole
    stz.w layer3_drift_x
    stz.w layer3_drift_y
    jsr.w MapLoadOtherLayer3Tiles
    jsr.w MapClearLayerBuffer
    ply
    tyx
    inx
    lda.l script_data,x
    bmi .L1
    sta.b field_scratch_word
    lda.b #$01
    sta.w map_layer_sizes
    bra .L2
.L1:
    and.b #$7F
    sta.b field_scratch_word
    lda.b #$02
    sta.w map_layer_sizes
.L2:
    stx.b script_position_kept
    ldx.w #$0000
    stz.b field_scratch_row
.L3:
    lda.b field_scratch_word
    cmp.b field_scratch_row
    beq .L6
.L4:
    lda.l staff_names,x
    bmi .L5
    inx
    bra .L4
.L5:
    inx
    inc.b field_scratch_row
    bra .L3
.L6:
    stx.w credits_text_at
    ldx.b script_position_kept
    inx
    rts

; @routine C0:3ED6 EventClearCreditsUpper
; WHAT IT DOES: Event command $2A: empties one half of the third layer, on which the staff's names stand.
; HOW: Sets bit 2 of the field's flags; the frame loop makes the map and has it sent in the vertical
; blank.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03ED6, $C03ED6)
EventClearCreditsUpper:
    lda.b #$04

; @routine C0:3ED8 EventSetCreditsFlags
; WHAT IT DOES: Sets bits of the field's flags; the common part of three commands for the staff's names.
; HOW: Leaves the other bits alone.
; WAITS: no.
; Entry: a = the bits, y = the command. Exit: x = the next command, carry clear: the object is done for
; this frame.
    %at($C03ED8, $C03ED8)
EventSetCreditsFlags:
    tsb.b field_state_switches
    tyx
    inx
    clc
    rts

; @routine C0:3EDE EventClearCreditsLower
; WHAT IT DOES: Event command $2B: empties the other half of the third layer, on which the staff's names
; stand.
; HOW: Sets bit 3 of the field's flags; the frame loop makes the map and has it sent in the vertical
; blank.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03EDE, $C03EDE)
EventClearCreditsLower:
    lda.b #$08
    bra EventSetCreditsFlags

; @routine C0:3EE2 EventNextCreditsLine
; WHAT IT DOES: Event command $32: shows the next line of the staff's names.
; HOW: Sets bit 4 of the field's flags; the frame loop then writes the line and moves on to the one after
; it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03EE2, $C03EE2)
EventNextCreditsLine:
    lda.b #$10
    bra EventSetCreditsFlags

; @routine C0:3EE6 EventPlaceThirdLayer
; WHAT IT DOES: Event command $2C: puts the third layer at a position.
; HOW: The two bytes are in tiles of eight pixels and become the layer's position in pixels; what was
; left over of its movement is cleared.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03EE6, $C03EE6)
EventPlaceThirdLayer:
    stz.w layer3_travel_x
    stz.w layer3_travel_y
    stz.w bg3_scroll_down+1
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    rep #$20
    asl a
    asl a
    asl a
    sta.w bg3_scroll_across
    inx
    lda.l script_data,x
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w bg3_scroll_down
    sep #$20
    inx
    clc
    rts

; @routine C0:3F12 EventPlaceCreditsLine
; WHAT IT DOES: Event command $2F: sets where the next line of the staff's names goes.
; HOW: Keeps the column and the line.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03F12, $C03F12)
EventPlaceCreditsLine:
    tyx
    inx
    lda.l script_data,x
    sta.w credits_column
    inx
    lda.l script_data,x
    sta.w credits_row
    inx
    sec
    rts
