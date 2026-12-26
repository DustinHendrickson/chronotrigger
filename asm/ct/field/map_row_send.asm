; The new rows of the map's three layers on their way to video memory. A row is one, two or three
; transfers, because the layer's tile map there is two pages side by side that are used round and round.
; The interrupt of the vertical blank calls these.

; @routine C0:8445 MapSendLayer1LowerRow
; WHAT IT DOES: Puts the row that came into view at the bottom of layer 1 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C08445, $C08445)
MapSendLayer1LowerRow:
    ldx.b layer1_row_lengths
    beq .L1
    rep #$20
    lda.b layer1_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer1_lower_row_places
    stx.w VMADDL
    ldx.w #$C800
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer1_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer1_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer1_lower_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer1_row_lengths
    clc
    adc.w #$C800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer1_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer1_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer1_lower_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer1_row_lengths
    clc
    adc.b layer1_row_lengths+2
    adc.w #$C800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:84A7 MapRowDmaStart
; WHAT IT DOES: Sends one stretch of a map row to video memory.
; HOW: Channel 7, whose size, source and target the caller has set, writes words one after the other.
; WAITS: no; the transfer holds the processor until it is over.
; Entry: the size, the source offset and the video address are in their registers. Exit: nothing.
    %at($C084A7, $C084A7)
MapRowDmaStart:
    lda.b #$80
    sta.w VMAIN
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:84C1 MapSendLayer2LowerRow
; WHAT IT DOES: Puts the row that came into view at the bottom of layer 2 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C084C1, $C084C1)
MapSendLayer2LowerRow:
    ldx.b layer2_row_lengths
    beq .L1
    rep #$20
    lda.b layer2_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer2_lower_row_places
    stx.w VMADDL
    ldx.w #$D000
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer2_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer2_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer2_lower_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer2_row_lengths
    clc
    adc.w #$D000
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer2_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer2_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer2_lower_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer2_row_lengths
    clc
    adc.b layer2_row_lengths+2
    adc.w #$D000
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:8523 MapSendLayer3LowerRow
; WHAT IT DOES: Puts the row that came into view at the bottom of layer 3 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C08523, $C08523)
MapSendLayer3LowerRow:
    ldx.b layer3_row_lengths
    beq .L1
    rep #$20
    lda.b layer3_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer3_lower_row_places
    stx.w VMADDL
    ldx.w #$D800
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer3_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer3_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer3_lower_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer3_row_lengths
    clc
    adc.w #$D800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer3_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer3_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer3_lower_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer3_row_lengths
    clc
    adc.b layer3_row_lengths+2
    adc.w #$D800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:8585 MapSendLayer1UpperRow
; WHAT IT DOES: Puts the row that came into view at the top of layer 1 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C08585, $C08585)
MapSendLayer1UpperRow:
    ldx.b layer1_row_lengths
    beq .L1
    rep #$20
    lda.b layer1_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer1_upper_row_places
    stx.w VMADDL
    ldx.w #$C800
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer1_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer1_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer1_upper_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer1_row_lengths
    clc
    adc.w #$C800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer1_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer1_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer1_upper_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer1_row_lengths
    clc
    adc.b layer1_row_lengths+2
    adc.w #$C800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:85E7 MapSendLayer2UpperRow
; WHAT IT DOES: Puts the row that came into view at the top of layer 2 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C085E7, $C085E7)
MapSendLayer2UpperRow:
    ldx.b layer2_row_lengths
    beq .L1
    rep #$20
    lda.b layer2_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer2_upper_row_places
    stx.w VMADDL
    ldx.w #$D000
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer2_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer2_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer2_upper_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer2_row_lengths
    clc
    adc.w #$D000
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer2_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer2_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer2_upper_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer2_row_lengths
    clc
    adc.b layer2_row_lengths+2
    adc.w #$D000
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:8649 MapSendLayer3UpperRow
; WHAT IT DOES: Puts the row that came into view at the top of layer 3 into video memory.
; HOW: Up to three transfers, one for each piece that has a length.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C08649, $C08649)
MapSendLayer3UpperRow:
    ldx.b layer3_row_lengths
    beq .L1
    rep #$20
    lda.b layer3_row_lengths
    sta.w DAS7L
    sep #$20
    ldx.b layer3_upper_row_places
    stx.w VMADDL
    ldx.w #$D800
    stx.w A1T7L
    jsr.w MapRowDmaStart
.L1:
    ldx.b layer3_row_lengths+2
    beq .L2
    rep #$20
    lda.b layer3_row_lengths+2
    sta.w DAS7L
    sep #$20
    ldx.b layer3_upper_row_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer3_row_lengths
    clc
    adc.w #$D800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L2:
    ldx.b layer3_row_lengths+4
    beq .L3
    rep #$20
    lda.b layer3_row_lengths+4
    sta.w DAS7L
    sep #$20
    ldx.b layer3_upper_row_places+4
    stx.w VMADDL
    rep #$20
    lda.b layer3_row_lengths
    clc
    adc.b layer3_row_lengths+2
    adc.w #$D800
    sta.w A1T7L
    sep #$20
    jsr.w MapRowDmaStart
.L3:
    rts

; @routine C0:86AB MapSendLayer1RightColumn
; WHAT IT DOES: Puts the column that came into view at the right of layer 1 into video memory.
; HOW: Two transfers, each left out when its length is zero: down to the tile map's lower edge, and on from
; its upper one.
; WAITS: no.
; Entry: the lengths and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C086AB, $C086AB)
MapSendLayer1RightColumn:
    ldx.b layer1_column_length
    beq .L1
    stx.w DAS7L
    ldx.b layer1_right_column_place
    stx.w VMADDL
    ldx.w #$C880
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer1_column_rest_length
    beq .L2
    stx.w DAS7L
    ldx.b layer1_right_column_rest_place
    stx.w VMADDL
    rep #$20
    lda.b layer1_column_length
    clc
    adc.w #$C880
    sta.w A1T7L
    sep #$20
    jsr.w MapColumnDmaStart
.L2:
    rts
