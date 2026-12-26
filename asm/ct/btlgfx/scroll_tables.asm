; Where the backgrounds stand: the line tables with their scroll positions, waves in them, and the shaking of
; the picture.

; @routine CD:06B4 BattleGfxBuildScrollTables
; WHAT IT DOES: Builds the frame's scroll tables in the way the running screen effect needs.
; HOW: A number picks the builder: 0 plain, 1 with the third background moved by the effect, 2 waves on all
; three, 3 waves on the third over the whole height.
; WAITS: no.
; Entry: a, of which only the high byte goes into the index. Exit: A's high byte.
    %at($CD06B4, $CD06B4)
BattleGfxBuildScrollTables:
    lda.w scroll_builder
    asl a
    tax
    jmp.w (BattleGfxScrollBuilder,x)

; @routine CD:06C4 BattleGfxScrollPlain
; WHAT IT DOES: Scroll tables with all three backgrounds where the scene has them.
; HOW: Adds the scene's positions and the shaking, and fills the tables.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD06C4, $CD06C4)
BattleGfxScrollPlain:
    sep #$10
    rep #$20
    lda.w field_scroll_places
    clc
    adc.w shake_bg1_x
    clc
    adc.w scene_drift_x
    sta.b screen_scratch
    lda.w field_scroll_places+2
    clc
    adc.w shake_bg1_y
    clc
    adc.w scene_drift_y
    sta.b screen_scratch+2
    lda.w field_scroll_places+4
    clc
    adc.w shake_bg2_x
    sta.b screen_scratch+4
    lda.w field_scroll_places+6
    clc
    adc.w shake_bg2_y
    sta.b screen_scratch+6
    lda.w field_scroll_places+8
    clc
    adc.w shake_bg3_x
    sta.b screen_scratch+8
    lda.w field_scroll_places+10
    clc
    adc.w shake_bg3_y
    sta.b screen_scratch+10

; @routine CD:0706 BattleGfxFillScrollTables
; WHAT IT DOES: Fills the three backgrounds' scroll tables with one position each.
; HOW: 32 entries a table, four at a time.
; WAITS: no.
; Entry: the six sums in scratch places. Exit: 0.
    %at($CD0706, $CD0706)
BattleGfxFillScrollTables:
    ldx.b #$00
.L1:
    lda.b screen_scratch
    sta.w line_bg1_scroll,x
    sta.w line_bg1_scroll+4,x
    sta.w line_bg1_scroll+8,x
    sta.w line_bg1_scroll+12,x
    lda.b screen_scratch+2
    sta.w line_bg1_scroll+2,x
    sta.w line_bg1_scroll+6,x
    sta.w line_bg1_scroll+10,x
    sta.w line_bg1_scroll+14,x
    lda.b screen_scratch+4
    sta.w line_bg2_scroll,x
    sta.w line_bg2_scroll+4,x
    sta.w line_bg2_scroll+8,x
    sta.w line_bg2_scroll+12,x
    lda.b screen_scratch+6
    sta.w line_bg2_scroll+2,x
    sta.w line_bg2_scroll+6,x
    sta.w line_bg2_scroll+10,x
    sta.w line_bg2_scroll+14,x
    lda.b screen_scratch+8
    sta.w line_bg3_scroll,x
    sta.w line_bg3_scroll+4,x
    sta.w line_bg3_scroll+8,x
    sta.w line_bg3_scroll+12,x
    lda.b screen_scratch+10
    sta.w line_bg3_scroll+2,x
    sta.w line_bg3_scroll+6,x
    sta.w line_bg3_scroll+10,x
    sta.w line_bg3_scroll+14,x
    txa
    clc
    adc.w #$0010
    tax
    cpx.b #$80
    bne .L1
    tdc
    sep #$20
    rep #$10
    rts

; @routine CD:076C BattleGfxScrollWithEffect
; WHAT IT DOES: Scroll tables with the third background moved by the screen effect.
; HOW: The effect's two scripts have a position each; both and the shaking are added.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD076C, $CD076C)
BattleGfxScrollWithEffect:
    sep #$10
    rep #$20
    lda.w field_scroll_places
    clc
    adc.w shake_bg1_x
    clc
    adc.w scene_drift_x
    sta.b screen_scratch
    lda.w field_scroll_places+2
    clc
    adc.w shake_bg1_y
    clc
    adc.w scene_drift_y
    sta.b screen_scratch+2
    lda.w field_scroll_places+4
    clc
    adc.w shake_bg2_x
    sta.b screen_scratch+4
    lda.w field_scroll_places+6
    clc
    adc.w shake_bg2_y
    sta.b screen_scratch+6
    lda.w script_layer_x
    clc
    adc.w script_moved_x
    clc
    adc.w shake_bg3_x
    sta.b screen_scratch+8
    lda.w script_layer_y
    clc
    adc.w script_moved_y
    clc
    adc.w shake_bg3_y
    sta.b screen_scratch+10
    jmp.w BattleGfxFillScrollTables

; @routine CD:07B9 BattleGfxScrollTallWaves
; WHAT IT DOES: Scroll tables with waves, the third background's twice as long as the others'.
; HOW: Builds the tables with waves and goes on for the third background's second half.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD07B9, $CD07B9)
BattleGfxScrollTallWaves:
    jsr.w BattleGfxScrollWaves
    rep #$20
    sep #$10
.L1:
    lda.b bg3_waves_now
    bne .L2
    lda.b screen_scratch+8
    bra .L3
.L2:
    lda.w wave_offsets,x
    clc
    adc.b screen_scratch+8
.L3:
    sta.w line_bg3_scroll,x
    lda.b screen_scratch+10
    sta.w line_bg3_scroll+2,x
    inx
    inx
    inx
    inx
    bne .L1
    tdc
    sep #$20
    rep #$10
    rts

; @routine CD:07E2 BattleGfxScrollWaves
; WHAT IT DOES: Scroll tables in which any of the three backgrounds can wave from side to side.
; HOW: A word for each background says whether it waves; the wave itself is a table with an offset for each
; line, added to the position across.
; WAITS: no.
; Entry: nothing. Exit: a 0, x the offset behind the last entry, $80.
    %at($CD07E2, $CD07E2)
BattleGfxScrollWaves:
    sep #$10
    rep #$20
    lda.w field_scroll_places
    clc
    adc.w shake_bg1_x
    clc
    adc.w scene_drift_x
    sta.b screen_scratch
    lda.w field_scroll_places+2
    clc
    adc.w shake_bg1_y
    clc
    adc.w scene_drift_y
    sta.b screen_scratch+2
    lda.w field_scroll_places+4
    clc
    adc.w shake_bg2_x
    sta.b screen_scratch+4
    lda.w field_scroll_places+6
    clc
    adc.w shake_bg2_y
    sta.b screen_scratch+6
    lda.w script_layer_x
    clc
    adc.w script_moved_x
    clc
    adc.w shake_bg3_x
    sta.b screen_scratch+8
    lda.w script_layer_y
    clc
    adc.w script_moved_y
    clc
    adc.w shake_bg3_y
    sta.b screen_scratch+10
    lda.w battle_bg1_waves
    sta.b bg1_waves_now
    lda.w battle_bg2_waves
    sta.b bg2_waves_now
    lda.w battle_bg3_waves
    sta.b bg3_waves_now
    ldx.b #$00
.L1:
    lda.b bg1_waves_now
    bne .L2
    lda.b screen_scratch
    bra .L3
.L2:
    lda.w wave_offsets,x
    clc
    adc.b screen_scratch
.L3:
    sta.w line_bg1_scroll,x
    lda.b bg2_waves_now
    bne .L4
    lda.b screen_scratch+4
    bra .L5
.L4:
    lda.w wave_offsets,x
    clc
    adc.b screen_scratch+4
.L5:
    sta.w line_bg2_scroll,x
    lda.b bg3_waves_now
    bne .L6
    lda.b screen_scratch+8
    bra .L7
.L6:
    lda.w wave_offsets,x
    clc
    adc.b screen_scratch+8
.L7:
    sta.w line_bg3_scroll,x
    lda.b screen_scratch+2
    sta.w line_bg1_scroll+2,x
    lda.b screen_scratch+6
    sta.w line_bg2_scroll+2,x
    lda.b screen_scratch+10
    sta.w line_bg3_scroll+2,x
    inx
    inx
    inx
    inx
    cpx.b #$80
    bne .L1
    tdc
    sep #$20
    rep #$10
    rts

; @routine CD:0B16 BattleGfxScatteredByte
; WHAT IT DOES: A number that looks random and changes every frame.
; HOW: A table of 256 scattered bytes, read at a place plus the frame counter plus carry.
; WAITS: no.
; Entry: a the place, its high byte part of the index; c added. Exit: a the number; c the sum's carry.
    %at($CD0B16, $CD0B16)
BattleGfxScatteredByte:
    adc.b battle_frame_count
    tax
    lda.l random_numbers,x
    rts

; @routine CD:0B51 BattleGfxShakeScreen
; WHAT IT DOES: Shakes the picture: every few frames a new scattered distance across and one down, multiplied
; by a strength that swells or fades. It also hands ordered colour changes to the field's colour routine.
; HOW: Across and down each have 8 bytes: on, distance, two counters with their limits, strength and the
; strength wanted. The high byte of the product goes to those backgrounds whose bits are set in a mask. When
; a direction is off its three offsets are cleared. An order for the colour routine is one entry of 12 bytes
; (bit 7) or two.
; WAITS: no.
; Entry: a, of which only the high byte goes into the table's index and the cleared offsets. Exit: A's high
; byte.
    %at($CD0B51, $CD0B51)
BattleGfxShakeScreen:
    lda.w shake_x_on
    bne .L1
    tax
    stx.w shake_bg1_x
    stx.w shake_bg2_x
    stx.w shake_bg3_x
    sta.b screen_scratch
    bra .L5
.L1:
    inc.w shake_x_count
    lda.w shake_x_count
    cmp.w shake_x_period
    bcc .L2
    stz.w shake_x_count
    jsr.w BattleGfxScatteredByte
    sta.w shake_x_distance
.L2:
    lda.w shake_x_distance
    sta.l WRMPYA
    inc.w shake_x_fade_count
    lda.w shake_x_fade_count
    cmp.w shake_x_fade_period
    bcc .L4
    stz.w shake_x_fade_count
    lda.w shake_x_strength
    cmp.w shake_x_goal
    beq .L4
    bcc .L3
    dec.w shake_x_strength
    bne .L4
    stz.w shake_x_on
    bra .L4
.L3:
    inc.w shake_x_strength
.L4:
    lda.w shake_x_strength
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b screen_scratch
.L5:
    lda.w shake_y_on
    bne .L6
    tax
    stx.w shake_bg1_y
    stx.w shake_bg2_y
    stx.w shake_bg3_y
    sta.b screen_scratch+2
    bra .L10
.L6:
    inc.w shake_y_count
    lda.w shake_y_count
    cmp.w shake_y_period
    bcc .L7
    stz.w shake_y_count
    lda.b #$40
    jsr.w BattleGfxScatteredByte
    sta.w shake_y_distance
.L7:
    lda.w shake_y_distance
    sta.l WRMPYA
    inc.w shake_y_fade_count
    lda.w shake_y_fade_count
    cmp.w shake_y_fade_period
    bcc .L9
    stz.w shake_y_fade_count
    lda.w shake_y_strength
    cmp.w shake_y_goal
    beq .L9
    bcc .L8
    dec.w shake_y_strength
    bne .L9
    stz.w shake_y_on
    bra .L9
.L8:
    inc.w shake_y_strength
.L9:
    lda.w shake_y_strength
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b screen_scratch+2
.L10:
    lda.b screen_scratch
    tay
    lda.b screen_scratch+2
    tax
    lda.w shake_layers
    beq .L16
    asl a
    bcc .L11
    sty.w shake_bg1_x
.L11:
    asl a
    bcc .L12
    stx.w shake_bg1_y
.L12:
    asl a
    bcc .L13
    sty.w shake_bg2_x
.L13:
    asl a
    bcc .L14
    stx.w shake_bg2_y
.L14:
    asl a
    bcc .L15
    sty.w shake_bg3_x
.L15:
    asl a
    bcc .L16
    stx.w shake_bg3_y
.L16:
    lda.w colour_order
    beq .L18
    bpl .L17
    rep #$20
    ldx.w #$CCD9
    ldy.w #$0598
    lda.w #$000B
    mvn $7E,$7E
    tdc
    sep #$20
    lda.w colour_order
    and.b #$7F
    sta.w colour_order
    rts
.L17:
    rep #$20
    ldx.w #$CCC1
    ldy.w #$0580
    lda.w #$0017
    mvn $7E,$7E
    tdc
    sep #$20
    lda.w colour_order
    and.b #$FE
    sta.w colour_order
.L18:
    rts

; @routine CD:0CA1 BattleGfxSetScreenDefaults
; WHAT IT DOES: Gives the battle's screen the layout the field left: map places, scroll tables and registers.
; HOW: Copies the field's values. With the darkened scene the second background's map loses its size bit.
; Then the scroll tables are filled, and the routine runs into the one for the registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0CA1, $CD0CA1)
BattleGfxSetScreenDefaults:
    lda.w field_map_places
    sta.w line_bg1_map
    lda.w field_map_places+1
    sta.w line_bg2_map
    lda.w field_map_places+3
    sta.w line_bg4_map
    lda.w battle_scene_marks
    and.b #$01
    beq .L1
    lda.w line_bg2_map
    and.b #$FE
    sta.w line_bg2_map
.L1:
    tdc
    tax
    rep #$20
.L2:
    lda.w field_scroll_places
    sta.w line_bg1_scroll,x
    lda.w field_scroll_places+2
    sta.w line_bg1_scroll+2,x
    lda.w field_scroll_places+4
    sta.w line_bg2_scroll,x
    lda.w field_scroll_places+6
    sta.w line_bg2_scroll+2,x
    lda.w field_scroll_places+8
    sta.w line_bg3_scroll,x
    lda.w field_scroll_places+10
    sta.w line_bg3_scroll+2,x
    inx
    inx
    inx
    inx
    cpx.w #$0080
    bne .L2
    tdc
    sep #$20

; @routine CD:0CF6 BattleGfxSetLayerDefaults
; WHAT IT DOES: Gives the layers, their windows and the colour mixing the values the scene had, at full
; brightness.
; HOW: Copies the field's values into the places the frame routine and the line tables read; the fixed colour
; is set to none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0CF6, $CD0CF6)
BattleGfxSetLayerDefaults:
    lda.w field_map_places+2
    sta.w line_bg3_map
    ldx.w field_screen_layers
    stx.w screen_layers
    ldx.w field_window_layers
    stx.w window_layers
    ldx.w field_colour_math
    stx.w colour_math
    ldx.w field_screen_mode
    stx.w screen_mode
    ldx.w field_fixed_colours
    stx.w fixed_colour_now
    lda.b #$E0
    sta.w fixed_colour_now
    sta.w fixed_colour_wanted
    lda.b #$0F
    sta.w battle_brightness
    rts

; The jump table of BattleGfxBuildScrollTables.
    %at($CD06BC, $CD06BC)
BattleGfxScrollBuilder:
    dw lo16(BattleGfxScrollPlain)
    dw lo16(BattleGfxScrollWithEffect)
    dw lo16(BattleGfxScrollWaves)
    dw lo16(BattleGfxScrollTallWaves)
