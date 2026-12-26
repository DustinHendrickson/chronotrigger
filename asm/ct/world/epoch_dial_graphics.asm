; Loading the pictures of the Epoch's dial and starting its objects.

; @routine C2:71F9 WorldEpochUnpack
; WHAT IT DOES: Unpacks one of the three packed blocks of the dial's screen.
; HOW: A table has where each lies and where in work RAM it goes: the tiles, the colours and
; the tile map.
; WAITS: no.
; Entry: A, the bank it lies in; its number, 0 to 2, at $0008. Exit: nothing.
    %at($C271F9, $C2714D)
WorldEpochUnpack:
    sta.w unpack_source_bank
    rep #$20
    lda.b world_look_x
    and.w #$00FF
    asl a
    asl a
    tax
    lda.l epoch_dial_packed,x
    sta.w unpack_source
    lda.l epoch_dial_packed_targets,x
    sta.w unpack_target
    sep #$20
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:722C WorldEpochSendBackground
; WHAT IT DOES: Sends the dots of the background's mode 7 tiles to video memory.
; HOW: 2048 bytes, 32 tiles, into the high bytes from the start on.
; WAITS: no.
; Entry: the screen is dark. Exit: nothing.
    %at($C2722C, $C27180)
WorldEpochSendBackground:
    ldx.w #$0000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1900
    stx.w DMAP7
    ldx.w #$9000
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0800
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C2:7254 WorldEpochSendTileMap
; WHAT IT DOES: Fills the mode 7 tile map with 16 copies of one block of 32 by 32 tiles.
; HOW: A table has where each copy begins. The block goes over row by row, 64 bytes each, as
; the map's own rows are 128 long.
; WAITS: no.
; Entry: the screen is dark; the block is unpacked. Exit: nothing.
    %at($C27254, $C271A8)
WorldEpochSendTileMap:
    rep #$20
    stz.b world_other_x
.L1:
    ldx.b world_other_x
    lda.l epoch_dial_map_copies,x
    sta.b world_look_x
    sep #$20
    ldx.w #$9000
    stx.b world_look_y_or_script_wait
    lda.b #$20
    sta.b world_argument_1
.L2:
    ldx.b world_look_x
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.b world_look_y_or_script_wait
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0040
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.b world_look_x
    clc
    adc.w #$0080
    sta.b world_look_x
    lda.b world_look_y_or_script_wait
    clc
    adc.w #$0040
    sta.b world_look_y_or_script_wait
    sep #$20
    dec.b world_argument_1
    bne .L2
    rep #$20
    inc.b world_other_x
    inc.b world_other_x
    ldx.b world_other_x
    cpx.w #$0020
    bne .L1
    sep #$20
    rts

; @routine C2:72D8 WorldSendListedTiles
; WHAT IT DOES: Sends tiles to video memory in the order of a list.
; HOW: Each byte of the list is a tile of 32 bytes; they go one behind the other.
; WAITS: no.
; Entry: how many at $0000, the place in video memory at $0008, the list at $0010 and the tiles
; at $0013. The screen is dark. Exit: nothing.
    %at($C272D8, $C2722C)
WorldSendListedTiles:
    rep #$20
.L1:
    lda.b [world_object_tiles]
    inc.b world_object_tiles
    and.w #$00FF
    xba
    lsr a
    lsr a
    lsr a
    adc.b world_tile_kinds_pointer
    sta.b world_look_y_or_script_wait
    sep #$20
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$80
    sta.w VMAIN
    ldx.b world_look_x
    stx.w VMADDL
    ldx.b world_look_y_or_script_wait
    stx.w A1T7L
    lda.b world_tile_kinds_bank
    sta.w A1B7
    ldx.w #$0020
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    clc
    lda.b world_look_x
    adc.w #$0010
    sta.b world_look_x
    dec.b world_argument_1
    bne .L1
    sep #$20
    rts

; @routine C2:7361 WorldEpochSpreadDots
; WHAT IT DOES: Makes the background's mode 7 tiles, which have a byte a dot, from
; a picture with two dots a byte.
; HOW: The high half of each byte is the first dot. 1024 bytes become 2048.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27361, $C272B5)
WorldEpochSpreadDots:
    tdc
    ldx.w #$9000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$0000
.L1:
    lda.l epoch_dial_background,x
    tay
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w WMDATA
    tya
    and.b #$0F
    sta.w WMDATA
    inx
    cpx.w #$0400
    bne .L1
    rts

; @routine C2:7389 WorldEpochLoadDial
; WHAT IT DOES: Loads everything the dial's screen shows and starts its objects.
; HOW: The sprites' tiles come first, half of them put together from a list. The colours go to
; $7E:C000 and, with one entry made white, to the palette that is sent in the next vertical blank.
; Then the background, and the objects: the needle, two scripts, the background's flow, the seven
; signs and a last script. A new object begins as a copy of the running one, so the running one's
; own number is counted up between the signs and put back afterwards.
; WAITS: no.
; Entry: the screen is dark. Exit: nothing.
    %at($C27389, $C272DD)
WorldEpochLoadDial:
    stz.b world_look_x
    lda.b #$C3
    jsr.w WorldEpochUnpack
    ldx.w #$6400
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$9800
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0800
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$6000
    stx.b world_look_x
    ldx.w #ver($7321,$7275)
    stx.b world_object_tiles
    lda.b #$C2
    sta.b world_object_x_fraction
    ldx.w #$9000
    stx.b world_tile_kinds_pointer
    lda.b #$7F
    sta.b world_tile_kinds_bank
    ldx.w #$0040
    stx.b world_argument_1
    jsr.w WorldSendListedTiles
    lda.b #$01
    sta.b world_look_x
    lda.b #$C6
    jsr.w WorldEpochUnpack
    rep #$20
    phb
    ldx.w #$8C00
    ldy.w #$C000
    lda.w #$01FF
    mvn $7E,$7F
    lda.w #$FFFF
    sta.l epoch_dial_colour_209
    ldx.w #$8C00
    ldy.w #$0920
    lda.w #$01FF
    mvn $00,$7F
    plb
    sep #$20
    inc.b world_look_x
    lda.b #$C6
    jsr.w WorldEpochUnpack
    jsr.w WorldEpochSendTileMap
    jsr.w WorldEpochSpreadDots
    jsr.w WorldEpochSendBackground
    ldx.w #lo16(WorldEpochNeedle)
    jsr.w WorldStartObject
    lda.b #$C2
    ldx.w #ver($74B8,$740C)
    jsr.w WorldStartScript
    lda.b #$C2
    ldx.w #ver($7504,$7458)
    jsr.w WorldStartScript
    ldx.w #lo16(WorldEpochRipple)
    jsr.w WorldStartObject
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    sta.b world_look_y_or_script_wait
    stz.w world_object_tiles_above,x
    lda.b #$07
    sta.b world_argument_2
.L1:
    ldx.w #lo16(WorldEpochSign)
    jsr.w WorldStartObject
    ldx.b world_current_object
    inc.w world_object_tiles_above,x
    dec.b world_argument_2
    bne .L1
    lda.b world_look_y_or_script_wait
    sta.w world_object_tiles_above,x
    lda.b #$C2
    ldx.w #ver($74AE,$7402)
    jmp.w WorldStartScript
