; The field's line tables. Eight registers or pairs of registers get new values while the picture is drawn:
; the maps' addresses, the scroll positions of three backgrounds, the layers on the two screens, the first
; window's edges, the colour mixing and one edge of the second window. Each has a table of entries of three
; bytes: a number of lines and the address of the value. With bit 7 set the value is a new one for every
; line. There are two sets of tables: one is shown while the other is written.
; 
; The dialogue window opens from its middle line, at the top or at the bottom of the picture. On its lines
; the tables point at other values, so that the window's frame, text and shaded ground stand over the map.

; @routine FD:C2C1 FieldBuildLineTables
; WHAT IT DOES: Writes the set of line tables that is not shown, for the dialogue window as it is now, and
; makes it the one to be shown next.
; HOW: The lowest bit of the picture state says which set is next and is turned over. The window's place
; (none, top, bottom) picks the routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC2C1, $FDC2C1)
FieldBuildLineTables:
    lda.b line_table_state
    bit.b #$01
    bne .L1
    lda.b dialogue_window_place
    asl a
    tax
    jsr.w (FieldLineTablesTwo,x)
    lda.b #$01
    tsb.b line_table_state
    rtl
.L1:
    lda.b dialogue_window_place
    asl a
    tax
    jsr.w (FieldLineTablesOne,x)
    lda.b #$01
    trb.b line_table_state
    rtl

; @routine FD:C2EB FieldPlainLinesOne
; WHAT IT DOES: Writes the first set of line tables for a picture without a dialogue window.
; HOW: Every table gives one value for all lines, but the two windows' edges, which change on every line,
; and background 3 when it waves. While the picture goes from the map to a battle (bit 7 of the picture
; state) the scroll positions are the battle's.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC2EB, $FDC2EB)
FieldPlainLinesOne:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$64
    sta.w line_maps_one
    ldx.w #$14F0
    stx.w line_maps_one+1
    lda.b #$70
    sta.w line_maps_one+3
    ldx.w #$14F0
    stx.w line_maps_one+4
    lda.b #$00
    sta.w line_maps_one+6
    lda.b #$64
    sta.w line_bg1_one
    ldx.w #$1508
    stx.w line_bg1_one+1
    lda.b #$70
    sta.w line_bg1_one+3
    ldx.w #$1508
    stx.w line_bg1_one+4
    lda.b #$00
    sta.w line_bg1_one+6
    jsr.w FieldBackground2LinesOne
    lda.l bank0(bg3_waves)
    bne .L1
    lda.b #$64
    sta.w line_bg3_one
    ldx.w #$1518
    stx.w line_bg3_one+1
    lda.b #$70
    sta.w line_bg3_one+3
    ldx.w #$1518
    stx.w line_bg3_one+4
    lda.b #$00
    sta.w line_bg3_one+6
    bra .L2
.L1:
    lda.b #$90
    sta.w line_bg3_one
    sta.w line_bg3_one+3
    sta.w line_bg3_one+6
    sta.w line_bg3_one+9
    sta.w line_bg3_one+12
    sta.w line_bg3_one+15
    sta.w line_bg3_one+18
    sta.w line_bg3_one+21
    sta.w line_bg3_one+24
    sta.w line_bg3_one+27
    sta.w line_bg3_one+30
    sta.w line_bg3_one+33
    sta.w line_bg3_one+36
    stz.w line_bg3_one+39
    ldx.w #$1D27
    stx.w line_bg3_one+1
    stx.w line_bg3_one+4
    stx.w line_bg3_one+7
    stx.w line_bg3_one+10
    stx.w line_bg3_one+13
    stx.w line_bg3_one+16
    stx.w line_bg3_one+19
    stx.w line_bg3_one+22
    stx.w line_bg3_one+25
    stx.w line_bg3_one+28
    stx.w line_bg3_one+31
    stx.w line_bg3_one+34
    stx.w line_bg3_one+37
.L2:
    lda.b #$64
    sta.w line_layers_one
    ldx.w #$1520
    stx.w line_layers_one+1
    lda.b #$70
    sta.w line_layers_one+3
    ldx.w #$1520
    stx.w line_layers_one+4
    lda.b #$00
    sta.w line_layers_one+6
    lda.b #$E4
    sta.w line_window_one
    ldx.w #$17C8
    stx.w line_window_one+1
    lda.b #$F0
    sta.w line_window_one+3
    ldx.w #$1890
    stx.w line_window_one+4
    lda.b #$00
    sta.w line_window_one+6
    lda.b #$64
    sta.w line_colour_one
    ldx.w #$152C
    stx.w line_colour_one+1
    lda.b #$70
    sta.w line_colour_one+3
    ldx.w #$152C
    stx.w line_colour_one+4
    lda.b #$00
    sta.w line_colour_one+6
    jsr.w FieldWindowEdgeOne
    lda.b line_table_state
    bmi .L3
    jsr.w FieldLineScrollOne
    plb
    rts
.L3:
    rep #$20
    lda.w battle_bg1_across
    sta.w lines_bg1_scroll_one
    lda.w battle_bg1_down
    sta.w lines_bg1_scroll_one+2
    lda.w battle_bg2_across
    sta.w lines_bg2_scroll_one
    lda.w battle_bg2_down
    sta.w lines_bg2_scroll_one+2
    lda.w battle_bg3_across
    sta.w lines_bg3_scroll_one
    lda.w battle_bg3_down
    sta.w lines_bg3_scroll_one+2
    sep #$30
    lda.b field_fixed_colour
    sta.w lines_colour_one+1
    lda.w battle_colour_mixing
    sta.w lines_colour_one
    sta.w lines_no_colour_one
    plb
    rts

; @routine FD:C439 FieldWindowEdgeOne
; WHAT IT DOES: Writes the first set's table for one edge of the second window.
; HOW: The lowest bit of a byte in the second bank of work RAM chooses one of two lists of 224 bytes. When
; it is clear the second list is taken; the routine for the other set does it the other way round.
; WAITS: no.
; Entry: nothing. Exit: the bit, as the carry that the next sums take along.
    %at($FDC439, $FDC439)
FieldWindowEdgeOne:
    lda.w window_edge_choice
    lsr a
    bcs .L1
    lda.b #$E4
    sta.w line_edge_one
    ldx.w #$18A8
    stx.w line_edge_one+1
    lda.b #$F0
    sta.w line_edge_one+3
    ldx.w #$190C
    stx.w line_edge_one+4
    lda.b #$00
    sta.w line_edge_one+6
    rts
.L1:
    lda.b #$E4
    sta.w line_edge_one
    ldx.w #$17C8
    stx.w line_edge_one+1
    lda.b #$F0
    sta.w line_edge_one+3
    ldx.w #$182C
    stx.w line_edge_one+4
    lda.b #$00
    sta.w line_edge_one+6
    rts

; @routine FD:C477 FieldWindowEdgeTwo
; WHAT IT DOES: Writes the second set's table for one edge of the second window.
; HOW: As for the first set, but the second list is taken when the bit is set.
; WAITS: no.
; Entry: nothing. Exit: the bit, as the carry that the next sums take along.
    %at($FDC477, $FDC477)
FieldWindowEdgeTwo:
    lda.w window_edge_choice
    lsr a
    bcc .L1
    lda.b #$E4
    sta.w line_edge_two
    ldx.w #$18A8
    stx.w line_edge_two+1
    lda.b #$F0
    sta.w line_edge_two+3
    ldx.w #$190C
    stx.w line_edge_two+4
    lda.b #$00
    sta.w line_edge_two+6
    rts
.L1:
    lda.b #$E4
    sta.w line_edge_two
    ldx.w #$17C8
    stx.w line_edge_two+1
    lda.b #$F0
    sta.w line_edge_two+3
    ldx.w #$182C
    stx.w line_edge_two+4
    lda.b #$00
    sta.w line_edge_two+6
    rts

; @routine FD:C4B5 FieldBackground2LinesOne
; WHAT IT DOES: Writes the first set's table for background 2's scroll position: one for the whole picture,
; or a wave.
; HOW: The wave is 16 lines long and given 13 times.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC4B5, $FDC4B5)
FieldBackground2LinesOne:
    lda.l bank0(bg2_waves)
    bne .L1
    lda.b #$64
    sta.w line_bg2_one
    ldx.w #$1510
    stx.w line_bg2_one+1
    lda.b #$70
    sta.w line_bg2_one+3
    ldx.w #$1510
    stx.w line_bg2_one+4
    lda.b #$00
    sta.w line_bg2_one+6
    rts
.L1:
    lda.b #$90
    sta.w line_bg2_one
    sta.w line_bg2_one+3
    sta.w line_bg2_one+6
    sta.w line_bg2_one+9
    sta.w line_bg2_one+12
    sta.w line_bg2_one+15
    sta.w line_bg2_one+18
    sta.w line_bg2_one+21
    sta.w line_bg2_one+24
    sta.w line_bg2_one+27
    sta.w line_bg2_one+30
    sta.w line_bg2_one+33
    sta.w line_bg2_one+36
    stz.w line_bg2_one+39
    ldx.w #$1D27
    stx.w line_bg2_one+1
    stx.w line_bg2_one+4
    stx.w line_bg2_one+7
    stx.w line_bg2_one+10
    stx.w line_bg2_one+13
    stx.w line_bg2_one+16
    stx.w line_bg2_one+19
    stx.w line_bg2_one+22
    stx.w line_bg2_one+25
    stx.w line_bg2_one+28
    stx.w line_bg2_one+31
    stx.w line_bg2_one+34
    stx.w line_bg2_one+37
    rts

; @routine FD:C52E FieldBackground2LinesTwo
; WHAT IT DOES: Writes the second set's table for background 2's scroll position: one for the whole
; picture, or a wave.
; HOW: As for the first set, with the second set's values.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC52E, $FDC52E)
FieldBackground2LinesTwo:
    lda.l bank0(bg2_waves)
    bne .L1
    lda.b #$64
    sta.w line_bg2_two
    ldx.w #$1514
    stx.w line_bg2_two+1
    lda.b #$70
    sta.w line_bg2_two+3
    ldx.w #$1514
    stx.w line_bg2_two+4
    lda.b #$00
    sta.w line_bg2_two+6
    rts
.L1:
    lda.b #$90
    sta.w line_bg2_two
    sta.w line_bg2_two+3
    sta.w line_bg2_two+6
    sta.w line_bg2_two+9
    sta.w line_bg2_two+12
    sta.w line_bg2_two+15
    sta.w line_bg2_two+18
    sta.w line_bg2_two+21
    sta.w line_bg2_two+24
    sta.w line_bg2_two+27
    sta.w line_bg2_two+30
    sta.w line_bg2_two+33
    sta.w line_bg2_two+36
    stz.w line_bg2_two+39
    ldx.w #$1DA7
    stx.w line_bg2_two+1
    stx.w line_bg2_two+4
    stx.w line_bg2_two+7
    stx.w line_bg2_two+10
    stx.w line_bg2_two+13
    stx.w line_bg2_two+16
    stx.w line_bg2_two+19
    stx.w line_bg2_two+22
    stx.w line_bg2_two+25
    stx.w line_bg2_two+28
    stx.w line_bg2_two+31
    stx.w line_bg2_two+34
    stx.w line_bg2_two+37
    rts

; @routine FD:C5A7 FieldLineScrollOne
; WHAT IT DOES: Gives the first set of line tables the map's scroll positions and colour mixing.
; HOW: When background 2 or 3 waves, the wave moves on by one and the positions of 16 lines are worked out
; from background 3's position and a table of a sine, then copied once more behind themselves, so that a
; run may begin at any line. The carry is never cleared between the sums: it comes in from the caller, and
; a negative offset mostly makes the next line's position one greater.
; WAITS: no.
; Entry: the carry of the routine before. Exit: nothing.
    %at($FDC5A7, $FDC5A7)
FieldLineScrollOne:
    rep #$20
    lda.l bank0(bg1_scroll_across)
    sta.w lines_bg1_scroll_one
    lda.l bank0(bg1_scroll_down)
    sta.w lines_bg1_scroll_one+2
    lda.l bank0(bg2_scroll_across)
    sta.w lines_bg2_scroll_one
    lda.l bank0(bg2_scroll_down)
    sta.w lines_bg2_scroll_one+2
    lda.l bank0(bg3_waves)
    bne .L1
    lda.l bank0(bg2_waves)
    bne .L1
    lda.l bank0(bg3_scroll_across)
    sta.w lines_bg3_scroll_one
    lda.l bank0(bg3_scroll_down)
    sta.w lines_bg3_scroll_one+2
    brl .L2
.L1:
    sep #$20
    lda.l bank0(layer3_wave_line)
    inc a
    sta.l bank0(layer3_wave_line)
    rep #$20
    and.w #$003E
    tax
    lda.l small_wave_offsets,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one
    lda.l small_wave_offsets+4,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+4
    lda.l small_wave_offsets+8,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+8
    lda.l small_wave_offsets+12,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+12
    lda.l small_wave_offsets+16,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+16
    lda.l small_wave_offsets+20,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+20
    lda.l small_wave_offsets+24,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+24
    lda.l small_wave_offsets+28,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+28
    lda.l small_wave_offsets+32,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+32
    lda.l small_wave_offsets+36,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+36
    lda.l small_wave_offsets+40,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+40
    lda.l small_wave_offsets+44,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+44
    lda.l small_wave_offsets+48,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+48
    lda.l small_wave_offsets+52,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+52
    lda.l small_wave_offsets+56,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+56
    lda.l small_wave_offsets+60,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_one+60
    lda.l bank0(bg3_scroll_down)
    sta.w wave_lines_one+2
    sta.w wave_lines_one+6
    sta.w wave_lines_one+10
    sta.w wave_lines_one+14
    sta.w wave_lines_one+18
    sta.w wave_lines_one+22
    sta.w wave_lines_one+26
    sta.w wave_lines_one+30
    sta.w wave_lines_one+34
    sta.w wave_lines_one+38
    sta.w wave_lines_one+42
    sta.w wave_lines_one+46
    sta.w wave_lines_one+50
    sta.w wave_lines_one+54
    sta.w wave_lines_one+58
    sta.w wave_lines_one+62
    phb
    ldx.w #$1D27
    ldy.w #$1D67
    lda.w #$003F
    mvn $7F,$7F
    plb
.L2:
    sep #$30
    lda.b field_fixed_colour
    sta.w lines_colour_one+1
    lda.l bank0(field_colour_mixing)
    sta.w lines_colour_one
    sta.w lines_no_colour_one
    rts

; @routine FD:C6F7 FieldLineScrollTwo
; WHAT IT DOES: Gives the second set of line tables the map's scroll positions and colour mixing.
; HOW: As for the first set, with the second set's places.
; WAITS: no.
; Entry: the carry of the routine before. Exit: nothing.
    %at($FDC6F7, $FDC6F7)
FieldLineScrollTwo:
    rep #$20
    lda.l bank0(bg1_scroll_across)
    sta.w lines_bg1_scroll_two
    lda.l bank0(bg1_scroll_down)
    sta.w lines_bg1_scroll_two+2
    lda.l bank0(bg2_scroll_across)
    sta.w lines_bg2_scroll_two
    lda.l bank0(bg2_scroll_down)
    sta.w lines_bg2_scroll_two+2
    lda.l bank0(bg3_waves)
    bne .L1
    lda.l bank0(bg2_waves)
    bne .L1
    lda.l bank0(bg3_scroll_across)
    sta.w lines_bg3_scroll_two
    lda.l bank0(bg3_scroll_down)
    sta.w lines_bg3_scroll_two+2
    brl .L2
.L1:
    sep #$20
    lda.l bank0(layer3_wave_line)
    inc a
    sta.l bank0(layer3_wave_line)
    rep #$20
    and.w #$003E
    tax
    lda.l small_wave_offsets,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two
    lda.l small_wave_offsets+4,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+4
    lda.l small_wave_offsets+8,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+8
    lda.l small_wave_offsets+12,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+12
    lda.l small_wave_offsets+16,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+16
    lda.l small_wave_offsets+20,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+20
    lda.l small_wave_offsets+24,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+24
    lda.l small_wave_offsets+28,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+28
    lda.l small_wave_offsets+32,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+32
    lda.l small_wave_offsets+36,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+36
    lda.l small_wave_offsets+40,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+40
    lda.l small_wave_offsets+44,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+44
    lda.l small_wave_offsets+48,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+48
    lda.l small_wave_offsets+52,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+52
    lda.l small_wave_offsets+56,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+56
    lda.l small_wave_offsets+60,x
    adc.l bank0(bg3_scroll_across)
    sta.w wave_lines_two+60
    lda.l bank0(bg3_scroll_down)
    sta.w wave_lines_two+2
    sta.w wave_lines_two+6
    sta.w wave_lines_two+10
    sta.w wave_lines_two+14
    sta.w wave_lines_two+18
    sta.w wave_lines_two+22
    sta.w wave_lines_two+26
    sta.w wave_lines_two+30
    sta.w wave_lines_two+34
    sta.w wave_lines_two+38
    sta.w wave_lines_two+42
    sta.w wave_lines_two+46
    sta.w wave_lines_two+50
    sta.w wave_lines_two+54
    sta.w wave_lines_two+58
    sta.w wave_lines_two+62
    phb
    ldx.w #$1DA7
    ldy.w #$1DE7
    lda.w #$003F
    mvn $7F,$7F
    plb
.L2:
    sep #$30
    lda.b field_fixed_colour
    sta.w lines_colour_two+1
    lda.l bank0(field_colour_mixing)
    sta.w lines_colour_two
    sta.w lines_no_colour_two
    rts

; @routine FD:C847 FieldPlainLinesTwo
; WHAT IT DOES: Writes the second set of line tables for a picture without a dialogue window.
; HOW: As for the first set, with the second set's places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC847, $FDC847)
FieldPlainLinesTwo:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$64
    sta.w line_maps_two
    ldx.w #$14F0
    stx.w line_maps_two+1
    lda.b #$70
    sta.w line_maps_two+3
    ldx.w #$14F0
    stx.w line_maps_two+4
    lda.b #$00
    sta.w line_maps_two+6
    lda.b #$64
    sta.w line_bg1_two
    ldx.w #$150C
    stx.w line_bg1_two+1
    lda.b #$70
    sta.w line_bg1_two+3
    ldx.w #$150C
    stx.w line_bg1_two+4
    lda.b #$00
    sta.w line_bg1_two+6
    jsr.w FieldBackground2LinesTwo
    lda.l bank0(bg3_waves)
    bne .L1
    lda.b #$64
    sta.w line_bg3_two
    ldx.w #$151C
    stx.w line_bg3_two+1
    lda.b #$70
    sta.w line_bg3_two+3
    ldx.w #$151C
    stx.w line_bg3_two+4
    lda.b #$00
    sta.w line_bg3_two+6
    bra .L2
.L1:
    lda.b #$90
    sta.w line_bg3_two
    sta.w line_bg3_two+3
    sta.w line_bg3_two+6
    sta.w line_bg3_two+9
    sta.w line_bg3_two+12
    sta.w line_bg3_two+15
    sta.w line_bg3_two+18
    sta.w line_bg3_two+21
    sta.w line_bg3_two+24
    sta.w line_bg3_two+27
    sta.w line_bg3_two+30
    sta.w line_bg3_two+33
    sta.w line_bg3_two+36
    stz.w line_bg3_two+39
    ldx.w #$1DA7
    stx.w line_bg3_two+1
    stx.w line_bg3_two+4
    stx.w line_bg3_two+7
    stx.w line_bg3_two+10
    stx.w line_bg3_two+13
    stx.w line_bg3_two+16
    stx.w line_bg3_two+19
    stx.w line_bg3_two+22
    stx.w line_bg3_two+25
    stx.w line_bg3_two+28
    stx.w line_bg3_two+31
    stx.w line_bg3_two+34
    stx.w line_bg3_two+37
.L2:
    lda.b #$64
    sta.w line_layers_two
    ldx.w #$1520
    stx.w line_layers_two+1
    lda.b #$70
    sta.w line_layers_two+3
    ldx.w #$1520
    stx.w line_layers_two+4
    lda.b #$00
    sta.w line_layers_two+6
    lda.b #$E4
    sta.w line_window_two
    ldx.w #$1AC8
    stx.w line_window_two+1
    lda.b #$F0
    sta.w line_window_two+3
    ldx.w #$1B90
    stx.w line_window_two+4
    lda.b #$00
    sta.w line_window_two+6
    lda.b #$64
    sta.w line_colour_two
    ldx.w #$152E
    stx.w line_colour_two+1
    lda.b #$70
    sta.w line_colour_two+3
    ldx.w #$152E
    stx.w line_colour_two+4
    lda.b #$00
    sta.w line_colour_two+6
    jsr.w FieldWindowEdgeTwo
    lda.b line_table_state
    bmi .L3
    jsr.w FieldLineScrollTwo
    plb
    rts
.L3:
    rep #$20
    lda.w battle_bg1_across
    sta.w lines_bg1_scroll_two
    lda.w battle_bg1_down
    sta.w lines_bg1_scroll_two+2
    lda.w battle_bg2_across
    sta.w lines_bg2_scroll_two
    lda.w battle_bg2_down
    sta.w lines_bg2_scroll_two+2
    lda.w battle_bg3_across
    sta.w lines_bg3_scroll_two
    lda.w battle_bg3_down
    sta.w lines_bg3_scroll_two+2
    sep #$30
    lda.b field_fixed_colour
    sta.w lines_colour_two+1
    lda.w battle_colour_mixing
    sta.w lines_colour_two
    sta.w lines_no_colour_two
    plb
    rts

; @routine FD:C995 FieldTopWindowLinesOne
; WHAT IT DOES: Writes the first set of line tables for a picture with a dialogue window at the top.
; HOW: While no line of the window is open the picture is the plain one. Else each table gives the map's
; value down to the window's edge, the window's own for twice the open lines, and the map's again.
; Background 2 goes on as it is behind the window, and background 3 carries the window's text. When
; background 3 waves, the wave is cut at the window and goes on after it with the line it would have come
; to. The table of layers has one entry of map lines more than the picture needs; it falls below the last
; line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC995, $FDC995)
FieldTopWindowLinesOne:
    lda.w dialogue_window_open_lines
    bne .L1
    brl FieldPlainLinesOne
.L1:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$07
    sta.w line_maps_one
    ldx.w #$14F0
    stx.w line_maps_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_maps_one+3
    ldx.w #$14F0
    stx.w line_maps_one+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_maps_one+6
    ldx.w #$14F4
    stx.w line_maps_one+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_maps_one+9
    ldx.w #$14F0
    stx.w line_maps_one+10
    lda.b #$1E
    sta.w line_maps_one+12
    ldx.w #$14F0
    stx.w line_maps_one+13
    lda.b #$00
    sta.w line_maps_one+15
    lda.b #$07
    sta.w line_bg1_one
    ldx.w #$1508
    stx.w line_bg1_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg1_one+3
    ldx.w #$1508
    stx.w line_bg1_one+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg1_one+6
    ldx.w #$14F8
    stx.w line_bg1_one+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg1_one+9
    ldx.w #$1508
    stx.w line_bg1_one+10
    lda.b #$1E
    sta.w line_bg1_one+12
    ldx.w #$1508
    stx.w line_bg1_one+13
    lda.b #$00
    sta.w line_bg1_one+15
    jsr.w FieldBackground2LinesOne
    lda.l bank0(bg3_waves)
    bne .L2
    lda.b #$07
    sta.w line_bg3_one
    ldx.w #$1518
    stx.w line_bg3_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg3_one+3
    ldx.w #$1518
    stx.w line_bg3_one+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_one+6
    ldx.w #$14FC
    stx.w line_bg3_one+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg3_one+9
    ldx.w #$1518
    stx.w line_bg3_one+10
    lda.b #$1E
    sta.w line_bg3_one+12
    ldx.w #$1518
    stx.w line_bg3_one+13
    lda.b #$00
    sta.w line_bg3_one+15
    bra .L3
.L2:
    jsr.w FieldWaveLinesStart
    lda.b #$07
    jsr.w FieldWaveLinesOne
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    jsr.w FieldWaveLinesOne
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_one,y
    rep #$20
    lda.w #$14FC
    sta.w line_bg3_one+1,y
    sep #$20
    iny
    iny
    iny
    lda.l bank0(dialogue_window_open_lines)
    asl a
    jsr.w FieldWaveLinesSkip
    lda.b #$82
    sec
    sbc.l bank0(dialogue_window_open_lines)
    jsr.w FieldWaveLinesOne
    lda.b #$1E
    jsr.w FieldWaveLinesOne
    lda.b #$00
    sta.w line_bg3_one,y
.L3:
    lda.b #$07
    sta.w line_layers_one
    ldx.w #$1520
    stx.w line_layers_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_one+3
    ldx.w #$1520
    stx.w line_layers_one+4
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L4
    bcc .L4
    lda.b #$0A
    bra .L5
.L4:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L5:
    sta.w line_layers_one+6
    ldx.w #$1528
    stx.w line_layers_one+7
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L6
    bcc .L6
    asl a
    sec
    sbc.b #$14
    bra .L7
.L6:
    lda.b #$02
.L7:
    sta.w line_layers_one+9
    ldx.w #$1524
    stx.w line_layers_one+10
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L8
    bcc .L8
    lda.b #$0A
    bra .L9
.L8:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L9:
    sta.w line_layers_one+12
    ldx.w #$1528
    stx.w line_layers_one+13
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_one+15
    ldx.w #$1520
    stx.w line_layers_one+16
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_one+18
    ldx.w #$1520
    stx.w line_layers_one+19
    lda.b #$1E
    sta.w line_layers_one+21
    ldx.w #$1520
    stx.w line_layers_one+22
    lda.b #$00
    sta.w line_layers_one+24
    lda.b #$87
    sta.w line_window_one
    ldx.w #$17C8
    stx.w line_window_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_one+3
    ldx.w #$17D6
    stx.b field_scratch_word
    stx.w line_window_one+4
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_window_one+6
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    ldx.w #$1534
    stx.w line_window_one+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_one+9
    ldx.b field_scratch_word
    stx.w line_window_one+10
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.b #$47
    ora.b #$80
    sta.w line_window_one+12
    ldx.b field_scratch_word
    stx.w line_window_one+13
    lda.b #$00
    sta.w line_window_one+15
    lda.b #$07
    sta.w line_colour_one
    ldx.w #$152C
    stx.w line_colour_one+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_colour_one+3
    ldx.w #$152C
    stx.w line_colour_one+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    dec a
    ora.b #$80
    sta.w line_colour_one+6
    lda.b #$28
    sec
    sbc.l bank0(dialogue_window_open_lines)
    rep #$20
    and.w #$003F
    asl a
    clc
    adc.w #$1538
    sta.w line_colour_one+7
    sep #$20
    lda.b #$01
    sta.w line_colour_one+9
    ldx.w #$1530
    stx.w line_colour_one+10
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_colour_one+12
    ldx.w #$152C
    stx.w line_colour_one+13
    lda.b #$1E
    sta.w line_colour_one+15
    ldx.w #$152C
    stx.w line_colour_one+16
    lda.b #$00
    sta.w line_colour_one+18
    jsr.w FieldWindowEdgeOne
    jsr.w FieldLineScrollOne
    plb
    rts

; @routine FD:CC58 FieldWaveLinesStart
; WHAT IT DOES: Begins a table for a waving background 3 that a dialogue window cuts through.
; HOW: Sets the count of lines given so far to 0.
; WAITS: no.
; Entry: nothing. Exit: 0, the offset of the table's first entry.
    %at($FDCC58, $FDCC58)
FieldWaveLinesStart:
    ldy.w #$0000
    sty.b direction_or_pose_wanted
    rts

; @routine FD:CC5E FieldWaveLinesOne
; WHAT IT DOES: Adds so many lines of the wave to the first set's table for background 3.
; HOW: Entries of 16 lines, then one for the rest. Each begins at the line of the wave that the count of
; lines given so far has come to.
; WAITS: no.
; Entry: the number of lines and the offset of the next entry. Exit: the offset after the entries written.
    %at($FDCC5E, $FDCC5E)
FieldWaveLinesOne:
    cmp.b #$10
    bcs .L2
    sta.b field_scratch_word
    ora.b #$80
    sta.w line_bg3_one,y
    lda.b direction_or_pose_wanted
    rep #$20
    and.w #$000F
    asl a
    asl a
    clc
    adc.w #$1D27
    sta.w line_bg3_one+1,y
    sep #$20
    iny
    iny
    iny
    lda.b direction_or_pose_wanted
    clc
    adc.b field_scratch_word
    sta.b direction_or_pose_wanted
.L1:
    rts
.L2:
    sec
    sbc.b #$10
    sta.b field_scratch_word
    lda.b #$90
    sta.w line_bg3_one,y
    lda.b direction_or_pose_wanted
    rep #$20
    and.w #$000F
    asl a
    asl a
    clc
    adc.w #$1D27
    sta.w line_bg3_one+1,y
    sep #$20
    iny
    iny
    iny
    lda.b direction_or_pose_wanted
    clc
    adc.b #$10
    sta.b direction_or_pose_wanted
    lda.b field_scratch_word
    beq .L1
    bra FieldWaveLinesOne

; @routine FD:CCB2 FieldWaveLinesSkip
; WHAT IT DOES: Counts lines that do not wave, so that the wave goes on in step after them.
; HOW: Adds them to the count of lines given so far.
; WAITS: no.
; Entry: the number of lines. Exit: nothing.
    %at($FDCCB2, $FDCCB2)
FieldWaveLinesSkip:
    clc
    adc.b direction_or_pose_wanted
    sta.b direction_or_pose_wanted
    rts

; @routine FD:CCB8 FieldWaveLinesTwo
; WHAT IT DOES: Adds so many lines of the wave to the second set's table for background 3.
; HOW: As for the first set, with the second set's places.
; WAITS: no.
; Entry: the number of lines and the offset of the next entry. Exit: the offset after the
; entries written.
    %at($FDCCB8, $FDCCB8)
FieldWaveLinesTwo:
    cmp.b #$10
    bcs .L2
    sta.b field_scratch_word
    ora.b #$80
    sta.w line_bg3_two,y
    lda.b direction_or_pose_wanted
    rep #$20
    and.w #$000F
    asl a
    asl a
    clc
    adc.w #$1DA7
    sta.w line_bg3_two+1,y
    sep #$20
    iny
    iny
    iny
    lda.b direction_or_pose_wanted
    clc
    adc.b field_scratch_word
    sta.b direction_or_pose_wanted
.L1:
    rts
.L2:
    sec
    sbc.b #$10
    sta.b field_scratch_word
    lda.b #$90
    sta.w line_bg3_two,y
    lda.b direction_or_pose_wanted
    rep #$20
    and.w #$000F
    asl a
    asl a
    clc
    adc.w #$1DA7
    sta.w line_bg3_two+1,y
    sep #$20
    iny
    iny
    iny
    lda.b direction_or_pose_wanted
    clc
    adc.b #$10
    sta.b direction_or_pose_wanted
    lda.b field_scratch_word
    beq .L1
    bra FieldWaveLinesTwo

; @routine FD:CD0C FieldTopWindowLinesTwo
; WHAT IT DOES: Writes the second set of line tables for a picture with a dialogue window at the top.
; HOW: As for the first set, with the second set's places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDCD0C, $FDCD0C)
FieldTopWindowLinesTwo:
    lda.w dialogue_window_open_lines
    bne .L1
    brl FieldPlainLinesTwo
.L1:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$07
    sta.w line_maps_two
    ldx.w #$14F0
    stx.w line_maps_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_maps_two+3
    ldx.w #$14F0
    stx.w line_maps_two+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_maps_two+6
    ldx.w #$14F4
    stx.w line_maps_two+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_maps_two+9
    ldx.w #$14F0
    stx.w line_maps_two+10
    lda.b #$1E
    sta.w line_maps_two+12
    ldx.w #$14F0
    stx.w line_maps_two+13
    lda.b #$00
    sta.w line_maps_two+15
    lda.b #$07
    sta.w line_bg1_two
    ldx.w #$150C
    stx.w line_bg1_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg1_two+3
    ldx.w #$150C
    stx.w line_bg1_two+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg1_two+6
    ldx.w #$14F8
    stx.w line_bg1_two+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg1_two+9
    ldx.w #$150C
    stx.w line_bg1_two+10
    lda.b #$1E
    sta.w line_bg1_two+12
    ldx.w #$150C
    stx.w line_bg1_two+13
    lda.b #$00
    sta.w line_bg1_two+15
    jsr.w FieldBackground2LinesTwo
    lda.l bank0(bg3_waves)
    bne .L2
    lda.b #$07
    sta.w line_bg3_two
    ldx.w #$151C
    stx.w line_bg3_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg3_two+3
    ldx.w #$151C
    stx.w line_bg3_two+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_two+6
    ldx.w #$14FC
    stx.w line_bg3_two+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_bg3_two+9
    ldx.w #$151C
    stx.w line_bg3_two+10
    lda.b #$1E
    sta.w line_bg3_two+12
    ldx.w #$151C
    stx.w line_bg3_two+13
    lda.b #$00
    sta.w line_bg3_two+15
    bra .L3
.L2:
    jsr.w FieldWaveLinesStart
    lda.b #$07
    jsr.w FieldWaveLinesTwo
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    jsr.w FieldWaveLinesTwo
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_two,y
    rep #$20
    lda.w #$14FC
    sta.w line_bg3_two+1,y
    sep #$20
    iny
    iny
    iny
    lda.l bank0(dialogue_window_open_lines)
    asl a
    jsr.w FieldWaveLinesSkip
    lda.b #$82
    sec
    sbc.l bank0(dialogue_window_open_lines)
    jsr.w FieldWaveLinesTwo
    lda.b #$1E
    jsr.w FieldWaveLinesTwo
    lda.b #$00
    sta.w line_bg3_two,y
.L3:
    lda.b #$07
    sta.w line_layers_two
    ldx.w #$1520
    stx.w line_layers_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_two+3
    ldx.w #$1520
    stx.w line_layers_two+4
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L4
    bcc .L4
    lda.b #$0A
    bra .L5
.L4:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L5:
    sta.w line_layers_two+6
    ldx.w #$1528
    stx.w line_layers_two+7
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L6
    bcc .L6
    asl a
    sec
    sbc.b #$14
    bra .L7
.L6:
    lda.b #$02
.L7:
    sta.w line_layers_two+9
    ldx.w #$1524
    stx.w line_layers_two+10
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L8
    bcc .L8
    lda.b #$0A
    bra .L9
.L8:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L9:
    sta.w line_layers_two+12
    ldx.w #$1528
    stx.w line_layers_two+13
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_two+15
    ldx.w #$1520
    stx.w line_layers_two+16
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_layers_two+18
    ldx.w #$1520
    stx.w line_layers_two+19
    lda.b #$1E
    sta.w line_layers_two+21
    ldx.w #$1520
    stx.w line_layers_two+22
    lda.b #$00
    sta.w line_layers_two+24
    lda.b #$87
    sta.w line_window_two
    ldx.w #$1AC8
    stx.w line_window_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_two+3
    ldx.w #$1AD6
    stx.b field_scratch_word
    stx.w line_window_two+4
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_window_two+6
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    ldx.w #$1536
    stx.w line_window_two+7
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_two+9
    ldx.b field_scratch_word
    stx.w line_window_two+10
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.b #$47
    ora.b #$80
    sta.w line_window_two+12
    ldx.b field_scratch_word
    stx.w line_window_two+13
    lda.b #$00
    sta.w line_window_two+15
    lda.b #$07
    sta.w line_colour_two
    ldx.w #$152E
    stx.w line_colour_two+1
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_colour_two+3
    ldx.w #$152E
    stx.w line_colour_two+4
    lda.l bank0(dialogue_window_open_lines)
    asl a
    dec a
    ora.b #$80
    sta.w line_colour_two+6
    lda.b #$28
    sec
    sbc.l bank0(dialogue_window_open_lines)
    rep #$20
    and.w #$003F
    asl a
    clc
    adc.w #$1600
    sta.w line_colour_two+7
    sep #$20
    lda.b #$01
    sta.w line_colour_two+9
    ldx.w #$1532
    stx.w line_colour_two+10
    lda.b #$64
    sec
    sbc.l bank0(dialogue_window_open_lines)
    sta.w line_colour_two+12
    ldx.w #$152E
    stx.w line_colour_two+13
    lda.b #$1E
    sta.w line_colour_two+15
    ldx.w #$152E
    stx.w line_colour_two+16
    lda.b #$00
    sta.w line_colour_two+18
    jsr.w FieldWindowEdgeTwo
    jsr.w FieldLineScrollTwo
    plb
    rts

; @routine FD:CFCF FieldBottomWindowLinesOne
; WHAT IT DOES: Writes the first set of line tables for a picture with a dialogue window at the bottom.
; HOW: As with a window at the top, but 129 map lines come first, and backgrounds 1 and 3 have other scroll
; positions on the window's lines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDCFCF, $FDCFCF)
FieldBottomWindowLinesOne:
    lda.w dialogue_window_open_lines
    bne .L1
    brl FieldPlainLinesOne
.L1:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$64
    sta.w line_maps_one
    ldx.w #$14F0
    stx.w line_maps_one+1
    lda.b #$1D
    sta.w line_maps_one+3
    ldx.w #$14F0
    stx.w line_maps_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_maps_one+6
    ldx.w #$14F0
    stx.w line_maps_one+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_maps_one+9
    ldx.w #$14F4
    stx.w line_maps_one+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_maps_one+12
    ldx.w #$14F0
    stx.w line_maps_one+13
    lda.b #$00
    sta.w line_maps_one+15
    lda.b #$64
    sta.w line_bg1_one
    ldx.w #$1508
    stx.w line_bg1_one+1
    lda.b #$1D
    sta.w line_bg1_one+3
    ldx.w #$1508
    stx.w line_bg1_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_bg1_one+6
    ldx.w #$1508
    stx.w line_bg1_one+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg1_one+9
    ldx.w #$1500
    stx.w line_bg1_one+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_bg1_one+12
    ldx.w #$1508
    stx.w line_bg1_one+13
    lda.b #$00
    sta.w line_bg1_one+15
    jsr.w FieldBackground2LinesOne
    lda.l bank0(bg3_waves)
    bne .L2
    lda.b #$64
    sta.w line_bg3_one
    ldx.w #$1518
    stx.w line_bg3_one+1
    lda.b #$1D
    sta.w line_bg3_one+3
    ldx.w #$1518
    stx.w line_bg3_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_bg3_one+6
    ldx.w #$1518
    stx.w line_bg3_one+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_one+9
    ldx.w #$1504
    stx.w line_bg3_one+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_bg3_one+12
    ldx.w #$1518
    stx.w line_bg3_one+13
    lda.b #$00
    sta.w line_bg3_one+15
    bra .L3
.L2:
    jsr.w FieldWaveLinesStart
    lda.b #$58
    jsr.w FieldWaveLinesOne
    lda.b #$29
    jsr.w FieldWaveLinesOne
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    jsr.w FieldWaveLinesOne
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_one,y
    rep #$20
    lda.w #$1504
    sta.w line_bg3_one+1,y
    sep #$20
    iny
    iny
    iny
    lda.l bank0(dialogue_window_open_lines)
    asl a
    jsr.w FieldWaveLinesSkip
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    jsr.w FieldWaveLinesOne
    lda.b #$00
    sta.w line_bg3_one,y
.L3:
    lda.b #$64
    sta.w line_layers_one
    ldx.w #$1520
    stx.w line_layers_one+1
    lda.b #$1D
    sta.w line_layers_one+3
    ldx.w #$1520
    stx.w line_layers_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_layers_one+6
    ldx.w #$1520
    stx.w line_layers_one+7
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L4
    bcc .L4
    lda.b #$0A
    bra .L5
.L4:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L5:
    sta.w line_layers_one+9
    ldx.w #$1528
    stx.w line_layers_one+10
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L6
    bcc .L6
    asl a
    sec
    sbc.b #$14
    bra .L7
.L6:
    lda.b #$02
.L7:
    sta.w line_layers_one+12
    ldx.w #$1524
    stx.w line_layers_one+13
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L8
    bcc .L8
    lda.b #$0A
    bra .L9
.L8:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L9:
    sta.w line_layers_one+15
    ldx.w #$1528
    stx.w line_layers_one+16
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_layers_one+18
    ldx.w #$1520
    stx.w line_layers_one+19
    lda.b #$00
    sta.w line_layers_one+21
    lda.b #$E4
    sta.w line_window_one
    ldx.w #$17C8
    stx.w line_window_one+1
    lda.b #$9D
    sta.w line_window_one+3
    ldx.w #$1890
    stx.w line_window_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_one+6
    ldx.w #$18CA
    stx.w line_window_one+7
    stx.b field_scratch_word
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_window_one+9
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    ldx.w #$1534
    stx.w line_window_one+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    ora.b #$80
    sta.w line_window_one+12
    ldx.b field_scratch_word
    stx.w line_window_one+13
    lda.b #$00
    sta.w line_window_one+15
    lda.b #$64
    sta.w line_colour_one
    ldx.w #$152C
    stx.w line_colour_one+1
    lda.b #$1D
    sta.w line_colour_one+3
    ldx.w #$152C
    stx.w line_colour_one+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_colour_one+6
    ldx.w #$152C
    stx.w line_colour_one+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    dec a
    ora.b #$80
    sta.w line_colour_one+9
    lda.b #$28
    sec
    sbc.l bank0(dialogue_window_open_lines)
    rep #$20
    and.w #$003F
    asl a
    clc
    adc.w #$1538
    sta.w line_colour_one+10
    sep #$20
    lda.b #$01
    sta.w line_colour_one+12
    ldx.w #$1530
    stx.w line_colour_one+13
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_colour_one+15
    ldx.w #$152C
    stx.w line_colour_one+16
    lda.b #$00
    sta.w line_colour_one+18
    jsr.w FieldWindowEdgeOne
    jsr.w FieldLineScrollOne
    plb
    rts

; @routine FD:D27E FieldBottomWindowLinesTwo
; WHAT IT DOES: Writes the second set of line tables for a picture with a dialogue window at the bottom.
; HOW: As for the first set, with the second set's places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDD27E, $FDD27E)
FieldBottomWindowLinesTwo:
    lda.w dialogue_window_open_lines
    bne .L1
    brl FieldPlainLinesTwo
.L1:
    phb
    lda.b #$7F
    pha
    plb
    rep #$10
    lda.b #$64
    sta.w line_maps_two
    ldx.w #$14F0
    stx.w line_maps_two+1
    lda.b #$1D
    sta.w line_maps_two+3
    ldx.w #$14F0
    stx.w line_maps_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_maps_two+6
    ldx.w #$14F0
    stx.w line_maps_two+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_maps_two+9
    ldx.w #$14F4
    stx.w line_maps_two+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_maps_two+12
    ldx.w #$14F0
    stx.w line_maps_two+13
    lda.b #$00
    sta.w line_maps_two+15
    lda.b #$64
    sta.w line_bg1_two
    ldx.w #$150C
    stx.w line_bg1_two+1
    lda.b #$1D
    sta.w line_bg1_two+3
    ldx.w #$150C
    stx.w line_bg1_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_bg1_two+6
    ldx.w #$150C
    stx.w line_bg1_two+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg1_two+9
    ldx.w #$1500
    stx.w line_bg1_two+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_bg1_two+12
    ldx.w #$150C
    stx.w line_bg1_two+13
    lda.b #$00
    sta.w line_bg1_two+15
    jsr.w FieldBackground2LinesTwo
    lda.l bank0(bg3_waves)
    bne .L2
    lda.b #$64
    sta.w line_bg3_two
    ldx.w #$151C
    stx.w line_bg3_two+1
    lda.b #$1D
    sta.w line_bg3_two+3
    ldx.w #$151C
    stx.w line_bg3_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_bg3_two+6
    ldx.w #$151C
    stx.w line_bg3_two+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_two+9
    ldx.w #$1504
    stx.w line_bg3_two+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_bg3_two+12
    ldx.w #$151C
    stx.w line_bg3_two+13
    lda.b #$00
    sta.w line_bg3_two+15
    bra .L3
.L2:
    jsr.w FieldWaveLinesStart
    lda.b #$58
    jsr.w FieldWaveLinesTwo
    lda.b #$29
    jsr.w FieldWaveLinesTwo
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    jsr.w FieldWaveLinesTwo
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_bg3_two,y
    rep #$20
    lda.w #$1504
    sta.w line_bg3_two+1,y
    sep #$20
    iny
    iny
    iny
    lda.l bank0(dialogue_window_open_lines)
    asl a
    jsr.w FieldWaveLinesSkip
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    jsr.w FieldWaveLinesTwo
    lda.b #$00
    sta.w line_bg3_two,y
.L3:
    lda.b #$64
    sta.w line_layers_two
    ldx.w #$1520
    stx.w line_layers_two+1
    lda.b #$1D
    sta.w line_layers_two+3
    ldx.w #$1520
    stx.w line_layers_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_layers_two+6
    ldx.w #$1520
    stx.w line_layers_two+7
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L4
    bcc .L4
    lda.b #$0A
    bra .L5
.L4:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L5:
    sta.w line_layers_two+9
    ldx.w #$1528
    stx.w line_layers_two+10
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L6
    bcc .L6
    asl a
    sec
    sbc.b #$14
    bra .L7
.L6:
    lda.b #$02
.L7:
    sta.w line_layers_two+12
    ldx.w #$1524
    stx.w line_layers_two+13
    lda.l bank0(dialogue_window_open_lines)
    cmp.b #$0A
    beq .L8
    bcc .L8
    lda.b #$0A
    bra .L9
.L8:
    lda.l bank0(dialogue_window_open_lines)
    dec a
.L9:
    sta.w line_layers_two+15
    ldx.w #$1528
    stx.w line_layers_two+16
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_layers_two+18
    ldx.w #$1520
    stx.w line_layers_two+19
    lda.b #$00
    sta.w line_layers_two+21
    lda.b #$E4
    sta.w line_window_two
    ldx.w #$1AC8
    stx.w line_window_two+1
    lda.b #$9D
    sta.w line_window_two+3
    ldx.w #$1B90
    stx.w line_window_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.b field_scratch_count
    ora.b #$80
    sta.w line_window_two+6
    ldx.w #$1BCA
    stx.w line_window_two+7
    stx.b field_scratch_word
    lda.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    lda.l bank0(dialogue_window_open_lines)
    asl a
    sta.w line_window_two+9
    rep #$20
    and.w #$00FF
    asl a
    clc
    adc.b field_scratch_word
    sta.b field_scratch_word
    sep #$20
    ldx.w #$1536
    stx.w line_window_two+10
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    ora.b #$80
    sta.w line_window_two+12
    ldx.b field_scratch_word
    stx.w line_window_two+13
    lda.b #$00
    sta.w line_window_two+15
    lda.b #$64
    sta.w line_colour_two
    ldx.w #$152E
    stx.w line_colour_two+1
    lda.b #$1D
    sta.w line_colour_two+3
    ldx.w #$152E
    stx.w line_colour_two+4
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    inc a
    sta.w line_colour_two+6
    ldx.w #$152E
    stx.w line_colour_two+7
    lda.l bank0(dialogue_window_open_lines)
    asl a
    dec a
    ora.b #$80
    sta.w line_colour_two+9
    lda.b #$28
    sec
    sbc.l bank0(dialogue_window_open_lines)
    rep #$20
    and.w #$003F
    asl a
    clc
    adc.w #$1600
    sta.w line_colour_two+10
    sep #$20
    lda.b #$01
    sta.w line_colour_two+12
    ldx.w #$1532
    stx.w line_colour_two+13
    lda.b #$29
    sec
    sbc.l bank0(dialogue_window_open_lines)
    dec a
    sta.w line_colour_two+15
    ldx.w #$152E
    stx.w line_colour_two+16
    lda.b #$00
    sta.w line_colour_two+18
    jsr.w FieldWindowEdgeTwo
    jsr.w FieldLineScrollTwo
    plb
    rts

; The jump table of FieldBuildLineTables.
    %at($FDC2DF, $FDC2DF)
FieldLineTablesOne:
    dw lo16(FieldPlainLinesOne)
    dw lo16(FieldTopWindowLinesOne)
    dw lo16(FieldBottomWindowLinesOne)

; The jump table of FieldBuildLineTables.
    %at($FDC2E5, $FDC2E5)
FieldLineTablesTwo:
    dw lo16(FieldPlainLinesTwo)
    dw lo16(FieldTopWindowLinesTwo)
    dw lo16(FieldBottomWindowLinesTwo)
