; The view of the ending flight, and of the craft scene before it: when the ground's line tables are made
; anew, where the ground scrolls to and turns about, and how these get into the picture registers.

; @routine 7E:82D1 SceneCraftRefreshView
; WHAT IT DOES: Makes the ground's line tables anew when the view has changed. Nothing is known to reach it.
; HOW: Compares the scale, the angle and the horizon with those the tables were last made for; when one
; differs, it and those after it are noted and the table maker runs.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E82D1, $7E8261)
SceneCraftRefreshView:
    lda.w #$0A00
    tcd
    lda.b view_size
    cmp.b shown_view_size
    bne .L1
    lda.b view_angle
    cmp.b shown_view_angle
    bne .L2
    lda.b view_backdrop_scroll
    cmp.b shown_horizon
    bne .L3
    rts
.L1:
    sta.b shown_view_size
    lda.b view_angle
.L2:
    sta.b shown_view_angle
    lda.b view_backdrop_scroll
.L3:
    sta.b shown_horizon
    jmp.w SceneGroundBuild

; @routine 7E:8E88 SceneFlightShowScroll
; WHAT IT DOES: Scrolls the second layer down to the object's place in the last part of the ending flight.
; HOW: Writes the register a byte at a time.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8E88, $7E8E18)
SceneFlightShowScroll:
    lda.w view_scroll_y
    sta.w BG2VOFS
    lda.w view_scroll_y+1
    sta.w BG2VOFS
    rts

; @routine 7E:9080 SceneFlightSetHorizon
; WHAT IT DOES: Puts the horizon at the line the object asks for, in every line table that is split there.
; HOW: A table counts at most 127 lines at once, so the number goes in as two halves; the second has the odd
; line.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9080, $7E9010)
SceneFlightSetHorizon:
    lda.w horizon_line_or_title_wave
    lsr a
    sta.l horizon_table_1_upper
    sta.l horizon_table_4_upper
    sta.l horizon_table_3_upper
    sta.l split_layers_upper
    adc.b #$00
    sta.l horizon_table_4_lower
    sta.l horizon_table_1_lower
    sta.l horizon_table_3_lower
    sta.l split_layers_lower
    rts

; @routine 7E:90C1 SceneFlightFlyOn
; WHAT IT DOES: Moves the ground on under the flight by the flyer's speed.
; HOW: The place stays between 0 and 1023, the size of the map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E90C1, $7E9051)
SceneFlightFlyOn:
    lda.w view_scroll_y
    clc
    adc.w object_b_speed
    and.w #$03FF
    sta.w view_scroll_y
    rts

; @routine 7E:9702 SceneFlightTakeColors
; WHAT IT DOES: Shows the first set of the landscape's colors at once, without a fade.
; HOW: Copies them over the colors in use, one byte more than the 256 there are.
; WAITS: no.
; Entry: nothing. Exit: the address behind what was copied.
    %ram_at($7E9702, $7E9692)
SceneFlightTakeColors:
    ldx.w #ver($C995,$C8AD)
    ldy.w #$2200
    lda.w #$0100
    mvn $7E,$7E
    rts

; @routine 7E:9ABD SceneFlightRefreshView
; WHAT IT DOES: Makes the ground's line tables anew when the view of the ending flight has changed.
; HOW: Compares the scale, the angle, the horizon and the start of the scales with those the tables were last
; made for; when one differs, it and those after it are noted and the table maker runs. In the parts where
; the whole picture turns, one set of turning numbers is worked out instead.
; WAITS: no.
; Entry: y a register that is handed on. Exit: y, or what the table maker left in it.
    %ram_at($7E9ABD, $7E9A4D)
SceneFlightRefreshView:
    lda.w #$0A00
    tcd
    lda.w flyer_is_large
    beq .L1
    jmp.w ScenePictureMatrix
.L1:
    lda.b view_size
    cmp.b shown_view_size
    bne .L2
    lda.b view_angle
    cmp.b shown_view_angle
    bne .L3
    lda.b horizon_line_or_title_wave
    cmp.b shown_horizon
    bne .L4
    lda.b ground_nearness
    cmp.b shown_nearness
    bne .L5
    rts
.L2:
    sta.b shown_view_size
    lda.b view_angle
.L3:
    sta.b shown_view_angle
    lda.b horizon_line_or_title_wave
.L4:
    sta.b shown_horizon
    lda.b ground_nearness
.L5:
    sta.b shown_nearness
    jmp.w SceneGroundBuild

; @routine 7E:9AF3 SceneFlightPlaceView
; WHAT IT DOES: Works out where the ground scrolls to and which point it turns about, so that the view goes
; round the place it looks from.
; HOW: The length of the view times the cosine and the sine of the angle is added to the object's place; the
; point to turn about lies half a screen across and a whole one down from there.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9AF3, $7E9A83)
SceneFlightPlaceView:
    rep #$20
    lda.w object_b_work_0c
    sta.w view_length
    lda.w #$0A00
    tcd
    lda.b view_angle
    jsr.w SceneCosine
    sta.b object_a_scratch
    lda.b view_length
    sta.b object_a_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_a_scratch+5
    sta.w flight_offset_y
    lda.b view_angle
    jsr.w SceneSine
    sta.b object_a_scratch
    lda.b view_length
    sta.b object_a_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_a_scratch+5
    sta.w flight_offset_x
    lda.b view_scroll_x
    clc
    adc.w flight_offset_x
    sta.w scene_buffer_two
    clc
    adc.w #$0080
    sta.w flight_centre_x
    lda.b view_scroll_y
    clc
    adc.w flight_offset_y
    sta.w flight_scroll_y
    clc
    adc.w #$00E0
    sta.w flight_centre_y
    rts

; @routine 7E:9B46 SceneFlightScales
; WHAT IT DOES: Gives the builder of the lines' scales its start for the landscape of the ending flight.
; HOW: The first line is the one over the horizon, four bytes a line; the first scale is the object's.
; WAITS: no.
; Entry: nothing. Exit: x the first scale, y the first line's offset.
    %ram_at($7E9B46, $7E9AD6)
SceneFlightScales:
    lda.b horizon_line_or_title_wave
    dec a
    asl a
    asl a
    tay
    ldx.b ground_nearness
    rts

; @routine 7E:9D45 SceneFlightTurnGlitter
; WHAT IT DOES: Turns the ending flight's view a step a frame, and lets the ground glitter.
; HOW: Goes on into the routine that changes the colors.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9D45, $7E9CD5)
SceneFlightTurnGlitter:
    dec.w view_angle

; @routine 7E:9D48 SceneFlightGlitter
; WHAT IT DOES: Lets the ground glitter: every eighth frame four pairs of colors change places.
; HOW: First among the colors in use, then the same pairs among the colors a fade leads to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9D48, $7E9CD8)
SceneFlightGlitter:
    lda.b frame_count
    and.w #$0007
    bne .L1
    phk
    plb
    lda.w shown_palettes+40
    ldx.w shown_palettes+42
    stx.w shown_palettes+40
    sta.w shown_palettes+42
    lda.w shown_palettes+34
    ldx.w shown_palettes+36
    stx.w shown_palettes+34
    sta.w shown_palettes+36
    lda.w shown_palettes+26
    ldx.w shown_palettes+90
    stx.w shown_palettes+26
    sta.w shown_palettes+90
    lda.w shown_palettes+28
    ldx.w shown_palettes+92
    stx.w shown_palettes+28
    sta.w shown_palettes+92
    lda.w screen_palettes+40
    ldx.w screen_palettes+42
    stx.w screen_palettes+40
    sta.w screen_palettes+42
    lda.w screen_palettes+34
    ldx.w screen_palettes+36
    stx.w screen_palettes+34
    sta.w screen_palettes+36
    lda.w screen_palettes+26
    ldx.w screen_palettes+90
    stx.w screen_palettes+26
    sta.w screen_palettes+90
    lda.w screen_palettes+28
    ldx.w screen_palettes+92
    stx.w screen_palettes+28
    sta.w screen_palettes+92
.L1:
    rts

; @routine 7E:9DB2 SceneFlightDriftAcross
; WHAT IT DOES: Counts a place on by two and moves the ground across by one dot a frame. Nothing is known to
; reach it.
; HOW: Three words are counted up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9DB2, $7E9D42)
SceneFlightDriftAcross:
    inc.w drift_count
    inc.w drift_count
    inc.w view_scroll_x
    rts

; @routine 7E:9DBC SceneFlightShowView
; WHAT IT DOES: Puts the ending flight's view on the screen: the point the ground turns about at once, the
; scroll places into the tables the line transfers read.
; HOW: The sky's scroll goes against the angle and the horizon. In the parts where the whole picture turns,
; the point lies half a screen from the object's place and a routine shared with another scene writes all the
; registers.
; WAITS: no; it runs in the vertical blank.
; Entry: carry goes into the first sum of those parts. Exit: nothing.
    %ram_at($7E9DBC, $7E9D4C)
SceneFlightShowView:
    lda.b flyer_is_large
    beq .L1
    rep #$20
    lda.w view_scroll_x
    adc.w #$0080
    sta.w view_centre_x
    lda.w view_scroll_y
    adc.w #$0080
    sta.w view_centre_y
    sep #$20
    jmp.w ScenePictureShow
.L1:
    sep #$20
    lda.w flight_centre_x
    sta.w M7X
    lda.w flight_centre_x+1
    sta.w M7X
    lda.w flight_centre_y
    sta.w M7Y
    lda.w flight_centre_y+1
    sta.w M7Y
    rep #$20
    lda.w scene_buffer_two
    sta.w line_scroll_ground_x
    lda.w flight_scroll_y
    sta.w line_scroll_ground_y
    lda.w view_angle
    eor.w #$FFFF
    inc a
    sta.w line_scroll_sky_x
    lda.w horizon_line_or_title_wave
    eor.w #$FFFF
    sec
    adc.w #$0027
    sta.w rival_request_or_sky_scroll_y
    rts

; @routine 7E:9E19 SceneFlightShowGroundAndSky
; WHAT IT DOES: Puts the scroll of the second layer and then the whole ground on the screen.
; HOW: Also hands the ground's scroll to the table the line transfers read. Goes on into the routine for the
; ground.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9E19, $7E9DA9)
SceneFlightShowGroundAndSky:
    lda.w view_backdrop_scroll
    sta.w BG2HOFS
    lda.w view_backdrop_scroll+1
    sta.w BG2HOFS
    ldx.w view_scroll_x
    stx.w line_scroll_ground_x

; @routine 7E:9E2B SceneFlightShowGround
; WHAT IT DOES: Puts a ground that is scaled but not turned on the screen: scale, the point it is scaled
; about, and scroll.
; HOW: The two numbers that would turn it are zero; the scale is the same across and down.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9E2B, $7E9DBB)
SceneFlightShowGround:
    pea.w $0A00
    pld
    lda.b #$00
    sta.w M7B
    sta.w M7B
    sta.w M7C
    sta.w M7C
    lda.b view_size
    sta.w M7A
    lda.b view_size+1
    sta.w M7A
    lda.b view_size
    sta.w M7D
    lda.b view_size+1
    sta.w M7D
    lda.b view_centre_x
    sta.w M7X
    lda.b view_centre_x+1
    sta.w M7X
    lda.b view_centre_y
    sta.w M7Y
    lda.b view_centre_y+1
    sta.w M7Y
    lda.b view_scroll_x
    sta.w BG1HOFS
    lda.b view_scroll_x+1
    sta.w BG1HOFS
    lda.b view_scroll_y
    sta.w BG1VOFS
    lda.b view_scroll_y+1
    sta.w BG1VOFS
    rts
