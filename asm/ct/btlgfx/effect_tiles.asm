; The tiles of a full-screen effect: unpacks a set of them from the ROM into a buffer, turned the
; way the set's list asks for, ready for the transfer to video memory.

; @routine CD:11B8 BattleGfxLoadEffectRecord
; WHAT IT DOES: Fetches the record that says which tiles, tile map and frames an effect uses.
; HOW: Six bytes a record. The third word goes to a second place as well, where the script engine
; keeps what belongs to the first script.
; WAITS: no.
; Entry: the effect's number (the top bit is ignored). Exit: always true, left over from the loop.
    %at($CD11B8, $CD11B8)
BattleGfxLoadEffectRecord:
    rep #$20
    txa
    and.w #$7FFF
    asl a
    sta.w effect_map_count
    asl a
    clc
    adc.w effect_map_count
    tax
    tdc
    tay
.L1:
    lda.l effect_records,x
    sta.w effect_map_count,y
    inx
    inx
    iny
    iny
    cpy.w #$0006
    bne .L1
    lda.w effect_map_base
    sta.w script_map_base
    tdc
    sep #$20
    rts

; @routine CD:11E4 BattleGfxBuildTileSet
; WHAT IT DOES: Builds 64 background tiles of four colours in the buffer.
; HOW: The set's list has a word for each tile; its two top bits choose how the tile is turned.
; WAITS: no.
; Entry: the set's number. Exit: 0.
    %at($CD11E4, $CD11E4)
BattleGfxBuildTileSet:
    lda.b #$CF
    sta.b screen_scratch_offset
    rep #$20
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$8000
    sta.b shake_setting
    tdc
    tay
    lda.w #$0040
    sta.b packed_tile_or_tiles_left
.L1:
    lda.b [shake_setting]
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0006
    tax
    jsr.w (BattleGfxCopyTileFlipped,x)
    inc.b shake_setting
    inc.b shake_setting
    dec.b packed_tile_or_tiles_left
    bne .L1
    tdc
    sep #$20
    rts

; @routine CD:1221 BattleGfxTileTurned
; WHAT IT DOES: Copies a background tile turned both ways.
; HOW: Upside down first, then mirrored where it lies.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD1221, $CD1221)
BattleGfxTileTurned:
    phy
    jsr.w BattleGfxTileUpsideDown
    ply
    jmp.w BattleGfxMirrorTile

; @routine CD:1229 BattleGfxTileUpsideDown
; WHAT IT DOES: Copies a background tile upside down.
; HOW: A plain copy whose rows then change places.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD1229, $CD1229)
BattleGfxTileUpsideDown:
    phy
    jsr.w BattleGfxTileAsIs
    ply
    lda.w effect_tile_buffer,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+14,y
    sta.w effect_tile_buffer,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+14,y
    lda.w effect_tile_buffer+2,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+12,y
    sta.w effect_tile_buffer+2,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+12,y
    lda.w effect_tile_buffer+4,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+10,y
    sta.w effect_tile_buffer+4,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+10,y
    lda.w effect_tile_buffer+6,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+8,y
    sta.w effect_tile_buffer+6,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+8,y
    tya
    clc
    adc.w #$0010
    tay
    rts

; @routine CD:1275 BattleGfxTileMirrored
; WHAT IT DOES: Copies a background tile mirrored left to right.
; HOW: A plain copy, then runs on into the mirroring.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD1275, $CD1275)
BattleGfxTileMirrored:
    phy
    jsr.w BattleGfxTileAsIs
    ply

; @routine CD:127A BattleGfxMirrorTile
; WHAT IT DOES: Mirrors the background tile that lies in the buffer.
; HOW: Each of its 16 bytes is looked up in a table of bytes in reverse bit order.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD127A, $CD127A)
BattleGfxMirrorTile:
    tdc
    sep #$20
    lda.b #$04
    sta.b mask_byte_or_mirror_groups
.L1:
    lda.w effect_tile_buffer,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer,y
    lda.w effect_tile_buffer+1,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+1,y
    lda.w effect_tile_buffer+2,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+2,y
    lda.w effect_tile_buffer+3,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+3,y
    iny
    iny
    iny
    iny
    dec.b mask_byte_or_mirror_groups
    bne .L1
    rep #$20
    rts

; @routine CD:12B8 BattleGfxTileAsIs
; WHAT IT DOES: Copies the background tile the list stands at into the buffer.
; HOW: Eight words, one from the upper half and one from the lower half by turns.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD12B8, $CD12B8)
BattleGfxTileAsIs:
    lda.b [shake_setting]
    and.w #$1FFF
    asl a
    asl a
    asl a
    tax
    lda.l effect_tile_graphics,x
    sta.w effect_tile_buffer,y
    lda.l effect_tile_graphics+8,x
    sta.w effect_tile_buffer+8,y
    lda.l effect_tile_graphics+2,x
    sta.w effect_tile_buffer+2,y
    lda.l effect_tile_graphics+10,x
    sta.w effect_tile_buffer+10,y
    lda.l effect_tile_graphics+4,x
    sta.w effect_tile_buffer+4,y
    lda.l effect_tile_graphics+12,x
    sta.w effect_tile_buffer+12,y
    lda.l effect_tile_graphics+6,x
    sta.w effect_tile_buffer+6,y
    lda.l effect_tile_graphics+14,x
    sta.w effect_tile_buffer+14,y
    tya
    clc
    adc.w #$0010
    tay
    rts

; @routine CD:1314 BattleGfxLoadTwoSpriteSets
; WHAT IT DOES: Loads two sets of sprite tiles into the fifth and sixth place in video memory.
; HOW: Sets the first set and the range of places, and goes on in the common loop.
; WAITS: for the transfers, a frame or more each.
; Entry: the first set's number in the low byte. Exit: 0.
    %at($CD1314, $CD1314)
BattleGfxLoadTwoSpriteSets:
    sta.w tile_set_count
    lda.b #$04
    sta.w sprite_set_place
    lda.b #$06
    sta.w sprite_set_places_end
    bra BattleGfxLoadSpriteSets

; @routine CD:1323 BattleGfxLoadFourSpriteSets
; WHAT IT DOES: Loads four sets of sprite tiles into the first four places in video memory.
; HOW: Sets the first set and the range of places, and runs on into the common loop.
; WAITS: for the transfers, a frame or more each.
; Entry: the first set's number in the low byte. Exit: 0.
    %at($CD1323, $CD1323)
BattleGfxLoadFourSpriteSets:
    sta.w tile_set_count
    stz.w sprite_set_place
    lda.b #$04
    sta.w sprite_set_places_end

; @routine CD:132E BattleGfxLoadSpriteSets
; WHAT IT DOES: Builds sets of sprite tiles one after the other and sends each to its place in video
; memory.
; HOW: 32 tiles, $400 bytes, a set. A table gives the place of each.
; WAITS: for the next frame first, then for each transfer.
; Entry: only the high byte of the argument, which is handed to the wait. Exit: 0.
    %at($CD132E, $CD132E)
BattleGfxLoadSpriteSets:
    jsr.w BattleGfxWaitFrameWithMenus
.L1:
    ldx.w #$0020
    stx.b packed_tile_or_tiles_left
    lda.w tile_set_count
    tax
    jsr.w BattleGfxBuildSpriteSet
    lda.w sprite_set_place
    asl a
    tax
    rep #$20
    lda.l sprite_set_addresses,x
    tay
    tdc
    sep #$20
    ldx.w #$0400
    stx.b shake_setting
    ldx.w #$2D00
    lda.b #$7E
    jsr.w BattleGfxSendInParts
    inc.w tile_set_count
    inc.w sprite_set_place
    lda.w sprite_set_place
    cmp.w sprite_set_places_end
    bne .L1
    rtl

; @routine CD:1368 BattleGfxBuildSpriteSet
; WHAT IT DOES: Builds the tiles of one sprite set, sixteen colours each, in the buffer.
; HOW: The set's list has a word a tile. Many tiles are stored with two bit planes only: a 2-bit
; field for each tile says whether the other two planes stay empty, are filled where the tile is
; drawn, or one of each, and so which colours it gets.
; WAITS: no.
; Entry: the set's number; the count of tiles in work RAM. Exit: 0.
    %at($CD1368, $CD1368)
BattleGfxBuildSpriteSet:
    lda.b #$CF
    sta.b screen_scratch_offset
    lda.b #$CF
    sta.b tile_unpack_pointer_bank
    rep #$20
    txa
    asl a
    sta.b tile_unpack_pointer
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$A000
    sta.b shake_setting
    ldx.b tile_unpack_pointer
    lda.l sprite_set_plane_fields,x
    sta.w sprite_set_planes
    sta.w sprite_set_planes+2
    tdc
    tay
    stz.b tiles_built
.L1:
    tdc
    sep #$20
    lda.b tiles_built
    and.b #$18
    lsr a
    lsr a
    lsr a
    tax
    lda.w sprite_set_planes,x
    sta.b tile_plane_fields
    jsr.w BattleGfxTilePlaneField
    tax
    rep #$20
    lda.l tile_plane_masks,x
    sta.b mask_bits_left_or_plane_mask
    lda.b [shake_setting]
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$0006
    tax
    jsr.w (BattleGfxCopySpriteTileFlipped,x)
    inc.b tiles_built
    inc.b shake_setting
    inc.b shake_setting
    dec.b packed_tile_or_tiles_left
    bne .L1
    tdc
    sep #$20
    rts

; @routine CD:13CA BattleGfxTilePlaneField
; WHAT IT DOES: Finds the 2-bit field of a sprite tile that says what its upper bit planes hold.
; HOW: Two tiles side by side share a field, and a byte has four. Which pair it is chooses where to
; enter a row of shifts.
; WAITS: no.
; Entry: only the high byte of the argument. Exit: twice the field.
    %at($CD13CA, $CD13CA)
BattleGfxTilePlaneField:
    lda.b tiles_built
    and.b #$06
    tax
    lda.b tile_plane_fields
    jmp.w (BattleGfxPlaneFieldOf,x)

; @routine CD:13DC BattleGfxPlaneField3
; WHAT IT DOES: Takes the fourth 2-bit field, the highest.
; HOW: Two bits down, and on into the next.
; WAITS: no.
; Entry: the byte. Exit: twice the field.
    %at($CD13DC, $CD13DC)
BattleGfxPlaneField3:
    lsr a
    lsr a

; @routine CD:13DE BattleGfxPlaneField2
; WHAT IT DOES: Takes the third 2-bit field.
; HOW: Two bits down, and on into the next.
; WAITS: no.
; Entry: the byte. Exit: twice the field.
    %at($CD13DE, $CD13DE)
BattleGfxPlaneField2:
    lsr a
    lsr a

; @routine CD:13E0 BattleGfxPlaneField1
; WHAT IT DOES: Takes the second 2-bit field.
; HOW: Two bits down, and on into the next.
; WAITS: no.
; Entry: the byte. Exit: twice the field.
    %at($CD13E0, $CD13E0)
BattleGfxPlaneField1:
    lsr a
    lsr a

; @routine CD:13E2 BattleGfxPlaneField0
; WHAT IT DOES: Takes the first 2-bit field, the lowest.
; HOW: Masked, and doubled to index a table of words.
; WAITS: no.
; Entry: the byte. Exit: twice the field.
    %at($CD13E2, $CD13E2)
BattleGfxPlaneField0:
    and.b #$03
    asl a
    rts

; @routine CD:13EE BattleGfxSpriteTileTurned
; WHAT IT DOES: Copies a sprite tile turned both ways.
; HOW: Upside down first, then mirrored where it lies.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD13EE, $CD13EE)
BattleGfxSpriteTileTurned:
    phy
    jsr.w BattleGfxSpriteTileUpsideDown
    ply
    jmp.w BattleGfxMirrorSpriteTile

; @routine CD:13F6 BattleGfxSpriteTileUpsideDown
; WHAT IT DOES: Copies a sprite tile upside down.
; HOW: A plain copy; then the rows of the lower and of the upper pair of bit planes change places.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD13F6, $CD13F6)
BattleGfxSpriteTileUpsideDown:
    phy
    jsr.w BattleGfxSpriteTileAsIs
    ply
    jsr.w BattleGfxSwapPlaneRows

; @routine CD:13FE BattleGfxSwapPlaneRows
; WHAT IT DOES: Turns one pair of bit planes of the tile in the buffer upside down.
; HOW: Four pairs of rows change places.
; WAITS: no.
; Entry: the pair's place in the buffer. Exit: the place 16 bytes on, where the next pair lies.
    %at($CD13FE, $CD13FE)
BattleGfxSwapPlaneRows:
    lda.w effect_tile_buffer,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+14,y
    sta.w effect_tile_buffer,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+14,y
    lda.w effect_tile_buffer+2,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+12,y
    sta.w effect_tile_buffer+2,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+12,y
    lda.w effect_tile_buffer+4,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+10,y
    sta.w effect_tile_buffer+4,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+10,y
    lda.w effect_tile_buffer+6,y
    sta.b map_column_offset_or_tile_row
    lda.w effect_tile_buffer+8,y
    sta.w effect_tile_buffer+6,y
    lda.b map_column_offset_or_tile_row
    sta.w effect_tile_buffer+8,y
    tya
    clc
    adc.w #$0010
    tay
    rts

; @routine CD:1445 BattleGfxSpriteTileMirrored
; WHAT IT DOES: Copies a sprite tile mirrored left to right.
; HOW: A plain copy, then runs on into the mirroring.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD1445, $CD1445)
BattleGfxSpriteTileMirrored:
    phy
    jsr.w BattleGfxSpriteTileAsIs
    ply

; @routine CD:144A BattleGfxMirrorSpriteTile
; WHAT IT DOES: Mirrors the sprite tile that lies in the buffer.
; HOW: Each of its 32 bytes is looked up in a table of bytes in reverse bit order.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD144A, $CD144A)
BattleGfxMirrorSpriteTile:
    tdc
    sep #$20
    lda.b #$08
    sta.b mask_byte_or_mirror_groups
.L1:
    lda.w effect_tile_buffer,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer,y
    lda.w effect_tile_buffer+1,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+1,y
    lda.w effect_tile_buffer+2,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+2,y
    lda.w effect_tile_buffer+3,y
    tax
    lda.l mirrored_bytes,x
    sta.w effect_tile_buffer+3,y
    iny
    iny
    iny
    iny
    dec.b mask_byte_or_mirror_groups
    bne .L1
    rep #$20
    rts

; @routine CD:1488 BattleGfxWidenTile
; WHAT IT DOES: Copies a tile with two bit planes and makes the other two from it.
; HOW: Where either plane has a dot, the new planes get one too, as far as the mask of the tile's
; colour field lets them.
; WAITS: no.
; Entry: the tile's place in the ROM and in the buffer. Exit: nothing.
    %at($CD1488, $CD1488)
BattleGfxWidenTile:
    lda.l effect_sprite_graphics,x
    sta.w effect_tile_buffer,y
    xba
    ora.w effect_tile_buffer,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+16,y
    lda.l effect_sprite_graphics+2,x
    sta.w effect_tile_buffer+2,y
    xba
    ora.w effect_tile_buffer+2,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+18,y
    lda.l effect_sprite_graphics+4,x
    sta.w effect_tile_buffer+4,y
    xba
    ora.w effect_tile_buffer+4,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+20,y
    lda.l effect_sprite_graphics+6,x
    sta.w effect_tile_buffer+6,y
    xba
    ora.w effect_tile_buffer+6,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+22,y
    lda.l effect_sprite_graphics+8,x
    sta.w effect_tile_buffer+8,y
    xba
    ora.w effect_tile_buffer+8,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+24,y
    lda.l effect_sprite_graphics+10,x
    sta.w effect_tile_buffer+10,y
    xba
    ora.w effect_tile_buffer+10,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+26,y
    lda.l effect_sprite_graphics+12,x
    sta.w effect_tile_buffer+12,y
    xba
    ora.w effect_tile_buffer+12,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+28,y
    lda.l effect_sprite_graphics+14,x
    sta.w effect_tile_buffer+14,y
    xba
    ora.w effect_tile_buffer+14,y
    and.b mask_bits_left_or_plane_mask
    sta.w effect_tile_buffer+30,y
    rts

; @routine CD:1509 BattleGfxSpriteTileAsIs
; WHAT IT DOES: Copies the sprite tile the list stands at into the buffer.
; HOW: A bit in the list's word tells a tile stored with two bit planes, which is widened, from one
; with three. The third plane is a byte a row after the other two; the fourth is again made from all
; of them and the mask.
; WAITS: no.
; Entry: the tile's place in the buffer. Exit: the next tile's.
    %at($CD1509, $CD1509)
BattleGfxSpriteTileAsIs:
    lda.b [shake_setting]
    sta.b map_column_or_list_entry
    and.w #$1FFF
    asl a
    asl a
    asl a
    tax
    lda.b [shake_setting]
    and.w #$2000
    beq .L1
    jsr.w BattleGfxWidenTile
    tya
    clc
    adc.w #$0020
    tay
    rts
.L1:
    jsr.w BattleGfxWidenTile
    txa
    clc
    adc.w #$0010
    tax
    lda.l effect_sprite_graphics,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+16,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+16,y
    lda.l effect_sprite_graphics+1,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+18,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+18,y
    lda.l effect_sprite_graphics+2,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+20,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+20,y
    lda.l effect_sprite_graphics+3,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+22,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+22,y
    lda.l effect_sprite_graphics+4,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+24,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+24,y
    lda.l effect_sprite_graphics+5,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+26,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+26,y
    lda.l effect_sprite_graphics+6,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+28,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+28,y
    lda.l effect_sprite_graphics+7,x
    and.w #$00FF
    sta.b tile_unpack_pointer
    ora.w effect_tile_buffer+30,y
    and.b mask_bits_left_or_plane_mask
    xba
    ora.b tile_unpack_pointer
    sta.w effect_tile_buffer+30,y
    tya
    clc
    adc.w #$0020
    tay
    rts

; The jump table of BattleGfxBuildTileSet.
    %at($CD1219, $CD1219)
BattleGfxCopyTileFlipped:
    dw lo16(BattleGfxTileAsIs)
    dw lo16(BattleGfxTileMirrored)
    dw lo16(BattleGfxTileUpsideDown)
    dw lo16(BattleGfxTileTurned)

; The jump table of BattleGfxTilePlaneField.
    %at($CD13D4, $CD13D4)
BattleGfxPlaneFieldOf:
    dw lo16(BattleGfxPlaneField0)
    dw lo16(BattleGfxPlaneField1)
    dw lo16(BattleGfxPlaneField2)
    dw lo16(BattleGfxPlaneField3)

; The jump table of BattleGfxBuildSpriteSet.
    %at($CD13E6, $CD13E6)
BattleGfxCopySpriteTileFlipped:
    dw lo16(BattleGfxSpriteTileAsIs)
    dw lo16(BattleGfxSpriteTileMirrored)
    dw lo16(BattleGfxSpriteTileUpsideDown)
    dw lo16(BattleGfxSpriteTileTurned)
