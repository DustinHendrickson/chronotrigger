; The map's tile layers and its properties: unpacked from the ROM, taken apart into planes of 64 by 64 tiles,
; and the map's exits and treasures entered on theirs. The planes lie side by side, 64 bytes of each to a row
; of 256.

; @routine C0:A33B MapLayersLoad
; WHAT IT DOES: Loads the map's tiles: unpacks them, reads its settings, and builds the planes of tiles,
; properties, exits and treasures.
; HOW: The scene's number for its map finds a three byte pointer. The unpacked map begins with six bytes: the
; sizes of layers 1 and 2, in steps of 16 tiles; layer 3's size and four switches; the drift of layer 2; the
; drift of layer 3; what the main and the sub screen show; the colour arithmetic. A map without layer 3 has
; the size of it stored all the same.
; WAITS: no.
; Entry: the scene's record is chosen. Exit: nothing.
    %at($C0A33B, $C0A33B)
MapLayersLoad:
    rep #$20
    ldx.b place_record_offset
    lda.l place_record_layout,x
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l map_layout_pointers,x
    sta.w unpack_source
    lda.w #$B500
    sta.w unpack_target
    sep #$20
    lda.l map_layout_pointers+2,x
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    stz.w layer1_width_high
    stz.w layer1_height_high
    stz.w layer2_width_high
    stz.w layer2_height_high
    stz.w layer3_width_high
    stz.w layer3_height_high
    lda.l map_data_switches
    sta.b layer_scratch_word
    bpl .L1
    lda.b #$01
    sta.w place_layer_settings
    bra .L2
.L1:
    stz.w place_layer_settings
.L2:
    lda.b layer_scratch_word
    bit.b #$40
    bne .L3
    stz.w layer2_at_half_speed
    bra .L4
.L3:
    lda.b #$80
    sta.w layer2_at_half_speed
.L4:
    lda.b layer_scratch_word
    bit.b #$20
    bne .L5
    stz.b layers_on_their_own
    bra .L6
.L5:
    lda.b #$04
    sta.b layers_on_their_own
.L6:
    lda.b layer_scratch_word
    bit.b #$10
    beq .L7
    lda.b layers_on_their_own
    ora.b #$02
    sta.b layers_on_their_own
.L7:
    lda.b layer_scratch_word
    and.b #$03
    inc a
    asl a
    asl a
    asl a
    asl a
    sta.w layer3_width
    lda.b layer_scratch_word
    and.b #$0C
    clc
    adc.b #$04
    asl a
    asl a
    sta.w layer3_height
    lda.l map_data_sizes
    sta.b layer_scratch_column
    and.b #$03
    inc a
    asl a
    asl a
    asl a
    asl a
    sta.w layer1_width
    lda.b layer_scratch_column
    and.b #$0C
    clc
    adc.b #$04
    asl a
    asl a
    sta.w layer1_height
    lda.b layer_scratch_column
    and.b #$30
    clc
    adc.b #$10
    sta.w layer2_width
    lda.b layer_scratch_column
    and.b #$C0
    lsr a
    lsr a
    clc
    adc.b #$10
    sta.w layer2_height
    lda.l map_data_colour_mixing
    sta.w place_colour_mixing
    sta.w field_colour_mixing
    lda.l map_data_screens
    sta.b layer_scratch_word
    and.b #$07
    sta.b layer_scratch_column
    lda.b layer_scratch_word
    and.b #$08
    asl a
    ora.b layer_scratch_column
    sta.w map_main_layers
    lda.w layer_3_given_up
    beq .L8
    lda.w map_main_layers
    and.b #$13
    sta.w map_main_layers
.L8:
    lda.b layer_scratch_word
    and.b #$70
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer_scratch_column
    lda.b layer_scratch_word
    and.b #$80
    lsr a
    lsr a
    lsr a
    ora.b layer_scratch_column
    sta.w map_sub_layers
    lda.w layer_3_given_up
    beq .L9
    lda.w map_sub_layers
    and.b #$13
    sta.w map_sub_layers
.L9:
    lda.b layers_on_their_own
    sta.b layers_drawn_whole
    lda.l map_data_drift_2
    beq .L16
    sta.b layer_scratch_column
    sep #$10
    and.b #$07
    beq .L12
    tay
    lda.b #$01
.L10:
    dey
    beq .L11
    asl a
    bra .L10
.L11:
    sta.b layer2_drift_x
    lda.b layer_scratch_column
    bit.b #$08
    beq .L12
    lda.b layer2_drift_x
    eor.b #$FF
    inc a
    sta.b layer2_drift_x
.L12:
    lda.b layer_scratch_column
    and.b #$70
    beq .L15
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda.b #$01
.L13:
    dey
    beq .L14
    asl a
    bra .L13
.L14:
    sta.b layer2_drift_y
    lda.b layer_scratch_column
    bit.b #$80
    beq .L15
    lda.b layer2_drift_y
    eor.b #$FF
    inc a
    sta.b layer2_drift_y
.L15:
    lda.b layers_drawn_whole
    ora.b #$02
    sta.b layers_drawn_whole
    rep #$10
.L16:
    lda.l map_data_drift_3
    beq .L23
    sta.b layer_scratch_column
    sep #$10
    and.b #$07
    beq .L19
    tay
    lda.b #$01
.L17:
    dey
    beq .L18
    asl a
    bra .L17
.L18:
    sta.b layer3_drift_x
    lda.b layer_scratch_column
    bit.b #$08
    beq .L19
    lda.b layer3_drift_x
    eor.b #$FF
    inc a
    sta.b layer3_drift_x
.L19:
    lda.b layer_scratch_column
    and.b #$70
    beq .L22
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda.b #$01
.L20:
    dey
    beq .L21
    asl a
    bra .L20
.L21:
    sta.b layer3_drift_y
    lda.b layer_scratch_column
    bit.b #$80
    beq .L22
    lda.b layer3_drift_y
    eor.b #$FF
    inc a
    sta.b layer3_drift_y
.L22:
    lda.b layers_drawn_whole
    ora.b #$04
    sta.b layers_drawn_whole
    rep #$10
.L23:
    jsr.w MapSetSizes
    jsr.w MapPlanesFromUnpacked
    jsr.w MapExitsPlane
    pld
    rts

; @routine C0:A508 MapNothing
; WHAT IT DOES: Nothing. The setting up of a map calls it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0A508, $C0A508)
MapNothing:
    rts

; @routine C0:A509 MapScreenSettings
; WHAT IT DOES: Gives the picture hardware the map's settings: which layers each screen shows and the colour
; arithmetic, and no mosaic.
; HOW: Four registers are written.
; WAITS: no.
; Entry: the map's settings are read. Exit: nothing.
    %at($C0A509, $C0A509)
MapScreenSettings:
    lda.w map_main_layers
    sta.w TM
    lda.w map_sub_layers
    sta.w TS
    lda.w place_colour_mixing
    sta.w CGADSUB
    lda.b #$00
    sta.w MOSAIC
    rts

; @routine C0:A521 MapPlanesFromUnpacked
; WHAT IT DOES: Spreads the unpacked map into planes: the tiles of layers 1 and 2, and of 3 if there is one,
; and three planes of what each tile of layer 1's size is to walk on.
; HOW: Everything is read in one go through the work RAM port. The properties come as three bytes a tile.
; With the first one's top bit set a count follows, and that many tiles, 256 for a count of 0, get the same
; three; such a run goes on over the ends of rows, and stops with the plane.
; WAITS: no.
; Entry: the map is unpacked and its sizes are read. Exit: nothing.
    %at($C0A521, $C0A521)
MapPlanesFromUnpacked:
    ldx.w #$B506
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.w layer1_height
    rep #$20
    xba
    and.w #$FF00
    sta.b layer_scratch_column
    sep #$20
    lda.w layer1_width
    rep #$20
    and.w #$00FF
    sta.b layer_scratch_row
    sep #$20
    ldx.w #$0000
.L1:
    lda.w WMDATA
    sta.l layer1_map,x
    inx
    cpx.b layer_scratch_row
    bcc .L1
    lda.b layer_scratch_row_high
    inc a
    sta.b layer_scratch_row_high
    xba
    lda.b #$00
    tax
    cpx.b layer_scratch_column
    bcc .L1
    lda.w layer2_height
    rep #$20
    xba
    and.w #$FF00
    sta.b layer_scratch_column
    sep #$20
    lda.w layer2_width
    rep #$20
    and.w #$00FF
    sta.b layer_scratch_row
    sep #$20
    ldx.w #$0000
.L2:
    lda.w WMDATA
    sta.l layer2_map,x
    inx
    cpx.b layer_scratch_row
    bcc .L2
    lda.b layer_scratch_row_high
    inc a
    sta.b layer_scratch_row_high
    xba
    lda.b #$00
    tax
    cpx.b layer_scratch_column
    bcc .L2
    lda.w place_layer_settings
    and.b #$01
    beq .L4
    lda.w layer3_height
    rep #$20
    xba
    and.w #$FF00
    sta.b layer_scratch_column
    sep #$20
    lda.w layer3_width
    rep #$20
    and.w #$00FF
    sta.b layer_scratch_row
    sep #$20
    ldx.w #$0000
.L3:
    lda.w WMDATA
    sta.l layer3_map,x
    inx
    cpx.b layer_scratch_row
    bcc .L3
    lda.b layer_scratch_row_high
    inc a
    sta.b layer_scratch_row_high
    xba
    lda.b #$00
    tax
    cpx.b layer_scratch_column
    bcc .L3
.L4:
    lda.w layer1_height
    rep #$20
    xba
    and.w #$FF00
    sta.b layer_scratch_column
    sep #$20
    lda.w layer1_width
    rep #$20
    and.w #$00FF
    sta.b layer_scratch_row
    sep #$20
    ldx.w #$0000
    tdc
    xba
.L5:
    lda.w WMDATA
    bmi .L7
    sta.l layer_map_extra_bits,x
    lda.w WMDATA
    sta.l map_properties,x
    lda.w WMDATA
    sta.l map_properties_second,x
.L6:
    inx
    cpx.b layer_scratch_row
    bcc .L5
    lda.b layer_scratch_row_high
    inc a
    sta.b layer_scratch_row_high
    xba
    lda.b #$00
    tax
    cpx.b layer_scratch_column
    bcc .L5
    rts
.L7:
    and.b #$7F
    sta.b strip_column_or_ground_shape
    sta.l layer_map_extra_bits,x
    lda.w WMDATA
    sta.b strip_row_or_ground_properties
    sta.l map_properties,x
    lda.w WMDATA
    sta.b strip_tiles_or_ground_heights
    sta.l map_properties_second,x
    tdc
    xba
    lda.w WMDATA
    bne .L8
    ldy.w #$0100
    bra .L9
.L8:
    tay
.L9:
    dey
    beq .L6
    inx
    cpx.b layer_scratch_row
    bcc .L10
    lda.b layer_scratch_row_high
    inc a
    sta.b layer_scratch_row_high
    xba
    lda.b #$00
    tax
    cpx.b layer_scratch_column
    bcc .L10
    rts
.L10:
    lda.b strip_column_or_ground_shape
    sta.l layer_map_extra_bits,x
    lda.b strip_row_or_ground_properties
    sta.l map_properties,x
    lda.b strip_tiles_or_ground_heights
    sta.l map_properties_second,x
    bra .L9

; @routine C0:A66B MapExitsPlane
; WHAT IT DOES: Enters the map's exits on a plane: each tile gets the number of the exit on it, or $80.
; HOW: The exits of all maps lie one after the other, found through a table of where each map's begin. A
; record of seven bytes begins with the first tile and a size less 1; the size's top bit says that the exit
; goes down instead of right. A tile past the map's edge comes in at the other side.
; WAITS: no.
; Entry: the map's number and size. Exit: nothing.
    %at($C0A66B, $C0A66B)
MapExitsPlane:
    lda.b #$80
    ldx.w #$0000
.L1:
    sta.l map_exit_numbers,x
    inx
    cpx.w #$0040
    bcc .L1
    rep #$20
    ldy.w #$AF80
.L2:
    ldx.w #$7080
    lda.w #$003F
    phb
    mvn $7E,$7E
    plb
    tya
    sec
    sbc.w #$0140
    tay
    cpy.w #$7080
    bne .L2
    lda.w place_number
    and.w #$01FF
    asl a
    tax
    lda.l map_exit_records,x
    sta.b place_exits_first
    inx
    inx
    lda.l map_exit_records,x
    sta.b layer_scratch_end
    ldx.b place_exits_first
    stz.b layer_scratch_row
.L3:
    cpx.b layer_scratch_end
    bcs .L8
    lda.w #$0000
    sep #$20
    lda.l exit_record_size,x
    bmi .L5
    tay
    rep #$20
    lda.l map_exit_records,x
    stx.b layer_scratch_column
.L4:
    and.b layer1_column_mask
    tax
    sep #$20
    lda.b layer_scratch_row
    sta.l map_exit_numbers,x
    cpy.w #$0000
    beq .L7
    dey
    inx
    txa
    bra .L4
.L5:
    and.b #$7F
    tay
    rep #$20
    lda.l map_exit_records,x
    stx.b layer_scratch_column
.L6:
    and.b layer1_column_mask
    tax
    sep #$20
    lda.b layer_scratch_row
    sta.l map_exit_numbers,x
    cpy.w #$0000
    beq .L7
    dey
    rep #$20
    txa
    clc
    adc.w #$0100
    bra .L6
.L7:
    inc a
    sta.b layer_scratch_row
    rep #$20
    lda.b layer_scratch_column
    clc
    adc.w #$0007
    tax
    bra .L3
.L8:
    sep #$20
    rts

; @routine C0:A712 MapTreasuresPlane
; WHAT IT DOES: Enters the map's treasures on a plane: each tile gets the number of the treasure on it, or
; $80. Those already taken are shown open.
; HOW: As for the exits, with records of four bytes. A list that begins with 0 stands for that of another
; map, whose number follows. Where the treasure is taken, the tile of layer 1 is changed from closed to open,
; for the two pictures of closed treasures, if the tile is one of the second tile set.
; WAITS: no.
; Entry: the map's number and size; the tiles are loaded. Exit: nothing.
    %at($C0A712, $C0A712)
MapTreasuresPlane:
    lda.b #$80
    ldx.w #$0000
.L1:
    sta.l map_chest_numbers,x
    inx
    cpx.w #$0040
    bcc .L1
    rep #$20
    ldy.w #$AFC0
.L2:
    ldx.w #$70C0
    lda.w #$003F
    phb
    mvn $7E,$7E
    plb
    tya
    sec
    sbc.w #$0140
    tay
    cpy.w #$70C0
    bne .L2
    lda.l place_chest_offsets
    sta.b chest_records_begin
    lda.w place_number
    and.w #$01FF
.L3:
    asl a
    tax
    lda.l place_chest_offsets+2,x
    sta.b layer_scratch_end
    lda.l place_chest_offsets,x
    cmp.b layer_scratch_end
    beq .L8
    sta.b place_chests_begin
    stx.b layer_scratch_word
    tax
    lda.l chest_positions,x
    bne .L4
    lda.l chest_contents,x
    bra .L3
.L4:
    ldx.b place_chests_begin
    stz.b layer_scratch_row
.L5:
    cpx.b layer_scratch_end
    bcs .L8
    lda.l chest_positions,x
    stx.b layer_scratch_column
    and.b layer1_column_mask
    tax
    sep #$20
    lda.b layer_scratch_row
    sta.l map_chest_numbers,x
    jsr.w MapTreasureTaken
    bcc .L7
    lda.l layer_map_extra_bits,x
    bit.b #$01
    beq .L7
    lda.l layer1_map,x
    cmp.b #$FE
    beq .L6
    cmp.b #$E0
    bne .L7
    lda.b #$E1
    sta.l layer1_map,x
    bra .L7
.L6:
    lda.b #$FF
    sta.l layer1_map,x
.L7:
    lda.b layer_scratch_row
    inc a
    sta.b layer_scratch_row
    rep #$20
    lda.b layer_scratch_column
    clc
    adc.w #$0004
    tax
    bra .L5
.L8:
    sep #$20
    rts

; @routine C0:A7BC MapTreasureTaken
; WHAT IT DOES: Tells whether the party has already taken the treasure being looked at.
; HOW: The record's place counted from the first treasure of the game is its number, and the number is that
; of a bit among the 512 kept for treasures.
; WAITS: no.
; Entry: the record's place is stored. Exit: true if it is taken.
    %at($C0A7BC, $C0A7BC)
MapTreasureTaken:
    phx
    rep #$20
    lda.b layer_scratch_column
    sec
    sbc.b chest_records_begin
    lsr a
    lsr a
    sta.b layer_scratch_word
    lsr a
    lsr a
    lsr a
    and.w #$003F
    tax
    sep #$20
    lda.b layer_scratch_word
    and.b #$07
    tay
    lda.w bit_masks,y
    sta.b layer_scratch_word
    lda.l chests_opened,x
    bit.b layer_scratch_word
    bne .L1
    plx
    clc
    rts
.L1:
    plx
    sec
    rts
