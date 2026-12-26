; The map of the whole era on one screen: the world shrunk into a mode 7 picture
; that turns in, with the era's name.

; @routine C2:631F WorldShowEraMap
; WHAT IT DOES: The screen with the whole era's map: builds it, shows it until the player
; closes it, and fades it out.
; HOW: The caller has saved the world map. The mode 7 picture, the name and the marks' graphics are
; made, an object that turns the picture is started, and it runs until that object sets
; another state. At the end mode 1 is noted again and the interrupts go off.
; WAITS: every vertical blank until the state changes, and 17 more for the fade.
; Entry: the screen is dark and the interrupts are off. Exit: the same.
    %at($C2631F, $C26273)
WorldShowEraMap:
    lda.b #$07
    sta.b world_object_y_speed_fraction
    lda.b #$63
    sta.w OBSEL
    stz.b world_colour_maths_where
    lda.b #$20
    sta.b world_colour_maths_layers
    jsr.w WorldClearVideoMemory
    jsr.w WorldClearTransfers
    jsr.w WorldClearObjects
    jsr.w WorldDrawEraName
    jsr.w WorldSetEraBackdrop
    jsr.w WorldBuildEraPicture
    ldx.w #$6000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$F500
    stx.w A1T7L
    lda.b #$C6
    sta.w A1B7
    ldx.w #$0020
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$6020
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$F520
    stx.w A1T7L
    lda.b #$C6
    sta.w A1B7
    ldx.w #$0020
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    stz.w world_colours
    phb
    ldx.w #$F540
    ldy.w #$0A20
    lda.w #$0020
    mvn $00,$C6
    plb
    sep #$20
    ldx.w #lo16(WorldEraTurnObject)
    jsr.w WorldStartObject
    lda.b #$C2
    ldx.w #ver($69F8,$694C)
    jsr.w WorldStartScript
    lda.b #$03
    tsb.b world_picture_flags
    lda.b #$81
    sta.w NMITIMEN
.L1:
    jsr.w WorldLoopWaitFrame
    lda.w world_main_state
    cmp.b #$06
    beq .L1
    ldx.w #$0011
    jsr.w WorldWaitFrames
    lda.b #$09
    sta.b world_object_y_speed_fraction
    lda.b #$60
    sta.w OBSEL
    lda.b #$00
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    rts

; @routine C2:63DF WorldBuildEraPicture
; WHAT IT DOES: Makes the shrunk picture of the world and its tile map.
; HOW: Unpacks the world's graphics, takes one dot of each tile, draws a dot for each half
; block of both layers, and writes the tile map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C263DF, $C26333)
WorldBuildEraPicture:
    jsr.w WorldUnpackLayerTiles
    jsr.w WorldSampleTiles
    ldx.w #$5800
    stx.b world_object_tiles
    ldx.w #$4000
    stx.b world_tile_kinds_pointer
    ldx.w #$3800
    stx.b world_object_y_fraction
    ldx.w #$3000
    stx.b world_trail_try
    jsr.w WorldDrawEraPicture
    jsr.w WorldSendEraTileMap
    rts

; @routine C2:6400 WorldSampleTiles
; WHAT IT DOES: Notes the colour of one dot of each of the world's 896 tiles, for the shrunk map.
; HOW: The dot in the third row and fourth column. Its four bits lie in four bytes of the
; tile, 32 bytes each; the highest is taken first.
; WAITS: no.
; Entry: the unpacked tiles at 7F:9000. Exit: A, the number of tiles; X, the list's place; carry set.
    %at($C26400, $C26354)
WorldSampleTiles:
    sep #$20
    ldx.w #$AB25
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    stz.b world_look_x
.L1:
    lda.b world_look_x
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$9000
    sta.b world_object_tiles
    sep #$20
    stz.b world_argument_1
    ldy.w #$0015
    jsr.w WorldSampleBit
    ldy.w #$0014
    jsr.w WorldSampleBit
    ldy.w #$0005
    jsr.w WorldSampleBit
    ldy.w #$0004
    jsr.w WorldSampleBit
    lda.b world_argument_1
    sta.l WMDATA
    rep #$20
    inc.b world_look_x
    lda.b world_look_x
    cmp.w #$0380
    bne .L1
    sep #$20
    plb
    rts

; @routine C2:6453 WorldSampleBit
; WHAT IT DOES: Adds one bit of a tile's fourth column to the colour being put together.
; HOW: Four turns to the left bring bit 4 into the carry, and one more into the colour.
; WAITS: no.
; Entry: Y, the byte in the tile; the carry given does not matter. Exit: carry, the bit that left the colour.
    %at($C26453, $C263A7)
WorldSampleBit:
    lda.b (world_object_tiles),y
    rol a
    rol a
    rol a
    rol a
    rol.b world_argument_1
    rts

; @routine C2:645C WorldDrawEraPicture
; WHAT IT DOES: Draws the world shrunk: each block of the map becomes two dots, one above the other.
; HOW: For each block the second layer of the map is drawn over the first, except in the world
; numbered $01F5,
; which has the first alone. The dots go into mode 7 tiles, 64 bytes each, in a
; strip of 12 tiles. After every four rows of blocks the strip is sent to video memory, from
; tile 1 on, and cleared.
; WAITS: no.
; Entry: the places of both maps and of their blocks are noted. The high byte of A is part of
; the length of the first clearing: 3 in the game. Exit: nothing.
    %at($C2645C, $C263B0)
WorldDrawEraPicture:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.b world_strip_pointer
    stx.b world_try_x
    stz.w world_argument_1,x
    txy
    iny
    lda.b #$FE
    mvn $7E,$7E
    ldx.w #$0040
    stx.b world_other_x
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
    jsr.w WorldDrawEraBlock
    ldy.w place_number
    cpy.w #$01F5
    beq .L3
    rep #$20
    ldy.b world_look_y_or_script_wait
    lda.b (world_tile_kinds_pointer),y
    and.w #$00FF
    asl a
    asl a
    asl a
    adc.b world_trail_try
    sta.b world_other_y_or_animation_wait
    sep #$20
    jsr.w WorldDrawEraBlock
.L3:
    rep #$20
    inc.b world_look_y_or_script_wait
    lda.b world_look_y_or_script_wait
    and.w #$0007
    bne .L4
    lda.b world_try_x
    clc
    adc.w #$0039
    sta.b world_try_x
    bra .L5
.L4:
    inc.b world_try_x
.L5:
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
    bne .L6
    lda.b world_other_x
    sta.l VMADDL
    lda.b world_strip_pointer
    sta.l A1T7L
    lda.w #$0300
    sta.l DAS7L
    lda.w #$1900
    sta.l DMAP7
    sep #$20
    lda.b #$80
    sta.l VMAIN
    lda.b world_strip_pointer_bank
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    ldx.b world_strip_pointer
    stx.b world_try_x
    rep #$20
    stz.w world_argument_1,x
    txy
    iny
    lda.w #$02FE
    mvn $7E,$7E
    lda.b world_other_x
    clc
    adc.w #$0300
    sta.b world_other_x
.L6:
    lda.b world_look_x
    cmp.w #$0040
    bcs .L7
    jmp.w .L1
.L7:
    plb
    rts

; @routine C2:653E WorldDrawEraBlock
; WHAT IT DOES: Draws one block of the map as two dots.
; HOW: The upper dot stands for the block's upper right tile, the lower one for its lower
; right one. The colour noted for the tile and the tile's palette make the dot.
; WAITS: no.
; Entry: the places of the block's tiles and of the dots are noted. Exit: nothing.
    %at($C2653E, $C26492)
WorldDrawEraBlock:
    sep #$20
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
    jsr.w WorldFilterEraColour
    sta.b (world_try_x)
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
    jsr.w WorldFilterEraColour
    sta.b (world_try_x),y
.L2:
    rts

; @routine C2:658E WorldFilterEraColour
; WHAT IT DOES: Leaves out colours that would not look right on the shrunk map.
; HOW: They become colour 0. In the world numbered $01F3 these are $40 to $4E,
; elsewhere $0F, $2F and $24 to $2B.
; WAITS: no.
; Entry: A, the colour. Exit: A, the colour or 0.
    %at($C2658E, $C264E2)
WorldFilterEraColour:
    ldx.w place_number
    cpx.w #$01F3
    beq .L3
    cmp.b #$0F
    beq .L1
    cmp.b #$2F
    beq .L1
    cmp.b #$24
    bcc .L2
    cmp.b #$2C
    bcs .L2
.L1:
    tdc
.L2:
    rts
.L3:
    cmp.b #$40
    bcc .L2
    cmp.b #$4F
    bcs .L2
    bra .L1

; @routine C2:65B2 WorldSendEraTileMap
; WHAT IT DOES: Sends the tile map of the shrunk world: 12 by 16 tiles in the third column and seventh row.
; HOW: The picture's tiles are numbered from 1, row by row. The map is made in work RAM, 32
; bytes a row and cleared around the picture, and sent to the low bytes of video memory, whose rows are
; 128 long.
; WAITS: no.
; Entry: the screen is dark. Exit: X, the length of a row; carry clear.
    %at($C265B2, $C26506)
WorldSendEraTileMap:
    rep #$20
    phb
    tdc
    sta.l era_map_buffer
    ldx.w #$F000
    ldy.w #$F001
    lda.w #$03FE
    mvn $7E,$7E
    sep #$20
    lda.b #$02
    sta.b world_argument_1
    lda.b #$06
    sta.b world_argument_2
    ldx.w #$F000
    stx.b world_object_tiles
    lda.b world_argument_2
    sta.l WRMPYA
    lda.b #$20
    sta.l WRMPYB
    rep #$20
    clc
    lda.b world_object_tiles
    adc.l RDMPYL
    sta.b world_object_tiles
    lda.b world_argument_1
    and.w #$00FF
    clc
    adc.b world_object_tiles
    sta.b world_object_tiles
    sep #$20
    lda.b #$01
    sta.b world_look_x
    stz.b world_look_y_or_script_wait
.L1:
    ldy.w #$0000
.L2:
    lda.b world_look_x
    sta.b (world_object_tiles),y
    inc.b world_look_x
    iny
    cpy.w #$000C
    bne .L2
    rep #$20
    lda.b world_object_tiles
    clc
    adc.w #$0020
    sta.b world_object_tiles
    sep #$20
    inc.b world_look_y_or_script_wait
    lda.b world_look_y_or_script_wait
    cmp.b #$10
    bne .L1
    plb
    lda.b #$20
    sta.b world_argument_1
    stz.b world_other_x
    stz.b world_object_animation_bank
    ldx.w #$F000
    stx.b world_look_y_or_script_wait
.L3:
    ldx.b world_other_x
    stx.w VMADDL
    tdc
    sta.w VMAIN
    ldx.w #$1800
    stx.w DMAP7
    ldx.b world_look_y_or_script_wait
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0020
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    lda.b world_other_x
    clc
    adc.w #$0080
    sta.b world_other_x
    lda.b world_look_y_or_script_wait
    clc
    adc.w #$0020
    sta.b world_look_y_or_script_wait
    sep #$20
    dec.b world_argument_1
    bne .L3
    rts

; @routine C2:68F4 WorldSetEraBackdrop
; WHAT IT DOES: Makes the background of the era's map a blue that grows brighter down the screen.
; HOW: Channel 1 writes the fixed colour in every line, from a list of 224 bytes, seven
; lines a step. The second half of the list ought to end at brightness 32, but the original
; compares with 16 again: it goes on through all 256 values and writes 1792 bytes in the place of 112, over
; the 1680 behind them.
; WAITS: no.
; Entry: nothing. Exit: X is 0, carry set.
    %at($C268F4, $C26848)
WorldSetEraBackdrop:
    ldx.w #$8B56
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    stz.b world_argument_1
.L1:
    ldx.w #$0007
    lda.b world_argument_1
    ora.b #$80
.L2:
    sta.w WMDATA
    dex
    bne .L2
    inc.b world_argument_1
    lda.b world_argument_1
    cmp.b #$10
    bne .L1
.L3:
    ldx.w #$0007
    lda.b world_argument_1
    ora.b #$80
.L4:
    sta.w WMDATA
    dex
    bne .L4
    inc.b world_argument_1
    lda.b world_argument_1
    cmp.b #$10
    bne .L3
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    rep #$20
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8BC6
    sta.l world_lines_lower_1
    sep #$20
    ldy.w #$3240
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rts

; @routine C2:6965 WorldDrawEraName
; WHAT IT DOES: Writes the name of the era for the map's screen and sends it to video memory.
; HOW: A table has the text for each world. Two of them depend on what has happened: the third
; world has another name while the story counter is under $36, and the second while a bit is clear.
; The text goes through the same routines as every window, all its letters in one step.
; WAITS: no.
; Entry: the screen is dark. Exit: nothing.
    %at($C26965, $C268B9)
WorldDrawEraName:
    jsr.w WorldPlaceNameClear
    rep #$20
    lda.w place_number
    and.w #$01FF
    sec
    sbc.w #$01F0
    tax
    lda.l era_map_names,x
    sta.w text_number
    sep #$20
    cmp.b #$6C
    bne .L1
    lda.w world_story_point
    cmp.b #$36
    bcs .L2
    lda.b #$6F
    sta.w text_number
    bra .L2
.L1:
    cmp.b #$6B
    bne .L2
    lda.w world_era_name_known
    bit.b #$01
    bne .L2
    lda.b #$6F
    sta.w text_number
.L2:
    ldx.w #$F400
    stx.w text_list_pointer
    lda.b #$C6
    sta.w text_list_bank
    lda.b #$02
    sta.w text_manner
    ldx.w #$8621
    stx.w text_letters_pointer
    lda.b #$7E
    sta.w text_letters_pointer_bank
    jsl TextStart
if !JP == 0
    lda.b #$0C
else
    lda.b #$0A
endif
    sta.w text_letters_per_call
    jsl TextStep
    ldx.w #$6200
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$8621
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0400
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts
