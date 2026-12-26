; Rectangles in the menus' tile maps: finding, filling, copying, swapping and colouring them, and a
; character's face.

; @routine C2:EC38 MenuFaceShow
; WHAT IT DOES: Puts a character's face into the tile map, six by six tiles, and its colours into the
; palettes.
; HOW: A table gives each character's first tile, another the place of the 32 bytes of colours in the bank of
; the menus' data. The tiles are numbered along the rows. The palette is the one the caller's tile
; attributes name.
; WAITS: no.
; Entry: the character's number; the place in the tile map; the high byte of a tile word in the second work
; byte. Exit: the palettes are marked as changed.
    %at($C2EC38, $C2ED6A)
MenuFaceShow:
    php
    sep #$30
    ldx.w face_character
    lda.l face_first_tiles,x
    sta.b menu_work
    ldy.b #$06
    rep #$30
    ldx.b tile_map_place
.L1:
    lda.b menu_work
    sta.w menu_work,x
    inc a
    sta.w menu_work+2,x
    inc a
    sta.w menu_work+4,x
    inc a
    sta.w menu_work+6,x
    inc a
    sta.w menu_work+8,x
    inc a
    sta.w menu_work+10,x
    inc a
    sta.b menu_work
    txa
    clc
    adc.w #$0040
    tax
    dey
    bne .L1
    lda.w face_character
    and.w #$0007
    asl a
    tax
    lda.l face_colours,x
    tax
    lda.b menu_work+1
    and.w #$001C
    asl a
    asl a
    asl a
    adc.w #$9480
    tay
    lda.w #$001F
    mvn $7E,$FF
    inc.w palettes_changed
    plp
    rts

; @routine C2:EC93 MenuTextRowsColour
; WHAT IT DOES: Gives a rectangle of tiles another palette, priority and mirroring.
; HOW: One row at a time; the place in the tile map is moved down with it.
; WAITS: no.
; Entry: shape has the row's length in the low byte and the new high bits of the tile words in the high
; byte; rows how many. The place in the tile map. Exit: the place is just below the rectangle.
    %at($C2EC93, $C2EDC5)
MenuTextRowsColour:
    php
    rep #$30
    pha
.L1:
    lda.b 1,s
    phx
    jsr.w MenuTextRowColour
    plx
    lda.b tile_map_place
    clc
    adc.w #$0040
    sta.b tile_map_place
    dex
    bne .L1
    pla
    plp
    rts

; @routine C2:ECAC MenuTextLineAttributes
; WHAT IT DOES: Sets the attribute byte of all the tiles of a line of text, which is two rows of tiles high.
; HOW: Writes the high byte of each tile word in both rows, whatever stood there.
; WAITS: no.
; Entry: the length in the low byte, the attributes in the high byte; the place in the tile map.
; Exit: nothing.
    %at($C2ECAC, $C2EDDE)
MenuTextLineAttributes:
    php
    sep #$30
    tay
    rep #$10
    xba
    ldx.b tile_map_place
.L1:
    sta.w menu_work+1,x
    sta.w row_below_or_product_middle+1,x
    inx
    inx
    dey
    bne .L1
    plp
    rts

; @routine C2:ECC2 MenuTextRowColour
; WHAT IT DOES: Gives a row of tiles another palette, priority and mirroring.
; HOW: Keeps the low four bits of each attribute byte, which are part of the tile's number and palette, and
; puts the new bits over the rest.
; WAITS: no.
; Entry: the row's length; the new bits, which the original finds on its caller's stack; the place in the
; tile map. Exit: nothing.
    %at($C2ECC2, $C2EDF4)
MenuTextRowColour:
    php
    sep #$30
    tay
    rep #$10
    ldx.b tile_map_place
.L1:
    lda.w menu_work+1,x
    and.b #$0F
    ora.b 7,s
    sta.w menu_work+1,x
    inx
    inx
    dey
    bne .L1
    plp
    rts

; @routine C2:ED77 MenuCommandFill
; WHAT IT DOES: Window command 0: fills a stretch of the tile map with one tile.
; HOW: Writes the word once and has a block move copy it on over itself.
; WAITS: no.
; Entry: the command's record: the length in bytes, then the tile word; the place in the tile map.
; Exit: the word is also noted as the present text attributes.
    %at($C2ED77, $C2EEA9)
MenuCommandFill:
    php
    rep #$20
    ldx.b tile_map_place
    lda.b window_command+2
    sta.b text_tile
    sta.w menu_work,x
    txy
    iny
    iny
    lda.b window_command
    dec a
    dec a
    dec a
    mvn $7E,$7E
    plp
    rts

; @routine C2:ED90 MenuTilePlace
; WHAT IT DOES: Works out where in the tile map a column and row lie.
; HOW: Row times 64 and column times 2, added to the map's own place.
; WAITS: no.
; Entry: the column (5 bits) and row in the command's record. Exit: the address.
    %at($C2ED90, $C2EEC2)
MenuTilePlace:
    php
    rep #$20
    lda.b window_command+2
    and.w #$FF00
    lsr a
    lsr a
    sta.b block_place
    lda.b window_command+2
    and.w #$001F
    asl a
    ora.b block_place
    adc.b tile_map_place
    sta.b block_place
    plp
    rts

; @routine C2:EF05 MenuCommandCopy
; WHAT IT DOES: Window command 2: copies a rectangle of tiles to another place in the tile map.
; HOW: Works out both places and copies row by row.
; WAITS: no.
; Entry: the record: column and row to copy from, column and row to copy to, width and height in tiles.
; Exit: nothing.
    %at($C2EF05, $C2F037)
MenuCommandCopy:
    php
    rep #$30
    lda.b window_command+5
    and.w #$00FF
    sta.b block_height
    lda.b window_command+4
    and.w #$00FF
    asl a
    dec a
    sta.b block_width
    jsr.w MenuTilePlace
    lda.b block_place
    sta.b second_block_place
    lda.b window_command
    sta.b window_command+2
    jsr.w MenuTilePlace
    jsr.w MenuTileRowsCopy
    plp
    rts

; @routine C2:EF2B MenuTileRowsCopy
; WHAT IT DOES: Copies rows of tiles from one place in the tile map to another.
; HOW: A block move a row; both places go down a row each time.
; WAITS: no.
; Entry: the two places, the bytes of a row less one, the number of rows. Exit: both places are below the
; rectangles and the number of rows is 0.
    %at($C2EF2B, $C2F05D)
MenuTileRowsCopy:
    ldx.b block_place
    ldy.b second_block_place
    lda.b block_width
    mvn $7E,$7E
    lda.b second_block_place
    clc
    adc.w #$0040
    sta.b second_block_place
    lda.b block_place
    adc.w #$0040
    sta.b block_place
    dec.b block_height
    bne MenuTileRowsCopy
    rts

; @routine C2:F378 MenuCommandSwap
; WHAT IT DOES: Window command 16: two rectangles of tiles change places.
; HOW: Tile by tile, row by row.
; WAITS: no.
; Entry: the record: column and row of the one, column and row of the other, width and height in tiles.
; Exit: nothing.
    %at($C2F378, $C2F4C2)
MenuCommandSwap:
    php
    rep #$30
    jsr.w MenuTilePlace
    lda.b block_place
    sta.b second_block_place
    lda.b window_command
    sta.b window_command+2
    jsr.w MenuTilePlace
    lda.b window_command+4
    and.w #$001F
    sta.b block_width
    lda.b window_command+5
    and.w #$003F
    sta.b block_height
.L1:
    ldx.b block_place
    ldy.b second_block_place
    lda.b block_width
    sta.b menu_work
.L2:
    lda.w menu_work,x
    pha
    lda.w menu_work,y
    sta.w menu_work,x
    pla
    sta.w menu_work,y
    inx
    inx
    iny
    iny
    dec.b menu_work
    bne .L2
    lda.b block_place
    clc
    adc.w #$0040
    sta.b block_place
    lda.b second_block_place
    adc.w #$0040
    sta.b second_block_place
    dec.b block_height
    bne .L1
    plp
    rts
