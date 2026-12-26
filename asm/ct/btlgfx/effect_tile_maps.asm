; A screen effect's tile maps and colours, unpacked into work RAM.

; @routine CD:1004 BattleGfxLoadEffectColours
; WHAT IT DOES: Loads the screen effect's colours, two sets of three.
; HOW: Each set's number is in the effect's record; $FF leaves the colours alone.
; WAITS: no.
; Entry: the record is loaded. Exit: 0.
    %at($CD1004, $CD1004)
BattleGfxLoadEffectColours:
    tdc
    tay
    lda.w effect_colour_sets
    cmp.b #$FF
    beq .L2
    rep #$20
    asl a
    asl a
    asl a
    tax
.L1:
    lda.l effect_colour_table,x
    sta.w effect_colours+2,y
    sta.w effect_colours_shown+2,y
    inx
    inx
    iny
    iny
    cpy.w #$0006
    bne .L1
    tdc
    sep #$20
.L2:
    tdc
    tay
    lda.w effect_colour_sets+1
    cmp.b #$FF
    beq .L4
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    tax
.L3:
    lda.l effect_colour_table,x
    sta.w effect_colours+10,y
    sta.w effect_colours_shown+10,y
    inx
    inx
    iny
    iny
    cpy.w #$0006
    bne .L3
    tdc
    sep #$20
.L4:
    rts

; @routine CD:1052 BattleGfxClearEffectMaps
; WHAT IT DOES: Fills the room for a screen effect's tile maps with empty tiles.
; HOW: Three stretches of 4 KB, one after the other.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1052, $CD1052)
BattleGfxClearEffectMaps:
    ldx.w #$0000
    jsr.w BattleGfxClearEffectMapPart
    ldx.w #$1000
    jsr.w BattleGfxClearEffectMapPart
    ldx.w #$2000

; @routine CD:1061 BattleGfxClearEffectMapPart
; WHAT IT DOES: Fills 4 KB of the tile maps with the empty tile.
; HOW: Writes the two halves of 2 KB side by side.
; WAITS: no.
; Entry: x the offset. Exit: 0.
    %at($CD1061, $CD1061)
BattleGfxClearEffectMapPart:
    rep #$20
    txa
    clc
    adc.w #$0800
    sta.b shake_setting
    lda.w #$00EE
.L1:
    sta.w effect_maps,x
    sta.w effect_maps+2048,x
    inx
    inx
    cpx.b shake_setting
    bne .L1
    tdc
    sep #$20
    rts

; @routine CD:107D BattleGfxUnpackEffectMaps
; WHAT IT DOES: Unpacks all tile maps of a screen effect.
; HOW: A map is 16 tiles wide and as many rows high as the record says. It begins with a step byte, then come
; two bytes a row whose bits say which tiles are not empty, then a byte for each of those: 6 bits of number,
; 2 for the tile's turning. The bytes are read with the step between them; a step with bit 7 set means one
; after the other in a ring of 32. A bit table by tile number, chosen by the effect's first tile set, says
; which tiles take the second set of colours. Each map goes 512 bytes behind the one before.
; WAITS: no.
; Entry: x the effect's first tile set. Exit: nothing.
    %at($CD107D, $CD107D)
BattleGfxUnpackEffectMaps:
    stx.b first_tile_set
    stz.w map_ring_count
    lda.b #$38
    sta.b map_tile_marks
    stz.b map_column_shift
    stz.b map_turning
    lda.b #$D1
    sta.b screen_scratch_offset
    ldx.w #$D000
    stx.b tile_unpack_pointer
    lda.b #$7E
    sta.b tile_unpack_pointer_bank
    lda.w effect_map_count
    and.b #$3F
    sta.w effect_map_count
.L1:
    lda.w effect_map_rows
    sta.b map_rows_left
    rep #$20
    lda.w effect_map_number
    asl a
    tax
    lda.l packed_map_pointers,x
    sta.b shake_setting
    lda.b [shake_setting]
    and.w #$00FF
    sta.w map_byte_step
    ldy.w #$0001
.L2:
    lda.b [shake_setting],y
    sta.w map_ring_count,y
    iny
    iny
    cpy.w #$0021
    bne .L2
    lda.w effect_map_rows
    and.w #$00FF
    asl a
    inc a
    clc
    adc.b shake_setting
    sta.b shake_setting
    stz.b map_column_or_list_entry
    stz.b mask_byte_or_mirror_groups
    tdc
    sep #$20
    tay
    inc a
    sta.b mask_bits_left_or_plane_mask
.L3:
    dec.b mask_bits_left_or_plane_mask
    bne .L4
    lda.b #$08
    sta.b mask_bits_left_or_plane_mask
    ldx.b mask_byte_or_mirror_groups
    inc.b mask_byte_or_mirror_groups
    lda.w map_masks,x
    sta.b mask_bits
.L4:
    asl.b mask_bits
    bcs .L5
    jmp.w .L11
.L5:
    lda.b map_column_or_list_entry
    clc
    adc.b map_column_shift
    tax
    lda.l map_columns,x
    tax
    stx.b map_column_offset_or_tile_row
    lda.b map_row
    rep #$20
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b map_column_offset_or_tile_row
    tay
    tdc
    sep #$20
    lda.b [shake_setting]
    sta.b packed_tile_or_tiles_left
    lda.w map_byte_step
    bpl .L7
    inc.w map_ring_count
    rep #$20
    inc.b shake_setting
    lda.w map_ring_count
    and.w #$001F
    bne .L6
    lda.b shake_setting
    sec
    sbc.w #$0020
    sta.b shake_setting
.L6:
    tdc
    sep #$20
    bra .L8
.L7:
    rep #$20
    lda.b shake_setting
    clc
    adc.w map_byte_step
    sta.b shake_setting
    tdc
    sep #$20
.L8:
    lda.b packed_tile_or_tiles_left
    and.b #$07
    asl a
    sta.b tile_number_low
    lda.b packed_tile_or_tiles_left
    and.b #$38
    asl a
    asl a
    clc
    adc.b tile_number_low
    sta.b [tile_unpack_pointer],y
    lsr a
    pha
    and.b #$07
    tax
    lda.l battle_bit_masks,x
    sta.b tile_palette_bit
    pla
    lsr a
    lsr a
    lsr a
    clc
    adc.b first_tile_set
    tax
    lda.l effect_tile_colour_bits,x
    and.b tile_palette_bit
    beq .L9
    lda.b #$04
    sta.b tile_palette_bit
    bra .L10
.L9:
    stz.b tile_palette_bit
.L10:
    lda.b packed_tile_or_tiles_left
    iny
    and.b #$C0
    eor.b map_turning
    ora.b map_tile_marks
    ora.b tile_palette_bit
    sta.b [tile_unpack_pointer],y
.L11:
    inc.b map_column_or_list_entry
    lda.b map_column_or_list_entry
    cmp.b #$10
    beq .L12
    jmp.w .L3
.L12:
    stz.b map_column_or_list_entry
    inc.b map_row
    dec.b map_rows_left
    beq .L13
    jmp.w .L3
.L13:
    rep #$20
    clc
    lda.b tile_unpack_pointer
    adc.w #$0200
    sta.b tile_unpack_pointer
    inc.w effect_map_number
    tdc
    sep #$20
    dec.w effect_map_count
    beq .L14
    jmp.w .L1
.L14:
    rts
