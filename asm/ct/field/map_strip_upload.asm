; The new columns of the map's three layers on their way to video memory: a column is one or two transfers,
; because the layer's tile map in video memory wraps at its lower edge. The interrupt of the vertical blank
; calls these.

; @routine C0:86DD MapColumnDmaStart
; WHAT IT DOES: Sends one stretch of a map column to video memory.
; HOW: Channel 7, whose size, source and target the caller has set, writes words downwards: after each one
; the video address goes on by 32, one row of the tile map.
; WAITS: no; the transfer holds the processor until it is over.
; Entry: the size, the source offset and the video address are in their registers. Exit: nothing.
    %at($C086DD, $C086DD)
MapColumnDmaStart:
    lda.b #$81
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

; @routine C0:86F7 MapSendLayer2RightColumn
; WHAT IT DOES: Puts the column that came into view at the right of layer 2 into video memory.
; HOW: Two transfers, each left out when its size is zero.
; WAITS: no.
; Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C086F7, $C086F7)
MapSendLayer2RightColumn:
    ldx.b layer2_column_lengths
    beq .L1
    stx.w DAS7L
    ldx.b layer2_right_column_places
    stx.w VMADDL
    ldx.w #$D080
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer2_column_lengths+2
    beq .L2
    stx.w DAS7L
    ldx.b layer2_right_column_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer2_column_lengths
    clc
    adc.w #$D080
    sta.w A1T7L
    sep #$20
    jsr.w MapColumnDmaStart
.L2:
    rts

; @routine C0:8729 MapSendLayer3RightColumn
; WHAT IT DOES: Puts the column that came into view at the right of layer 3 into video memory.
; HOW: Two transfers, each left out when its size is zero.
; WAITS: no.
; Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C08729, $C08729)
MapSendLayer3RightColumn:
    ldx.b layer3_column_lengths
    beq .L1
    stx.w DAS7L
    ldx.b layer3_right_column_places
    stx.w VMADDL
    ldx.w #$D880
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer3_column_lengths+2
    beq .L2
    stx.w DAS7L
    ldx.b layer3_right_column_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer3_column_lengths
    clc
    adc.w #$D880
    sta.w A1T7L
    sep #$20
    jsr.w MapColumnDmaStart
.L2:
    rts

; @routine C0:875B MapSendLayer1LeftColumn
; WHAT IT DOES: Puts the column that came into view at the left of layer 1 into video memory.
; HOW: Two transfers, each left out when its size is zero.
; WAITS: no.
; Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C0875B, $C0875B)
MapSendLayer1LeftColumn:
    ldx.b layer1_column_length
    beq .L1
    stx.w DAS7L
    ldx.b layer1_left_column_places
    stx.w VMADDL
    ldx.w #$C880
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer1_column_rest_length
    beq .L2
    stx.w DAS7L
    ldx.b layer1_left_column_places+2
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

; @routine C0:878D MapSendLayer2LeftColumn
; WHAT IT DOES: Puts the column that came into view at the left of layer 2 into video memory.
; HOW: Two transfers, each left out when its size is zero.
; WAITS: no.
; Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C0878D, $C0878D)
MapSendLayer2LeftColumn:
    ldx.b layer2_column_lengths
    beq .L1
    stx.w DAS7L
    ldx.b layer2_left_column_places
    stx.w VMADDL
    ldx.w #$D080
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer2_column_lengths+2
    beq .L2
    stx.w DAS7L
    ldx.b layer2_left_column_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer2_column_lengths
    clc
    adc.w #$D080
    sta.w A1T7L
    sep #$20
    jsr.w MapColumnDmaStart
.L2:
    rts

; @routine C0:87BF MapSendLayer3LeftColumn
; WHAT IT DOES: Puts the column that came into view at the left of layer 3 into video memory.
; HOW: Two transfers, each left out when its size is zero.
; WAITS: no.
; Entry: the sizes and video addresses were worked out with the scrolling. Exit: nothing.
    %at($C087BF, $C087BF)
MapSendLayer3LeftColumn:
    ldx.b layer3_column_lengths
    beq .L1
    stx.w DAS7L
    ldx.b layer3_left_column_places
    stx.w VMADDL
    ldx.w #$D880
    stx.w A1T7L
    jsr.w MapColumnDmaStart
.L1:
    ldx.b layer3_column_lengths+2
    beq .L2
    stx.w DAS7L
    ldx.b layer3_left_column_places+2
    stx.w VMADDL
    rep #$20
    lda.b layer3_column_lengths
    clc
    adc.w #$D880
    sta.w A1T7L
    sep #$20
    jsr.w MapColumnDmaStart
.L2:
    rts
