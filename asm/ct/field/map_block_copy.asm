; Copying a block of the map over another place of it, plane by plane, as events do to change the map.

; @routine C0:AF4E MapCopyBlock
; WHAT IT DOES: Copies a block of the map's tiles and properties to another place on the same map.
; HOW: Eight switches say what is copied: the tiles of the three layers, the three property planes, and the
; bits that say which tile set the tiles of layers 1 and 2 are from. The switches are read again after each
; part.
; WAITS: no.
; Entry: the block's first and last tile, the first tile of the target and the switches are stored; y = the
; caller's. Exit: y, or the low byte of the place the last copy ended at.
    %at($C0AF4E, $C0AF4E)
MapCopyBlock:
    lda.b map_copy_layers
    bne .L1
    rts
.L1:
    bit.b #$01
    beq .L2
    ldx.w #$3000
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L2:
    bit.b #$02
    beq .L3
    ldx.w #$3040
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L3:
    bit.b #$04
    beq .L4
    ldx.w #$3080
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L4:
    bit.b #$08
    beq .L5
    ldx.w #$30C0
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L5:
    bit.b #$10
    beq .L6
    ldx.w #$7000
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L6:
    bit.b #$20
    beq .L7
    ldx.w #$7040
    stx.b way_from_column
    jsr.w MapCopyBlockPlane
    lda.b map_copy_layers
.L7:
    bit.b #$40
    beq .L12
    stz.b field_scratch_high
    stz.b field_scratch_row+1
    stz.b field_scratch_place_2+1
    lda.b map_copy_last_column
    sec
    sbc.b map_copy_first_column
    sta.b field_scratch_count
    lda.b map_copy_last_row
    sec
    sbc.b map_copy_first_row
    sta.b field_scratch_row
    rep #$20
    lda.b map_copy_first_column
    tax
    and.w #$00FF
    sta.b field_scratch_df
    lda.b map_copy_target
    tay
    and.w #$00FF
    sta.b field_scratch_e1
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
.L8:
    sep #$20
    lda.b field_scratch_count
    sta.b field_scratch_place_2
.L9:
    lda.w layer_map_extra_bits,x
    and.b #$01
    sta.b field_scratch_word
    lda.w layer_map_extra_bits,y
    and.b #$FE
    ora.b field_scratch_word
    sta.w layer_map_extra_bits,y
    lda.b field_scratch_place_2
    beq .L10
    dec a
    sta.b field_scratch_place_2
    inx
    iny
    bra .L9
.L10:
    lda.b field_scratch_row
    beq .L11
    dec.b field_scratch_row
    rep #$20
    txa
    clc
    adc.w #$0100
    and.w #$FF00
    ora.b field_scratch_df
    tax
    tya
    clc
    adc.w #$0100
    and.w #$FF00
    ora.b field_scratch_e1
    tay
    bra .L8
.L11:
    sep #$20
    plb
.L12:
    lda.b map_copy_layers
    bit.b #$80
    beq .L17
    stz.b field_scratch_high
    stz.b field_scratch_row+1
    stz.b field_scratch_place_2+1
    lda.b map_copy_last_column
    sec
    sbc.b map_copy_first_column
    sta.b field_scratch_count
    lda.b map_copy_last_row
    sec
    sbc.b map_copy_first_row
    sta.b field_scratch_row
    rep #$20
    lda.b map_copy_first_column
    tax
    and.w #$00FF
    sta.b field_scratch_df
    lda.b map_copy_target
    tay
    and.w #$00FF
    sta.b field_scratch_e1
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
.L13:
    sep #$20
    lda.b field_scratch_count
    sta.b field_scratch_place_2
.L14:
    lda.w layer_map_extra_bits,x
    and.b #$02
    sta.b field_scratch_word
    lda.w layer_map_extra_bits,y
    and.b #$FD
    ora.b field_scratch_word
    sta.w layer_map_extra_bits,y
    lda.b field_scratch_place_2
    beq .L15
    dec a
    sta.b field_scratch_place_2
    inx
    iny
    bra .L14
.L15:
    lda.b field_scratch_row
    beq .L16
    dec.b field_scratch_row
    rep #$20
    txa
    clc
    adc.w #$0100
    and.w #$FF00
    ora.b field_scratch_df
    tax
    tya
    clc
    adc.w #$0100
    and.w #$FF00
    ora.b field_scratch_e1
    tay
    bra .L13
.L16:
    sep #$20
    plb
.L17:
    rts

; @routine C0:B096 MapCopyBlockPlane
; WHAT IT DOES: Copies the block in one plane.
; HOW: Row by row with a block move, from the first row down and from left to right, so a block that is
; copied a little to the right or down over itself repeats its beginning.
; WAITS: no.
; Entry: the block, the target and the plane's beginning are stored. Exit: the low byte of the place behind
; the last tile written.
    %at($C0B096, $C0B096)
MapCopyBlockPlane:
    stz.b field_scratch_high
    stz.b field_scratch_row+1
    lda.b map_copy_last_column
    sec
    sbc.b map_copy_first_column
    sta.b field_scratch_count
    lda.b map_copy_last_row
    sec
    sbc.b map_copy_first_row
    sta.b field_scratch_row
    rep #$20
    lda.b map_copy_first_column
    clc
    adc.b way_from_column
    tax
    and.w #$00FF
    sta.b field_scratch_df
    lda.b map_copy_target
    clc
    adc.b way_from_column
    tay
    and.w #$00FF
    sta.b field_scratch_e1
.L1:
    lda.b field_scratch_count
    phb
    mvn $7E,$7E
    plb
    lda.b field_scratch_row
    beq .L2
    dec.b field_scratch_row
    txa
    sec
    sbc.b field_scratch_count
    dec a
    clc
    adc.w #$0100
    tax
    tya
    sec
    sbc.b field_scratch_count
    dec a
    clc
    adc.w #$0100
    tay
    bra .L1
.L2:
    sep #$20
    rts
