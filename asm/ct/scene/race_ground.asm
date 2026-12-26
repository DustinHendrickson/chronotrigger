; The bike race's road: how the view swings, and where the road, the hills and the sky stand on the screen.

; @routine 7E:43B8 SceneRaceSwingRight
; WHAT IT DOES: Builds up the turn of the race's view while the R button is held, and lets it die away after.
; HOW: One step a frame, 0 to 12.
; WAITS: no.
; Entry: buttons the held buttons. Exit: nothing; the caller's buttons are kept.
    %ram_at($7E43B8, $7E43B8)
SceneRaceSwingRight:
    pha
    ldx.b swing_right
    bit.w #$0010
    beq .L1
    inx
    cpx.w #$000C
    bmi .L2
    ldx.w #$000C
    bra .L2
.L1:
    cpx.w #$0000
    beq .L2
    dex
.L2:
    stx.b swing_right
    pla
    rts

; @routine 7E:43D5 SceneRaceSwingLeft
; WHAT IT DOES: Builds up the turn of the race's view the other way while the L button is held, and lets it
; die away after.
; HOW: One step a frame, 0 to 12.
; WAITS: no.
; Entry: buttons the held buttons. Exit: nothing; the caller's buttons are kept.
    %ram_at($7E43D5, $7E43D5)
SceneRaceSwingLeft:
    pha
    ldx.b swing_left
    bit.w #$0020
    beq .L1
    inx
    cpx.w #$000C
    bmi .L2
    ldx.w #$000C
    bra .L2
.L1:
    cpx.w #$0000
    beq .L2
    dex
.L2:
    stx.b swing_left
    pla
    rts

; @routine 7E:43F2 SceneRaceShowScroll
; WHAT IT DOES: Puts the race's view on the screen: the point the road turns about, and the places of the two
; layers behind it.
; HOW: Writes the registers a byte at a time, then copies the road's own two scroll places to where the line
; table for the scroll registers reads them.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E43F2, $7E43F2)
SceneRaceShowScroll:
    lda.w road_centre_x
    sta.w M7X
    lda.w road_centre_x+1
    sta.w M7X
    lda.w road_centre_y
    sta.w M7Y
    lda.w road_centre_y+1
    sta.w M7Y
    lda.w far_layer_x
    sta.w BG2HOFS
    lda.w far_layer_x+1
    sta.w BG2HOFS
    lda.w near_layer_x
    sta.w BG3HOFS
    lda.w near_layer_x+1
    sta.w BG3HOFS
    lda.w near_layer_y
    sta.w BG3VOFS
    lda.w near_layer_y+1
    sta.w BG3VOFS
    ldx.w road_scroll
    stx.w road_scroll_shown
    ldx.w road_scroll+4
    stx.w road_scroll_shown+4
    ldx.w road_scroll+2
    stx.w road_scroll_shown+2
    ldx.w road_scroll+6
    stx.w road_scroll_shown+6
    rts

; @routine 7E:4447 SceneRacePlaceView
; WHAT IT DOES: Works out, from the way the view faces, where the road's centre and the two layers behind it
; stand.
; HOW: The view's length times the cosine and the sine of its direction gives the offset of the point looked
; at. The layers scroll by the direction itself, the nearest at full speed, the next at half and the last at
; a quarter; their height follows the horizon.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4447, $7E4447)
SceneRacePlaceView:
    rep #$20
    lda.w #$0A00
    tcd
    lda.b view_angle
    jsr.w SceneCosine
    sta.b object_a_scratch
    lda.b view_scroll_y
    sta.b object_a_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_a_scratch+5
    sta.w view_offset_y
    lda.b view_angle
    jsr.w SceneSine
    sta.b object_a_scratch
    lda.b view_scroll_y
    sta.b object_a_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_a_scratch+5
    sta.w view_offset_x
    lda.b horizon_line_or_title_wave
    eor.w #$FFFF
    inc a
    clc
    adc.w #$0017
    sta.w road_scroll+2
    dec a
    dec a
    sta.w near_layer_y
    lda.w #$0000
    clc
    adc.w view_angle
    eor.w #$FFFF
    inc a
    sta.w road_scroll
    lsr a
    sta.w near_layer_x
    lsr a
    sta.w far_layer_x
    rts

; @routine 7E:449C SceneRaceScrollBackdrop
; WHAT IT DOES: Moves the layers behind the road by how far the bikes have come, for the view after the race
; is lost.
; HOW: Middle bytes of the bikes' mean place over four, half the road's scroll and $88 are taken from the
; base scroll. The far layers go at a quarter of it, and at three eighths. The odd bits shifted out are
; carried into the sums.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E449C, $7E449C)
SceneRaceScrollBackdrop:
    rep #$20
    lda.w bikes_middle+1
    lsr a
    lsr a
    sta.b scene_scratch
    lda.w view_scroll_x
    lsr a
    adc.b scene_scratch
    adc.w #$0088
    eor.w #$FFFF
    inc a
    sta.b scene_scratch
    clc
    adc.w backdrop_base
    sta.w road_scroll
    lsr a
    lsr a
    sta.w far_layer_x
    lda.w road_scroll
    lsr a
    lsr a
    sta.b scene_scratch
    lsr a
    adc.b scene_scratch
    sta.w near_layer_x
    rts

; @routine 7E:45B0 SceneRaceRoadStart
; WHAT IT DOES: Says where on the screen the race's road begins, before its lines are worked out.
; HOW: The horizon is at least line 1; each line has 4 bytes in the table. It also puts in place the
; instruction that takes the line builder from one line to the next: one line at a time, or, when the view
; asks for it, a branch to the short way that is kept in a table.
; WAITS: no.
; Entry: nothing. Exit: x the nearness of the first line, y its place in the line table.
    %ram_at($7E45B0, $7E45B0)
SceneRaceRoadStart:
    lda.b horizon_line_or_title_wave
    cmp.w #$0001
    bcs .L1
    lda.w #$0001
    sta.b horizon_line_or_title_wave
.L1:
    asl a
    asl a
    tay
    ldx.b ground_nearness
    lda.b matrix_b_or_line_step
    beq .L2
    lda.l short_way_opcode
    sta.l next_line_opcode
    rts
.L2:
    lda.w #$E8EA
    sta.l next_line_opcode
    rts
