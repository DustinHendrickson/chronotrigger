; Drawing rows and columns of the map: from the numbers of the map's 16-dot tiles to the four 8-dot tiles
; each is made of, written through the work RAM port to where it was pointed before. A row or column is
; asked for in 8-dot units, so it may start with half a tile. The maps of the three layers lie side by side
; in one block of 64 rows of 256 bytes; the last 64 bytes of each row hold a ninth bit for the numbers of
; layers 1 and 2.

; @routine C0:7612 MapDrawLayer1Row
; WHAT IT DOES: Draws a row of layer 1, one 8-dot row high.
; HOW: Takes the upper or the lower halves of the tiles along the map's row, which goes on at its other
; end. A row that starts in the middle of a tile begins with that tile's right half, which counts as one of
; the tiles asked for, and ends with half a tile more; that one too is a right half, where the left would
; belong, but it lies past what is sent to the screen.
; WAITS: no.
; Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C07612, $C07612)
MapDrawLayer1Row:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L8
.L1:
    lsr a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L4
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+2,x
    sta.w WMDATA
    lda.l layer_tiles+3,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L3
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    rts
.L4:
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    dec.b strip_tiles_or_ground_heights
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L5:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+2,x
    sta.w WMDATA
    lda.l layer_tiles+3,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L6
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L5
.L6:
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
.L7:
    rts
.L8:
    lsr a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L10
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L9:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L7
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L9
.L10:
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    dec.b strip_tiles_or_ground_heights
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L11:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L12
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L11
.L12:
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rts

; @routine C0:77E4 MapDrawLayer1Column
; WHAT IT DOES: Draws a column of layer 1, one 8-dot column wide.
; HOW: Takes the left or the right halves of the tiles down the map's column, which goes on at its other
; end. A column that starts in the middle of a tile begins with that tile's lower half, on top of the count
; asked for.
; WAITS: no.
; Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C077E4, $C077E4)
MapDrawLayer1Column:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L6
.L1:
    lsr a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L3
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+4,x
    sta.w WMDATA
    lda.l layer_tiles+5,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
.L4:
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L4
.L5:
    rts
.L6:
    lsr a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L7
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L2
.L7:
    lsr a
    and.b layer1_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    and.b #$01
    xba
    lda.l layer1_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer1_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L4

; @routine C0:79CF MapDrawLayer2Row
; WHAT IT DOES: Draws a row of layer 2, one 8-dot row high.
; HOW: As for layer 1, with layer 2's part of the map, its own size and the second of the added bits; the
; tiles are the same ones.
; WAITS: no.
; Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C079CF, $C079CF)
MapDrawLayer2Row:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L8
.L1:
    lsr a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L4
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+2,x
    sta.w WMDATA
    lda.l layer_tiles+3,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L3
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    rts
.L4:
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    dec.b strip_tiles_or_ground_heights
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L5:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+2,x
    sta.w WMDATA
    lda.l layer_tiles+3,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L6
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L5
.L6:
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
.L7:
    rts
.L8:
    lsr a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L10
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L9:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L7
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L9
.L10:
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    dec.b strip_tiles_or_ground_heights
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L11:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L12
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L11
.L12:
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rts

; @routine C0:7BA9 MapDrawLayer2Column
; WHAT IT DOES: Draws a column of layer 2, one 8-dot column wide.
; HOW: As for layer 1, with layer 2's part of the map, its own size and the second of the added bits; the
; tiles are the same ones.
; WAITS: no.
; Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C07BA9, $C07BA9)
MapDrawLayer2Column:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L6
.L1:
    lsr a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L3
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+4,x
    sta.w WMDATA
    lda.l layer_tiles+5,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
.L4:
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer_tiles+6,x
    sta.w WMDATA
    lda.l layer_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L4
.L5:
    rts
.L6:
    lsr a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L7
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L2
.L7:
    lsr a
    and.b layer2_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer_map_extra_bits,x
    lsr a
    and.b #$01
    xba
    lda.l layer2_map,x
    rep #$20
    asl a
    asl a
    asl a
    tax
    lda.l layer_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer2_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L4

; @routine C0:7D66 MapDrawLayer3Row
; WHAT IT DOES: Draws a row of layer 3, one 8-dot row high.
; HOW: Layer 3 has tiles of its own, at most 256. A row that starts in the middle of a tile begins with
; that tile's right half on top of the count asked for, and nothing is added at its end.
; WAITS: no.
; Entry: the first column, the row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C07D66, $C07D66)
MapDrawLayer3Row:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L5
.L1:
    lsr a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L3
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer3_tiles+2,x
    sta.w WMDATA
    lda.l layer3_tiles+3,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L4
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    bra .L2
.L4:
    rts
.L5:
    lsr a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L7
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
.L6:
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer3_tiles+6,x
    sta.w WMDATA
    lda.l layer3_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_column
    inc a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    dec.b strip_tiles_or_ground_heights
    beq .L4
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L6
.L7:
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    inc a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    bra .L6

; @routine C0:7E60 MapDrawLayer3Column
; WHAT IT DOES: Draws a column of layer 3, one 8-dot column wide.
; HOW: As for layer 1, with layer 3's part of the map, its own size and its own tiles, at most 256.
; WAITS: no.
; Entry: the column, the first row and the count of tiles, in work RAM; the port points to the buffer.
; Exit: nothing.
    %at($C07E60, $C07E60)
MapDrawLayer3Column:
    lda.b strip_row_or_ground_properties
    bit.b #$01
    beq .L1
    brl .L6
.L1:
    lsr a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L3
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
.L2:
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer3_tiles+4,x
    sta.w WMDATA
    lda.l layer3_tiles+5,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L2
.L3:
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
.L4:
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+2,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.l layer3_tiles+6,x
    sta.w WMDATA
    lda.l layer3_tiles+7,x
    sta.w WMDATA
    lda.b layer_scratch_row
    dec.b strip_tiles_or_ground_heights
    beq .L5
    inc a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    bra .L4
.L5:
    rts
.L6:
    lsr a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b strip_column_or_ground_shape
    bit.b #$01
    bne .L7
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+4,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L2
.L7:
    lsr a
    and.b layer3_column_mask
    sta.b layer_scratch_column
    tax
    lda.l layer3_map,x
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
    lda.l layer3_tiles+6,x
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b layer_scratch_row
    inc a
    and.b layer3_row_mask
    sta.b layer_scratch_row
    xba
    lda.b layer_scratch_column
    brl .L4
