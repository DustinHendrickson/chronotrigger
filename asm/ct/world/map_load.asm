; Loading a world: its record in the ROM, and the unpacking of its tiles, colours, maps, places and
; scripts.

; @routine C2:2703 WorldPlaceLeader
; WHAT IT DOES: Puts the leader at the place where the party arrives.
; HOW: The place is given in tiles of 8 pixels, and is kept in pixels.
; WAITS: no.
; Entry: the place at $0102 and $0103. Exit: nothing.
    %at($C22703, $C22703)
WorldPlaceLeader:
    rep #$20
    lda.w party_tile_x
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w world_walker_places
    lda.w party_tile_y
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.w world_walker_places+2
    sep #$20
    rts

; @routine C2:2720 WorldPlacePicture
; WHAT IT DOES: Puts the picture's top left corner so that the leader is in the middle.
; HOW: 16 small tiles to the left and 14 up, round the map's edge if needed, for layers 1 and 2.
; WAITS: no.
; Entry: the place at $0102 and $0103. Exit: nothing.
    %at($C22720, $C22720)
WorldPlacePicture:
    rep #$20
    lda.w party_tile_x
    and.w #$00FF
    sec
    sbc.w #$0010
    bpl .L1
    clc
    adc.w #$00C0
.L1:
    sta.b world_layer_columns
    sta.b world_layer2_column
    lda.w party_tile_y
    and.w #$00FF
    sec
    sbc.w #$000E
    bpl .L2
    clc
    adc.w #$0080
.L2:
    sta.b world_layer_rows
    sta.b world_layer2_row
    sep #$20
    rts

; @routine C2:274D WorldFindRecord
; WHAT IT DOES: Finds the record that says what a world is made of.
; HOW: The worlds are the maps from $01F0 on; a table holds the address of each one's record.
; WAITS: no.
; Entry: the map at $0100. Exit: the record's address at $ED.
    %at($C2274D, $C2274D)
WorldFindRecord:
    rep #$20
    lda.w place_number
    and.w #$01FF
    sec
    sbc.w #$01F0
    asl a
    tax
    lda.l world_records,x
    sta.b world_record
    sep #$20
    lda.b #$C6
    sta.b world_record+2
    rts

; @routine C2:2768 WorldUnpackSpriteTiles
; WHAT IT DOES: Unpacks the four blocks of sprite tiles of a world.
; HOW: One after the other, 4 KB apart; one the world does not have leaves its room as it was.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22768, $C22768)
WorldUnpackSpriteTiles:
    lda.b world_record+2
    sta.b world_object_x_fraction
    lda.b #$7F
    sta.w unpack_target_bank
    rep #$20
    clc
    lda.b world_record
    adc.w #$000C
    sta.b world_object_tiles
    lda.w #$9000
    sta.w unpack_target
    stz.b world_look_x
.L1:
    sep #$20
    ldy.b world_look_x
    tdc
    lda.b [world_object_tiles],y
    bmi .L2
    asl a
    adc.b [world_object_tiles],y
    tax
    rep #$20
    lda.l world_packed_sprite_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_sprites_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L2:
    rep #$20
    clc
    lda.w unpack_target
    adc.w #$1000
    sta.w unpack_target
    inc.b world_look_x
    lda.b world_look_x
    cmp.w #$0004
    bne .L1
    rts

; @routine C2:27BC WorldUnpackKeptSpriteTiles
; WHAT IT DOES: Unpacks the second block of the sprite tiles' table to work RAM, for every
; world the same.
; HOW: It stays at $C800 in the work RAM's bank and is not sent to video memory here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C227BC, $C227BC)
WorldUnpackKeptSpriteTiles:
    ldx.w #$C800
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    rep #$20
    lda.l world_packed_sprite_tiles+3
    sta.w unpack_source
    sep #$20
    lda.l world_packed_sprite_tiles+5
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:27DE WorldUnpackLayerTiles
; WHAT IT DOES: Unpacks the seven blocks of tiles for a world's layers.
; HOW: One after the other, 4 KB apart; one the world does not have leaves its room as it was.
; WAITS: no.
; Entry: the record at $ED. Exit: x, the offset in the table of the last block unpacked, or
; where they go if there was none; carry set.
    %at($C227DE, $C227DE)
WorldUnpackLayerTiles:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    stz.b world_look_x
    stz.b world_object_script_bank
.L1:
    sep #$20
    ldy.b world_look_x
    tdc
    lda.b [world_record],y
    bmi .L2
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_tiles_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L2:
    rep #$20
    clc
    lda.w unpack_target
    adc.w #$1000
    sta.w unpack_target
    inc.b world_look_x
    lda.b world_look_x
    cmp.w #$0007
    bne .L1
    rts

; @routine C2:2826 WorldUnpackTextTiles
; WHAT IT DOES: Unpacks the tiles of layer 3, which shows the texts.
; HOW: The record's byte 8 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22826, $C22826)
WorldUnpackTextTiles:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldy.w #$0008
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_tiles_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:2854 WorldUnpackLayer3
; WHAT IT DOES: Unpacks the block that goes behind layer 3's tiles in video memory.
; HOW: The record's byte 20 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22854, $C22854)
WorldUnpackLayer3:
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$9000
    stx.w unpack_target
    ldy.w #$0014
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_layer_3,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_second_list_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:2882 WorldUnpackColours
; WHAT IT DOES: Unpacks a world's 256 colours and puts the three party members' own among them.
; HOW: The colours of all walking characters are the first block of the table; the members'
; go to lines 12, 13 and 14, the last one by going on into the copying routine.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22882, $C22882)
WorldUnpackColours:
    ldx.w #$8C00
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldy.w #$000A
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rep #$20
    lda.l world_packed_colours
    sta.w unpack_source
    lda.w #$8E00
    sta.w unpack_target
    sep #$20
    lda.l world_packed_colours_banks
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    rep #$20
    lda.l party_members
    ldy.w #$8D80
    jsr.w WorldCopyCharacterColours
    lda.l party_members+1
    ldy.w #$8DA0
    jsr.w WorldCopyCharacterColours
    lda.l party_members+2
    ldy.w #$8DC0

; @routine C2:28ED WorldCopyCharacterColours
; WHAT IT DOES: Copies one walking character's colours to a line of the world's.
; HOW: 8 colours of the 16 that there is room for with each character.
; WAITS: no.
; Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
    %at($C228ED, $C228ED)
WorldCopyCharacterColours:
    phb
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$8E00
    tax
    lda.w #$000F
    mvn $7F,$7F
    plb
    rts

; @routine C2:2902 WorldUnpackKeptTiles
; WHAT IT DOES: Unpacks a block of layer tiles that stays in work RAM.
; HOW: The record's byte 7 is the number; the block goes to $B800 in the work RAM's bank.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22902, $C22902)
WorldUnpackKeptTiles:
    ldx.w #$B800
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$0007
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_tiles_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:2930 WorldUnpackKeptColours
; WHAT IT DOES: Unpacks a second set of colours that stays in work RAM.
; HOW: The record's byte 11 is the number; the block goes to $C000 in the work RAM's bank.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22930, $C22930)
WorldUnpackKeptColours:
    ldx.w #$C000
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$000B
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:295E WorldUnpackBigTiles
; WHAT IT DOES: Unpacks the tables that say which four small tiles make each big one.
; HOW: The record's byte 16 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C2295E, $C2295E)
WorldUnpackBigTiles:
    ldx.w #$3000
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$0010
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_big_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_big_tiles+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:298C WorldUnpackMaps
; WHAT IT DOES: Unpacks the maps of layers 1 and 2: 96 by 64 big tiles each.
; HOW: The record's byte 17 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C2298C, $C2298C)
WorldUnpackMaps:
    ldx.w #$4000
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$0011
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_maps,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_maps+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:29BA WorldUnpackTileKinds
; WHAT IT DOES: Unpacks the table that says what kind of ground the big tiles are.
; HOW: The record's byte 18 is the number; the 512 bytes lie ahead of the regions.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C229BA, $C229BA)
WorldUnpackTileKinds:
    ldx.w #$7000
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$0012
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_tile_kinds,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_tile_kinds+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:29E8 WorldUnpackRegions
; WHAT IT DOES: Unpacks the map of a world's regions, which pick its songs.
; HOW: The record's byte 19 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C229E8, $C229E8)
WorldUnpackRegions:
    ldx.w #$7200
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    ldy.w #$0013
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_regions,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_regions+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:2A16 WorldUnpackScripts
; WHAT IT DOES: Unpacks a world's scripts.
; HOW: The record's byte 22 is the number.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22A16, $C22A16)
WorldUnpackScripts:
    ldx.w #$0400
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldy.w #$0016
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_scripts,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_scripts+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C2:2A44 WorldUnpackPlaces
; WHAT IT DOES: Unpacks a world's exits, the two lists of places that start something, and the
; addresses of its event scripts, and puts them where the engine looks for them.
; HOW: The record's byte 21 is the number. The block holds four lists, each with its length
; ahead: exits of 7 bytes, two lists of 3 bytes each, and addresses. The first three
; lengths are kept. A length of 0 would copy 65536 records.
; WAITS: no.
; Entry: the record at $ED. Exit: nothing.
    %at($C22A44, $C22A44)
WorldUnpackPlaces:
    ldx.w #$0400
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldy.w #$0015
    tdc
    lda.b [world_record],y
    bmi .L1
    asl a
    adc.b [world_record],y
    tax
    rep #$20
    lda.l world_packed_places,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_places+2,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
.L1:
    ldx.w #$7E00
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    rep #$20
    lda.l world_scripts
    and.w #$00FF
    tay
    sep #$20
    sta.w world_exit_count
    ldx.w #$0001
.L2:
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    dey
    bne .L2
    ldy.w #$8300
    sty.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    rep #$20
    lda.l world_scripts,x
    inx
    and.w #$00FF
    tay
    sep #$20
    sta.w world_event_count
.L3:
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    dey
    bne .L3
    ldy.w #$8180
    sty.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    rep #$20
    lda.l world_scripts,x
    inx
    and.w #$00FF
    tay
    sep #$20
    sta.w world_mark_count
.L4:
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    dey
    bne .L4
    ldy.w #$8480
    sty.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    rep #$20
    lda.l world_scripts,x
    inx
    and.w #$00FF
    tay
    sep #$20
.L5:
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    lda.l world_scripts,x
    sta.w WMDATA
    inx
    dey
    bne .L5
    rts

; @routine C2:2B61 WorldUnpackCharacters
; WHAT IT DOES: Unpacks the tiles of all walking characters and puts those of the three party
; members in the order they are sent in.
; HOW: Each member has 1 KB of tiles, and four more from a block behind everybody's.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22B61, $C22B61)
WorldUnpackCharacters:
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$9000
    stx.w unpack_target
    lda.l world_packed_sprites_banks
    sta.w unpack_source_bank
    rep #$20
    lda.l world_packed_sprite_tiles
    sta.w unpack_source
    jsl SystemUnpackDataEntry
    lda.l party_members
    ldy.w #$B000
    jsr.w WorldCopyCharacterTiles
    lda.l party_members
    ldy.w #$BC00
    jsr.w WorldCopyCharacterExtraTiles
    lda.l party_members+1
    ldy.w #$B400
    jsr.w WorldCopyCharacterTiles
    lda.l party_members+1
    ldy.w #$BC40
    jsr.w WorldCopyCharacterExtraTiles
    lda.l party_members+2
    ldy.w #$B800
    jsr.w WorldCopyCharacterTiles
    lda.l party_members+2
    ldy.w #$BC80
    jmp.w WorldCopyCharacterExtraTiles

; @routine C2:2BBC WorldCopyCharacterTiles
; WHAT IT DOES: Copies one walking character's 32 tiles.
; HOW: 1 KB a character. An empty place in the party has the number $80; what is copied for it
; is some other memory, and nobody shows it.
; WAITS: no.
; Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
    %at($C22BBC, $C22BBC)
WorldCopyCharacterTiles:
    phb
    and.w #$00FF
    xba
    asl a
    asl a
    adc.w #$9000
    tax
    lda.w #$03FF
    mvn $7F,$7F
    plb
    rts

; @routine C2:2BCF WorldCopyCharacterExtraTiles
; WHAT IT DOES: Copies one walking character's four extra tiles.
; HOW: Two next to each other and the two below them, which lie 512 bytes on, both in the
; block and where they go.
; WAITS: no.
; Entry: a, the character; y, where they go in bank 7F. Exit: nothing.
    %at($C22BCF, $C22BCF)
WorldCopyCharacterExtraTiles:
    phb
    and.w #$00FF
    xba
    lsr a
    lsr a
    clc
    adc.w #$AC00
    sta.b world_look_x
    sty.b world_look_y_or_script_wait
    tax
    lda.w #$003F
    mvn $7F,$7F
    clc
    lda.b world_look_x
    adc.w #$0200
    tax
    clc
    lda.b world_look_y_or_script_wait
    adc.w #$0200
    tay
    lda.w #$003F
    mvn $7F,$7F
    plb
    rts

; @routine C2:2BFB WorldClearLineTables
; WHAT IT DOES: Clears 2 KB of work RAM from $8621 on, behind the table that the line effects
; begin with.
; HOW: Through the port to work RAM, four bytes a turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22BFB, $C22BFB)
WorldClearLineTables:
    phd
    lda.b #$21
    xba
    lda.b #$00
    tcd
    ldx.w #$8621
    stx.b world_transfers+33
    lda.b #$7E
    sta.b world_transfers+35
    ldx.w #$0200
    lda.b #$00
.L1:
    sta.b world_transfers+32
    sta.b world_transfers+32
    sta.b world_transfers+32
    sta.b world_transfers+32
    dex
    bne .L1
    pld
    rts

; @routine C2:2C1D WorldLoad
; WHAT IT DOES: Loads a world when the map opens: variables, graphics, maps, places and
; scripts, draws both layers, and starts the world's first script.
; HOW: The song that plays is taken over from the game's data. No exit and no place is
; stood on yet.
; WAITS: no.
; Entry: the map at $0100; the screen off. Exit: nothing.
    %at($C22C1D, $C22C1D)
WorldLoad:
    stz.w world_main_state
    stz.w world_spare_state
    stz.b world_fixed_blue
    stz.b world_fixed_red
    stz.b world_fixed_green
    stz.w world_guidance
    stz.w world_guidance_before
    stz.w world_place_signs
    stz.w world_place_name
    stz.w world_place_name_again
    stz.w world_step_flag
    stz.w world_idle_frames
    stz.w world_idle_frames+1
    stz.w world_idle_frames+2
    ldx.w #$FFFF
    stx.w world_exit_found
    stx.w world_event_found
    stx.w world_mark_found
    lda.l song_playing
    sta.w world_song
    lda.b #$04
    trb.w world_epoch_status
    jsr.w WorldFindRecord
    jsr.w WorldLoadGraphics
    jsr.w WorldUnpackBigTiles
    jsr.w WorldUnpackMaps
    jsr.w WorldUnpackTileKinds
    jsr.w WorldUnpackRegions
    jsr.w WorldUnpackPlaces
    jsr.w WorldUnpackScripts
    jsr.w WorldUnpackKeptTiles
    jsr.w WorldUnpackKeptColours
    jsr.w WorldClearLineTables
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldDrawLayer
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldDrawLayer
    ldx.w #$0400
    lda.b #$7F
    jmp.w WorldStartScript

; @routine C2:2C93 WorldLoadAgain
; WHAT IT DOES: Loads what another screen has overwritten, when the world map comes back.
; HOW: Graphics and the tables that never change; the maps, places and scripts are the ones
; that were kept. Both layers are drawn again.
; WAITS: no.
; Entry: the record at $ED; the screen off. Exit: nothing.
    %at($C22C93, $C22C93)
WorldLoadAgain:
    jsr.w WorldPlaceNameBuildPicture
    jsr.w WorldClearLineTables
    rep #$20
    lda.w #$A925
    sta.l world_wave_list
    sep #$20
    jsr.w WorldLoadGraphics
    jsr.w WorldUnpackBigTiles
    jsr.w WorldUnpackTileKinds
    jsr.w WorldUnpackKeptTiles
    jsr.w WorldUnpackKeptColours
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldDrawLayer
    lda.b #$02
    sta.b world_argument_1
    jmp.w WorldDrawLayer

; @routine C2:2CC1 WorldLoadGraphics
; WHAT IT DOES: Unpacks all tiles and colours of a world and sends them to video memory.
; HOW: Sprites go to $0000, with the party's own over the second quarter; the layers' tiles to
; $2000, layer 3's to $7000 and the block behind them to $7800. The four colours of the text
; are set here. The colours go to the copy in work RAM, whose last line is then taken from the
; ROM, and to the hardware; both copies take one byte too many. Last come the changes the
; story has made.
; WAITS: no.
; Entry: the record at $ED; the screen off. Exit: nothing.
    %at($C22CC1, $C22CC1)
WorldLoadGraphics:
    jsr.w WorldUnpackSpriteTiles
    ldx.w #$9000
    ldy.w #$0000
    lda.w #$4000
    jsr.w WorldSendUnpacked
    jsr.w WorldUnpackCharacters
    ldx.w #$B000
    ldy.w #$1000
    lda.w #$1000
    jsr.w WorldSendUnpacked
    jsr.w WorldUnpackLayerTiles
    ldx.w #$9000
    ldy.w #$2000
    lda.w #$7000
    jsr.w WorldSendUnpacked
    jsr.w WorldUnpackTextTiles
    rep #$20
    ldx.w #$9000
    ldy.w #$7000
    lda.w #$1000
    jsr.w WorldSendUnpacked
    jsr.w WorldUnpackLayer3
    rep #$20
    ldx.w #$9000
    ldy.w #$7800
    lda.w #$1000
    jsr.w WorldSendUnpacked
    jsr.w WorldUnpackColours
    tdc
    sta.l world_text_colours
    lda.w #$14A5
    sta.l world_text_colours+2
    lda.w #$294A
    sta.l world_text_colours+4
    lda.w #$6B5A
    sta.l world_text_colours+6
    phb
    ldx.w #$8C00
    ldy.w #$0920
    lda.w #$0200
    mvn $00,$7F
    ldx.w #$F620
    ldy.w #$0B00
    lda.w #$0020
    mvn $00,$C6
    plb
    sep #$20
    lda.b #$00
    sta.w CGADD
    ldx.w #$2200
    stx.w DMAP7
    ldx.w #$8C00
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    jsr.w WorldLoadStoryGraphics
    jmp.w WorldUnpackKeptSpriteTiles

; @routine C2:2D70 WorldSendUnpacked
; WHAT IT DOES: Sends a block of what was unpacked to video memory.
; HOW: One DMA of words from bank 7F on channel 7.
; WAITS: no.
; Entry: a, the bytes; x, where they are in bank 7F; y, the place in video memory; the screen
; off. Exit: nothing.
    %at($C22D70, $C22D70)
WorldSendUnpacked:
    stx.w A1T7L
    sty.w VMADDL
    sta.w DAS7L
    sep #$20
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C2:2D91 WorldLoadStoryGraphics
; WHAT IT DOES: From a late point of the story on, replaces some sprite tiles and colours in
; four of the worlds.
; HOW: The story's counter has to be at least $D4. In three worlds the tiles go to $0C00 and
; one line of colours is replaced; in the second world an event flag picks the line. In the
; seventh the tiles go to $0000 and no colours change. The other worlds stay as they are.
; WAITS: no.
; Entry: the map at $0100; the screen off. Exit: nothing.
    %at($C22D91, $C22D91)
WorldLoadStoryGraphics:
    lda.l story_progress
    cmp.b #$D4
    bcc .L1
    ldx.w place_number
    cpx.w #$01F0
    beq .L2
    cpx.w #$01F1
    beq .L3
    cpx.w #$01F2
    beq .L5
    cpx.w #$01F6
    beq .L6
.L1:
    rts
.L2:
    jsr.w WorldUnpackFourthSprites
    rep #$20
    ldx.w #$9000
    ldy.w #$0C00
    lda.w #$0800
    jsr.w WorldSendUnpacked
    lda.b #$00
    ldx.w #$0A40
    jsr.w WorldUnpackFourthColours
    jmp.w WorldUnpackNineteenthColours
.L3:
    jsr.w WorldUnpackFourthSprites
    rep #$20
    ldx.w #$9000
    ldy.w #$0C00
    lda.w #$0800
    jsr.w WorldSendUnpacked
    ldx.w #$0A80
    lda.w world_event_flags+1
    bit.b #$80
    beq .L4
    ldx.w #$0A60
.L4:
    lda.b #$00
    jsr.w WorldUnpackFourthColours
    jmp.w WorldUnpackNineteenthColours
.L5:
    jsr.w WorldUnpackFourthSprites
    rep #$20
    ldx.w #$9000
    ldy.w #$0C00
    lda.w #$0800
    jsr.w WorldSendUnpacked
    lda.b #$00
    ldx.w #$0A40
    jsr.w WorldUnpackFourthColours
    jmp.w WorldUnpackNineteenthColours
.L6:
    jsr.w WorldUnpackFourthSprites
    rep #$20
    ldx.w #$9000
    ldy.w #$0000
    lda.w #$0800
    jsr.w WorldSendUnpacked
    jmp.w WorldUnpackNineteenthColours
