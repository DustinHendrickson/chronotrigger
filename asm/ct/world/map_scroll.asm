; Scrolling the world map: moving a layer by pixels and preparing the strips that come into view.

; @routine C2:0568 WorldScrollAcross
; WHAT IT DOES: Moves one layer of the world map sideways by up to 128 pixels.
; HOW: Finds the layer's tables (tile pictures, map, screen) and goes left or right by the
; sign of the distance. With no layer named the original loops for ever.
; WAITS: no.
; Entry: the layer at $00, the signed distance at $01. Exit: nothing.
    %at($C20568, $C20568)
WorldScrollAcross:
    rep #$20
    lda.b world_argument_1
    and.w #$0003
    beq .L4
    dec a
    asl a
    sta.b world_other_y_or_animation_wait
    tax
    lda.l world_big_tile_tables,x
    sta.b world_object_tiles
    lda.l world_layer_maps,x
    sta.b world_tile_kinds_pointer
    lda.l world_layer_screens,x
    sta.b world_object_y_fraction
    sep #$20
    lda.b world_argument_2
    beq .L3
    bpl .L1
    jsr.w WorldScrollLeft
    bra .L2
.L1:
    jsr.w WorldScrollRight
.L2:
    sep #$20
.L3:
    rts
.L4:
    bra .L4

; @routine C2:059D WorldScrollLeft
; WHAT IT DOES: Moves a layer left, a pixel at a time, and prepares a column of tiles each
; time a new one comes into view.
; HOW: The place in pixels ($20) and in small tiles ($E3) wrap around the map. When the
; place is on a tile's edge, the column one tile to the left of the picture is built from
; the map, starting a tile above the picture, and put into the list for the vertical blank.
; WAITS: no.
; Entry: a, the negative distance in its low byte; the layer's offset at $0E. Exit: nothing.
    %at($C2059D, $C2059D)
WorldScrollLeft:
    rep #$20
    ora.w #$FF00
    eor.w #$FFFF
    inc a
    sta.b world_other_x
.L1:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_y_speed,x
    and.w #$0007
    bne .L3
    lda.w world_layer_columns,x
    dec a
    bpl .L2
    lda.w #$00BF
.L2:
    sta.w world_layer_columns,x
.L3:
    lda.b world_object_y_speed,x
    dec a
    bpl .L4
    lda.w #$05FF
.L4:
    sta.b world_object_y_speed,x
    and.w #$0007
    beq .L6
.L5:
    dec.b world_other_x
    bne .L1
    rts
.L6:
    lda.w world_layer_columns,x
    dec a
    bpl .L7
    lda.w #$00BF
.L7:
    lsr a
    sta.b world_look_x
    lda.w world_layer_rows,x
    dec a
    bpl .L8
    lda.w #$007F
.L8:
    lsr a
    sta.b world_look_y_or_script_wait
    lda.b world_object_y_speed,x
    and.w #$0008
    bne .L9
    jsr.w WorldBuildRightColumn
    bra .L10
.L9:
    jsr.w WorldBuildLeftColumn
.L10:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_y_speed,x
    sec
    sbc.w #$0008
    sta.b world_look_x
    jsr.w WorldSendColumn
    bra .L5

; @routine C2:0607 WorldScrollRight
; WHAT IT DOES: Moves a layer right, a pixel at a time, and prepares a column of tiles each
; time a new one comes into view.
; HOW: As to the left; the new column is the one 32 small tiles on.
; WAITS: no.
; Entry: a, the distance; the layer's offset at $0E. Exit: nothing.
    %at($C20607, $C20607)
WorldScrollRight:
    rep #$20
    and.w #$00FF
    sta.b world_other_x
.L1:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_y_speed,x
    inc a
    cmp.w #$0600
    bcc .L2
    tdc
.L2:
    sta.b world_object_y_speed,x
    and.w #$0007
    beq .L4
.L3:
    dec.b world_other_x
    bne .L1
    rts
.L4:
    lda.w world_layer_columns,x
    inc a
    cmp.w #$00C0
    bcc .L5
    tdc
.L5:
    sta.w world_layer_columns,x
    clc
    adc.w #$0020
    cmp.w #$00C0
    bcc .L6
    sec
    sbc.w #$00C0
.L6:
    lsr a
    sta.b world_look_x
    lda.w world_layer_rows,x
    dec a
    bpl .L7
    lda.w #$007F
.L7:
    lsr a
    sta.b world_look_y_or_script_wait
    lda.b world_object_y_speed,x
    and.w #$0008
    bne .L8
    jsr.w WorldBuildLeftColumn
    bra .L9
.L8:
    jsr.w WorldBuildRightColumn
.L9:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_y_speed,x
    clc
    adc.w #$0100
    sta.b world_look_x
    jsr.w WorldSendColumn
    bra .L3

; @routine C2:066C WorldScrollUpOrDown
; WHAT IT DOES: Moves one layer of the world map up or down by up to 128 pixels.
; HOW: Finds the layer's tables and goes by the sign of the distance. With no layer named
; the original loops for ever.
; WAITS: no.
; Entry: the layer at $00, the signed distance at $01, positive for down.
; Exit: x as the last step leaves it: the layer's offset, or the last entry in the list of
; transfers.
    %at($C2066C, $C2066C)
WorldScrollUpOrDown:
    rep #$20
    lda.b world_argument_1
    and.w #$0003
    beq .L4
    dec a
    asl a
    sta.b world_other_y_or_animation_wait
    tax
    lda.l world_big_tile_tables,x
    sta.b world_object_tiles
    lda.l world_layer_maps,x
    sta.b world_tile_kinds_pointer
    lda.l world_layer_screens,x
    sta.b world_object_y_fraction
    sep #$20
    lda.b world_argument_2
    beq .L3
    bpl .L1
    jsr.w WorldScrollUpSteps
    bra .L2
.L1:
    jsr.w WorldScrollDownSteps
.L2:
    sep #$20
.L3:
    rts
.L4:
    bra .L4

; @routine C2:06A1 WorldScrollUpSteps
; WHAT IT DOES: Moves a layer up, a pixel at a time, and prepares a row of tiles each time a
; new one comes into view.
; HOW: As sideways, with $26 and $E7. The row is the one above the picture, and starts a
; tile to the left of it.
; WAITS: no.
; Entry: a, the negative distance in its low byte; the layer's offset at $0E.
; Exit: x, the layer's offset, or the list entry if the last pixel brought a row.
    %at($C206A1, $C206A1)
WorldScrollUpSteps:
    rep #$20
    ora.w #$FF00
    eor.w #$FFFF
    inc a
    sta.b world_other_x
.L1:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_foot_or_limit,x
    and.w #$0007
    bne .L3
    lda.w world_layer_rows,x
    dec a
    bpl .L2
    lda.w #$007F
.L2:
    sta.w world_layer_rows,x
.L3:
    lda.b world_object_foot_or_limit,x
    dec a
    bpl .L4
    lda.w #$03FF
.L4:
    sta.b world_object_foot_or_limit,x
    and.w #$0007
    beq .L6
.L5:
    dec.b world_other_x
    bne .L1
    rts
.L6:
    lda.w world_layer_columns,x
    dec a
    bpl .L7
    lda.w #$00BF
.L7:
    lsr a
    sta.b world_look_x
    lda.w world_layer_rows,x
    dec a
    bpl .L8
    lda.w #$007F
.L8:
    lsr a
    sta.b world_look_y_or_script_wait
    lda.b world_object_foot_or_limit,x
    and.w #$0008
    bne .L9
    jsr.w WorldBuildLowerRow
    bra .L10
.L9:
    jsr.w WorldBuildUpperRow
.L10:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_foot_or_limit,x
    sec
    sbc.w #$0008
    sta.b world_look_y_or_script_wait
    jsr.w WorldSendRow
    bra .L5

; @routine C2:070B WorldScrollDownSteps
; WHAT IT DOES: Moves a layer down, a pixel at a time, and prepares a row of tiles each time
; a new one comes into view.
; HOW: As upwards; the new row is the one 28 small tiles below the picture's top.
; WAITS: no.
; Entry: a, the distance; the layer's offset at $0E.
; Exit: x, the layer's offset, or the list entry if the last pixel brought a row.
    %at($C2070B, $C2070B)
WorldScrollDownSteps:
    rep #$20
    and.w #$00FF
    sta.b world_other_x
.L1:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_foot_or_limit,x
    inc a
    cmp.w #$0400
    bcc .L2
    tdc
.L2:
    sta.b world_object_foot_or_limit,x
    and.w #$0007
    beq .L4
.L3:
    dec.b world_other_x
    bne .L1
    rts
.L4:
    lda.w world_layer_rows,x
    inc a
    cmp.w #$0080
    bcc .L5
    tdc
.L5:
    sta.w world_layer_rows,x
    lda.w world_layer_columns,x
    dec a
    bpl .L6
    lda.w #$00BF
.L6:
    lsr a
    sta.b world_look_x
    lda.w world_layer_rows,x
    clc
    adc.w #$001C
    cmp.w #$0080
    bcc .L7
    sec
    sbc.w #$0080
.L7:
    lsr a
    sta.b world_look_y_or_script_wait
    lda.b world_object_foot_or_limit,x
    and.w #$0008
    bne .L8
    jsr.w WorldBuildUpperRow
    bra .L9
.L8:
    jsr.w WorldBuildLowerRow
.L9:
    ldx.b world_other_y_or_animation_wait
    lda.b world_object_foot_or_limit,x
    clc
    adc.w #$00E0
    sta.b world_look_y_or_script_wait
    jsr.w WorldSendRow
    bra .L3

; @routine C2:0773 WorldBuildLeftColumn
; WHAT IT DOES: Builds in the strip buffer a column of 30 small tiles, taken from the left
; halves of a column of the map's big tiles.
; HOW: Two small tiles come from each byte of the map; the map's bottom goes on at its top
; and the strip wraps at 32 tiles like the screen it is for. $0008 counts the small tiles
; and says by its lowest bit which half of a big tile is next.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
; Exit: nothing.
    %at($C20773, $C20773)
WorldBuildLeftColumn:
    jsr.w WorldColumnPlaces
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$001E
    sta.b world_trail_try
.L1:
    ldy.b world_sprite_x_or_work_word
    lda.b (world_object_state),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_tiles
    tax
    ldy.b world_look_y_or_script_wait
    lda.b world_look_x
    lsr a
    bcs .L2
    lda.w world_argument_1,x
    sta.b (world_try_y),y
    bra .L4
.L2:
    lda.w world_sprite_x_or_work_word,x
    sta.b (world_try_y),y
    clc
    lda.b world_sprite_x_or_work_word
    adc.w #$0060
    cmp.w #$1800
    bcc .L3
    tdc
.L3:
    sta.b world_sprite_x_or_work_word
.L4:
    tya
    inc a
    inc a
    and.w #$003F
    sta.b world_look_y_or_script_wait
    inc.b world_look_x
    dec.b world_trail_try
    bne .L1
    plb
    rts

; @routine C2:07C2 WorldBuildRightColumn
; WHAT IT DOES: Builds in the strip buffer a column of 30 small tiles, taken from the right
; halves of a column of the map's big tiles.
; HOW: As for the left halves.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
; Exit: nothing.
    %at($C207C2, $C207C2)
WorldBuildRightColumn:
    jsr.w WorldColumnPlaces
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$001E
    sta.b world_trail_try
.L1:
    ldy.b world_sprite_x_or_work_word
    lda.b (world_object_state),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_tiles
    tax
    ldy.b world_look_y_or_script_wait
    lda.b world_look_x
    lsr a
    bcs .L2
    lda.w world_object_state,x
    sta.b (world_try_y),y
    bra .L4
.L2:
    lda.w world_try_y,x
    sta.b (world_try_y),y
    clc
    lda.b world_sprite_x_or_work_word
    adc.w #$0060
    cmp.w #$1800
    bcc .L3
    tdc
.L3:
    sta.b world_sprite_x_or_work_word
.L4:
    tya
    inc a
    inc a
    and.w #$003F
    sta.b world_look_y_or_script_wait
    inc.b world_look_x
    dec.b world_trail_try
    bne .L1
    plb
    rts

; @routine C2:0811 WorldColumnPlaces
; WHAT IT DOES: Works out where a column starts in the map, in the big tile and in the strip.
; HOW: $02 gets the address of the column in the map's first row, $04 the offset of the row,
; $06 the place in the strip buffer. $08 becomes 1 if the strip starts with the lower half
; of a big tile, and $0A the place in the strip by the layer's height on the screen.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the map at $13, the layer's offset at $0E.
; Exit: nothing.
    %at($C20811, $C20811)
WorldColumnPlaces:
    lda.b world_look_y_or_script_wait
    xba
    lsr a
    lsr a
    sta.b world_trail_try
    lsr a
    adc.b world_trail_try
    sta.b world_sprite_x_or_work_word
    lda.b world_tile_kinds_pointer
    clc
    adc.b world_look_x
    sta.b world_object_state
    lda.w world_strip_pointer
    sta.b world_try_y
    ldx.b world_other_y_or_animation_wait
    stz.b world_look_x
    lda.w world_layer_rows,x
    lsr a
    bcs .L1
    inc.b world_look_x
.L1:
    lda.b world_object_foot_or_limit,x
    sec
    sbc.w #$0008
    and.w #$00F8
    lsr a
    lsr a
    sta.b world_look_y_or_script_wait
    rts

; @routine C2:0843 WorldBuildUpperRow
; WHAT IT DOES: Builds in the strip buffer a row of 34 small tiles, taken from the upper
; halves of a row of the map's big tiles.
; HOW: As a column, but along the row: the map's right edge goes on at its left one, and the
; strip wraps at the 64 tiles of the screen.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
; Exit: nothing.
    %at($C20843, $C20843)
WorldBuildUpperRow:
    jsr.w WorldRowPlaces
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0022
    sta.b world_trail_try
.L1:
    ldy.b world_sprite_x_or_work_word
    lda.b (world_object_state),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_tiles
    tax
    ldy.b world_look_y_or_script_wait
    lda.b world_look_x
    lsr a
    bcs .L2
    lda.w world_argument_1,x
    sta.b (world_try_y),y
    bra .L4
.L2:
    lda.w world_object_state,x
    sta.b (world_try_y),y
    lda.b world_sprite_x_or_work_word
    inc a
    cmp.w #$0060
    bcc .L3
    tdc
.L3:
    sta.b world_sprite_x_or_work_word
.L4:
    tya
    inc a
    inc a
    and.w #$007F
    sta.b world_look_y_or_script_wait
    inc.b world_look_x
    dec.b world_trail_try
    bne .L1
    plb
    rts

; @routine C2:088F WorldBuildLowerRow
; WHAT IT DOES: Builds in the strip buffer a row of 34 small tiles, taken from the lower
; halves of a row of the map's big tiles.
; HOW: As for the upper halves.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the layer's tables at $10 and $13.
; Exit: nothing.
    %at($C2088F, $C2088F)
WorldBuildLowerRow:
    jsr.w WorldRowPlaces
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0022
    sta.b world_trail_try
.L1:
    ldy.b world_sprite_x_or_work_word
    lda.b (world_object_state),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_tiles
    tax
    ldy.b world_look_y_or_script_wait
    lda.b world_look_x
    lsr a
    bcs .L2
    lda.w world_sprite_x_or_work_word,x
    sta.b (world_try_y),y
    bra .L4
.L2:
    lda.w world_try_y,x
    sta.b (world_try_y),y
    lda.b world_sprite_x_or_work_word
    inc a
    cmp.w #$0060
    bcc .L3
    tdc
.L3:
    sta.b world_sprite_x_or_work_word
.L4:
    tya
    inc a
    inc a
    and.w #$007F
    sta.b world_look_y_or_script_wait
    inc.b world_look_x
    dec.b world_trail_try
    bne .L1
    plb
    rts

; @routine C2:08DB WorldRowPlaces
; WHAT IT DOES: Works out where a row starts in the map, in the big tile and in the strip.
; HOW: $02 gets the address of the row in the map, $04 the column in it, $06 the place in
; the strip buffer. $08 becomes 1 if the strip starts with the right half of a big tile,
; and $0A the place in the strip by the layer's sideways place on the screen.
; WAITS: no.
; Entry: the map's column and row at $08 and $0A, the map at $13, the layer's offset at $0E.
; Exit: nothing.
    %at($C208DB, $C208DB)
WorldRowPlaces:
    lda.b world_look_x
    sta.b world_sprite_x_or_work_word
    lda.b world_look_y_or_script_wait
    xba
    lsr a
    lsr a
    sta.b world_trail_try
    lsr a
    adc.b world_trail_try
    clc
    adc.b world_tile_kinds_pointer
    sta.b world_object_state
    lda.w world_strip_pointer
    sta.b world_try_y
    ldx.b world_other_y_or_animation_wait
    stz.b world_look_x
    lda.w world_layer_columns,x
    lsr a
    bcs .L1
    inc.b world_look_x
.L1:
    lda.b world_object_y_speed,x
    sec
    sbc.w #$0008
    and.w #$01F8
    lsr a
    lsr a
    sta.b world_look_y_or_script_wait
    rts

; @routine C2:090D WorldSendColumn
; WHAT IT DOES: Puts the column just built into the list of transfers for the vertical blank.
; HOW: The screen is two screens of 32 columns side by side; the second one's columns lie
; $400 words on. The list is locked while the entry is written. The data goes down the
; screen, 32 words, and the strip buffer moves on behind it.
; WAITS: no.
; Entry: the column's place in pixels at $08, the layer's screen at $16. Exit: nothing.
    %at($C2090D, $C2090D)
WorldSendColumn:
    lda.b world_look_x
    lsr a
    lsr a
    lsr a
    and.w #$003F
    cmp.w #$0020
    bcc .L1
    clc
    adc.w #$03E0
.L1:
    clc
    adc.b world_object_y_fraction
    sta.b world_look_x
    sep #$30
    inc.w world_transfers_being_listed
    ldx.w world_transfers_end
    lda.b #$7E
    sta.w world_transfers+2,x
    lda.b #$81
    sta.w world_transfers+7,x
    rep #$20
    lda.w world_strip_pointer
    sta.w world_transfers,x
    lda.b world_look_x
    sta.w world_transfers+3,x
    lda.w #$0040
    sta.w world_transfers+5,x
    sep #$20
    txa
    clc
    adc.b #$08
    sta.w world_transfers_end
    stz.w world_transfers_being_listed
    rep #$30
    clc
    lda.w world_strip_pointer
    adc.w #$0040
    sta.w world_strip_pointer
    rts

; @routine C2:0961 WorldSendRow
; WHAT IT DOES: Puts the row just built into the list of transfers for the vertical blank.
; HOW: Two entries, as the row crosses the two screens that lie side by side: 32 words each.
; WAITS: no.
; Entry: the row's place in pixels at $0A, the layer's screen at $16.
; Exit: x, the first of the two entries in the list.
    %at($C20961, $C20961)
WorldSendRow:
    lda.b world_look_y_or_script_wait
    and.w #$00F8
    asl a
    asl a
    adc.b world_object_y_fraction
    sta.b world_look_x
    clc
    adc.w #$0400
    sta.b world_look_y_or_script_wait
    sep #$30
    inc.w world_transfers_being_listed
    ldx.w world_transfers_end
    lda.b #$7E
    sta.w world_transfers+2,x
    sta.w world_transfers+10,x
    lda.b #$80
    sta.w world_transfers+7,x
    sta.w world_transfers+15,x
    rep #$20
    lda.w #$0040
    sta.w world_transfers+5,x
    sta.w world_transfers+13,x
    lda.w world_strip_pointer
    sta.w world_transfers,x
    clc
    adc.w #$0040
    sta.w world_transfers+8,x
    lda.b world_look_x
    sta.w world_transfers+3,x
    lda.b world_look_y_or_script_wait
    sta.w world_transfers+11,x
    sep #$20
    txa
    clc
    adc.b #$10
    sta.w world_transfers_end
    stz.w world_transfers_being_listed
    rep #$30
    clc
    lda.w world_strip_pointer
    adc.w #$0080
    sta.w world_strip_pointer
    rts
