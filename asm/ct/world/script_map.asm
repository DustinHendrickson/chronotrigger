; World script commands about the map: changing its tiles, its exits and places, sending tiles, and
; leaving it.

; @routine C2:1100 WorldScriptOpenMap
; WHAT IT DOES: World script command 5: leaves the world map for another map.
; HOW: The map that is left and the place of the picture's middle are noted twice, for coming
; back. The command holds the map's number (9 bits) with the way to look above it, and the
; place to arrive at. The main loop does the rest when it sees its new state.
; WAITS: no.
; Entry: the script at $58. Exit: a, 5 bytes on; x, the way to look; carry, the lowest bit
; of the command's second byte; zero clear.
    %at($C21100, $C21100)
WorldScriptOpenMap:
    lda.w place_number
    sta.w left_place_number
    sta.w world_return_number
    lda.b world_layer2_column
    clc
    adc.w #$0010
    cmp.w #$00C0
    bcc .L1
    sbc.w #$00C0
.L1:
    sta.w left_x
    sta.w world_return_x
    lda.b world_layer2_row
    clc
    adc.w #$0010
    and.w #$007F
    sep #$20
    sta.w left_y
    sta.w world_return_y
    rep #$20
    ldy.w #$0001
    lda.b [world_script],y
    and.w #$01FF
    sta.w place_number
    sep #$20
    iny
    lda.b [world_script],y
    lsr a
    sta.w party_way
    iny
    lda.b [world_script],y
    sta.w party_tile_x
    iny
    lda.b [world_script],y
    sta.w party_tile_y
    tdc
    lda.w party_way
    and.b #$03
    tax
    lda.l world_way_to_look,x
    sta.w left_facing
    lda.b #$02
    sta.w world_main_state
    rep #$20
    lda.w #$0005
    rts

; @routine C2:116B WorldScriptSetTile
; WHAT IT DOES: World script command 7: changes one big tile of the stored map.
; HOW: The command holds the layer, x, y and the tile. The row is multiplied by 96 in the
; processor's multiplier. The picture is not redrawn here.
; WAITS: no.
; Entry: the script at $58. Exit: a, 5 bytes on; x, the layer's offset; the carry of the
; address sum; zero clear.
    %at($C2116B, $C2116B)
WorldScriptSetTile:
    ldy.w #$0001
    lda.b [world_script],y
    dec a
    and.w #$00FF
    asl a
    tax
    lda.l world_layer_maps,x
    sta.b world_object_tiles
    sep #$20
    lda.b #$7E
    sta.b world_object_x_fraction
    ldy.w #$0003
    lda.b [world_script],y
    sta.w WRMPYA
    lda.b #$60
    sta.w WRMPYB
    rep #$20
    clc
    ldy.w #$0002
    lda.b [world_script],y
    and.w #$00FF
    adc.w RDMPYL
    clc
    adc.b world_object_tiles
    sta.b world_object_tiles
    tdc
    sep #$20
    ldy.w #$0004
    lda.b [world_script],y
    sta.b [world_object_tiles]
    rep #$20
    lda.w #$0005
    rts

; @routine C2:11B2 WorldScriptTakeOver
; WHAT IT DOES: World script command 8: names the script that is to lead a member of the party.
; HOW: The command holds the script's address and the character. The address goes to the
; place of whichever of the three members that is; character 7 has a place of its own. If the
; character is not in the party nothing happens.
; WAITS: no.
; Entry: the script at $58; x, handed on if nothing happens. Exit: a, 4 bytes on; x, the
; script's address if it was taken; the carry of the last compare; zero clear.
    %at($C211B2, $C211B2)
WorldScriptTakeOver:
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_look_x
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    cmp.b #$07
    bne .L1
    ldx.b world_look_x
    stx.w world_last_character_script
    bra .L4
.L1:
    cmp.l party_members
    bne .L2
    ldx.b world_look_x
    stx.w world_walker_scripts
    bra .L4
.L2:
    cmp.l party_members+1
    bne .L3
    ldx.b world_look_x
    stx.w world_walker_scripts+2
    bra .L4
.L3:
    cmp.l party_members+2
    bne .L4
    ldx.b world_look_x
    stx.w world_walker_scripts+4
.L4:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:17D2 WorldScriptSendTiles
; WHAT IT DOES: World script command 51: has tiles sent to video memory in the next vertical
; blank.
; HOW: The command holds the source's bank, its address, the place in video memory and the
; length. They become the next entry of the list, which is locked meanwhile.
; WAITS: no.
; Entry: the script at $58. Exit: a, 8 bytes on; x, the entry; carry clear unless the list
; wrapped; zero clear.
    %at($C217D2, $C217D2)
WorldScriptSendTiles:
    sep #$30
    ldx.b world_transfers_end
    inc.b world_transfers_being_listed
    ldy.b #$01
    lda.b [world_script],y
    sta.w world_transfers+2,x
    lda.b #$80
    sta.b world_transfers+7,x
    rep #$20
    ldy.b #$02
    lda.b [world_script],y
    sta.b world_transfers,x
    ldy.b #$04
    lda.b [world_script],y
    sta.b world_transfers+3,x
    ldy.b #$06
    lda.b [world_script],y
    sta.b world_transfers+5,x
    sep #$20
    txa
    clc
    adc.b #$08
    sta.b world_transfers_end
    stz.b world_transfers_being_listed
    rep #$30
    lda.w #$0008
    rts

; @routine C2:1947 WorldScriptDrawLayer
; WHAT IT DOES: World script command 62: draws a whole layer of the map again.
; HOW: The command's byte is the layer. It writes to video memory at once, so the screen has to
; be off.
; WAITS: no.
; Entry: the script at $58. Exit: a, 2 bytes on; x and carry as the drawing leaves them.
    %at($C21947, $C21947)
WorldScriptDrawLayer:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_argument_1
    jsr.w WorldDrawLayer
    rep #$20
    lda.w #$0002
    rts

; @routine C2:1A52 WorldScriptPlaceOn
; WHAT IT DOES: World script command 68: makes an exit or a place of the map work.
; HOW: The command holds which of the three lists and the number in it. The top bit of a
; record's first byte says that it counts.
; WAITS: no.
; Entry: a, whose high byte counts in the list's offset; the script at $58. Exit: a, 3 bytes
; on; x, the list's offset; the carry of the address sum; zero clear.
    %at($C21A52, $C21A52)
WorldScriptPlaceOn:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    asl a
    tax
    jsr.w (WorldPlaceListKind,x)
    sep #$20
    lda.b #$7E
    sta.b world_object_x_fraction
    lda.b [world_object_tiles]
    ora.b #$80
    sta.b [world_object_tiles]
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1A76 WorldFindExit
; WHAT IT DOES: Finds an exit's record by its number.
; HOW: Seven bytes each: eight times the number less once.
; WAITS: no.
; Entry: a, whose high byte joins the number; y, the byte before the number in the command;
; the script at $58. Exit: the address at $10; the carry of the last sum.
    %at($C21A76, $C21A76)
WorldFindExit:
    iny
    lda.b [world_script],y
    rep #$20
    sta.b world_argument_1
    asl a
    asl a
    asl a
    sec
    sbc.b world_argument_1
    clc
    adc.w #$7E00
    sta.b world_object_tiles
    rts

; @routine C2:1A8A WorldFindEventPlace
; WHAT IT DOES: Finds the record of a place that starts a script, by its number.
; HOW: Three bytes each.
; WAITS: no.
; Entry: a, whose high byte joins the number; y, the byte before the number in the command;
; the script at $58. Exit: the address at $10; the carry of the last sum.
    %at($C21A8A, $C21A8A)
WorldFindEventPlace:
    iny
    lda.b [world_script],y
    rep #$20
    sta.b world_argument_1
    asl a
    adc.b world_argument_1
    clc
    adc.w #$8300
    sta.b world_object_tiles
    rts

; @routine C2:1A9B WorldFindThirdPlace
; WHAT IT DOES: Finds a record of the third list of places by its number.
; HOW: Three bytes each.
; WAITS: no.
; Entry: a, whose high byte joins the number; y, the byte before the number in the command;
; the script at $58. Exit: the address at $10; the carry of the last sum.
    %at($C21A9B, $C21A9B)
WorldFindThirdPlace:
    iny
    lda.b [world_script],y
    rep #$20
    sta.b world_argument_1
    asl a
    adc.b world_argument_1
    clc
    adc.w #$8180
    sta.b world_object_tiles
    rts

; @routine C2:1AAC WorldScriptPlaceOff
; WHAT IT DOES: World script command 69: makes an exit or a place of the map do nothing.
; HOW: As for making one work, with the top bit taken away.
; WAITS: no.
; Entry: a, whose high byte counts in the list's offset; the script at $58. Exit: a, 3 bytes
; on; x, the list's offset; the carry of the address sum; zero clear.
    %at($C21AAC, $C21AAC)
WorldScriptPlaceOff:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    asl a
    tax
    jsr.w (WorldPlaceListKind,x)
    sep #$20
    lda.b #$7E
    sta.b world_object_x_fraction
    lda.b [world_object_tiles]
    and.b #$7F
    sta.b [world_object_tiles]
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1B2F WorldScriptCopyTiles
; WHAT IT DOES: World script command 79: copies a rectangle of big tiles from one place of the
; stored maps to another, even from one layer to the other.
; HOW: The command holds layer, x and y of the source, the same of the goal, then width and
; height. Row by row through the port to work RAM; a width or height of 0 would be 256.
; WAITS: no.
; Entry: the script at $58. Exit: a, 9 bytes on; x, the goal of the last row; the carry of
; the last address sum; zero clear.
    %at($C21B2F, $C21B2F)
WorldScriptCopyTiles:
    sep #$20
    tdc
    lda.b #$7E
    sta.b world_object_x_fraction
    sta.b world_tile_kinds_bank
    ldy.w #$0001
    lda.b [world_script],y
    cmp.b #$01
    bne .L1
    ldx.w #$4000
    bra .L2
.L1:
    ldx.w #$5800
.L2:
    stx.b world_object_tiles
    ldy.w #$0003
    lda.b [world_script],y
    sta.w WRMPYA
    lda.b #$60
    sta.w WRMPYB
    dey
    clc
    lda.b [world_script],y
    rep #$20
    adc.w RDMPYL
    clc
    adc.b world_object_tiles
    sta.b world_object_tiles
    sep #$20
    tdc
    ldy.w #$0004
    lda.b [world_script],y
    cmp.b #$01
    bne .L3
    ldx.w #$4000
    bra .L4
.L3:
    ldx.w #$5800
.L4:
    stx.b world_tile_kinds_pointer
    ldy.w #$0006
    lda.b [world_script],y
    sta.w WRMPYA
    lda.b #$60
    sta.w WRMPYB
    dey
    clc
    lda.b [world_script],y
    rep #$20
    adc.w RDMPYL
    clc
    adc.b world_tile_kinds_pointer
    sta.b world_tile_kinds_pointer
    sep #$20
    tdc
    ldy.w #$0007
    lda.b [world_script],y
    sta.b world_argument_1
    iny
    lda.b [world_script],y
    sta.b world_argument_2
.L5:
    lda.b world_argument_1
    sta.b world_object_state
    ldx.b world_tile_kinds_pointer
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0000
.L6:
    lda.b [world_object_tiles],y
    sta.w WMDATA
    iny
    dec.b world_object_state
    bne .L6
    rep #$20
    clc
    lda.b world_object_tiles
    adc.w #$0060
    sta.b world_object_tiles
    clc
    lda.b world_tile_kinds_pointer
    adc.w #$0060
    sta.b world_tile_kinds_pointer
    tdc
    sep #$20
    dec.b world_argument_2
    bne .L5
    rep #$20
    lda.w #$0009
    rts

; @routine C2:1BE0 WorldScriptShowTile
; WHAT IT DOES: World script command 80: changes one big tile in the picture, not in the
; stored map.
; HOW: The command holds the layer, x and y on its screen and the tile. The tile's four words
; go out as two entries of the list for the vertical blank, one for each line. The
; layer's two screens lie side by side, so x from 16 on is $400 words further.
; WAITS: no.
; Entry: the script at $58. Exit: a, 5 bytes on; x, the first entry; carry clear unless the
; list wrapped; zero clear.
    %at($C21BE0, $C21BE0)
WorldScriptShowTile:
    sep #$20
    tdc
    ldy.w #$0001
    lda.b [world_script],y
    cmp.b #$01
    bne .L1
    ldx.w #$3000
    ldy.w #$6000
    bra .L2
.L1:
    ldx.w #$3800
    ldy.w #$6800
.L2:
    stx.b world_object_tiles
    sty.b world_tile_kinds_pointer
    ldy.w #$0002
    lda.b [world_script],y
    asl a
    and.b #$3F
    sta.b world_argument_1
    stz.b world_argument_2
    and.b #$1F
    sta.b world_object_state
    stz.b world_object_frames
    iny
    lda.b [world_script],y
    asl a
    and.b #$1F
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.b world_tile_kinds_pointer
    clc
    adc.b world_object_state
    sta.b world_tile_kinds_pointer
    lda.b world_argument_1
    bit.w #$0020
    beq .L3
    clc
    lda.b world_tile_kinds_pointer
    adc.w #$0400
    sta.b world_tile_kinds_pointer
.L3:
    iny
    lda.b [world_script],y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_tiles
    sta.b world_object_tiles
    sep #$30
    ldx.b world_transfers_end
    inc.b world_transfers_being_listed
    lda.b #$7E
    sta.w world_transfers+2,x
    sta.w world_transfers+10,x
    lda.b #$80
    sta.b world_transfers+7,x
    sta.b world_transfers+15,x
    rep #$20
    lda.b world_object_tiles
    sta.b world_transfers,x
    clc
    adc.w #$0004
    sta.b world_transfers+8,x
    lda.b world_tile_kinds_pointer
    sta.b world_transfers+3,x
    clc
    adc.w #$0020
    sta.b world_transfers+11,x
    lda.w #$0004
    sta.b world_transfers+5,x
    sta.b world_transfers+13,x
    sep #$20
    txa
    clc
    adc.b #$10
    sta.b world_transfers_end
    stz.b world_transfers_being_listed
    rep #$30
    lda.w #$0005
    rts

; The jump table of WorldScriptPlaceOn.
    %at($C21A70, $C21A70)
WorldPlaceListKind:
    dw lo16(WorldFindExit)
    dw lo16(WorldFindEventPlace)
    dw lo16(WorldFindThirdPlace)
