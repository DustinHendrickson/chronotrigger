; The list of sprites the picture hardware draws, put together from the objects' own sprites every frame in
; the order that lets who stands lower hide who stands higher. The list has three parts: objects in front of
; the others, the ordinary ones, and those behind the others.

; @routine C0:B262 SpriteFirstFourHide
; WHAT IT DOES: Takes the list's first four sprites, which belong to no object, off the screen.
; HOW: Their place down becomes 224.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B262, $C0B262)
SpriteFirstFourHide:
    lda.b #$E0
    sta.w sprite_table+1
    sta.w sprite_table+5
    sta.w sprite_table+9
    sta.w sprite_table+13
    rts

; @routine C0:B271 SpriteListBuild
; WHAT IT DOES: Builds the frame's list of sprites from all objects on the screen.
; HOW: Goes through the rows of the screen from the lowest up, and in each through its list of objects. The
; hardware lets an earlier sprite hide a later one, so the lower objects win. Each part of the list has a
; place for its next sprites and one for its next byte of ninth bits and sizes. What a part had more in the
; last frame is taken off the screen.
; WAITS: no.
; Entry: the rows' lists. Exit: nothing.
    %at($C0B271, $C0B271)
SpriteListBuild:
    ldx.w #$0901
    stx.b sprite_bits_next_before
    ldx.w #$0000
    stx.b sprite_bits_next_before_high
    ldx.w #$0907
    stx.b object_sprite_bits_next
    ldx.w #$0000
    stx.b sprite_bits_next_high
    ldx.w #$091A
    stx.b sprite_bits_next_behind
    ldx.w #$0000
    stx.b sprite_bits_next_behind_high
    ldx.w #$0710
    stx.b field_scratch_df
    ldx.w #$0770
    stx.b field_scratch_count
    lda.b #$00
    sta.w WMADDH
    sta.b current_object+1
    ldx.w #$08A0
    stx.b field_scratch_row
    ldy.w #$007E
.L1:
    lda.w row_first_object,y
    bmi .L3
    sta.b current_object
    jsr.w SpriteListAddObject
.L2:
    ldx.b current_object
    lda.w object_after_in_row,x
    bmi .L3
    sta.b current_object
    jsr.w SpriteListAddObject
    bra .L2
.L3:
    dey
    dey
    bpl .L1
    ldx.b field_scratch_count
    lda.b #$E0
.L4:
    cpx.b sprite_group_ends
    bcs .L5
    sta.w sprite_line_by_address,x
    inx
    inx
    inx
    inx
    cpx.w #$08A0
    bcc .L4
.L5:
    ldx.b field_scratch_count
    stx.b sprite_group_ends
    ldx.b field_scratch_row
.L6:
    cpx.b sprite_group_end_second
    bcs .L7
    sta.w sprite_line_by_address,x
    inx
    inx
    inx
    inx
    cpx.w #$0900
    bcc .L6
.L7:
    ldx.b field_scratch_row
    stx.b sprite_group_end_second
    ldx.b field_scratch_df
.L8:
    cpx.b sprite_group_end_third
    bcs .L9
    sta.w sprite_line_by_address,x
    inx
    inx
    inx
    inx
    cpx.w #$0770
    bcc .L8
.L9:
    ldx.b field_scratch_df
    stx.b sprite_group_end_third
    rts

; @routine C0:B309 SpriteListAddObject
; WHAT IT DOES: Puts one object's sprites into the list, if it has any this frame.
; HOW: Its own sprites are brought up to date first; that also says whether there are any. The object's
; sprite priority chooses the part of the list, its size the number of sprites. They are copied through the
; work RAM port, four bytes a sprite out of eight.
; WAITS: no.
; Entry: the object handled; only the high byte of y is used, and handed on. Exit: y as the first routine
; left it.
    %at($C0B309, $C0B309)
SpriteListAddObject:
    jsr.w ObjectSpritesUpdate
    bcc .L1
    rts
.L1:
    ldx.b current_object
    lda.w object_size,x
    and.b #$03
    beq .L4
    cmp.b #$01
    bne .L2
    brl .L10
.L2:
    cmp.b #$02
    bne .L3
    brl .L17
.L3:
    brl .L24
.L4:
    ldx.b current_object
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.w object_depth_rule,x
    and.b #$0C
    beq .L5
    bit.b #$04
    bne .L8
    bra .L9
.L5:
    lda.l sprite_bits_rows_1_2,x
    ldx.w object_sprite_bits_next
    sta.w low_memory,x
    inx
    stx.w object_sprite_bits_next
    ldx.w field_scratch_count
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_count
    clc
    adc.w #$0010
    sta.w field_scratch_count
.L6:
    lda.w object_sprite_list,x
    tax
    sep #$20
    lda.b #$04
    sta.w field_scratch_counter
.L7:
    lda.l shown_sprite_list,x
    sta.b WMDATA
    lda.l shown_sprite_list+1,x
    sta.b WMDATA
    lda.l shown_sprite_list+6,x
    sta.b WMDATA
    lda.l shown_sprite_list+7,x
    sta.b WMDATA
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.w field_scratch_counter
    bne .L7
    pld
    rts
.L8:
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_behind
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_behind
    ldx.w field_scratch_row
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_row
    clc
    adc.w #$0010
    sta.w field_scratch_row
    bra .L6
.L9:
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_before
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_before
    ldx.w field_scratch_df
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_df
    clc
    adc.w #$0010
    sta.w field_scratch_df
    bra .L6
.L10:
    ldx.b current_object
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.w object_depth_rule,x
    and.b #$0C
    beq .L12
    bit.b #$04
    bne .L11
    brl .L15
.L11:
    brl .L16
.L12:
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w object_sprite_bits_next
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w object_sprite_bits_next
    ldx.w field_scratch_count
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_count
    clc
    adc.w #$0020
    sta.w field_scratch_count
.L13:
    lda.w object_sprite_list,x
    tax
    sep #$20
    lda.b #$08
    sta.w field_scratch_counter
.L14:
    lda.l shown_sprite_list,x
    sta.b WMDATA
    lda.l shown_sprite_list+1,x
    sta.b WMDATA
    lda.l shown_sprite_list+6,x
    sta.b WMDATA
    lda.l shown_sprite_list+7,x
    sta.b WMDATA
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.w field_scratch_counter
    bne .L14
    pld
    rts
.L15:
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_before
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_before
    ldx.w field_scratch_df
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_df
    clc
    adc.w #$0020
    sta.w field_scratch_df
    bra .L13
.L16:
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_behind
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_behind
    ldx.w field_scratch_row
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_row
    clc
    adc.w #$0020
    sta.w field_scratch_row
    brl .L13
.L17:
    ldx.b current_object
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.w object_depth_rule,x
    and.b #$0C
    beq .L19
    bit.b #$04
    bne .L18
    brl .L22
.L18:
    brl .L23
.L19:
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w object_sprite_bits_next
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w object_sprite_bits_next
    ldx.w field_scratch_count
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_count
    clc
    adc.w #$0030
    sta.w field_scratch_count
.L20:
    lda.w object_sprite_list,x
    tax
    sep #$20
    lda.b #$0C
    sta.w field_scratch_counter
.L21:
    lda.l shown_sprite_list,x
    sta.b WMDATA
    lda.l shown_sprite_list+1,x
    sta.b WMDATA
    lda.l shown_sprite_list+6,x
    sta.b WMDATA
    lda.l shown_sprite_list+7,x
    sta.b WMDATA
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.w field_scratch_counter
    bne .L21
    pld
    rts
.L22:
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_before
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_before
    ldx.w field_scratch_df
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_df
    clc
    adc.w #$0030
    sta.w field_scratch_df
    bra .L20
.L23:
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_behind
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_behind
    ldx.w field_scratch_row
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_row
    clc
    adc.w #$0030
    sta.w field_scratch_row
    brl .L20
.L24:
    ldx.b current_object
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.w object_depth_rule,x
    and.b #$0C
    beq .L26
    bit.b #$04
    bne .L25
    brl .L29
.L25:
    brl .L30
.L26:
    lda.l sprite_bits_rows_5_6+1,x
    pha
    lda.l sprite_bits_rows_5_6,x
    pha
    lda.l sprite_bits_rows_3_4+1,x
    pha
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w object_sprite_bits_next
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w object_sprite_bits_next
    ldx.w field_scratch_count
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_count
    clc
    adc.w #$0060
    sta.w field_scratch_count
.L27:
    lda.w object_sprite_list,x
    tax
    sep #$20
    lda.b #$18
    sta.w field_scratch_counter
.L28:
    lda.l shown_sprite_list,x
    sta.b WMDATA
    lda.l shown_sprite_list+1,x
    sta.b WMDATA
    lda.l shown_sprite_list+6,x
    sta.b WMDATA
    lda.l shown_sprite_list+7,x
    sta.b WMDATA
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.w field_scratch_counter
    bne .L28
    pld
    rts
.L29:
    lda.l sprite_bits_rows_5_6+1,x
    pha
    lda.l sprite_bits_rows_5_6,x
    pha
    lda.l sprite_bits_rows_3_4+1,x
    pha
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_before
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_before
    ldx.w field_scratch_df
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_df
    clc
    adc.w #$0060
    sta.w field_scratch_df
    brl .L27
.L30:
    lda.l sprite_bits_rows_5_6+1,x
    pha
    lda.l sprite_bits_rows_5_6,x
    pha
    lda.l sprite_bits_rows_3_4+1,x
    pha
    lda.l sprite_bits_rows_3_4,x
    pha
    lda.l sprite_bits_rows_1_2+1,x
    pha
    lda.l sprite_bits_rows_1_2,x
    ldx.w sprite_bits_next_behind
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    pla
    sta.w low_memory,x
    inx
    stx.w sprite_bits_next_behind
    ldx.w field_scratch_row
    stx.b WMADDL
    ldx.w current_object
    rep #$20
    lda.w field_scratch_row
    clc
    adc.w #$0060
    sta.w field_scratch_row
    brl .L27
