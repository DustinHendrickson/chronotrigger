; The bike race's sprites: where the two bikes stand on the screen and how large, their pictures, the course
; gauge's markers, the boosts left and the numbers.

; @routine 7E:4D0D SceneRaceProjectBikes
; WHAT IT DOES: Works out where both bikes stand on the screen, seen from the turning camera, and how large
; they are.
; HOW: The sine and cosine of the view's direction are kept with both signs, and both bikes' places are
; turned by them. Which bike is then put on the screen first goes by these places, because each search for a
; road line starts from the line found before.
; WAITS: no.
; Entry: y passes through and out again, c goes into the first sum. Exit: y.
    %ram_at($7E4D0D, $7E4D0D)
SceneRaceProjectBikes:
    lda.w view_angle
    eor.w #$FFFF
    inc a
    adc.w #$0100
    sta.b scene_scratch
    jsr.w SceneCosine
    sta.b heading_cosine
    eor.w #$FFFF
    inc a
    sta.b heading_cosine_negative
    lda.b scene_scratch
    jsr.w SceneSine
    sta.b heading_sine
    eor.w #$FFFF
    inc a
    sta.b heading_sine_negative
    jsr.w SceneRaceTurnPlayer
    jsr.w SceneRaceTurnRival
    lda.w horizon_line_or_title_wave
    sta.b line_searched_last
    lda.b player_screen_y_or_roll_line
    cmp.b rival_screen_y_or_sway_x
    bmi .L1
    jsr.w SceneRaceShowRival
    jmp.w SceneRaceShowPlayer
.L1:
    jsr.w SceneRaceShowPlayer
    jmp.w SceneRaceShowRival

; @routine 7E:4D4E SceneRaceTurnPlayer
; WHAT IT DOES: Turns the player's place on the road by the view's direction: across the view, and into it.
; HOW: The lead over the rival (after the end the value kept) and the place across the road, counted from the
; middle, are multiplied by sine and cosine and added.
; WAITS: no.
; Entry: nothing. Exit: x what the last product leaves, c the last sum's carry.
    %ram_at($7E4D4E, $7E4D4E)
SceneRaceTurnPlayer:
    ldx.b heading_sine
    stx.b scene_scratch
    ldx.b player_lead
    lda.b race_step
    beq .L1
    ldx.b kept_lead
.L1:
    stx.b scene_scratch+2
    jsl SceneMultiplySigned
    lda.b scene_scratch+4
    pha
    ldx.b heading_cosine
    stx.b scene_scratch
    lda.b whirl_wave_angle
    clc
    adc.w #$FFC0
    sta.b scene_scratch+2
    jsl SceneMultiplySigned
    pla
    clc
    adc.b scene_scratch+4
    sta.b scene_work_46
    ldx.b heading_cosine
    stx.b scene_scratch
    ldx.b player_lead
    lda.b race_step
    beq .L2
    ldx.b kept_lead
.L2:
    stx.b scene_scratch+2
    jsl SceneMultiplySigned
    lda.b scene_scratch+4
    pha
    ldx.b heading_sine_negative
    stx.b scene_scratch
    lda.b whirl_wave_angle
    clc
    adc.w #$FFC0
    sta.b scene_scratch+2
    jsl SceneMultiplySigned
    pla
    clc
    adc.b scene_scratch+4
    sta.b player_screen_y_or_roll_line
    rts

; @routine 7E:4DA5 SceneRaceTurnRival
; WHAT IT DOES: Turns the rival's place on the road by the view's direction: across the view, and into it.
; HOW: As SceneRaceTurnPlayer, with the signs of the lead changed about; the value kept at the end counts
; only in the race's other form. Nothing happens once the rival is out of the picture. Carries run from sum
; to sum.
; WAITS: no.
; Entry: x is handed on, c goes into the first sum. Exit: x what the last product leaves.
    %ram_at($7E4DA5, $7E4DA5)
SceneRaceTurnRival:
    lda.w rival_gone
    beq .L1
    rts
.L1:
    ldx.b heading_sine_negative
    stx.b scene_scratch
    ldx.b player_lead
    lda.b race_step
    beq .L2
    lda.b scene_work_44
    beq .L2
    ldx.b kept_lead
.L2:
    stx.b scene_scratch+2
    jsl SceneMultiplySigned
    lda.b scene_scratch+4
    pha
    ldx.b heading_cosine
    stx.b scene_scratch
    lda.b rival_side_or_light_height+1
    adc.w #$FFC0
    sta.b scene_scratch+2
    jsl SceneMultiplySigned
    pla
    adc.b scene_scratch+4
    sta.b rival_screen_x_or_sway_strength
    ldx.b heading_cosine_negative
    stx.b scene_scratch
    ldx.b player_lead
    lda.b race_step
    beq .L3
    lda.b scene_work_44
    beq .L3
    ldx.b kept_lead
.L3:
    stx.b scene_scratch+2
    jsl SceneMultiplySigned
    lda.b scene_scratch+4
    pha
    ldx.b heading_sine_negative
    stx.b scene_scratch
    lda.b rival_side_or_light_height+1
    adc.w #$FFC0
    sta.b scene_scratch+2
    jsl SceneMultiplySigned
    pla
    adc.b scene_scratch+4
    sta.b rival_screen_y_or_sway_x
    rts

; @routine 7E:4E06 SceneRaceShowPlayer
; WHAT IT DOES: Puts the player's bike on the screen: its line, how far away it is, and the box it fills.
; HOW: The road line it stands on gives a divisor, and that the distance. The height is $0C00 and the width
; $1000 over half the distance. The column is the place across the view made smaller by the distance, from
; the screen's middle, less half the width.
; WAITS: only as long as the divider needs.
; Entry: x and y pass through SceneRaceFindLine, c goes into its first sum. Exit: x, y and the last sum's
; carry.
    %ram_at($7E4E06, $7E4E06)
SceneRaceShowPlayer:
    lda.b player_screen_y_or_roll_line
    sta.b scene_scratch
    jsr.w SceneRaceFindLine
    sta.w WRDIVB
    adc.b scene_scratch+8
    sec
    sbc.b player_height_or_figure_distance
    sta.b player_screen_y_or_roll_line
    lda.w RDDIVL
    and.w #$0FFF
    sta.w object_b_work_00
    lsr a
    cmp.w #$0040
    bpl .L1
    lda.w #$0040
.L1:
    sta.b scene_scratch+12
    sta.b scene_scratch+2
    lda.w #$0C00
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    sta.b player_height_or_figure_distance
    clc
    adc.b player_screen_y_or_roll_line
    sta.b player_foot
    lda.b scene_scratch+12
    sta.b scene_scratch+2
    lda.w #$1000
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    and.w #$00FF
    sta.b player_width_or_figure_angle
    lda.w object_b_work_00
    sta.b scene_scratch+2
    lda.w #$8000
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    asl a
    sta.b scene_scratch
    lda.b scene_work_46
    sta.b scene_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b scene_scratch+6
    clc
    adc.w #$0080
    sta.b scene_scratch+2
    lda.b player_width_or_figure_angle
    lsr a
    sta.b scene_scratch
    lda.b scene_scratch+2
    sbc.b scene_scratch
    sta.b scene_work_46
    clc
    adc.b player_width_or_figure_angle
    sta.b player_right_or_figure_motion
    rts

; @routine 7E:4E7D SceneRaceShowRival
; WHAT IT DOES: Puts the rival's bike on the screen: its line, how far away it is, and the box it fills.
; HOW: As SceneRaceShowPlayer; here the picture is as wide as high. Nothing happens once the rival is out of
; the picture. Carries run from sum to sum.
; WAITS: only as long as the divider needs.
; Entry: x and y pass through SceneRaceFindLine, c goes into its first sum. Exit: x, y and the last sum's
; carry.
    %ram_at($7E4E7D, $7E4E7D)
SceneRaceShowRival:
    lda.w rival_gone
    beq .L1
    rts
.L1:
    lda.b rival_screen_y_or_sway_x
    sta.b scene_scratch
    jsr.w SceneRaceFindLine
    sta.w WRDIVB
    adc.b scene_scratch+8
    sec
    sbc.b rival_height
    sta.b rival_screen_y_or_sway_x
    lda.w RDDIVL
    and.w #$0FFF
    sta.w object_b_work_0c
    lsr a
    cmp.w #$0040
    bpl .L2
    lda.w #$0040
.L2:
    sta.b scene_scratch+2
    lda.w #$0C00
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    and.w #$00FF
    sta.b rival_width_or_number_port
    sta.b rival_height
    lda.w object_b_work_0c
    sta.b scene_scratch+2
    lda.w #$8000
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    asl a
    sta.b scene_scratch
    lda.b rival_screen_x_or_sway_strength
    sta.b scene_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b scene_scratch+6
    adc.w #$0080
    sta.b scene_scratch+2
    lda.b rival_width_or_number_port
    lsr a
    sta.b scene_scratch
    lda.b scene_scratch+2
    sbc.b scene_scratch
    sta.b rival_screen_x_or_sway_strength
    adc.b rival_width_or_number_port
    sta.b rival_right_edge
    lda.b rival_screen_y_or_sway_x
    adc.b rival_height
    sta.b rival_foot
    rts

; @routine 7E:4EEB SceneRaceFindLine
; WHAT IT DOES: Finds the screen line on which a place on the road shows, and the divisor that gives its
; distance.
; HOW: The depth into the view picks an entry of a table. An entry still empty is searched for by dividing
; the view's length by one line number after the other, and kept. The line picked is remembered as the next
; search's start. The divisor is the line times what lies between the horizon and the screen's foot.
; WAITS: only as long as the divider needs.
; Entry: the turned place in the first scratch word; x and y pass through where the table is not used; c goes
; into the first sum. Exit: a the product's upper word, x the line, y the table's index, c the last
; difference's carry.
    %ram_at($7E4EEB, $7E4EEB)
SceneRaceFindLine:
    lda.w view_size
    and.w #$00FF
    sta.b scene_scratch+2
    xba
    sta.w WRDIVL
    sep #$10
    lda.b scene_scratch
    eor.w #$FFFF
    inc a
    xba
    adc.w view_scroll_y
    and.w #$00FF
    beq .L1
    adc.b scene_scratch+2
    sta.b scene_scratch+4
    tay
    ldx.w road_line_of_depth,y
    bne .L1
    lda.w #$4200
    tcd
    ldx.w line_searched_last
    stx.b WRDIVB
    nop
    jsl SceneFindDivisor
    sep #$20
    ldy.w scene_scratch+4
    txa
    sta.w road_line_of_depth,y
    rep #$20
.L1:
    rep #$10
    lda.w #$0000
    tcd
    lda.w horizon_line_or_title_wave
    sbc.w ground_nearness
    sta.b scene_scratch+8
    sta.b scene_scratch+14
    txa
    sta.b line_searched_last
    dec.b line_searched_last
    xba
    sta.b scene_scratch
    lda.w #$00E0
    sbc.b scene_scratch+8
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+14
    sta.b scene_scratch+8
    lda.b scene_scratch+6
    rts

; @routine 7E:4F54 SceneRaceDraw
; WHAT IT DOES: Draws the bike race's sprites for one frame, the bike nearer to the camera in front of the
; other.
; HOW: The view's direction picks one of eight pictures of a bike. The bikes' markers on the course gauge
; come first, then the numbers, then the bikes; one form of the scene has only the bikes. The multiplier is
; given the length of the gauge.
; WAITS: only as long as the multiplier needs.
; Entry: y is handed on, c goes into the first sum. Exit: y the next free place in the sprite list.
    %ram_at($7E4F54, $7E4F54)
SceneRaceDraw:
    lda.w view_angle
    adc.w #$0040
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w matrix_c_or_turn_added
    asl a
    and.w #$000E
    sta.b scene_scratch+14
    lda.w bike_pictures_change
    bne .L1
    stz.w matrix_a_or_phase
.L1:
    lda.w #$00B8
    sbc.w #$0021
    sta.w WRMPYA
    lda.b player_foot
    cmp.b rival_foot
    bmi .L3
    lda.w scene_number
    bit.w #$0040
    bne .L2
    jsr.w SceneRaceMarkPlayer
    jsr.w SceneRaceMarkRival
    jsr.w SceneRaceDrawNumbers
.L2:
    jsr.w SceneRaceDrawPlayer
    jmp.w SceneRaceDrawRival
.L3:
    lda.w scene_number
    bit.w #$0040
    bne .L4
    jsr.w SceneRaceMarkRival
    jsr.w SceneRaceMarkPlayer
    jsr.w SceneRaceDrawNumbers
.L4:
    jsr.w SceneRaceDrawRival

; @routine 7E:4FAD SceneRaceDrawPlayer
; WHAT IT DOES: Asks for the player's bike picture in its present size, and draws the bike's sprites.
; HOW: While a request waits, nothing new is asked for. A finished one is told to the vertical blank, and the
; next is made: the picture by the view's direction, by which way the bike is steered, and by two phases that
; take turns; the size from the distance. The number of sprites drawn goes by the size too: they come from a
; list that is cut short when the bike is small. Nothing is drawn while the bike is hidden.
; WAITS: no.
; Entry: y is handed on. Exit: y the next free place in the sprite list.
    %ram_at($7E4FAD, $7E4FAD)
SceneRaceDrawPlayer:
    lda.w flight_scroll_y
    cmp.w #$0001
    beq .L7
    cmp.w #$0002
    bne .L1
    stz.w flight_scroll_y
    inc.b player_picture_ready
.L1:
    ldx.b scene_scratch+14
    stx.b scene_scratch
    lda.l bike_picture_sizes,x
    sta.w line_scroll_sky_x
    lda.l bike_picture_starts,x
    sta.w line_scroll_ground_y
    lda.w flight_centre_x
    cmp.w #$0080
    bpl .L2
    lda.l bike_sprite_counts,x
    bra .L4
.L2:
    cmp.w #$0100
    bpl .L3
    lda.w #$0005
    bra .L4
.L3:
    lda.w #$0002
.L4:
    sep #$20
    sta.l player_bike_sprites
    rep #$20
    lda.w object_b_work_00
    cmp.w #$0080
    bpl .L5
    lda.w #$0080
    sta.w object_b_work_00
.L5:
    lsr a
    sta.w flight_centre_x
    inc.w matrix_a_or_phase
    lda.w matrix_a_or_phase
    lsr a
    bcc .L6
    lda.b scene_scratch
    adc.w #$000F
    sta.b scene_scratch
.L6:
    lda.b player_steers
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.b scene_scratch
    tax
    lda.l player_bike_pictures,x
    sta.w line_scroll_ground_x
    lda.w #$0004
    sta.w scene_buffer_two
    lda.w #$0001
    sta.w flight_scroll_y
.L7:
    lda.b player_hidden_or_figure_times
    bne .L8
    lda.b scene_work_46
    sta.b sprite_offset_x
    lda.b player_screen_y_or_roll_line
    sta.b sprite_offset_y
    lda.w #$531B
    jsl SceneDrawLargeParts
.L8:
    rts

; @routine 7E:5047 SceneRaceDrawRival
; WHAT IT DOES: Asks for the rival's bike picture in its present size, and draws the bike's sprites.
; HOW: As SceneRaceDrawPlayer; the rival's picture does not change when it is steered, and its two phases are
; the other way about.
; WAITS: no.
; Entry: y is handed on. Exit: y the next free place in the sprite list.
    %ram_at($7E5047, $7E5047)
SceneRaceDrawRival:
    lda.w flight_offset_x
    cmp.w #$0001
    beq .L7
    cmp.w #$0002
    bne .L1
    stz.w flight_offset_x
    inc.b rival_ready_or_flyer_height
.L1:
    lda.w object_b_work_0c
    lsr a
    and.w #$0FFF
    cmp.w #$0040
    bpl .L2
    lda.w #$0040
    sta.w object_b_work_0c
.L2:
    sta.w roll_line+2
    lda.w roll_line+2
    cmp.w #$0080
    bpl .L3
    lda.w #$000A
    bra .L5
.L3:
    lda.w roll_line+2
    cmp.w #$0100
    bpl .L4
    lda.w #$0005
    bra .L5
.L4:
    lda.w #$0002
.L5:
    sep #$20
    sta.l rival_bike_sprites
    rep #$20
    ldx.b scene_scratch+14
    lda.w matrix_a_or_phase
    lsr a
    bcs .L6
    txa
    adc.w #$0010
    tax
.L6:
    lda.l rival_bike_pictures,x
    sta.w flight_offset_y
    lda.w #$0600
    sta.w roll_line+6
    lda.w #$0030
    sta.w roll_line
    lda.w #$0003
    sta.w rival_request_or_sky_scroll_y
    lda.w #$0001
    sta.w flight_offset_x
.L7:
    lda.b rival_hidden
    bne .L8
    lda.b rival_screen_x_or_sway_strength
    sta.b sprite_offset_x
    lda.b rival_screen_y_or_sway_x
    sta.b sprite_offset_y
    lda.w #$535C
    jsl SceneDrawLargeParts
.L8:
    rts

; @routine 7E:50D3 SceneRaceGaugeColumn
; WHAT IT DOES: Works out how far along the course gauge a bike's marker stands.
; HOW: An eighth of the place times the gauge's length, which the multiplier already has, is taken from the
; right end.
; WAITS: only as long as the multiplier needs.
; Entry: place the bike's place along the course. Exit: nothing.
    %ram_at($7E50D3, $7E50D3)
SceneRaceGaugeColumn:
    lsr a
    lsr a
    lsr a
    sta.w WRMPYB
    lda.w #$00B8
    sec
    clc
    adc.w #$0006
    sbc.w RDMPYH
    sta.b sprite_offset_x
    rts

; @routine 7E:50E7 SceneRaceGaugeLine
; WHAT IT DOES: Works out the line of a bike's marker on the course gauge from its place across the road.
; HOW: An eighth of the place, from line 192.
; WAITS: no.
; Entry: place the bike's place across the road. Exit: nothing.
    %ram_at($7E50E7, $7E50E7)
SceneRaceGaugeLine:
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$00C0
    sta.b sprite_offset_y
    rts

; @routine 7E:50F1 SceneRaceMarkRival
; WHAT IT DOES: Draws the rival's marker on the course gauge.
; HOW: Finds its place, then SceneRaceDrawMarker.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E50F1, $7E50F1)
SceneRaceMarkRival:
    lda.b light_corner_3_height
    jsr.w SceneRaceGaugeColumn
    lda.b rival_side_or_light_height+1
    jsr.w SceneRaceGaugeLine
    ldx.w #$538D
    bra SceneRaceDrawMarker

; @routine 7E:5100 SceneRaceMarkPlayer
; WHAT IT DOES: Draws the player's marker on the course gauge.
; HOW: Finds its place, then SceneRaceDrawMarker.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5100, $7E5100)
SceneRaceMarkPlayer:
    lda.b figure_character
    jsr.w SceneRaceGaugeColumn
    lda.b whirl_wave_angle
    jsr.w SceneRaceGaugeLine
    ldx.w #$5391

; @routine 7E:510D SceneRaceDrawMarker
; WHAT IT DOES: Draws one marker on the course gauge while the race is running.
; HOW: A lost race puts a return over this routine's first instruction, which switches it off for good; a won
; one is seen by the race's step.
; WAITS: no.
; Entry: sprite where the marker's sprite is described. Exit: nothing.
    %ram_at($7E510D, $7E510D)
SceneRaceDrawMarker:
    lda.b race_step
    bne .L1
    jsl SceneDrawPart
.L1:
    rts

; @routine 7E:5116 SceneRaceDrawNumbers
; WHAT IT DOES: Draws the boosts left, the race's fixed sprites, the way still to go and the points.
; HOW: The boosts stand side by side from the right; when one alone is left it looks different as long as the
; gauge is full. The way left is what the player lacks to the end of the course, less a number that itself
; counts down once in 64 frames. It shows 0 when it would be 1001 or more, and after the race. Points below
; zero are set to 0, and half of them are shown.
; WAITS: only as long as the divider needs.
; Entry: nothing. Exit: y the next free place in the sprite list.
    %ram_at($7E5116, $7E5116)
SceneRaceDrawNumbers:
    lda.w #$00D0
    sta.b sprite_offset_y
    lda.w #$00EA
    sta.b sprite_offset_x
    lda.b boosts_left
    beq .L3
    sta.b scene_scratch
.L1:
    ldx.w #$5389
    lda.b scene_scratch
    cmp.w #$0001
    bne .L2
    lda.b boost_wait
    bne .L2
    ldx.w #$5385
.L2:
    jsl SceneDrawPart
    lda.b sprite_offset_x
    sec
    sbc.w #$0008
    sta.b sprite_offset_x
    dec.b scene_scratch
    bne .L1
.L3:
    stz.b sprite_offset_y
    stz.b sprite_offset_x
    lda.w #$5395
    jsl SceneDrawLargeParts
    lda.w #$53AE
    jsl SceneDrawParts
    lda.b race_step
    bne .L4
    lda.w #$0000
    sec
    sbc.b player_place_or_figure_pose
    sta.b scene_scratch
    lda.w #$0008
    sbc.b figure_character+1
    sta.b scene_scratch+2
    lda.b scene_scratch+1
    lsr a
    sec
    sbc.w #$0018
    cmp.w #$03E9
    bmi .L5
.L4:
    lda.w #$0000
.L5:
    sta.b scene_scratch
    lda.w #$0010
    sta.b sprite_offset_x
    lda.w #$000E
    sta.b sprite_offset_y
    jsr.w SceneDrawNumber
    lda.b race_frames
    inc a
    and.w #$003F
    bne .L6
    lda.l way_left_operand
    beq .L6
    dec a
    sta.l way_left_operand
.L6:
    lda.w #$0018
    sta.b sprite_offset_y
    lda.b race_points
    bpl .L7
    lda.w #$0000
    sta.b race_points
.L7:
    lsr a
    sta.b scene_scratch
    jmp.w SceneDrawNumber
