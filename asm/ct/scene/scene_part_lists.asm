; Numbers drawn as sprites, and lists of sprites that may lie partly beyond the screen's rims.

; @routine 7E:39F5 SceneDrawNumber
; WHAT IT DOES: Draws a number of up to five digits as sprites.
; HOW: Counts ten thousands, thousands and hundreds off and leaves the last two digits to the divider. The
; digits go into a list of sprites in the program, which runs from the last digit to the first; its count is
; made smaller by the zeros in front, so that those are not drawn.
; WAITS: no.
; Entry: the number in work RAM, with the place to draw it at. Exit: the next free place in the sprite table.
    %ram_at($7E39F5, $7E39F5)
SceneDrawNumber:
    lda.b scene_scratch
    sep #$10
    pea.w $007E
    plb
    ldy.b #$1F
.L1:
    sec
    sbc.w #$2710
    iny
    bcs .L1
    adc.w #$2710
    sty.w digit_sprites+17
    ldy.b #$1F
.L2:
    sec
    sbc.w #$03E8
    iny
    bcs .L2
    adc.w #$03E8
    sty.w digit_sprites+13
    ldy.b #$1F
.L3:
    sec
    sbc.w #$0064
    iny
    bcs .L3
    adc.w #$0064
    sty.w digit_sprites+9
    sta.l WRDIVL
    lda.w #$000A
    sta.l WRDIVB
    sep #$20
    ldy.w digit_sprites+17
    ldx.b #$06
    nop
    lda.b #$20
    clc
    adc.l RDDIVL
    sta.w digit_sprites+5
    lda.l RDMPYL
    clc
    adc.b #$20
    sta.w digit_sprites+1
    tya
    cmp.b #$20
    bne .L4
    dex
    lda.w digit_sprites+13
    cmp.b #$20
    bne .L4
    dex
    lda.w digit_sprites+9
    cmp.b #$20
    bne .L4
    dex
    lda.w digit_sprites+5
    cmp.b #$20
    bne .L4
    dex
.L4:
    stx.w digit_sprites
    plb
    rep #$30
    lda.w #$3A7D
    jsl SceneDrawParts
    rts

; @routine 7E:3A92 ScenePartsDone
; WHAT IT DOES: The end of the routine below: keeps the next free place in the sprite table.
; HOW: One store.
; WAITS: no.
; Entry: sprite the place. Exit: nothing.
    %ram_at($7E3A92, $7E3A92)
ScenePartsDone:
    rep #$20
    sty.b sprite_list_next
    rtl

; @routine 7E:3A97 SceneDrawPartsClipped
; WHAT IT DOES: Puts a list of sprites into the sprite table around a point that may lie beyond the screen's
; rims.
; HOW: Read through the work RAM port, the list is a count (parts and one more) and for each part tile,
; attributes and the distances across and down from the point, with sign. A part at column 256 or more, or
; above or below the screen, is put on line 224, where it is not seen; one to the left of column 0 gets its
; ninth bit set. The line is read as a word, so the register behind the port is read with it.
; WAITS: no.
; Entry: list where it lies in bank $7E; carry the last one; the point and the places in both tables in work
; RAM. Exit: the last thing worked with, the next free place in the table, and the last carry.
    %ram_at($7E3A97, $7E3A97)
SceneDrawPartsClipped:
    sta.w WMADDL
    ldy.b sprite_list_next
    lda.w #$007E
    sep #$20
    sta.w WMADDH
    lda.w WMDATA
    sta.b sprites_left
.L1:
    dec.b sprites_left
    beq ScenePartsDone
    lda.w WMDATA
    sta.w sprite_table+2,y
    lda.w WMDATA
    sta.b part_attributes
    and.b #$EF
    sta.w sprite_table+3,y
    lda.w WMDATA
    rep #$20
    ora.w #$FF00
    bit.w #$0080
    bne .L2
    and.w #$00FF
.L2:
    clc
    adc.b sprite_offset_x
    bmi .L4
    cmp.w #$0100
    bpl .L12
    sep #$20
    sta.w sprite_table,y
    lda.b part_attributes
    bit.b #$10
    beq .L3
    lda.b (sprite_bits_next)
    lsr a
    sec
    ror a
    bra .L6
.L3:
    lda.b (sprite_bits_next)
    lsr a
    lsr a
    bra .L6
.L4:
    sep #$20
    sta.w sprite_table,y
    lda.b part_attributes
    bit.b #$10
    beq .L5
    lda.b (sprite_bits_next)
    sec
    ror a
    sec
    ror a
    bra .L6
.L5:
    lda.b (sprite_bits_next)
    sec
    ror a
    lsr a
.L6:
    sta.b (sprite_bits_next)
    rep #$20
    lda.w WMDATA
    ora.w #$FF00
    bit.w #$0080
    bne .L7
    and.w #$00FF
.L7:
    clc
    adc.b sprite_offset_y
    bmi .L8
    cmp.w #$00E0
    bmi .L9
.L8:
    lda.w #$00E0
.L9:
    sep #$20
.L10:
    sta.w sprite_table+1,y
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L11
    inc.b sprite_bits_next
.L11:
    jmp.w .L1
.L12:
    sep #$20
    lda.b (sprite_bits_next)
    lsr a
    lsr a
    sta.b (sprite_bits_next)
    lda.w WMDATA
    lda.b #$E0
    bra .L10
