; Tiles, colours and line tables that the menus make for themselves out of smaller parts.

; @routine FF:F548 ShopNumberTiles
; WHAT IT DOES: Makes tiles with whole small numbers in them for the shop: one tile for each number from 0 to
; 99, and beside them one for the hundreds.
; HOW: The digits are five dots wide, so the ones fill the tile's right side, the tens are moved left by five
; and what does not fit of them goes into the tile before. First the ten ones are laid out and copied on for
; every ten, then the tens are put over them. The second set has a blank, a 1 and a 2 for the hundreds beside
; the upper bits of each ten; its very first tile is wiped. A tile has 16 bytes of picture and 16 left as
; they are.
; WAITS: no.
; Entry: nothing. Exit: the tiles are in work RAM.
    %at($FFF548, $FFED7C)
ShopNumberTiles:
    php
    rep #$30
    ldx.w #ver($CAFC,$C996)
    ldy.w #$B000
.L1:
    lda.w #$000F
    mvn $7E,$FF
    tya
    clc
    adc.w #$0010
    tay
    cpx.w #ver($CB9C,$CA36)
    bcc .L1
    ldx.w #$B000
    ldy.w #$B140
    lda.w #$0C7F
    mvn $7E,$7E
    ldy.b menu_zero
    stz.b menu_work
    sep #$20
.L2:
    lda.b #$0A
    sta.b menu_work+7
.L3:
    lda.b #$10
    sta.b menu_work+6
    ldx.b menu_work
.L4:
    lda.l small_digits,x
    asl a
    asl a
    asl a
    asl a
    asl a
    ora.w help_number_tiles,y
    sta.w help_number_tiles,y
    inx
    iny
    dec.b menu_work+6
    bne .L4
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    sep #$20
    dec.b menu_work+7
    bne .L3
    lda.b menu_work
    clc
    adc.b #$10
    sta.b menu_work
    cmp.b #$A0
    bcc .L2
    rep #$30
    stz.w menu_work_block
    ldx.w #$9890
    ldy.w #$9892
    lda.w #$000D
    mvn $7E,$7E
    ldx.w #ver($CB0C,$C9A6)
    ldy.w #$98A0
    lda.w #$001F
    mvn $7E,$FF
    ldy.b menu_zero
    stz.b menu_work
.L5:
    ldx.b menu_zero
.L6:
    sep #$20
    lda.b #$10
    sta.b menu_work+2
    lda.b menu_work
    sta.b menu_work+6
.L7:
    lda.l small_digits,x
    sta.b menu_work+4
    phx
    ldx.b menu_work+6
    lda.w menu_work_block,x
    plx
    asl.b menu_work+4
    asl.b menu_work+4
    asl.b menu_work+4
    asl.b menu_work+4
    rol a
    asl.b menu_work+4
    rol a
    sta.w hundreds_tiles,y
    inc.b menu_work+6
    inx
    iny
    dec.b menu_work+2
    bne .L7
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    cpx.w #$00A0
    bcc .L6
    lda.b menu_work
    clc
    adc.w #$0010
    sta.b menu_work
    cmp.w #$0030
    bcc .L5
    stz.w hundreds_tiles
    ldx.w #$BDC0
    ldy.w #$BDC2
    lda.w #$000D
    mvn $7E,$7E
    plp
    rtl

; @routine FF:F628 ShopFigureColours
; WHAT IT DOES: Loads the colours of a character's figure into a palette, as they are or half as bright: in
; the shop those who cannot use an item stand in the dark.
; HOW: Each character has a palette of the same number. Twelve colours come from the figures' data. Half
; brightness is a shift that keeps the three parts of a colour apart; it loses the highest bit but one of
; each.
; WAITS: no.
; Entry: the character (0 to 7) in the first work byte, in the fourth not 0 for the dark ones. Exit: X as it
; was; the palettes are marked as changed.
    %at($FFF628, $FFEE5C)
ShopFigureColours:
    phx
    php
    rep #$30
    inc.w palettes_changed
    lda.b menu_work
    xba
    and.w #$0700
    lsr a
    lsr a
    lsr a
    adc.w #$95A2
    tay
    lda.b menu_work
    and.w #$0007
    asl a
    adc.l figure_colours_list
    tax
    lda.l pose_data,x
    tax
    lda.b menu_work+2
    and.w #$FF00
    bne .L1
    lda.w #$0017
    mvn $7E,$E4
    plp
    plx
    rtl
.L1:
    lda.w #$000C
    sta.b menu_work
.L2:
    lda.l pose_data,x
    lsr a
    and.w #$3DEF
    sta.w menu_work,y
    inx
    inx
    iny
    iny
    dec.b menu_work
    bne .L2
    plp
    plx
    rtl

; @routine FF:F677 MenuExchangeBackground
; WHAT IT DOES: Makes the picture behind the party exchange screen: its tiles, its tile map and its colours.
; HOW: The tiles are packed and are unpacked to work RAM. The map is made of six bands two rows of 16 tiles
; high; a table gives each band's first tile, the others follow by number, and each half row is copied beside
; itself. The pattern is then copied on down the map. Two short lists of colours and tables come from the
; menus' data.
; WAITS: no.
; Entry: nothing. Exit: the waves begin at their start.
    %at($FFF677, $FFEEAB)
MenuExchangeBackground:
    php
    lda.b #$FF
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    rep #$30
    lda.w #ver($E8DC,$E110)
    sta.w unpack_source
    lda.w #$B000
    sta.w unpack_target
    jsl SystemUnpackDataEntry
    lda.w #$01FF
    sta.w layer_3_scroll_down
    stz.b menu_work
    lda.w #$4E00
    sta.b menu_work+2
    lda.w #$0006
    sta.b menu_work+4
.L1:
    ldx.b menu_work
    lda.l save_band_tiles,x
    ldx.w #$0010
    ldy.b menu_work+2
.L2:
    sta.w menu_work,y
    inc a
    iny
    iny
    dex
    bne .L2
    ldx.b menu_work+2
    lda.w #$001F
    mvn $7E,$7E
    sty.b menu_work+2
    inc.b menu_work
    inc.b menu_work
    dec.b menu_work+4
    bne .L1
    ldx.w #$4E00
    ldy.w #$4F80
    lda.w #$067F
    mvn $7E,$7E
    ldx.w #ver($F706,$EF3A)
    ldy.w #$94B0
    lda.w #$000F
    mvn $7E,$FF
    ldx.w #ver($F6FE,$EF32)
    ldy.w #$9100
    lda.w #$0007
    mvn $7E,$FF
    plp
    rtl

; @routine FF:F716 MenuExchangeWaves
; WHAT IT DOES: Moves the picture behind the party exchange screen on: it drifts and waves from line to line.
; HOW: Counts two bytes up every turn; every fourth turn the whole picture drifts one dot both ways and the
; wave is taken back by two. Sixteen words of a sine table, every second one from the present place on, are
; added to the drift.
; WAITS: no.
; Entry: nothing. Exit: the place in the sine table after the last word taken.
    %at($FFF716, $FFEF4A)
MenuExchangeWaves:
    php
    sep #$20
    inc.w save_wave_place
    inc.w save_wave_turns
    lda.w save_wave_turns
    and.b #$03
    bne .L1
    inc.w save_drift
    dec.w layer_3_scroll_down
    dec.w save_wave_place
    dec.w save_wave_place
.L1:
    rep #$30
    lda.w save_drift
    sta.b menu_work
    lda.w save_wave_place
    asl a
    and.w #$003E
    tax
    ldy.b menu_zero
.L2:
    lda.l save_wave_table,x
    adc.b menu_work
    sta.w save_wave_lines,y
    inx
    inx
    inx
    inx
    iny
    iny
    cpy.w #$0020
    bcc .L2
    plp
    rtl

; @routine FF:F7D9 MenuBarTiles
; WHAT IT DOES: Gets the ten tiles of the bars ready that show how full something is.
; HOW: Each picture has two of the four bit planes. For each row of dots the third plane is made of both of
; them together; the fourth is left as it is.
; WAITS: no.
; Entry: nothing. Exit: the tiles are in work RAM.
    %at($FFF7D9, $FFF00D)
MenuBarTiles:
    php
    rep #$30
    ldx.w #$9390
    lda.w #$8E80
    sta.b menu_work
.L1:
    ldy.b menu_work
    lda.w #$000F
    mvn $7E,$FF
    sep #$20
    lda.b #$08
    sta.b menu_work+2
    ldy.b menu_work
.L2:
    lda.w menu_work,y
    ora.w menu_work+1,y
    sta.w menu_work_plane_3,y
    iny
    iny
    dec.b menu_work+2
    bne .L2
    rep #$21
    lda.b menu_work
    adc.w #$0020
    sta.b menu_work
    cpx.w #$9430
    bcc .L1
    plp
    rtl

; @routine FF:FC04 MenuNameLineTable
; WHAT IT DOES: Makes the table that shades the screen where a name is entered from line to line: a bar that
; is bright at the top and dark at the bottom.
; HOW: 96 lines as they are, then sixteen steps of three single lines each. Two registers of the colour sums
; get a byte each: light added, 8 falling to 1, then light taken away, 0 rising to 7. The transfer's own
; address register is set too.
; WAITS: no.
; Entry: nothing. Exit: the table is in work RAM and the second transfer channel points at it.
    %at($FFFC04, $FFF438)
MenuNameLineTable:
    php
    rep #$30
    lda.w #$6E00
    sta.l A1T1L
    ldx.w #$0060
    stx.w shop_prices_or_name_lines
    lda.w #$00E0
    sta.w shop_prices_or_name_lines+2
    stz.w shop_prices_or_name_lines+147
    sep #$30
    stz.b menu_work+2
    lda.b #$02
    sta.b menu_work
    ldy.b #$03
.L1:
    lda.b #$03
    sta.b menu_work+1
.L2:
    lda.b #$01
    sta.w shop_prices_or_name_lines,y
    iny
    lda.b menu_work
    sta.w shop_prices_or_name_lines,y
    iny
    ldx.b menu_work+2
    lda.l name_screen_light,x
    sta.w shop_prices_or_name_lines,y
    iny
    dec.b menu_work+1
    bne .L2
    inc.b menu_work+2
    lda.b menu_work+2
    cmp.b #$08
    bcc .L3
    ldx.b #$82
    stx.b menu_work
.L3:
    cmp.b #$10
    bcc .L1
    plp
    rtl
