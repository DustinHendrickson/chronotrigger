; Drawing a whole layer of the world map at once, with the screen off.

; @routine C2:09C5 WorldDrawLayer
; WHAT IT DOES: Draws one layer of the world map from its place on: used when the map opens
; and after a menu or another screen.
; HOW: The layer's place in pixels is set from its place in small tiles. Then 18 columns of
; 16 big tiles, from the one left of the picture on, are built in the strip buffer and sent
; to video memory at once. With no layer named the original loops for ever.
; WAITS: no.
; Entry: the layer (1 or 2) at $00; the screen off. Exit: x is $40, carry clear.
    %at($C209C5, $C209C5)
WorldDrawLayer:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.b world_argument_1
    and.w #$0003
    bne .L1
    jmp.w .L10
.L1:
    dec a
    asl a
    tax
    lda.b world_layer_columns,x
    asl a
    asl a
    asl a
    sta.b world_object_y_speed,x
    lda.b world_layer_rows,x
    asl a
    asl a
    asl a
    sta.b world_object_foot_or_limit,x
    lda.l world_big_tile_tables,x
    sta.b world_object_x
    lda.l world_layer_maps,x
    sta.b world_object_y_fraction
    lda.l world_layer_screens,x
    sta.b world_object_tiles
    lda.b world_layer_columns,x
    lsr a
    bcs .L2
    dec a
    bpl .L2
    lda.w #$005F
.L2:
    sta.b world_look_x
    lda.b world_layer_rows,x
    lsr a
    bcs .L3
    dec a
    bpl .L3
    lda.w #$003F
.L3:
    sta.b world_look_y_or_script_wait
    lda.b world_object_y_speed,x
    bit.w #$0008
    beq .L4
    sec
    sbc.w #$0008
    bra .L5
.L4:
    sec
    sbc.w #$0010
.L5:
    and.w #$01FF
    sta.b world_other_x
    lda.b world_object_foot_or_limit,x
    bit.w #$0008
    beq .L6
    sec
    sbc.w #$0008
    bra .L7
.L6:
    sec
    sbc.w #$0010
.L7:
    and.w #$00FF
    sta.b world_other_y_or_animation_wait
    lda.w #$0012
    sta.b world_object_state
.L8:
    jsr.w WorldBuildWholeColumn
    jsr.w WorldSendWholeColumn
    lda.b world_look_x
    inc a
    cmp.w #$0060
    bcc .L9
    tdc
.L9:
    sta.b world_look_x
    lda.b world_other_x
    clc
    adc.w #$0010
    and.w #$01FF
    sta.b world_other_x
    dec.b world_object_state
    bne .L8
    sep #$20
    plb
    rts
.L10:
    bra .L10

; @routine C2:0A6C WorldBuildWholeColumn
; WHAT IT DOES: Builds the small tiles of 16 big ones, a column from top to bottom.
; HOW: The map's bottom goes on at its top, and the strip wraps at the screen's 32 lines.
; WAITS: no.
; Entry: the column and row in the map at $08 and $0A, the screen's height in pixels at
; $0E, the tables at $14 and $16. Exit: nothing.
    %at($C20A6C, $C20A6C)
WorldBuildWholeColumn:
    lda.w #$0010
    sta.b world_argument_1
    lda.b world_look_x
    clc
    adc.b world_object_y_fraction
    sta.b world_object_y
    lda.b world_look_y_or_script_wait
    xba
    lsr a
    lsr a
    sta.b world_object_x_speed_fraction
    lsr a
    adc.b world_object_x_speed_fraction
    sta.b world_sprite_x_or_work_word
    lda.b world_other_y_or_animation_wait
    and.w #$00F0
    lsr a
    lsr a
    sta.b world_try_y
.L1:
    jsr.w WorldBuildBigTile
    lda.b world_sprite_x_or_work_word
    clc
    adc.w #$0060
    cmp.w #$1800
    bcc .L2
    tdc
.L2:
    sta.b world_sprite_x_or_work_word
    lda.b world_try_y
    clc
    adc.w #$0004
    and.w #$003F
    sta.b world_try_y
    dec.b world_argument_1
    bne .L1
    rts

; @routine C2:0AAE WorldBuildBigTile
; WHAT IT DOES: Writes one big tile's four small ones into the strip buffer.
; HOW: The left two go into the buffer's first 64 bytes, the right two into the next 64, so
; the two halves can be sent as columns.
; WAITS: no.
; Entry: the map's column address at $18, the row's offset at $04, the place in the strip at
; $06, the table of tiles at $14. Exit: nothing.
    %at($C20AAE, $C20AAE)
WorldBuildBigTile:
    ldy.b world_sprite_x_or_work_word
    lda.b (world_object_y),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_x
    tax
    ldy.b world_try_y
    lda.w world_argument_1,x
    sta.b (world_strip_pointer),y
    iny
    iny
    lda.w world_sprite_x_or_work_word,x
    sta.b (world_strip_pointer),y
    tya
    clc
    adc.w #$003E
    tay
    lda.w world_object_state,x
    sta.b (world_strip_pointer),y
    iny
    iny
    lda.w world_try_y,x
    sta.b (world_strip_pointer),y
    rts

; @routine C2:0ADC WorldSendWholeColumn
; WHAT IT DOES: Sends the two columns of small tiles just built straight to video memory.
; HOW: Two DMAs of 32 words, down the screen, on channel 7. The two screens lie side by
; side, the second $400 words on. The second DMA's bank is written as a word, whose high
; byte (the one after the buffer's bank in work RAM) lands in the length and is then replaced.
; WAITS: no.
; Entry: the screen off; the column's place in pixels at $0C, the layer's screen at $10.
; Exit: x is $40.
    %at($C20ADC, $C20ADC)
WorldSendWholeColumn:
    lda.b world_other_x
    lsr a
    lsr a
    lsr a
    cmp.w #$0020
    bcc .L1
    clc
    adc.w #$03E0
.L1:
    clc
    adc.b world_object_tiles
    sta.b world_object_x_fraction
    tax
    sep #$20
    phb
    tdc
    pha
    plb
    stx.w VMADDL
    lda.b #$81
    sta.w VMAIN
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.b world_strip_pointer
    stx.w A1T7L
    lda.b world_strip_pointer_bank
    sta.w A1B7
    ldx.w #$0040
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.b world_object_x_fraction
    inc a
    sta.w VMADDL
    lda.b world_strip_pointer
    clc
    adc.w #$0040
    sta.w A1T7L
    lda.b world_strip_pointer_bank
    sta.w A1B7
    sep #$20
    lda.b #$81
    sta.w VMAIN
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0040
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    plb
    rts
