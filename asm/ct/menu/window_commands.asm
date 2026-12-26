; The lists of commands that lay out a menu screen, and the windows with their frames.

; @routine C2:ECDB MenuWindowDesignShow
; WHAT IT DOES: Draws a window again in the design that is now chosen, with that design's colours, in the
; palette of a saved game's window.
; HOW: The design gives the first tile, the save's number the palette. Frame, inside and colours follow.
; WAITS: no.
; Entry: the design, the save's number, the window's size and place. Exit: nothing.
    %at($C2ECDB, $C2EE0D)
MenuWindowDesignShow:
    phb
    php
    sep #$20
    pea.w $7E7E
    plb
    plb
    lda.w window_design_chosen
    asl a
    asl a
    pha
    asl a
    asl a
    adc.b 1,s
    sta.w frame_first_tile
    pla
    lda.b save_slot
    inc a
    asl a
    asl a
    ora.b #$03
    sta.w frame_attributes
    jsr.w MenuFrameDraw
    jsr.w MenuInsideDraw
    jsr.w MenuWindowDesignColours
    plp
    plb
    rts

; @routine C2:ED08 MenuWindowDesignColours
; WHAT IT DOES: Puts the chosen window design's eight colours into the palettes.
; HOW: Sixteen bytes a design, to the upper half of the palette that the window's tiles use.
; WAITS: no.
; Entry: the design, the window's attributes. Exit: the palettes are marked as changed.
    %at($C2ED08, $C2EE3A)
MenuWindowDesignColours:
    php
    rep #$30
    lda.w window_design_chosen
    and.w #$0007
    asl a
    asl a
    asl a
    asl a
    adc.w #$B210
    tax
    lda.w frame_attributes
    and.w #$001C
    asl a
    asl a
    asl a
    adc.w #$9490
    tay
    lda.w #$000F
    mvn $7E,$FF
    inc.w palettes_changed
    plp
    rts

; @routine C2:ED31 MenuCommandsRun
; WHAT IT DOES: Runs a list of window commands: the way every menu screen's fixed parts are drawn.
; HOW: Each command is its number and a record. A table tells how long the record is; it is copied to the
; command's place in work RAM and the command is called through the jump table. A byte from $80 up ends the
; list.
; WAITS: no.
; Entry: the list's place in the bank of the menus' data. Exit: the high byte is 0.
    %at($C2ED31, $C2EE63)
MenuCommandsRun:
    phb
    php
.L1:
    sep #$20
    rep #$10
    lda.b #$FF
    pha
    plb
    tdc
    lda.w menu_data,x
    bmi .L2
    inx
    tay
    lda.w window_command_lengths,y
    phy
    ldy.w #$005B
    mvn $7E,$FF
    ply
    phx
    tyx
    jsr.w (MenuCommandTable,x)
    plx
    bra .L1
.L2:
    plp
    plb
    rts

; @routine C2:ED6F MenuCommandRecord
; WHAT IT DOES: Copies a command's record to its place in work RAM.
; HOW: The end of an older form of the loop over a list. Nothing found calls it.
; WAITS: no.
; Entry: last is the record's length less one, list the place of the command's number in the list.
; Exit: nothing.
    %at($C2ED6F, $C2EEA1)
MenuCommandRecord:
    inx
    ldy.w #$005B
    mvn $7E,$FF
    rts

; @routine C2:EDAA MenuCommandWindow
; WHAT IT DOES: Window command 4: draws a window, frame and inside.
; HOW: The command for a frame, then the inside with the numbers it leaves.
; WAITS: no.
; Entry: the record: design (from $80 up: the chosen one), attributes, column and row, width and height.
; Exit: nothing.
    %at($C2EDAA, $C2EEDC)
MenuCommandWindow:
    jsr.w MenuCommandFrame
    jmp.w MenuInsideDraw

; @routine C2:EDB0 MenuCommandFrame
; WHAT IT DOES: Window command 18: draws only the frame of a window.
; HOW: Sets the design and the place, then draws.
; WAITS: no.
; Entry: the record as for a whole window. Exit: the size of the inside is ready.
    %at($C2EDB0, $C2EEE2)
MenuCommandFrame:
    jsr.w MenuWindowPrepare
    jmp.w MenuFrameDraw

; @routine C2:EDB6 MenuCommandInside
; WHAT IT DOES: Window command 20: draws only the inside of a window.
; HOW: Sets the design and the place, takes the frame off the size and draws.
; WAITS: no.
; Entry: the record as for a whole window. Exit: nothing.
    %at($C2EDB6, $C2EEE8)
MenuCommandInside:
    php
    rep #$30
    jsr.w MenuWindowPrepare
    lda.b window_command+4
    and.w #$001F
    dec a
    dec a
    sta.b block_width
    lda.b window_command+5
    and.w #$003F
    dec a
    dec a
    sta.b block_height
    jsr.w MenuInsideDraw
    plp
    rts

; @routine C2:EDD3 MenuWindowPrepare
; WHAT IT DOES: Works out a window's first tile, its attributes and its place in the tile map.
; HOW: A design in the record is its number; one with bit 7 clear stands for the design the player chose.
; Each design has 20 tiles.
; WAITS: no.
; Entry: the command's record. Exit: tile, attributes and address in work RAM.
    %at($C2EDD3, $C2EF05)
MenuWindowPrepare:
    php
    sep #$20
    lda.w window_command
    bmi .L1
    lda.w window_design_chosen
    and.b #$07
.L1:
    asl a
    asl a
    sta.b menu_work
    asl a
    asl a
    adc.b menu_work
    sta.w frame_first_tile
    lda.w window_command+1
    sta.w frame_attributes
    jsr.w MenuTilePlace
    plp
    rts

; @routine C2:EDF6 MenuFrameDraw
; WHAT IT DOES: Draws the frame of a window.
; HOW: Twelve tiles: a top row of a corner, two edge tiles in turn and a corner, two tiles in turn for each
; side, and a bottom row like the top one.
; WAITS: no.
; Entry: the window's address, size, first tile and attributes. Exit: the inside's width and height, and the
; offset of the right side.
    %at($C2EDF6, $C2EF28)
MenuFrameDraw:
    php
    rep #$30
    lda.b block_place
    sta.b second_block_place
    lda.b window_command+4
    and.w #$001F
    dec a
    sta.b menu_work+6
    dec a
    sta.b block_width
    asl.b menu_work+6
    lda.b window_command+5
    and.w #$003F
    dec a
    dec a
    sta.b block_height
    lda.w frame_first_tile
    sta.b menu_work+8
    jsr.w MenuFrameRow
    jsr.w MenuFrameSides
    jsr.w MenuFrameRow
    plp
    rts

; @routine C2:EE23 MenuFrameRow
; WHAT IT DOES: Draws the top or the bottom row of a window's frame.
; HOW: The left corner and the two edge tiles are written, a block move copies the pair on over itself, and
; the right corner, the last of the four tiles, goes behind them. A window without room for more keeps the
; pair.
; WAITS: no.
; Entry: the row's address, its first tile, the inside's width. Exit: both go on to the next row.
    %at($C2EE23, $C2EF55)
MenuFrameRow:
    ldx.b second_block_place
    lda.b menu_work+8
    sta.w menu_work,x
    inc a
    sta.w menu_work+2,x
    inc a
    sta.w menu_work+4,x
    inx
    inx
    txy
    iny
    iny
    iny
    iny
    lda.b block_width
    dec a
    dec a
    asl a
    dec a
    bmi .L1
    mvn $7E,$7E
.L1:
    lda.b menu_work+8
    ora.w #$0003
    sta.w menu_work,y
    inc a
    sta.b menu_work+8
    lda.b second_block_place
    clc
    adc.w #$0040
    sta.b second_block_place
    rts

; @routine C2:EE58 MenuFrameSides
; WHAT IT DOES: Draws the left and right sides of a window's frame.
; HOW: One tile on each side of a row; two pairs take turns downwards.
; WAITS: no.
; Entry: the first row's address, the sides' first tile, the height of the inside, the offset of the right
; side. Exit: the address is that of the bottom row, the tile its first.
    %at($C2EE58, $C2EF8A)
MenuFrameSides:
    ldx.b block_height
    beq .L2
    ldy.b second_block_place
.L1:
    lda.b menu_work+8
    sta.w menu_work,y
    inc a
    sta.b (menu_work+6),y
    eor.w #$0003
    sta.b menu_work+8
    tya
    clc
    adc.w #$0040
    tay
    dex
    bne .L1
    sta.b second_block_place
.L2:
    lda.b menu_work+8
    ora.w #$0003
    inc a
    sta.b menu_work+8
    rts

; @routine C2:EE7F MenuInsideDraw
; WHAT IT DOES: Fills the inside of a window with its pattern.
; HOW: The pattern is four by four tiles, made of the design's last eight. A table gives the order. The first
; four rows are written; in the first of them only four tiles, which a block move copies on. The rows below
; are copied from the ones four higher.
; WAITS: no.
; Entry: the window's address, first tile and attributes, the inside's width and height. Exit: nothing.
    %at($C2EE7F, $C2EFB1)
MenuInsideDraw:
    php
    rep #$31
    lda.b block_place
    adc.w #$0042
    sta.b second_block_place
    lda.w frame_first_tile
    sta.b menu_work+8
    stz.b menu_work+10
.L1:
    lda.b block_width
    sta.b menu_work+6
    ldy.b second_block_place
    ldx.b menu_work+10
.L2:
    sep #$20
    lda.l window_pattern,x
    adc.b menu_work+8
    sta.w menu_work,y
    lda.b menu_work+9
    sta.w menu_work+1,y
    iny
    iny
    rep #$20
    dec.b menu_work+6
    beq .L3
    txa
    inc a
    and.w #$0003
    ora.b menu_work+10
    tax
    bne .L2
    tya
    sec
    sbc.w #$0008
    tax
    lda.b menu_work+6
    asl a
    dec a
    mvn $7E,$7E
.L3:
    lda.b second_block_place
    clc
    adc.w #$0040
    sta.b second_block_place
    lda.b menu_work+10
    adc.w #$0004
    and.w #$000C
    sta.b menu_work+10
    beq .L4
    dec.b block_height
    bne .L1
    plp
    rts
.L4:
    dec.b block_height
    beq .L5
    asl.b block_width
    dec.b block_width
    lda.b block_place
    adc.w #$0042
    sta.b block_place
    jsr.w MenuTileRowsCopy
.L5:
    plp
    rts

; @routine C2:F332 MenuCommandMap
; WHAT IT DOES: Window command 8: sets the place in the tile map that the next commands draw at.
; HOW: Takes the address from the record.
; WAITS: no.
; Entry: the record. Exit: nothing.
    %at($C2F332, $C2F47C)
MenuCommandMap:
    ldx.b window_command
    stx.b tile_map_place
    rts

; @routine C2:F337 MenuCommandLineTable
; WHAT IT DOES: Window command 12: sets up one of the channels that change a register from line to line.
; HOW: Writes the channel's own registers: how it works and which register it feeds, where its table lies,
; and bank $7E for the table and for what the table points at. The tables stand 128 bytes apart by the
; channel's number; the place is also noted as the one the next commands write to.
; WAITS: no.
; Entry: the record: the address of the channel's registers, then the word for the first two. Exit: nothing.
    %at($C2F337, $C2F481)
MenuCommandLineTable:
    phb
    php
    pea.w $0000
    plb
    plb
    ldy.b window_command
    lda.b #$7E
    sta.w menu_work+4,y
    sta.w menu_work+7,y
    rep #$20
    lda.b window_command+2
    sta.w menu_work,y
    lda.b window_command
    and.w #$00F0
    asl a
    asl a
    asl a
    adc.w #$9000
    sta.b tile_map_place
    sta.w menu_work+2,y
    plp
    plb
    rts

; @routine C2:F362 MenuCommandBytesWide
; WHAT IT DOES: The next command with the index registers made 16 bits wide first.
; HOW: Goes on into it. Nothing found calls it.
; WAITS: no.
; Entry: as the next. Exit: as the next.
    %at($C2F362, $C2F4AC)
MenuCommandBytesWide:
    rep #$10

; @routine C2:F364 MenuCommandBytes
; WHAT IT DOES: Window commands 10 and 14: copies bytes from the menus' data to the present place in
; work RAM, for tables, colours and ready tile maps.
; HOW: The first byte of the data is their number.
; WAITS: no.
; Entry: the record: where the data lie; the present place. Exit: nothing.
    %at($C2F364, $C2F4AE)
MenuCommandBytes:
    php
    lda.b #$FF
    pha
    plb
    tdc
    ldx.b window_command
    lda.w menu_data,x
    dec a
    inx
    ldy.b tile_map_place
    mvn $7E,$FF
    plp
    rts

; The jump table of MenuCommandsRun.
    %at($C2ED59, $C2EE8B)
MenuCommandTable:
    dw lo16(MenuCommandFill)
    dw lo16(MenuCommandCopy)
    dw lo16(MenuCommandWindow)
    dw lo16(MenuCommandText)
    dw lo16(MenuCommandMap)
    dw lo16(MenuCommandBytes)
    dw lo16(MenuCommandLineTable)
    dw lo16(MenuCommandBytes)
    dw lo16(MenuCommandSwap)
    dw lo16(MenuCommandFrame)
    dw lo16(MenuCommandInside)
