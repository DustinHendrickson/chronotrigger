; Where in video memory the next strips of the map go. A layer's tile map there is 64 columns by 32 rows,
; in two pages of 32 by 32, and is used round and round: when the picture moves on, only a row or a column
; is drawn at its edge. For each layer the four strips' places are kept ready: a row above, a row below, a
; column at the left and one at the right. A strip that crosses the end of a page is sent in two or three
; pieces.

; @routine C0:7F9A MapPlaceStrips
; WHAT IT DOES: Works out where the next row and column strips of all three layers go.
; HOW: Each layer has its own column and row in its tile map, which move with the scrolling. For the rows
; above and below, the strip starts one column to the left of the picture; for the columns at the left and
; at the right, one row above it. The four routines after this one give the pieces' places inside the tile
; map and their lengths.
; WAITS: no.
; Entry: the layers' places in their tile maps. Exit: the row that layer 3's column strips start in.
    %at($C07F9A, $C07F9A)
MapPlaceStrips:
    rep #$20
    lda.b layer1_map_row
    and.w #$001F
    tay
    lda.b layer1_map_column
    dec a
    and.w #$003F
    pha
    jsr.w MapPlaceUpperRow
    txa
    clc
    adc.b background_map_places
    sta.b layer1_upper_row_places
    tya
    clc
    adc.b background_map_places
    sta.b layer1_upper_row_places+2
    lda.b strip_rest_or_ground_marks
    clc
    adc.b background_map_places
    sta.b layer1_upper_row_places+4
    lda.b strip_first_or_spot_apart
    sta.b layer1_row_lengths
    lda.b strip_second_or_spot_upper_depth
    sta.b layer1_row_lengths+2
    lda.b strip_third_or_spot_height
    sta.b layer1_row_lengths+4
    lda.b layer1_map_row
    clc
    adc.w #$001C
    and.w #$001F
    tay
    pla
    jsr.w MapPlaceLowerRow
    clc
    adc.b background_map_places
    sta.b layer1_lower_row_places+2
    txa
    clc
    adc.b background_map_places
    sta.b layer1_lower_row_places
    tya
    clc
    adc.b background_map_places
    sta.b layer1_lower_row_places+4
    lda.b layer1_map_row
    dec a
    and.w #$001F
    pha
    tay
    lda.b layer1_map_column
    and.w #$003F
    jsr.w MapPlaceLeftColumn
    txa
    clc
    adc.b background_map_places
    sta.b layer1_left_column_places
    tya
    clc
    adc.b background_map_places
    sta.b layer1_left_column_places+2
    lda.b strip_first_or_spot_apart
    sta.b layer1_column_length
    lda.b strip_second_or_spot_upper_depth
    sta.b layer1_column_rest_length
    ply
    lda.b layer1_map_column
    clc
    adc.w #$0020
    and.w #$003F
    jsr.w MapPlaceRightColumn
    clc
    adc.b background_map_places
    sta.b layer1_right_column_rest_place
    txa
    clc
    adc.b background_map_places
    sta.b layer1_right_column_place
    lda.b layer2_map_corner+1
    and.w #$001F
    tay
    lda.b layer2_map_corner
    dec a
    and.w #$003F
    pha
    jsr.w MapPlaceUpperRow
    txa
    clc
    adc.b background_map_places+2
    sta.b layer2_upper_row_places
    tya
    clc
    adc.b background_map_places+2
    sta.b layer2_upper_row_places+2
    lda.b strip_rest_or_ground_marks
    clc
    adc.b background_map_places+2
    sta.b layer2_upper_row_places+4
    lda.b strip_first_or_spot_apart
    sta.b layer2_row_lengths
    lda.b strip_second_or_spot_upper_depth
    sta.b layer2_row_lengths+2
    lda.b strip_third_or_spot_height
    sta.b layer2_row_lengths+4
    lda.b layer2_map_corner+1
    clc
    adc.w #$001C
    and.w #$001F
    tay
    pla
    jsr.w MapPlaceLowerRow
    clc
    adc.b background_map_places+2
    sta.b layer2_lower_row_places+2
    txa
    clc
    adc.b background_map_places+2
    sta.b layer2_lower_row_places
    tya
    clc
    adc.b background_map_places+2
    sta.b layer2_lower_row_places+4
    lda.b layer2_map_corner+1
    dec a
    and.w #$001F
    pha
    tay
    lda.b layer2_map_corner
    and.w #$003F
    jsr.w MapPlaceLeftColumn
    txa
    clc
    adc.b background_map_places+2
    sta.b layer2_left_column_places
    tya
    clc
    adc.b background_map_places+2
    sta.b layer2_left_column_places+2
    lda.b strip_first_or_spot_apart
    sta.b layer2_column_lengths
    lda.b strip_second_or_spot_upper_depth
    sta.b layer2_column_lengths+2
    ply
    lda.b layer2_map_corner
    clc
    adc.w #$0020
    and.w #$003F
    jsr.w MapPlaceRightColumn
    clc
    adc.b background_map_places+2
    sta.b layer2_right_column_places+2
    txa
    clc
    adc.b background_map_places+2
    sta.b layer2_right_column_places
    lda.b layer3_map_corner+1
    and.w #$001F
    tay
    lda.b layer3_map_corner
    dec a
    and.w #$003F
    pha
    jsr.w MapPlaceUpperRow
    txa
    clc
    adc.b background_map_places+4
    sta.b layer3_upper_row_places
    tya
    clc
    adc.b background_map_places+4
    sta.b layer3_upper_row_places+2
    lda.b strip_rest_or_ground_marks
    clc
    adc.b background_map_places+4
    sta.b layer3_upper_row_places+4
    lda.b strip_first_or_spot_apart
    sta.b layer3_row_lengths
    lda.b strip_second_or_spot_upper_depth
    sta.b layer3_row_lengths+2
    lda.b strip_third_or_spot_height
    sta.b layer3_row_lengths+4
    lda.b layer3_map_corner+1
    clc
    adc.w #$001C
    and.w #$001F
    tay
    pla
    jsr.w MapPlaceLowerRow
    clc
    adc.b background_map_places+4
    sta.b layer3_lower_row_places+2
    txa
    clc
    adc.b background_map_places+4
    sta.b layer3_lower_row_places
    tya
    clc
    adc.b background_map_places+4
    sta.b layer3_lower_row_places+4
    lda.b layer3_map_corner+1
    dec a
    and.w #$001F
    pha
    tay
    lda.b layer3_map_corner
    and.w #$003F
    jsr.w MapPlaceLeftColumn
    txa
    clc
    adc.b background_map_places+4
    sta.b layer3_left_column_places
    tya
    clc
    adc.b background_map_places+4
    sta.b layer3_left_column_places+2
    lda.b strip_first_or_spot_apart
    sta.b layer3_column_lengths
    lda.b strip_second_or_spot_upper_depth
    sta.b layer3_column_lengths+2
    ply
    lda.b layer3_map_corner
    clc
    adc.w #$0020
    and.w #$003F
    jsr.w MapPlaceRightColumn
    clc
    adc.b background_map_places+4
    sta.b layer3_right_column_places+2
    txa
    clc
    adc.b background_map_places+4
    sta.b layer3_right_column_places
    sep #$20
    rts

; @routine C0:813D MapPlaceUpperRow
; WHAT IT DOES: Cuts a row strip of 34 tiles into the pieces that fit the pages of the tile map, and gives
; their places.
; HOW: The first piece goes from the starting column to its page's end, the second from the start of the
; other page. If the first has only one tile, the second is a whole page and a third piece of one tile goes
; back to the first page. Lengths are in bytes, all in scratch memory; the third's is 0 if there is none.
; WAITS: no.
; Entry: a = the column, 0 to 63; y = the row. Exit: x and y = the places of the first and the second
; piece.
    %at($C0813D, $C0813D)
MapPlaceUpperRow:
    sta.b strip_column_or_leader_test_x
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b layer_scratch_column
    lda.b strip_column_or_leader_test_x
    cmp.w #$0020
    bcs .L1
    clc
    adc.b layer_scratch_column
    tax
    lda.b layer_scratch_column
    clc
    adc.w #$0400
    tay
    lda.w #$0020
    sec
    sbc.b strip_column_or_leader_test_x
    sta.b strip_first_or_spot_apart
    bra .L2
.L1:
    sec
    sbc.w #$0020
    clc
    adc.b layer_scratch_column
    clc
    adc.w #$0400
    tax
    ldy.b layer_scratch_column
    lda.w #$0040
    sec
    sbc.b strip_column_or_leader_test_x
    sta.b strip_first_or_spot_apart
.L2:
    lda.w #$0022
    sec
    sbc.b strip_first_or_spot_apart
    cmp.w #$0021
    bcc .L3
    lda.w #$0020
    asl a
    sta.b strip_second_or_spot_upper_depth
    asl.b strip_first_or_spot_apart
    lda.w #$0002
    sta.b strip_third_or_spot_height
    txa
    sec
    sbc.w #$001F
    sta.b strip_rest_or_ground_marks
    rts
.L3:
    asl a
    sta.b strip_second_or_spot_upper_depth
    asl.b strip_first_or_spot_apart
    stz.b strip_third_or_spot_height
    rts

; @routine C0:81A1 MapPlaceLowerRow
; WHAT IT DOES: Gives the places of the pieces of the row strip below the picture.
; HOW: The pieces are as long as those of the upper row, because both start in the same column.
; WAITS: no.
; Entry: a = the column, 0 to 63; y = the row. Exit: x, a and y = the places of the first, the second and
; the third piece.
    %at($C081A1, $C081A1)
MapPlaceLowerRow:
    sta.b strip_column_or_leader_test_x
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b layer_scratch_column
    lda.b strip_column_or_leader_test_x
    cmp.w #$0020
    bcs .L1
    clc
    adc.b layer_scratch_column
    tax
    sec
    sbc.w #$001F
    tay
    lda.b layer_scratch_column
    clc
    adc.w #$0400
    rts
.L1:
    sec
    sbc.w #$0020
    clc
    adc.b layer_scratch_column
    clc
    adc.w #$0400
    tax
    sec
    sbc.w #$001F
    tay
    lda.b layer_scratch_column
    rts

; @routine C0:81D6 MapPlaceLeftColumn
; WHAT IT DOES: Cuts a column strip of 32 tiles into two pieces at the tile map's lower edge, and gives
; their places.
; HOW: The first piece goes from the starting row down, the second from row 0 on. The lengths, in bytes, go
; to scratch memory; the second's is 0 for a strip that starts in row 0.
; WAITS: no.
; Entry: a = the column, 0 to 63; y = the row. Exit: x and y = the places of the first and the second
; piece.
    %at($C081D6, $C081D6)
MapPlaceLeftColumn:
    sta.b strip_column_or_leader_test_x
    tya
    sta.b strip_row_or_leader_test_y
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b layer_scratch_column
    lda.b strip_column_or_leader_test_x
    cmp.w #$0020
    bcs .L1
    clc
    adc.b layer_scratch_column
    tax
    ldy.b strip_column_or_leader_test_x
    bra .L2
.L1:
    sec
    sbc.w #$0020
    clc
    adc.b layer_scratch_column
    clc
    adc.w #$0400
    tax
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$03E0
    tay
.L2:
    lda.w #$0020
    sec
    sbc.b strip_row_or_leader_test_y
    sta.b strip_first_or_spot_apart
    lda.w #$0020
    sec
    sbc.b strip_first_or_spot_apart
    asl a
    sta.b strip_second_or_spot_upper_depth
    asl.b strip_first_or_spot_apart
    rts

; @routine C0:8218 MapPlaceRightColumn
; WHAT IT DOES: Gives the places of the two pieces of the column strip at the right of the picture.
; HOW: The pieces are as long as those of the left column, because both start in the same row.
; WAITS: no.
; Entry: a = the column, 0 to 63; y = the row. Exit: x and a = the places of the first and the second piece.
    %at($C08218, $C08218)
MapPlaceRightColumn:
    sta.b strip_column_or_leader_test_x
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b layer_scratch_column
    lda.b strip_column_or_leader_test_x
    cmp.w #$0020
    bcs .L1
    clc
    adc.b layer_scratch_column
    tax
    lda.b strip_column_or_leader_test_x
    rts
.L1:
    sec
    sbc.w #$0020
    clc
    adc.b layer_scratch_column
    clc
    adc.w #$0400
    tax
    lda.b strip_column_or_leader_test_x
    clc
    adc.w #$03E0
    rts
