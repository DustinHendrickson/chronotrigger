; The craft scene as it moves: the scroll of the ground, the line tables that follow the craft, the round
; window and the starts of the lines' scales.

; @routine 7E:7BF2 SceneCraftOpenLines
; WHAT IT DOES: Opens the bands of the ground's line table a little further each frame, until they have their
; full height.
; HOW: Changes the line counts in the table itself. First one band shrinks to two lines while two others
; grow; when it has got there the next pair goes on, and the transfer is pointed behind the band that is used
; up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7BF2, $7E7B82)
SceneCraftOpenLines:
    sep #$20
    phk
    plb
    lda.w craft_opening_above
    cmp.b #$02
    beq .L1
    dec.w craft_opening_above
    dec.w craft_opening_above
    inc.w craft_opening_grows
    inc.w craft_opening_grows
    inc.w craft_opening_grows_slowly
    rts
.L1:
    lda.w craft_opening_shown
    cmp.b #$1E
    beq .L2
    inc.w craft_opening_shown
    inc.w craft_opening_shown
    dec.w craft_opening_middle
    dec.w craft_opening_middle
    inc.w craft_opening_grows
    inc.w craft_opening_grows
    rep #$20
    lda.w #ver($7BE5,$7B75)
    sta.l A1T0L
.L2:
    rts

; @routine 7E:7F12 SceneCraftScrollAcross
; WHAT IT DOES: Scrolls the ground across by the object's speed. Nothing is known to reach it.
; HOW: The place stays between 0 and 1023, and the point the picture turns about follows half a screen on.
; When it comes in from below it lands one dot too far, by a carry that is not cleared.
; WAITS: no.
; Entry: carry goes into the first sum. Exit: nothing.
    %ram_at($7E7F12, $7E7EA2)
SceneCraftScrollAcross:
    pea.w $0A00
    pld
    lda.b view_scroll_x
    adc.b ground_nearness
    cmp.w #$0400
    bmi .L1
    sbc.w #$0400
    bra .L2
.L1:
    cmp.w #$0000
    bpl .L2
    adc.w #$0400
.L2:
    sta.b view_scroll_x
    clc
    adc.w #$0080
    sta.b view_centre_x
    rts

; @routine 7E:7F35 SceneCraftScrollDown
; WHAT IT DOES: Scrolls the ground down by the object's speed. Nothing is known to reach it.
; HOW: As the routine for across, but the point the picture turns about lies 129 dots back.
; WAITS: no.
; Entry: carry goes into the first sum. Exit: nothing.
    %ram_at($7E7F35, $7E7EC5)
SceneCraftScrollDown:
    pea.w $0A00
    pld
    lda.b view_scroll_y
    adc.b ground_nearness
    cmp.w #$0400
    bmi .L1
    sbc.w #$0400
    bra .L2
.L1:
    cmp.w #$0000
    bpl .L2
    adc.w #$0400
.L2:
    sta.b view_scroll_y
    clc
    sbc.w #$0080
    sta.b view_centre_y
    rts

; @routine 7E:7F58 SceneCraftSetBand
; WHAT IT DOES: Fits the line tables to the height the craft flies at.
; HOW: The craft's row gives the count of the lines below it and the count of the band's own lines, which
; stands in three tables. The craft's column gives the scroll of the band.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7F58, $7E7EE8)
SceneCraftSetBand:
    phk
    plb
    lda.b #$FF
    sec
    sbc.b scene_work_46
    sta.w craft_band_scroll_y
    lda.b scene_work_46
    sec
    sbc.b #$A7
    sta.w craft_band_lines_2
    sta.w craft_band_lines_3
    sta.w craft_band_lines_1
    rep #$20
    lda.w #$0100
    sbc.l bank0(object_b_work_02)
    sta.w craft_band_scroll_x
    rts

; @routine 7E:7FC4 SceneCraftTakeSize
; WHAT IT DOES: Makes the round window as large as the craft has been drawn.
; HOW: Copies the size the drawing routine has worked out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7FC4, $7E7F54)
SceneCraftTakeSize:
    lda.w craft_window_size
    sta.w object_b_work_0c
    rts

; @routine 7E:7FCB SceneCraftRoundWindow
; WHAT IT DOES: Cuts the craft out of the picture with a round window that follows it.
; HOW: The circle routine makes the edges for a circle in the corner of the screen. The line tables get the
; lines above the circle and its height, twice the size. Then the edges are moved to the craft's column and
; stop at the left end of the screen; the right edge is always the screen's.
; WAITS: no.
; Entry: y a register that is handed on. Exit: y, or 0 when edges were moved.
    %ram_at($7E7FCB, $7E7F5B)
SceneCraftRoundWindow:
    sep #$20
    pea.w $0B00
    pld
    lda.b object_b_work_0c
    sta.w window_shape_work_54
    sta.w window_shape_work_50
    sta.w window_shape_work_52
    lda.b #$80
    jsl SystemCircleWindow
    phk
    plb
    lda.b object_b_work_04
    clc
    sbc.b object_b_work_0c
    sta.w craft_window_above_1
    sta.w craft_window_above_2
    lda.b object_b_work_0c
    asl a
    sta.w craft_window_lines_2
    ora.b #$80
    sta.w craft_window_lines_1
    rep #$20
    lda.b object_b_work_0c
    inc a
    asl a
    beq .L3
    tay
    ldx.w #$0000
.L1:
    lda.w craft_window_edges,x
    and.w #$00FF
    adc.b object_b_work_02
    bpl .L2
    lda.w #$0000
.L2:
    ora.w #$FF00
    sta.w craft_window_edges_shown,x
    inx
    inx
    dey
    bne .L1
.L3:
    rts

; @routine 7E:801F SceneCraftGroundScales
; WHAT IT DOES: Gives the builder of the lines' scales its start for the ground in perspective.
; HOW: The builder stops at the line whose number is written into its instruction. The first scale is the
; first byte of the curve that was made at the start of the scene.
; WAITS: no.
; Entry: nothing. Exit: x the first scale, y the first line's offset.
    %ram_at($7E801F, $7E7FAF)
SceneCraftGroundScales:
    lda.w #$0318
    sta.w scales_last_line
    ldy.w #$0068
    lda.w #$E260
    sta.l WMADDL
    sep #$20
    lda.b #$7E
    sta.l WMADDH
    lda.l WMDATA
    rep #$20
    and.w #$00FF
    tax
    rts

; @routine 7E:8042 SceneCraftSkyScales
; WHAT IT DOES: Gives the builder of the lines' scales its start for the scene's first picture: the lines of
; the upper part in one frame, those of the lower part in the next.
; HOW: On odd frames the scale falls by two a line from 255 and the upper part ends at line 112; the object
; also counts on. On even frames it rises by two from 32, from line 128 down to where the craft is.
; WAITS: no.
; Entry: nothing. Exit: x the first scale, y the first line's offset.
    %ram_at($7E8042, $7E7FD2)
SceneCraftSkyScales:
    lda.w scene_work_44
    inc a
    sta.w scene_work_44
    bit.w #$0001
    beq .L1
    lda.w #$CACA
    sta.w next_line_opcode
    inc.b view_backdrop_scroll
    lda.w #$01C0
    sta.w scales_last_line
    ldx.w #$00FF
    ldy.w #$0000
    rts
.L1:
    lda.w #$E8E8
    sta.w next_line_opcode
    lda.l bank0(scene_work_46)
    asl a
    asl a
    sta.w scales_last_line
    ldx.w #$0020
    ldy.w #$0200
    rts

; @routine 7E:81C4 SceneCraftShowScroll
; WHAT IT DOES: Puts the ground's scroll and the point it turns about into the picture registers.
; HOW: Each register takes its two bytes one after the other.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E81C4, $7E8154)
SceneCraftShowScroll:
    pea.w $0A00
    pld
    lda.b view_scroll_x
    sta.w BG1HOFS
    lda.b view_scroll_x+1
    sta.w BG1HOFS
    lda.b view_scroll_y
    sta.w BG1VOFS
    lda.b view_scroll_y+1
    sta.w BG1VOFS
    lda.b view_centre_x
    sta.w M7X
    lda.b view_centre_x+1
    sta.w M7X
    lda.b view_centre_y
    sta.w M7Y
    lda.b view_centre_y+1
    sta.w M7Y
    rts

; @routine 7E:81F1 SceneCraftDriftScroll
; WHAT IT DOES: Scrolls the ground down three dots a frame.
; HOW: The carry it is entered with is added too.
; WAITS: no.
; Entry: carry goes into the sum. Exit: nothing.
    %ram_at($7E81F1, $7E8181)
SceneCraftDriftScroll:
    lda.w view_scroll_y
    adc.w #$0003
    sta.w view_scroll_y
    rts

; @routine 7E:81FB SceneCraftDriftCentre
; WHAT IT DOES: Moves the point the ground turns about up three dots. Nothing is known to reach it.
; HOW: The carry it is entered with is added too.
; WAITS: no.
; Entry: carry goes into the sum. Exit: nothing.
    %ram_at($7E81FB, $7E818B)
SceneCraftDriftCentre:
    lda.w view_centre_y
    adc.w #$FFFD
    sta.w view_centre_y
    rts

; @routine 7E:82F5 SceneCraftStartFade
; WHAT IT DOES: Starts the change of the background's colors that opens the craft scene, and does its first
; step.
; HOW: Fills the first of the slots the color effects work from.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the Y register as the color effects left
; it.
    %ram_at($7E82F5, $7E8285)
SceneCraftStartFade:
    sep #$20
    pea.w $7E00
    plb
    lda.b #$40
    sta.w colour_effect_kind
    ldx.w #$2020
    stx.w colour_effect_first
    ldx.w #$0001
    stx.w colour_effect_speed
    ldx.w #$0001
    stx.w colour_effect_wait
    ldx.w #$00FF
    stx.w colour_effect_from
    plb
    jsr.w SceneRunSoundSystem
    rep #$20
    rts

; @routine 7E:831F SceneCraftStartTwoFades
; WHAT IT DOES: Starts two changes of colors at once, those of the background and those of the sprites, and
; does their first step.
; HOW: Fills the first two of the slots the color effects work from.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the Y register as the color effects left
; it.
    %ram_at($7E831F, $7E82AF)
SceneCraftStartTwoFades:
    sep #$20
    pea.w $7E00
    plb
    lda.b #$40
    sta.w colour_effect_kind
    sta.w colour_effect_2_kind
    ldx.w #$4080
    stx.w colour_effect_first
    ldx.w #$3050
    stx.w colour_effect_2_first
    ldx.w #$0008
    stx.w colour_effect_speed
    stx.w colour_effect_2_speed
    ldx.w #$0001
    stx.w colour_effect_wait
    stx.w colour_effect_2_wait
    ldx.w #$FF00
    stx.w colour_effect_from
    stx.w colour_effect_2_from
    plb
    jsr.w SceneRunSoundSystem
    rep #$20
    rts
