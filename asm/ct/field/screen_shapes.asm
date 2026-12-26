; Effects that cut a shape out of the picture: the circles that open and close, the flattened spot, the
; four-cornered shape, and the two that take the map over for a time. A script gives the effect's number,
; and it runs one step a frame until it takes itself off.

; @routine C0:21E1 FieldStepEffect
; WHAT IT DOES: Goes one step on in the screen effect a script has started.
; HOW: The effect's number less 1 picks a routine; 0 is no effect.
; WAITS: only in the two effects that take the map over.
; Entry: nothing. Exit: nothing.
    %at($C021E1, $C021E1)
FieldStepEffect:
    tdc
    xba
    lda.b screen_effect
    beq .L1
    dec a
    asl a
    tax
    jsr.w (FieldScreenEffect,x)
.L1:
    rts

; @routine C0:220E FieldCircleOpens
; WHAT IT DOES: Effect 1: a round hole in layers 1 and 2 grows.
; HOW: The radius goes up by one each frame. At the wanted size the effect takes itself off after a last
; drawing.
; WAITS: no.
; Entry: centre, radius and last radius in work RAM. Exit: nothing.
    %at($C0220E, $C0220E)
FieldCircleOpens:
    lda.b window_shape_step
    cmp.b effect_circle_last_radius
    bcs .L4
.L1:
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$22
    sta.w window_setting_bg12
    lda.b #$00
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b effect_circle_x
    sta.w window_shape_work_50
    lda.b effect_circle_y
    sta.w window_shape_work_52
    lda.b window_shape_step
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L2
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L3
.L2:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L3:
    lda.b #$00
    jsl SystemCircleWindowEntry
    inc.b window_shape_step
    rts
.L4:
    stz.b screen_effect
    dec.b window_shape_step
    bra .L1

; @routine C0:2269 FieldCircleCloses
; WHAT IT DOES: Effect 2: the round hole shrinks to nothing.
; HOW: The radius goes down by one each frame. At 0 the windows are turned off and the effect takes
; itself off.
; WAITS: no.
; Entry: centre and radius in work RAM. Exit: nothing.
    %at($C02269, $C02269)
FieldCircleCloses:
    lda.b window_shape_step
    beq .L3
    dec.b window_shape_step
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$22
    sta.w window_setting_bg12
    lda.b #$00
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b effect_circle_x
    sta.w window_shape_work_50
    lda.b effect_circle_y
    sta.w window_shape_work_52
    lda.b window_shape_step
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L1
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L2
.L1:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L2:
    lda.b #$00
    jsl SystemCircleWindowEntry
    rts
.L3:
    stz.b screen_effect
    lda.b #$00
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b #$20
    trb.b line_effect_channels
    rts

; @routine C0:22D8 FieldLineFade
; WHAT IT DOES: Effect 3: the picture goes or comes line by line, by window edges that another program
; moves.
; HOW: While that program is at work, its step is run and the window is kept over everything, with full
; brightness. Afterwards the windows are turned off for the kinds below 2; the others leave the picture
; covered. The effect stays on until the script takes it off.
; WAITS: no.
; Entry: x: only handed on. Exit: nothing.
    %at($C022D8, $C022D8)
FieldLineFade:
    lda.w window_shape_work_50
    beq .L1
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$88
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    stz.w second_window_left
    lda.b #$FF
    sta.w second_window_right
    jsl SystemWindowWipeEntry
    lda.b #$80
    tsb.b line_effect_channels
    lda.b #$0F
    sta.b field_brightness
    rts
.L1:
    lda.b window_shape_step
    cmp.b #$02
    bcs FieldEffectRests
    lda.b #$00
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    sta.w second_window_right
    lda.b #$80
    trb.b line_effect_channels

; @routine C0:2329 FieldEffectRests
; WHAT IT DOES: Effect 13: nothing happens, but the number shows the script that an effect is there.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02329, $C02329)
FieldEffectRests:
    rts

; @routine C0:232A FieldSpotGrows
; WHAT IT DOES: Effect 4: a spot in which the colours are blended with the fixed colour grows.
; HOW: As the growing circle, but the shape is flattened below and only colour goes by it.
; WAITS: no.
; Entry: centre, radius and last radius in work RAM. Exit: nothing.
    %at($C0232A, $C0232A)
FieldSpotGrows:
    lda.b window_shape_step
    cmp.b effect_circle_last_radius
    bcs .L4
.L1:
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    lda.b #$20
    sta.w window_setting_sprites
    lda.b #$12
    sta.w colour_mixing_window
    lda.b effect_circle_x
    sta.w window_shape_work_50
    lda.b effect_circle_y
    sta.w window_shape_work_52
    lda.b window_shape_step
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L2
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L3
.L2:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L3:
    lda.b #$01
    jsl SystemCircleWindowEntry
    inc.b window_shape_step
    rts
.L4:
    stz.b screen_effect
    dec.b window_shape_step
    bra .L1

; @routine C0:238A FieldSpotShrinks
; WHAT IT DOES: Effect 5: the spot shrinks to nothing.
; HOW: The radius goes down by one each frame; at 0 everything is put back.
; WAITS: no.
; Entry: centre and radius in work RAM. Exit: nothing.
    %at($C0238A, $C0238A)
FieldSpotShrinks:
    lda.b window_shape_step
    beq FieldEffectEnds
    dec.b window_shape_step
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    lda.b #$20
    sta.w window_setting_sprites
    lda.b #$12
    sta.w colour_mixing_window
    lda.b effect_circle_x
    sta.w window_shape_work_50
    lda.b effect_circle_y
    sta.w window_shape_work_52
    lda.b window_shape_step
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L1
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L2
.L1:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L2:
    lda.b #$01
    jsl SystemCircleWindowEntry
    rts

; @routine C0:23E2 FieldEffectEnds
; WHAT IT DOES: Effect 14, and the end of the spot: takes any shape off the picture.
; HOW: No effect, no windows, usual colour blending, a neutral fixed colour, and the channel off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C023E2, $C023E2)
FieldEffectEnds:
    stz.b screen_effect
    lda.b #$00
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b #$02
    sta.w colour_mixing_window
    lda.b #$E0
    sta.b field_fixed_colour
    sta.b fixed_colour_target
    lda.b #$20
    trb.b line_effect_channels
    rts

; @routine C0:2409 FieldFourCornersMove
; WHAT IT DOES: Effect 6: a four-cornered shape in the colour window, whose corners move.
; HOW: Counts the frames that are left; at the end the effect takes itself off and the first, third,
; fifth and seventh of the eight speeds become 0. The whole pixels of the corners go to the routine that
; fills the shape's lines, then the corners move on.
; WAITS: no.
; Entry: frames, corners and speeds in bank $7F. Exit: nothing.
    %at($C02409, $C02409)
FieldFourCornersMove:
    lda.l corners_frames_left
    beq .L1
    dec a
    sta.l corners_frames_left
    bra .L2
.L1:
    stz.b screen_effect
    rep #$20
    lda.w #$0000
    sta.l corner_speeds
    sta.l corner_speeds+4
    sta.l corner_speeds+8
    sta.l corner_speeds+12
    sep #$20
.L2:
    lda.b #$17
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    lda.b #$20
    sta.w window_setting_sprites
    lda.b #$12
    sta.w colour_mixing_window
    lda.l corner_places+1
    sta.w shape_corners
    lda.l corner_places+5
    sta.w shape_corners+2
    lda.l corner_places+9
    sta.w shape_corners+4
    lda.l corner_places+13
    sta.w shape_corners+6
    lda.l corner_places+3
    sta.w shape_corners+1
    lda.l corner_places+7
    sta.w shape_corners+3
    lda.l corner_places+11
    sta.w shape_corners+5
    lda.l corner_places+15
    sta.w shape_corners+7
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L3
    ldx.w #$17C8
    stx.w window_shape_work_50
    lda.b #$7F
    sta.w window_shape_work_52
    bra .L4
.L3:
    ldx.w #$1AC8
    stx.w window_shape_work_50
    lda.b #$7F
    sta.w window_shape_work_52
.L4:
    jsl SystemFourCornerWindowEntry

; @routine C0:24A7 FieldFourCornersStep
; WHAT IT DOES: Moves the corners of the four-cornered shape on by their speeds.
; HOW: Eight words, column and row of each corner in 256ths of a pixel, each with its speed added.
; WAITS: no.
; Entry: corners and speeds in bank $7F. Exit: nothing.
    %at($C024A7, $C024A7)
FieldFourCornersStep:
    rep #$20
    lda.l corner_places
    clc
    adc.l corner_speeds
    sta.l corner_places
    lda.l corner_places+2
    clc
    adc.l corner_speeds+2
    sta.l corner_places+2
    lda.l corner_places+4
    clc
    adc.l corner_speeds+4
    sta.l corner_places+4
    lda.l corner_places+6
    clc
    adc.l corner_speeds+6
    sta.l corner_places+6
    lda.l corner_places+8
    clc
    adc.l corner_speeds+8
    sta.l corner_places+8
    lda.l corner_places+10
    clc
    adc.l corner_speeds+10
    sta.l corner_places+10
    lda.l corner_places+12
    clc
    adc.l corner_speeds+12
    sta.l corner_places+12
    lda.l corner_places+14
    clc
    adc.l corner_speeds+14
    sta.l corner_places+14
    sep #$20
    rts

; @routine C0:2514 FieldLayer3InCircle
; WHAT IT DOES: Effects 7 and 8: a circle of radius 41 at the top of the picture inside which layer 3 is
; seen.
; HOW: Layer 3 has the window, the colour math goes by it, and the scroll positions of layers 2 and 3 are
; set to fixed places. Drawn twice, once for each table; it stays afterwards.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02514, $C02514)
FieldLayer3InCircle:
    lda.b #$17
    sta.l lines_map_layers+2
    lda.b #$00
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_sprites
    lda.b #$03
    sta.w window_setting_bg34
    lda.b #$22
    sta.w colour_mixing_window
    lda.b #$7C
    sta.w window_shape_work_50
    lda.b #$06
    sta.w window_shape_work_52
    lda.b #$29
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    rep #$20
    lda.w #$0100
    sta.w bg2_scroll_down
    lda.w #$F01D
    sta.w bg3_scroll_across
    lda.w #$01C0
    sta.w bg3_scroll_down
    sep #$20
    lda.b line_table_state
    beq .L1
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L2
.L1:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L2:
    lda.b #$00
    jsl SystemCircleWindowEntry
    lda.b screen_effect
    cmp.b #$07
    bne .L3
    inc.b screen_effect
    rts
.L3:
    stz.b screen_effect
    rts

; @routine C0:2589 FieldLayer3CutByCircle
; WHAT IT DOES: Effects 9 and 10: the same kind of circle, of radius 39, inside which layer 3 is left out.
; HOW: Layer 3 goes to the main screen, the other layers and the sprites to the sub screen, layer 2
; moves to a fixed place, and layer 3 is the one blended. Layer 2 has the window too, but nothing on the
; sub screen is cut. Drawn twice, once for each table; it stays afterwards.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02589, $C02589)
FieldLayer3CutByCircle:
    lda.b #$17
    sta.l lines_map_layers+2
    lda.b #$00
    sta.l lines_map_layers+3
    lda.b #$20
    sta.w window_setting_bg12
    lda.b #$00
    sta.w window_setting_sprites
    lda.b #$02
    sta.w window_setting_bg34
    lda.b #$22
    sta.w colour_mixing_window
    lda.b #$04
    sta.w place_colour_mixing
    sta.w field_colour_mixing
    lda.b #$04
    sta.w map_main_layers
    sta.l lines_map_layers
    lda.b #$13
    sta.w map_sub_layers
    sta.l lines_map_layers+1
    rep #$20
    lda.w #$0100
    sta.w bg2_scroll_down
    sep #$20
    lda.b #$7C
    sta.w window_shape_work_50
    lda.b #$06
    sta.w window_shape_work_52
    lda.b #$27
    sta.w window_shape_work_54
    lda.b #$20
    tsb.b line_effect_channels
    lda.b line_table_state
    beq .L1
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L2
.L1:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L2:
    lda.b #$00
    jsl SystemCircleWindowEntry
    lda.b screen_effect
    cmp.b #$09
    bne .L3
    inc.b screen_effect
    rts
.L3:
    stz.b screen_effect
    rts

; @routine C0:260E FieldEffectToScene
; WHAT IT DOES: Effect 11: leaves the map for one of the scenes the scene loader runs, number $85.
; HOW: Layer 1's tile map is built anew at its first place and sent, the battle's lists are written as if
; a battle began, one more frame is shown, and the line interrupt's work is switched off before the
; loader takes over.
; WAITS: the vertical blank, twice; it does not come back.
; Entry: nothing. Exit: none.
    %at($C0260E, $C0260E)
FieldEffectToScene:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1
    pld
    jsr.w MapRestartLayer1
    jsr.w FieldBuildLines
    lda.b #$01
    sta.b map_uploads_wanted
    jsr.w FieldWaitForBlank
    jsr.w FieldPrepareBattle
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    lda.b #$81
    sta.l NMITIMEN
    lda.b #$00
    sta.l HDMAEN
    lda.b #$80
    sta.l bank0(line_interrupt_off)
    ldx.w #$06FF
    txs
    tdc
    xba
    lda.b #$85
    jml SystemSceneStartEntry

; @routine C0:264F FieldCircleShowsLayer
; WHAT IT DOES: Effect 12: everything stops while a circle opens over the map, stays for a while and
; closes again.
; HOW: The first layer's tile map is built in the place of the second's, so that the circle can show the
; bare map. After 32 frames the circle grows by 2 a frame for 20 frames, keeps its size for 32, and
; shrinks for 20. Then the windows go and layer 2 has its own tile map again. The effect ends as number
; 13, which rests. The byte for the layers cut on the sub screen gets the tile map's address, surely a
; slip.
; WAITS: the vertical blank, 106 times.
; Entry: nothing. Exit: nothing.
    %at($C0264F, $C0264F)
FieldCircleShowsLayer:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1
    pld
    jsr.w MapRestartLayer2
    jsr.w MapRestartLayer3
    jsr.w FieldBuildLines
    lda.b #$02
    sta.b map_uploads_wanted
    lda.b #$13
    sta.l lines_map_layers
    lda.b #$11
    sta.l lines_map_layers+2
    sta.w bg2_waves
    lda.w bg2_map_page
    sta.l lines_map_addresses+1
    sta.l lines_map_layers+3
    lda.b #$20
    sta.w circle_scene_count
    jsr.w FieldWaitForBlank
.L1:
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    dec.w circle_scene_count
    bne .L1
    lda.b #$22
    sta.w window_setting_bg12
    lda.b #$00
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b #$78
    sta.w window_shape_work_50
    lda.b #$20
    sta.w window_shape_work_52
    lda.b #$01
    sta.b window_shape_step
    lda.b #$20
    tsb.b line_effect_channels
    lda.b #$14
    sta.w circle_scene_count
.L2:
    jsr.w FieldDrawStandingCircle
    inc.b window_shape_step
    inc.b window_shape_step
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    dec.w circle_scene_count
    bne .L2
    lda.b #$20
    sta.w circle_scene_count
.L3:
    jsr.w FieldDrawStandingCircle
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    dec.w circle_scene_count
    bne .L3
    lda.b #$14
    sta.w circle_scene_count
.L4:
    jsr.w FieldDrawStandingCircle
    dec.b window_shape_step
    dec.b window_shape_step
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    dec.w circle_scene_count
    bne .L4
    lda.b #$0D
    sta.b screen_effect
    lda.b #$00
    sta.l bank0(bg2_waves)
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    lda.b #$20
    trb.b line_effect_channels
    lda.w bg2_map_page
    ora.w bg2_map_size
    sta.l lines_map_addresses+1
    jsr.w FieldBuildLines
    brl FieldWaitForBlank+ver(-65536,-65536)

; @routine C0:2725 FieldDrawStandingCircle
; WHAT IT DOES: Draws the circle of effect 12 for one frame.
; HOW: Only the radius changes; the lines above and below the circle are left as they are.
; WAITS: no.
; Entry: the radius in work RAM. Exit: nothing.
    %at($C02725, $C02725)
FieldDrawStandingCircle:
    lda.b window_shape_step
    sta.w window_shape_work_54
    lda.b line_table_state
    beq .L1
    ldx.w #$17C8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
    bra .L2
.L1:
    ldx.w #$1AC8
    stx.w round_window_table
    lda.b #$7F
    sta.w round_window_bank
.L2:
    lda.b #$80
    jsl SystemCircleWindowEntry
    rts

; The jump table of FieldStepEffect.
    %at($C021EE, $C021EE)
FieldScreenEffect:
    dw lo16(FieldCircleOpens)
    dw lo16(FieldCircleCloses)
    dw lo16(FieldLineFade)
    dw lo16(FieldSpotGrows)
    dw lo16(FieldSpotShrinks)
    dw lo16(FieldFourCornersMove)
    dw lo16(FieldLayer3InCircle)
    dw lo16(FieldLayer3InCircle)
    dw lo16(FieldLayer3CutByCircle)
    dw lo16(FieldLayer3CutByCircle)
    dw lo16(FieldEffectToScene)
    dw lo16(FieldCircleShowsLayer)
    dw lo16(FieldEffectRests)
    dw lo16(FieldEffectEnds)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
