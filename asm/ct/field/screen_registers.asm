; The field's picture registers, the values its line tables hand out, and the channels that carry them.

; @routine FD:C0D7 FieldSetScreenRegisters
; WHAT IT DOES: Sets up the picture for the field: the screen mode, where each background finds its tiles
; and its map, no scrolling, and which layers mix.
; HOW: Mode 1 with background 3 in front. The first two backgrounds share one set of tiles, the third has
; its own. Every background's map is two screens wide. Backgrounds 1 and 2 and the sprites are on the main
; screen, and the fixed colour is black.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC0D7, $FDC0D7)
FieldSetScreenRegisters:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.b #$09
    sta.b BGMODE
    lda.b #$11
    sta.b BG12NBA
    lda.b #$05
    sta.b BG34NBA
    lda.b #$69
    sta.b BG1SC
    lda.b #$71
    sta.b BG2SC
    lda.b #$79
    sta.b BG3SC
    lda.b #$00
    sta.b OBSEL
    sta.b SETINI
    sta.b BG1HOFS
    sta.b BG1HOFS
    sta.b BG1VOFS
    sta.b BG1VOFS
    sta.b BG2HOFS
    sta.b BG2HOFS
    sta.b BG2VOFS
    sta.b BG2VOFS
    sta.b BG3HOFS
    sta.b BG3HOFS
    sta.b BG3VOFS
    sta.b BG3VOFS
    lda.b #$13
    sta.b TM
    lda.b #$02
    sta.b CGWSEL
    lda.b #$E0
    sta.b COLDATA
    pld
    rtl

; @routine FD:C124 FieldSetLineValues
; WHAT IT DOES: Writes the values the field's line tables point at: what the picture registers hold on the
; lines of the map, and what they hold on the lines of the dialogue window.
; HOW: For the map lines, each background's map address with its size bits, and the layers the map asked
; for. For the window's lines, maps and scroll positions that put the window's frame in place, one pair for
; a window at the top and one for a window at the bottom, and backgrounds 1 and 3 alone on the main screen.
; The window's first and last lines show background 1 alone. Closes the dialogue window and works out the
; shades of its background.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC124, $FDC124)
FieldSetLineValues:
    phb
    lda.b #$7F
    pha
    plb
    lda.l bank0(bg1_map_page)
    ora.l bank0(bg1_map_size)
    sta.w lines_map_addresses
    lda.l bank0(bg2_map_page)
    ora.l bank0(bg2_map_size)
    sta.w lines_map_addresses+1
    lda.l bank0(bg3_map_page)
    ora.l bank0(bg3_map_size)
    sta.w lines_map_addresses+2
    lda.b #$00
    sta.w lines_map_addresses+3
    lda.b #$1C
    sta.w lines_dialogue_addresses
    lda.l bank0(bg2_map_page)
    ora.b #$01
    sta.w lines_dialogue_addresses+1
    lda.b #$1C
    sta.w lines_dialogue_addresses+2
    lda.b #$00
    sta.l lines_dialogue_addresses+3
    rep #$20
    lda.w #$0000
    sta.w top_dialogue_bg1_scroll
    lda.w #$0037
    sta.w top_dialogue_bg1_scroll+2
    lda.w #$0000
    sta.w top_dialogue_bg3_scroll
    lda.w #$FFF1
    sta.w top_dialogue_bg3_scroll+2
    lda.w #$0000
    sta.w bottom_dialogue_bg1_scroll
    lda.w #$FFBC
    sta.w bottom_dialogue_bg1_scroll+2
    lda.w #$0000
    sta.w bottom_dialogue_bg3_scroll
    lda.w #$FF76
    sta.w bottom_dialogue_bg3_scroll+2
    lda.w #$FF00
    sta.w lines_whole_window_one
    sta.w lines_whole_window_two
    sep #$20
    lda.b #$E0
    sta.w lines_no_colour_one+1
    sta.w lines_no_colour_two+1
    lda.l bank0(map_main_layers)
    sta.w lines_map_layers
    lda.l bank0(map_sub_layers)
    sta.w lines_map_layers+1
    lda.b #$00
    sta.w lines_map_layers+2
    sta.w lines_map_layers+3
    lda.b #$05
    sta.w lines_dialogue_layers
    lda.b #$00
    sta.w lines_dialogue_layers+1
    lda.b #$00
    sta.w lines_dialogue_layers+2
    sta.w lines_dialogue_layers+3
    lda.b #$01
    sta.w lines_dialogue_edge_layers
    lda.b #$00
    sta.w lines_dialogue_edge_layers+1
    lda.b #$00
    sta.w lines_dialogue_edge_layers+2
    sta.w lines_dialogue_edge_layers+3
    stz.b dialogue_window_open_lines
    jsr.w FieldMakeDialogueShades
    plb
    rtl

; @routine FD:C1EE FieldSetLineChannels
; WHAT IT DOES: Points the eight channels that write registers line by line at the field's eight line
; tables: the maps' addresses, the scroll positions of the three backgrounds, the layers, the first window,
; the colour mixing and one edge of the second window.
; HOW: Each channel reads through pointers in work RAM. The last channel writes the left edge of the second
; window in one frame and the right edge in another, by the lowest bit of a counter. There are two sets of
; tables; the low 4 bits of the picture state say which one is shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDC1EE, $FDC1EE)
FieldSetLineChannels:
    phd
    rep #$20
    lda.w #$4300
    tcd
    sep #$20
    lda.b #$44
    sta.b DMAP0
    lda.b #$43
    sta.b DMAP1
    lda.b #$43
    sta.b DMAP2
    lda.b #$43
    sta.b DMAP3
    lda.b #$44
    sta.b DMAP4
    lda.b #$41
    sta.b DMAP5
    lda.b #$41
    sta.b DMAP6
    lda.b #$40
    sta.b DMAP7
    lda.b #$07
    sta.b BBAD0
    lda.b #$0D
    sta.b BBAD1
    lda.b #$0F
    sta.b BBAD2
    lda.b #$11
    sta.b BBAD3
    lda.b #$2C
    sta.b BBAD4
    lda.b #$26
    sta.b BBAD5
    lda.b #$31
    sta.b BBAD6
    lda.w window_shape_step
    bit.b #$01
    bne .L1
    lda.b #$28
    bra .L2
.L1:
    lda.b #$29
.L2:
    sta.b BBAD7
    lda.b #$7F
    sta.b A1B0
    sta.b A1B1
    sta.b A1B2
    sta.b A1B3
    sta.b A1B4
    sta.b A1B5
    sta.b A1B6
    sta.b A1B7
    sta.b DASB0
    sta.b DASB1
    sta.b DASB2
    sta.b DASB3
    sta.b DASB4
    sta.b DASB5
    sta.b DASB6
    sta.b DASB7
    lda.w line_table_state
    and.b #$0F
    beq .L3
    bra .L4
.L3:
    ldx.w #$0F80
    stx.b A1T0L
    ldx.w #$0FD7
    stx.b A1T1L
    ldx.w #$102E
    stx.b A1T2L
    ldx.w #$1085
    stx.b A1T3L
    ldx.w #$10DC
    stx.b A1T4L
    ldx.w #$1133
    stx.b A1T5L
    ldx.w #$118A
    stx.b A1T6L
    ldx.w #$11E1
    stx.b A1T7L
    pld
    rtl
.L4:
    ldx.w #$1238
    stx.b A1T0L
    ldx.w #$128F
    stx.b A1T1L
    ldx.w #$12E6
    stx.b A1T2L
    ldx.w #$133D
    stx.b A1T3L
    ldx.w #$1394
    stx.b A1T4L
    ldx.w #$13EB
    stx.b A1T5L
    ldx.w #$1442
    stx.b A1T6L
    ldx.w #$1499
    stx.b A1T7L
    pld
    rtl
