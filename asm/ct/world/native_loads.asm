; Far routines world scripts call to unpack pictures, to read and set what the game remembers, and
; to draw the whole world small.

; @routine C6:E028 WorldUnpackThirdSprites
; WHAT IT DOES: Unpacks the third block of the worlds' sprite tiles to $7F:9000.
; HOW: The list has three bytes for each block, so its record begins at 6.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C6E028, $C6E028)
WorldUnpackThirdSprites:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$0006
    rep #$20
    lda.l world_packed_sprite_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_sprites_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rtl

; @routine C6:E04D WorldUnpackSecondColours
; WHAT IT DOES: Unpacks the second block of the worlds' colours to $7F:8C00.
; HOW: The list has three bytes for each block, so its record begins at 3.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C6E04D, $C6E04D)
WorldUnpackSecondColours:
    ldx.w #$8C00
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$0003
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rtl

; @routine C6:E237 WorldAskStoryNumber
; WHAT IT DOES: Gives a script the number from 0 to 15 that four bits of the game's memory hold.
; HOW: The bits are 2 to 5 of the third of the sixteen bytes that are copied from $7F:01F0 when the
; world map starts.
; WAITS: no.
; Entry: nothing. Exit: the number at $00; carry clear.
    %at($C6E237, $C6E237)
WorldAskStoryNumber:
    lda.w world_story_number_bits
    and.b #$3C
    lsr a
    lsr a
    sta.b world_argument_1
    rtl

; @routine C6:E2AF WorldClearSharedByte
; WHAT IT DOES: Sets the byte at $7F:0062 to 0. What it is for is not to be seen here.
; HOW: One byte is written.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E2AF, $C6E2AF)
WorldClearSharedByte:
    tdc
    sta.l world_shared_byte_cleared
    rtl

; @routine C6:E63D WorldKeepSongInBattle
; WHAT IT DOES: Lets the song go on when a battle begins.
; HOW: Sets the byte that the start of a battle looks at to 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E63D, $C6E63D)
WorldKeepSongInBattle:
    lda.b #$01
    sta.l battle_song_off
    rtl

; @routine C6:E644 WorldChangeSongInBattle
; WHAT IT DOES: Lets battles have their own song again.
; HOW: Sets the same byte to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E644, $C6E644)
WorldChangeSongInBattle:
    tdc
    sta.l battle_song_off
    rtl

; @routine C6:E64A WorldUnpackFourteenthSprites
; WHAT IT DOES: Unpacks the fourteenth block of the worlds' sprite tiles to $7F:9000.
; HOW: The list has three bytes for each block, so its record begins at $27.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C6E64A, $C6E64A)
WorldUnpackFourteenthSprites:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$0027
    rep #$20
    lda.l world_packed_sprite_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_sprites_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rtl

; @routine C6:E66F WorldUnpackThirdColours
; WHAT IT DOES: Unpacks the third block of the worlds' colours to $7F:8C00.
; HOW: The list has three bytes for each block, so its record begins at 6.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C6E66F, $C6E66F)
WorldUnpackThirdColours:
    ldx.w #$8C00
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$0006
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rtl

; @routine C6:E7FA WorldDrawWorldSmall
; WHAT IT DOES: Draws the whole world as a small mode 7 picture, 96 dots wide and 128 high, and sends
; it to video memory.
; HOW: The picture is made at $7F:9000. Every block of the map becomes two dots, one above the
; other; the second layer is drawn over the first. After eight dots the next tile begins, and after
; eight rows, which are four rows of blocks, the next row of twelve tiles. Colour 0 is
; left where neither layer has anything.
; WAITS: no. It needs a dark screen, as it sends 12288 bytes at once.
; Entry: the places of the two maps in bank $7E at $10 and $13, and of their blocks at $16 and $19.
; Exit: X, the last tile that was looked up; carry set.
    %at($C6E7FA, $C6E7FA)
WorldDrawWorldSmall:
    rep #$20
    phb
    ldx.w #$9000
    stx.b world_try_x
    tdc
    sta.l unpacked_dot_patterns
    txy
    iny
    lda.w #$2FFE
    mvn $7F,$7F
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b world_object_script
    rep #$20
    stz.b world_look_x
.L1:
    stz.b world_look_y_or_script_wait
.L2:
    ldy.b world_look_y_or_script_wait
    lda.b (world_object_tiles),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_object_y_fraction
    sta.b world_other_y_or_animation_wait
    sep #$20
    jsr.w WorldDrawSmallBlock
    ldy.b world_look_y_or_script_wait
    lda.b (world_tile_kinds_pointer),y
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_trail_try
    sta.b world_other_y_or_animation_wait
    sep #$20
    jsr.w WorldDrawSmallBlock
    rep #$20
    inc.b world_look_y_or_script_wait
    lda.b world_look_y_or_script_wait
    and.w #$0007
    bne .L3
    clc
    lda.b world_try_x
    adc.w #$0039
    sta.b world_try_x
    bra .L4
.L3:
    inc.b world_try_x
.L4:
    lda.b world_look_y_or_script_wait
    cmp.w #$0060
    bcc .L2
    lda.b world_object_tiles
    clc
    adc.w #$0060
    sta.b world_object_tiles
    lda.b world_tile_kinds_pointer
    clc
    adc.w #$0060
    sta.b world_tile_kinds_pointer
    lda.b world_try_x
    sec
    sbc.w #$02F0
    sta.b world_try_x
    inc.b world_look_x
    lda.b world_look_x
    and.w #$0003
    bne .L5
    clc
    lda.b world_try_x
    adc.w #$02C0
    sta.b world_try_x
.L5:
    lda.b world_look_x
    cmp.w #$0040
    bcc .L1
    lda.w #$0040
    sta.l VMADDL
    lda.w #$9000
    sta.l A1T7L
    lda.w #$3000
    sta.l DAS7L
    lda.w #$1900
    sta.l DMAP7
    sep #$20
    lda.b #$80
    sta.l VMAIN
    lda.b #$7F
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    plb
    rtl

; @routine C6:E8C7 WorldDrawSmallBlock
; WHAT IT DOES: Draws one block of the map as two dots of the small picture.
; HOW: The upper dot stands for the block's upper right tile, the lower one for its lower right one. The
; colour noted for the tile and the tile's palette make the dot; colour 0 leaves what is there.
; WAITS: no.
; Entry: the block's tiles at $0E, the dot's place and bank at $05. Exit: X, the number of the lower tile.
    %at($C6E8C7, $C6E8C7)
WorldDrawSmallBlock:
    ldy.w #$0003
    lda.b (world_other_y_or_animation_wait),y
    and.b #$1C
    asl a
    asl a
    sta.b world_argument_1
    ldy.w #$0007
    lda.b (world_other_y_or_animation_wait),y
    and.b #$1C
    asl a
    asl a
    sta.b world_argument_2
    rep #$20
    ldy.w #$0002
    lda.b (world_other_y_or_animation_wait),y
    and.w #$03FF
    tax
    sep #$20
    lda.l world_tile_colours,x
    beq .L1
    ora.b world_argument_1
    sta.b [world_try_x]
.L1:
    rep #$20
    ldy.w #$0006
    lda.b (world_other_y_or_animation_wait),y
    and.w #$03FF
    tax
    sep #$20
    ldy.w #$0008
    lda.l world_tile_colours,x
    beq .L2
    ora.b world_argument_2
    sta.b [world_try_x],y
.L2:
    rts

; @routine C6:EE31 WorldSetStoryByte
; WHAT IT DOES: Stores a script's number in a byte of the story's memory.
; HOW: Copies the byte at $00 to $7F:00CD.
; WAITS: no.
; Entry: the number at $00. Exit: nothing.
    %at($C6EE31, $C6EE31)
WorldSetStoryByte:
    lda.b world_argument_1
    sta.l story_byte_epoch_arrival
    rtl

; @routine C6:EE38 WorldClearStoryBit
; WHAT IT DOES: Clears the lowest bit of the byte at $7F:01F5. Nothing is known to call it.
; HOW: The other bits stay; bit 1 of the same byte keeps the world map from starting its song.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6EE38, $C6EE38)
WorldClearStoryBit:
    lda.l story_flags_world_song
    and.b #$FE
    sta.l story_flags_world_song
    rtl
