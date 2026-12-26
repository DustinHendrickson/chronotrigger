; Sprites for the scenes: lists of parts from the scene program's data, put into the sprite table.

; @routine C3:0D0E SceneDrawParts
; WHAT IT DOES: Puts a list of small sprites into the sprite table, all moved by the same amount.
; HOW: The list, read through the work RAM port, is a count (parts and one more) and for each part its tile,
; its attributes, column and line. Each sprite's two bits in the high table are shifted in as 0, that is
; small and not beyond the left rim.
; WAITS: no.
; Entry: list where it lies in bank $7E; the place in both tables and the amounts to move by in work RAM.
; Exit: the place after the last sprite, also kept in work RAM.
    %at($C30D0E, $C30D4F)
SceneDrawParts:
    sta.w WMADDL
    sep #$20
    ldy.b sprite_list_next
    ldx.b sprite_bits_next
    stz.w WMADDH
    lda.w WMDATA
    sta.b sprites_left
.L1:
    dec.b sprites_left
    beq .L3
    lda.w WMDATA
    sta.w sprite_table+2,y
    lda.w WMDATA
    sta.w sprite_table+3,y
    lda.w WMDATA
    clc
    adc.b sprite_offset_x
    sta.w sprite_table,y
    lda.w WMDATA
    clc
    adc.b sprite_offset_y
    sta.w sprite_table+1,y
    lda.w scene_over,x
    beq .L2
    lsr a
    lsr a
    sta.w scene_over,x
.L2:
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L1
    inx
    bra .L1
.L3:
    rep #$20
    stx.b sprite_bits_next
    sty.b sprite_list_next
    rtl

; @routine C3:0D5E SceneDrawLargeParts
; WHAT IT DOES: Puts a list of large sprites into the sprite table, moved by the same amount, and hides those
; that would come in again at the left.
; HOW: The same list as for the small ones. The column is a word here: a part at column 256 or more is put
; beside the screen; one below 0 gets its ninth bit set. The size bit is always set.
; WAITS: no.
; Entry: list where it lies in bank $7E; the place in both tables and the amounts to move by in work RAM.
; Exit: the place after the last sprite, also kept in work RAM.
    %at($C30D5E, $C30D9F)
SceneDrawLargeParts:
    sta.w WMADDL
    sep #$20
    ldy.b sprite_list_next
    ldx.b sprite_bits_next
    stz.w WMADDH
    lda.w WMDATA
    sta.b sprites_left
.L1:
    dec.b sprites_left
    beq .L3
    lda.w WMDATA
    sta.w sprite_table+2,y
    lda.w WMDATA
    sta.w sprite_table+3,y
    lda.w WMDATA
    rep #$21
    and.w #$00FF
    adc.b sprite_offset_x
    cmp.w #$0100
    bmi .L2
    lda.w #$9801
.L2:
    sta.w sprite_table,y
    asl a
    sep #$20
    lda.w scene_over,x
    ror a
    sec
    ror a
    sta.w scene_over,x
    lda.w WMDATA
    clc
    adc.b sprite_offset_y
    sta.w sprite_table+1,y
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L1
    inx
    bra .L1
.L3:
    rep #$20
    stx.b sprite_bits_next
    sty.b sprite_list_next
    rtl

; @routine C3:0DBC SceneDrawPart
; WHAT IT DOES: Puts one small sprite into the sprite table.
; HOW: Its four bytes in bank $7E are the tile, the attributes, the column and the line; the last two are
; moved by the amounts in work RAM. Its bits in the high table are shifted in as 0.
; WAITS: no.
; Entry: part where it is described. Exit: the place after it in the table, also kept in work RAM.
    %at($C30DBC, $C30DFD)
SceneDrawPart:
    php
    ldy.b sprite_list_next
    lda.l scene_over,x
    sta.w sprite_table+2,y
    sep #$20
    lda.l pad_buttons,x
    clc
    adc.b sprite_offset_x
    sta.w sprite_table,y
    lda.l pad_buttons+1,x
    clc
    adc.b sprite_offset_y
    sta.w sprite_table+1,y
    lda.b (sprite_bits_next)
    beq .L1
    lsr a
    lsr a
    sta.b (sprite_bits_next)
.L1:
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L2
    inc.b sprite_bits_next
.L2:
    sty.b sprite_list_next
    plp
    rtl

; @routine C3:0DF3 SceneDrawLargePart
; WHAT IT DOES: Puts one large sprite into the sprite table. Nothing found calls it.
; HOW: As for a small one, with the size bit set.
; WAITS: no.
; Entry: part where it is described. Exit: the place after it kept in work RAM.
    %at($C30DF3, $C30E34)
SceneDrawLargePart:
    php
    ldy.b sprite_list_next
    lda.l scene_over,x
    sta.w sprite_table+2,y
    sep #$20
    lda.l pad_buttons,x
    clc
    adc.b sprite_offset_x
    sta.w sprite_table,y
    lda.l pad_buttons+1,x
    clc
    adc.b sprite_offset_y
    sta.w sprite_table+1,y
    lda.b (sprite_bits_next)
    lsr a
    sec
    ror a
    sta.b (sprite_bits_next)
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L1
    inc.b sprite_bits_next
.L1:
    sty.b sprite_list_next
    plp
    rtl
