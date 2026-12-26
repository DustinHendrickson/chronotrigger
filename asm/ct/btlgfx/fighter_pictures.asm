; A fighter's picture: puts the pieces of one animation frame together in work RAM.

; @routine C1:1C4A BattleGfxBuildPicture
; WHAT IT DOES: Builds a fighter's picture, unless he is of the size that is not built here.
; HOW: Looks at his size and runs on into the building.
; WAITS: no.
; Entry: the high byte of A; the fighter and the frame have places of their own. Exit: the high
; byte of A, and the carry, always true.
    %at($C11C4A, $C11CCF)
BattleGfxBuildPicture:
    ldx.w picture_fighter
    lda.w battler_sizes,x
    cmp.b #$03
    bne BattleGfxBuildPictureNow
    rts

; @routine C1:1C55 BattleGfxBuildPictureNow
; WHAT IT DOES: Builds a fighter's picture for one animation frame: gathers its tiles, some turned
; round, where the vertical blank sends them from, and notes which of its parts lie in front.
; HOW: Nothing if that frame is there already. The frame's number times the bytes a frame of this
; size takes finds its list of tiles; the size also gives how many tiles are in a row, how many
; rows, and where each row goes. A word of the list has the tile's number in 11 bits, 0 for none,
; and a bit for turning it. Behind the tiles a byte for each part is copied out: with its top bit
; set the byte after it becomes $FF, else 0. A large fighter other than the first enemy uses a
; sixth set of rows. In the end a count says that a picture waits to be sent.
; WAITS: no.
; Entry: the high byte of A; the fighter and the frame have places of their own. Exit: the high
; byte of A, and the carry, always true.
    %at($C11C55, $C11CDA)
BattleGfxBuildPictureNow:
    ldx.w picture_fighter
    stx.b gfx_work_5
    stz.w picture_put_off,x
    lda.w picture_number
    cmp.w shown_directions,x
    bne .L1
    rts
.L1:
    sta.w shown_directions,x
    lda.w battler_sizes,x
    asl a
    tax
    lda.l picture_list_sizes,x
    sta.b product_factor_word
    lda.l picture_list_sizes+1,x
    sta.b product_factor_word+1
    lda.w picture_number
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b gfx_work_5
    lda.l battler_pointer_places,x
    tax
    rep #$21
    lda.w picture_list_pointers,x
    adc.b word_product
    sta.b picture_list_pointer
    lda.w picture_pointers,x
    sta.b picture_tiles_address
    tdc
    sep #$20
    phb
    lda.w picture_list_pointers+2,x
    sta.b picture_list_pointer+2
    lda.w picture_pointers+2,x
    pha
    ldx.b gfx_work_5
    lda.w battler_sizes,x
    sta.b byte_factor_1
    cmp.b #$02
    bne .L2
    lda.w picture_fighter
    cmp.b #$03
    beq .L2
    lda.b #$05
    sta.b byte_factor_1
.L2:
    lda.b #$0E
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    lda.l picture_row_sizes,x
    sta.b gfx_work_1
    sta.b gfx_work_1+1
    lda.l picture_row_sizes+1,x
    sta.b gfx_work_3+1
    rep #$21
    txa
    adc.w #ver($F3B6,$F3D1)
    sta.b gfx_work_2
    asl.b gfx_work_5
    tdc
    sep #$20
    lda.b #$CC
    sta.b gfx_work_3
    lda.b #$7E
    sta.b byte_product
    plb
.L3:
    rep #$21
    ldx.b gfx_work_5
    lda.l figure_build_places,x
    adc.b [gfx_work_2]
    tax
    inc.b gfx_work_2
    inc.b gfx_work_2
.L4:
    rep #$20
    lda.b [picture_list_pointer]
    sta.b gfx_work_10
    and.w #$07FF
    bne .L5
    sta.l gfx_scratch_00,x
    sta.l wave_sine,x
    sta.l wave_product,x
    sta.l second_slope_or_wave_whole+1,x
    sta.l third_side_slope+1,x
    sta.l gfx_scratch_00+10,x
    sta.l slope_start,x
    sta.l gfx_scratch_00+14,x
    sta.l window_last_line,x
    sta.l corner_scratch,x
    sta.l corner_scratch+2,x
    sta.l corner_scratch+4,x
    sta.l corner_scratch+6,x
    sta.l bg1_waves_now,x
    sta.l bg2_waves_now,x
    sta.l bg3_waves_now,x
    txa
    clc
    adc.w #$0020
    tax
    jmp.w .L7
.L5:
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b picture_tiles_address
    tay
    lda.b gfx_work_10
    and.w #$4000
    bne .L6
    lda.w gfx_scratch_00,y
    sta.l gfx_scratch_00,x
    lda.w wave_sine,y
    sta.l wave_sine,x
    lda.w wave_product,y
    sta.l wave_product,x
    lda.w second_slope_or_wave_whole+1,y
    sta.l second_slope_or_wave_whole+1,x
    lda.w third_side_slope+1,y
    sta.l third_side_slope+1,x
    lda.w gfx_scratch_00+10,y
    sta.l gfx_scratch_00+10,x
    lda.w slope_start,y
    sta.l slope_start,x
    lda.w gfx_scratch_00+14,y
    sta.l gfx_scratch_00+14,x
    lda.w window_last_line,y
    sta.l window_last_line,x
    lda.w corner_scratch,y
    sta.l corner_scratch,x
    lda.w corner_scratch+2,y
    sta.l corner_scratch+2,x
    lda.w corner_scratch+4,y
    sta.l corner_scratch+4,x
    lda.w corner_scratch+6,y
    sta.l corner_scratch+6,x
    lda.w bg1_waves_now,y
    sta.l bg1_waves_now,x
    lda.w bg2_waves_now,y
    sta.l bg2_waves_now,x
    lda.w bg3_waves_now,y
    sta.l bg3_waves_now,x
    txa
    clc
    adc.w #$0020
    tax
    jmp.w .L7
.L6:
    sty.b gfx_work_10
    stx.b byte_factor_1
    sep #$30
    ldy.b #$00
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    lda.b (gfx_work_10),y
    tax
    lda.l mirrored_bytes,x
    sta.b [byte_factor_1],y
    iny
    rep #$31
    lda.b byte_factor_1
    adc.w #$0020
    tax
.L7:
    inc.b picture_list_pointer
    inc.b picture_list_pointer
    tdc
    sep #$20
    dec.b gfx_work_1
    beq .L8
    jmp.w .L4
.L8:
    dec.b gfx_work_3+1
    beq .L9
    lda.b gfx_work_1+1
    sta.b gfx_work_1
    jmp.w .L3
.L9:
    plb
    lda.w picture_fighter
    tax
    lda.w battler_sizes,x
    tax
    lda.l picture_sprite_counts,x
    tax
    stx.b gfx_work_1
    ldx.b gfx_work_5
    lda.l figure_offset_places,x
    sta.b gfx_work_2
    lda.l figure_offset_places+1,x
    sta.b gfx_work_2+1
    ldx.b gfx_work_2
    ldy.w #$0000
.L10:
    lda.b [picture_list_pointer],y
    sta.w figure_sprite_offsets,x
    bmi .L11
    tdc
    bra .L12
.L11:
    lda.b #$FF
.L12:
    sta.w figure_sprite_offsets+1,x
    inx
    inx
    iny
    cpy.b gfx_work_1
    bne .L10
    inc.w picture_made
    rts
