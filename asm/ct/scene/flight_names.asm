; What the ending flight's scripts work with: the names shown over the picture, the changes of the
; landscape's colors, the course of the flyer, its sway, and the light that opens at the end.

; @routine 7E:98F6 SceneFlightFadeToColorsOne
; WHAT IT DOES: Lets the landscape go over into its first set of colors.
; HOW: Goes on into the routine that starts such a change.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E98F6, $7E9886)
SceneFlightFadeToColorsOne:
    lda.w #ver($C995,$C8AD)
    bra SceneFlightFadeToColors

; @routine 7E:98FB SceneFlightFadeToColorsTwo
; WHAT IT DOES: Lets the landscape go over into its second set of colors.
; HOW: Goes on into the routine that starts such a change.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E98FB, $7E988B)
SceneFlightFadeToColorsTwo:
    lda.w #ver($CA95,$C9AD)
    bra SceneFlightFadeToColors

; @routine 7E:9900 SceneFlightFadeToColorsThree
; WHAT IT DOES: Lets the landscape go over into its third set of colors.
; HOW: Goes on into the routine that starts such a change.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9900, $7E9890)
SceneFlightFadeToColorsThree:
    lda.w #ver($CB95,$CAAD)

; @routine 7E:9903 SceneFlightFadeToColors
; WHAT IT DOES: Starts the slow change of the first 112 colors in use into another set.
; HOW: Notes the set, where the colors are, how many, and the 32 steps it takes; a task of the frame does the
; rest.
; WAITS: no.
; Entry: colors where the set lies. Exit: nothing.
    %ram_at($7E9903, $7E9893)
SceneFlightFadeToColors:
    sta.w colours_goal
    lda.w #$2200
    sta.w colours_changing
    lda.w #$0020
    sta.w colours_steps_left
    lda.w #$0070
    sta.w colours_changing_count
    rts

; @routine 7E:9919 SceneNamesSetPlace
; WHAT IT DOES: Sets where on the screen the next names begin.
; HOW: Writes the column and the row the script has given into the instructions of the routine that draws the
; names.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9919, $7E98A9)
SceneNamesSetPlace:
    sep #$20
    lda.w names_column
    sta.w text_column
    lda.w scene_work_65
    sta.w text_line
    rep #$20
    rts

; @routine 7E:992A SceneFlyerCircle
; WHAT IT DOES: Lets the flyer go round in a flat oval, and picks the picture that fits its course.
; HOW: The radius times the sine and the cosine of the angle, added to the middle of the screen; the oval is
; half as high as it is wide. The picture's angle runs the other way and starts three quarters on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E992A, $7E98BA)
SceneFlyerCircle:
    lda.w #$0B00
    tcd
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneSine
    sta.b object_b_scratch
    lda.b object_b_speed
    sta.b object_b_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_b_scratch+5
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0080
    sta.b object_b_work_02
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneCosine
    sta.b object_b_scratch
    lda.b object_b_speed
    sta.b object_b_scratch+2
    jsr.w SceneMultiplySignedWords
    lda.b object_b_scratch+5
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0070
    sta.b object_b_work_04
    lda.b object_b_growing_or_flyer_angle
    eor.w #$FFFF
    inc a
    sbc.w #$0300
    jmp.w SceneFlyerSetPicture

; @routine 7E:997D SceneFlightStarCourse
; WHAT IT DOES: Turns the direction the flight takes among the stars into the stars' speeds.
; HOW: A 64th of the sine moves them down and a 64th of the cosine towards the viewer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E997D, $7E990D)
SceneFlightStarCourse:
    pea.w $0B00
    pld
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneSine
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b object_b_work_04
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneCosine
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b object_b_work_00
    rts

; @routine 7E:99B5 SceneFlyerSway
; WHAT IT DOES: Lets the flyer sway a little, across and up and down.
; HOW: The frame counter gives the angles: up and down goes through the sine at half the speed of across, so
; the flyer draws an eight. The script sets the strength.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E99B5, $7E9945)
SceneFlyerSway:
    lda.b frame_count
    asl a
    sta.b scene_scratch+14
    asl a
    jsr.w SceneSine
    php
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b scene_scratch
    lda.b rival_screen_x_or_sway_strength
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    plp
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b rival_screen_y_or_sway_x
    lda.b scene_scratch+14
    jsr.w SceneCosine
    php
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b scene_scratch
    lda.b rival_screen_x_or_sway_strength
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b rival_speed_or_sway_y
    rts

; @routine 7E:99FA SceneFlightDrawStanding
; WHAT IT DOES: Draws the picture made of sprites that stands at the left during the last part.
; HOW: One list of sprites at a fixed place.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the sprite routine left it.
    %ram_at($7E99FA, $7E998A)
SceneFlightDrawStanding:
    lda.w #$003C
    sta.b sprite_offset_x
    lda.w #$0090
    sta.b sprite_offset_y
    lda.w #ver($A1A1,$A131)
    jsl SceneDrawLargeParts
    rts

; @routine 7E:9A0C SceneFlightOpenLight
; WHAT IT DOES: Opens the light of the last part: a point runs in from the right, drawing a beam behind it,
; and then the beam grows until it covers the screen.
; HOW: The window with four corners is made anew each frame; two corners are at the point and two at the
; right end of the screen. The heights are kept in quarters of a line. A sprite is drawn at the point while
; it runs. When the upper right corner is through, the fixed color is cleared and the task ends itself. The
; ground scrolls in every second field.
; WAITS: no.
; Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y as the
; window, the sprite or the rest of the loop left it; drop true at the end: the loop's return address is
; dropped.
    %ram_at($7E9A0C, $7E999C)
SceneFlightOpenLight:
    lda.w #$7E00
    sta.w window_shape_work_51
    lda.w #$E000
    sta.w window_shape_work_50
    lda.b light_corner_4_height
    lsr a
    lsr a
    sta.w light_corner_4_y
    lda.b light_corner_3_height
    lsr a
    lsr a
    sta.w light_corner_3_y
    lda.b light_corner_2_height
    lsr a
    lsr a
    clc
    adc.w #$0008
    inc a
    sta.w light_corner_2_y
    lda.b rival_side_or_light_height
    lsr a
    lsr a
    clc
    adc.w #$0008
    sta.w light_corner_1_y
    sep #$20
    lda.b #$FF
    sta.w colours_changing_count
    sta.w colours_steps_left
    lda.b rival_gain_or_light_point_x
    sta.w colours_goal
    sta.w colours_changing
    jsl SystemFourCornerWindow
    rep #$20
    lda.b rival_gain_or_light_point_x
    beq .L1
    lda.b rival_gain_or_light_point_x
    sec
    sbc.w #$000C
    sta.b sprite_offset_x
    lda.b rival_side_or_light_height
    lsr a
    lsr a
    sta.b sprite_offset_y
    lda.w #ver($A1E2,$A172)
    jsl SceneDrawPartsClipped
    dec.b rival_gain_or_light_point_x
    dec.b rival_gain_or_light_point_x
    lda.b rival_side_or_light_height
    inc a
    inc a
    inc a
    inc a
    sta.b rival_side_or_light_height
    sta.b light_corner_2_height
    bra .L3
.L1:
    lda.b rival_side_or_light_height
    cmp.w #$0390
    bpl .L2
    inc a
    sta.b rival_side_or_light_height
.L2:
    lda.b light_corner_2_height
    cmp.w #$0390
    bpl .L3
    inc a
    inc a
    inc a
    sta.b light_corner_2_height
.L3:
    lda.b light_corner_4_height
    cmp.w #$0390
    bmi .L4
    tdc
    sta.w COLDATA
    jmp.w SceneEndFrameTask
.L4:
    inc a
    sta.b light_corner_4_height
    lda.b light_corner_3_height
    cmp.w #$0390
    bpl .L5
    inc a
    inc a
    inc a
    sta.b light_corner_3_height
.L5:
    sep #$20
    lda.w STAT78
    asl a
    bcc .L6
    dec.w view_scroll_y
.L6:
    rts

; @routine 7E:9B4F SceneNamesStep
; WHAT IT DOES: Shows the names of the ending flight one after the other: each is faded in, stands for a
; while and is faded out, then the screen is free of names for a while.
; HOW: The script says how many are to come. An odd phase draws the names at the place in the text; its
; countdown only runs while the screen is fully bright, and the fade out starts 32 frames before its end. An
; even phase counts the pause and starts the next fade in. The fades are left to the color effects. When the
; text is at its end the task ends itself.
; WAITS: no.
; Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y, or what the
; drawing of the names or the rest of the loop left in it; drop true at the end of the text: the loop's
; return address is dropped.
    %ram_at($7E9B4F, $7E9ADF)
SceneNamesStep:
    lda.b names_to_come
    bne .L1
    rts
.L1:
    lda.b names_phase
    lsr a
    bcc .L5
    ldx.w race_points_or_text_place
    jsr.w SceneTextDraw
    lda.w screen_brightness
    and.w #$000F
    cmp.w #$000F
    bne .L4
    dec.b names_frames_left
    bne .L3
    dec.b names_to_come
    inc.b names_phase
    lda.b names_pause
    sta.b names_frames_left
    cpx.w #ver($AB1A,$AAAA)
    bmi .L2
    jmp.w SceneEndFrameTask
.L2:
    stx.w race_points_or_text_place
    rts
.L3:
    lda.b names_frames_left
    cmp.w #$0020
    beq .L6
.L4:
    rts
.L5:
    dec.b names_frames_left
    bne .L4
    lda.b names_time
    sta.b names_frames_left
    inc.b names_phase
    ldx.w #$FF00
    bra .L7
.L6:
    ldx.w #$00FF
.L7:
    stx.w colour_effect_from
    lda.w #$0050
    sta.w colour_effect_kind
    ldx.w #$04F0
    stx.w colour_effect_first
    ldx.w #$0008
    stx.w colour_effect_speed
    ldx.w #$0001
    stx.w colour_effect_wait
    rts

; @routine 7E:9F8A SceneFlightFadeText
; WHAT IT DOES: Starts the slow change of the letters' colors for the last part of the ending flight.
; HOW: Fills the first of the slots the color effects work from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9F8A, $7E9F1A)
SceneFlightFadeText:
    ldx.w #$FF00
    stx.w colour_effect_from
    ldx.w #$0050
    stx.w colour_effect_kind
    ldx.w #$0FE1
    stx.w colour_effect_first
    ldx.w #$0001
    stx.w colour_effect_speed
    ldx.w #$0001
    stx.w colour_effect_wait
    rts

; @routine 7E:9FA9 SceneRollFadePicture
; WHAT IT DOES: Starts the change of the picture's colors after the staff roll over the stars.
; HOW: Fills the first of the slots the color effects work from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9FA9, $7E9F39)
SceneRollFadePicture:
    ldx.w #$00E0
    stx.w colour_effect_from
    ldx.w #$0040
    stx.w colour_effect_kind
    ldx.w #$0F11
    stx.w colour_effect_first
    ldx.w #$0001
    stx.w colour_effect_speed
    ldx.w #$0001
    stx.w colour_effect_wait
    rts

; @routine 7E:9FC8 SceneFlightFadeGround
; WHAT IT DOES: Starts the first of the two changes of the landscape's colors in the ending flight.
; HOW: Fills the second of the slots the color effects work from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9FC8, $7E9F58)
SceneFlightFadeGround:
    sep #$20
    ldx.w #$FF00
    stx.w colour_effect_2_from
    lda.b #$50
    sta.w colour_effect_2_kind
    ldx.w #$4001
    stx.w colour_effect_2_first
    ldx.w #$0001
    stx.w colour_effect_2_speed
    ldx.w #$0002
    stx.w colour_effect_2_wait
    rep #$20
    rts

; @routine 7E:9FEA SceneFlightFadeGroundRest
; WHAT IT DOES: Starts the second of the two changes of the landscape's colors in the ending flight.
; HOW: Fills the third of the slots the color effects work from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9FEA, $7E9F7A)
SceneFlightFadeGroundRest:
    sep #$20
    ldx.w #$FF00
    stx.w colour_effect_3_from
    lda.b #$50
    sta.w colour_effect_3_kind
    ldx.w #$3F41
    stx.w colour_effect_3_first
    ldx.w #$0001
    stx.w colour_effect_3_speed
    ldx.w #$0002
    stx.w colour_effect_3_wait
    rep #$20
    rts
