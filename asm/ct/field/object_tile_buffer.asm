; object_tile_buffer.c: the tiles of the objects' new poses. They are put
; together in a buffer in work RAM with room for eight blocks of 16 tiles, of
; which four are given out. A block belongs to one object until its picture
; is shown.

; @routine C0:E534 ObjectTileCopyFlipped
; WHAT IT DOES: Copies one tile of an object to the tile buffer, turned left to right.
; HOW: 32 bytes through the work RAM port, each by way of a table that has every byte with
; its bits in the opposite order. The port goes on by itself, so this tile lands right
; after the last.
; WAITS: no.
; Entry: A the tile's word, Y a place in the pose. Exit: Y the same.
    %at($C0E534, $C0E534)
ObjectTileCopyFlipped:
    and.w #$07FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sty.b field_scratch_c5
    tay
    sep #$20
    tdc
    xba
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    iny
    lda.b [field_source_pointer],y
    tax
    lda.w mirrored_bytes,x
    sta.w WMDATA
    rep #$20
    ldy.b field_scratch_c5
    rts

; @routine C0:E687 ObjectTileCopy
; WHAT IT DOES: Copies one tile of an object to the tile buffer as it is.
; HOW: 16 words. The tiles lie in work RAM, where they were unpacked, or in one of four
; banks of the ROM; any other bank number means the last of the four. The work RAM port
; is then set past the tile, for the case that the next one is turned.
; WAITS: no.
; Entry: A the tile's word, Y a place in the pose, the buffer place in work RAM.
; Exit: Y the same.
    %at($C0E687, $C0E687)
ObjectTileCopy:
    and.w #$07FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sty.b field_scratch_c5
    clc
    adc.b field_source_pointer
    tax
    ldy.b field_target_pointer
    sep #$20
    lda.b field_source_pointer_bank
    cmp.b #$7F
    bne .L1
    brl .L8
.L1:
    sec
    sbc.b #$D2
    bne .L2
    brl .L6
.L2:
    dec a
    bne .L3
    brl .L7
.L3:
    dec a
    bne .L4
    brl .L5
.L4:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l object_tiles_bank_4,x
    sta.w story_progress,y
    lda.l object_tiles_bank_4+2,x
    sta.w chests_opened+1,y
    lda.l object_tiles_bank_4+4,x
    sta.w chests_opened+3,y
    lda.l object_tiles_bank_4+6,x
    sta.w chests_opened+5,y
    lda.l object_tiles_bank_4+8,x
    sta.w chests_opened+7,y
    lda.l object_tiles_bank_4+10,x
    sta.w chests_opened+9,y
    lda.l object_tiles_bank_4+12,x
    sta.w chests_opened+11,y
    lda.l object_tiles_bank_4+14,x
    sta.w chests_opened+13,y
    lda.l object_tiles_bank_4+16,x
    sta.w chests_opened+15,y
    lda.l object_tiles_bank_4+18,x
    sta.w chests_opened+17,y
    lda.l object_tiles_bank_4+20,x
    sta.w chests_opened+19,y
    lda.l object_tiles_bank_4+22,x
    sta.w chests_opened+21,y
    lda.l object_tiles_bank_4+24,x
    sta.w chests_opened+23,y
    lda.l object_tiles_bank_4+26,x
    sta.w chests_opened+25,y
    lda.l object_tiles_bank_4+28,x
    sta.w chests_opened+27,y
    lda.l object_tiles_bank_4+30,x
    sta.w chests_opened+29,y
    plb
    tya
    clc
    adc.w #$0020
    sta.w WMADDL
    ldy.b field_scratch_c5
    rts
.L5:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l object_tiles_bank_3,x
    sta.w story_progress,y
    lda.l object_tiles_bank_3+2,x
    sta.w chests_opened+1,y
    lda.l object_tiles_bank_3+4,x
    sta.w chests_opened+3,y
    lda.l object_tiles_bank_3+6,x
    sta.w chests_opened+5,y
    lda.l object_tiles_bank_3+8,x
    sta.w chests_opened+7,y
    lda.l object_tiles_bank_3+10,x
    sta.w chests_opened+9,y
    lda.l object_tiles_bank_3+12,x
    sta.w chests_opened+11,y
    lda.l object_tiles_bank_3+14,x
    sta.w chests_opened+13,y
    lda.l object_tiles_bank_3+16,x
    sta.w chests_opened+15,y
    lda.l object_tiles_bank_3+18,x
    sta.w chests_opened+17,y
    lda.l object_tiles_bank_3+20,x
    sta.w chests_opened+19,y
    lda.l object_tiles_bank_3+22,x
    sta.w chests_opened+21,y
    lda.l object_tiles_bank_3+24,x
    sta.w chests_opened+23,y
    lda.l object_tiles_bank_3+26,x
    sta.w chests_opened+25,y
    lda.l object_tiles_bank_3+28,x
    sta.w chests_opened+27,y
    lda.l object_tiles_bank_3+30,x
    sta.w chests_opened+29,y
    plb
    tya
    clc
    adc.w #$0020
    sta.w WMADDL
    ldy.b field_scratch_c5
    rts
.L6:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l object_tiles_bank_1,x
    sta.w story_progress,y
    lda.l object_tiles_bank_1+2,x
    sta.w chests_opened+1,y
    lda.l object_tiles_bank_1+4,x
    sta.w chests_opened+3,y
    lda.l object_tiles_bank_1+6,x
    sta.w chests_opened+5,y
    lda.l object_tiles_bank_1+8,x
    sta.w chests_opened+7,y
    lda.l object_tiles_bank_1+10,x
    sta.w chests_opened+9,y
    lda.l object_tiles_bank_1+12,x
    sta.w chests_opened+11,y
    lda.l object_tiles_bank_1+14,x
    sta.w chests_opened+13,y
    lda.l object_tiles_bank_1+16,x
    sta.w chests_opened+15,y
    lda.l object_tiles_bank_1+18,x
    sta.w chests_opened+17,y
    lda.l object_tiles_bank_1+20,x
    sta.w chests_opened+19,y
    lda.l object_tiles_bank_1+22,x
    sta.w chests_opened+21,y
    lda.l object_tiles_bank_1+24,x
    sta.w chests_opened+23,y
    lda.l object_tiles_bank_1+26,x
    sta.w chests_opened+25,y
    lda.l object_tiles_bank_1+28,x
    sta.w chests_opened+27,y
    lda.l object_tiles_bank_1+30,x
    sta.w chests_opened+29,y
    plb
    tya
    clc
    adc.w #$0020
    sta.w WMADDL
    ldy.b field_scratch_c5
    rts
.L7:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l object_tiles_bank_2,x
    sta.w story_progress,y
    lda.l object_tiles_bank_2+2,x
    sta.w chests_opened+1,y
    lda.l object_tiles_bank_2+4,x
    sta.w chests_opened+3,y
    lda.l object_tiles_bank_2+6,x
    sta.w chests_opened+5,y
    lda.l object_tiles_bank_2+8,x
    sta.w chests_opened+7,y
    lda.l object_tiles_bank_2+10,x
    sta.w chests_opened+9,y
    lda.l object_tiles_bank_2+12,x
    sta.w chests_opened+11,y
    lda.l object_tiles_bank_2+14,x
    sta.w chests_opened+13,y
    lda.l object_tiles_bank_2+16,x
    sta.w chests_opened+15,y
    lda.l object_tiles_bank_2+18,x
    sta.w chests_opened+17,y
    lda.l object_tiles_bank_2+20,x
    sta.w chests_opened+19,y
    lda.l object_tiles_bank_2+22,x
    sta.w chests_opened+21,y
    lda.l object_tiles_bank_2+24,x
    sta.w chests_opened+23,y
    lda.l object_tiles_bank_2+26,x
    sta.w chests_opened+25,y
    lda.l object_tiles_bank_2+28,x
    sta.w chests_opened+27,y
    lda.l object_tiles_bank_2+30,x
    sta.w chests_opened+29,y
    plb
    tya
    clc
    adc.w #$0020
    sta.w WMADDL
    ldy.b field_scratch_c5
    rts
.L8:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w story_progress,x
    sta.w story_progress,y
    lda.w chests_opened+1,x
    sta.w chests_opened+1,y
    lda.w chests_opened+3,x
    sta.w chests_opened+3,y
    lda.w chests_opened+5,x
    sta.w chests_opened+5,y
    lda.w chests_opened+7,x
    sta.w chests_opened+7,y
    lda.w chests_opened+9,x
    sta.w chests_opened+9,y
    lda.w chests_opened+11,x
    sta.w chests_opened+11,y
    lda.w chests_opened+13,x
    sta.w chests_opened+13,y
    lda.w chests_opened+15,x
    sta.w chests_opened+15,y
    lda.w chests_opened+17,x
    sta.w chests_opened+17,y
    lda.w chests_opened+19,x
    sta.w chests_opened+19,y
    lda.w chests_opened+21,x
    sta.w chests_opened+21,y
    lda.w chests_opened+23,x
    sta.w chests_opened+23,y
    lda.w chests_opened+25,x
    sta.w chests_opened+25,y
    lda.w chests_opened+27,x
    sta.w chests_opened+27,y
    lda.w chests_opened+29,x
    sta.w chests_opened+29,y
    plb
    tya
    clc
    adc.w #$0020
    sta.w WMADDL
    ldy.b field_scratch_c5
    rts

; @routine C0:E935 ObjectTileRoomClear
; WHAT IT DOES: Marks the whole tile buffer as free.
; HOW: Eight entries, though only the first four blocks are ever given out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0E935, $C0E935)
ObjectTileRoomClear:
    phd
    rep #$20
    lda.w #$0B00
    tcd
    sep #$20
    lda.b #$80
    sta.b tile_block_owners
    sta.b tile_block_owners+1
    sta.b tile_block_owners+2
    sta.b tile_block_owners+3
    sta.b tile_block_owners+4
    sta.b tile_block_owners+5
    sta.b tile_block_owners+6
    sta.b tile_block_owners+7
    pld
    rts

; @routine C0:E952 ObjectTileRoomTake1
; WHAT IT DOES: Takes one block of the tile buffer, 16 tiles, for the current object.
; HOW: The first free one of the four. The object remembers where the block starts.
; WAITS: no.
; Entry: the current object. Exit: carry set: X the object. Carry clear: none was free.
    %at($C0E952, $C0E952)
ObjectTileRoomTake1:
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    bpl .L2
    lda.b current_object
    sta.w tile_block_owners,x
    txa
    xba
    rep #$20
    and.w #$FF00
    asl a
    clc
    adc.w #$3800
    ldx.b current_object
    sta.w object_buffer_place,x
    sep #$20
    sec
    rts
.L2:
    inx
    cpx.b #$04
    bmi .L1
    clc
    rts

; @routine C0:E97A ObjectTileRoomTake2
; WHAT IT DOES: Takes two blocks in a row, 32 tiles, for the current object.
; HOW: Tries blocks 0, 1 and 2 as the first.
; WAITS: no.
; Entry: the current object. Exit: carry set: X the object. Carry clear: no two were free.
    %at($C0E97A, $C0E97A)
ObjectTileRoomTake2:
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    bpl .L2
    lda.w tile_block_owners+1,x
    bpl .L2
    lda.b current_object
    sta.w tile_block_owners,x
    sta.w tile_block_owners+1,x
    txa
    xba
    rep #$20
    and.w #$FF00
    asl a
    clc
    adc.w #$3800
    ldx.b current_object
    sta.w object_buffer_place,x
    sep #$20
    sec
    rts
.L2:
    inx
    cpx.b #$03
    bmi .L1
    clc
    rts

; @routine C0:E9AA ObjectTileRoomTake3
; WHAT IT DOES: Takes three blocks in a row, 48 tiles, for the current object.
; HOW: Tries blocks 0 and 1 as the first.
; WAITS: no.
; Entry: the current object. Exit: carry set: X the object. Carry clear: no three were free.
    %at($C0E9AA, $C0E9AA)
ObjectTileRoomTake3:
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    bpl .L2
    lda.w tile_block_owners+1,x
    bpl .L2
    lda.w tile_block_owners+2,x
    bpl .L2
    lda.b current_object
    sta.w tile_block_owners,x
    sta.w tile_block_owners+1,x
    sta.w tile_block_owners+2,x
    txa
    xba
    rep #$20
    and.w #$FF00
    asl a
    clc
    adc.w #$3800
    ldx.b current_object
    sta.w object_buffer_place,x
    sep #$20
    sec
    rts
.L2:
    inx
    cpx.b #$02
    bmi .L1
    clc
    rts

; @routine C0:E9E2 ObjectTileRoomFree1
; WHAT IT DOES: Gives back the block of a small object whose picture was taken over.
; HOW: Looks for the object's number in the four entries.
; WAITS: no.
; Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
; and nobody uses it.
    %at($C0E9E2, $C0E9E2)
ObjectTileRoomFree1:
    sep #$10
    ldx.b current_object
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    cmp.b current_object
    beq .L2
    inx
    cpx.b #$04
    bne .L1
    rep #$10
    rts
.L2:
    lda.b #$80
    sta.w tile_block_owners,x
    rep #$10
    rts

; @routine C0:E9FF ObjectTileRoomFree2
; WHAT IT DOES: Gives back the two blocks of a middle sized object.
; HOW: Looks for the object's number in the first three entries.
; WAITS: no.
; Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
; and nobody uses it.
    %at($C0E9FF, $C0E9FF)
ObjectTileRoomFree2:
    sep #$10
    ldx.b current_object
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    cmp.b current_object
    beq .L2
    inx
    cpx.b #$03
    bne .L1
    rep #$10
    rts
.L2:
    lda.b #$80
    sta.w tile_block_owners,x
    sta.w tile_block_owners+1,x
    rep #$10
    rts

; @routine C0:EA1F ObjectTileRoomFree3
; WHAT IT DOES: Gives back the three blocks of a large object.
; HOW: Looks for the object's number in the first two entries.
; WAITS: no.
; Entry: the current object. Exit: Y with its high byte 0; its low byte is left as it was
; and nobody uses it.
    %at($C0EA1F, $C0EA1F)
ObjectTileRoomFree3:
    sep #$10
    ldx.b current_object
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    cmp.b current_object
    beq .L2
    inx
    cpx.b #$02
    bne .L1
    rep #$10
    rts
.L2:
    lda.b #$80
    sta.w tile_block_owners,x
    sta.w tile_block_owners+1,x
    sta.w tile_block_owners+2,x
    rep #$10
    rts

; @routine C0:EA42 ObjectTileRoomFreeAll
; WHAT IT DOES: Gives back whatever blocks the current object has, for one that is taken
; off the screen in the middle of its work.
; HOW: Finds its first block among the four and goes on as long as the next is its own.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0EA42, $C0EA42)
ObjectTileRoomFreeAll:
    ldx.b #$00
.L1:
    lda.w tile_block_owners,x
    cmp.b current_object
    beq .L3
    inx
    cpx.b #$04
    bne .L1
.L2:
    rts
.L3:
    lda.b #$80
    sta.w tile_block_owners,x
    inx
    cpx.b #$04
    beq .L2
    lda.w tile_block_owners,x
    cmp.b current_object
    beq .L3
    rts
