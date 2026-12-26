; The figures of the whirl scene: which way one lies from the middle, and the pictures they are drawn with.

; @routine 7E:5872 SceneFigureAngle
; WHAT IT DOES: Finds the direction in which a figure of the whirl scene lies from the screen's middle, 1024
; for a full turn.
; HOW: The quotient of down over across is looked up in a table of tangents, and the two signs pick the
; quarter. The divisor is one less than the distance across; for a distance of 0 or 1 the figure lies
; straight up or down.
; WAITS: only as long as the divider needs.
; Entry: across and down, both signed. Exit: the direction.
    %ram_at($7E5872, $7E5872)
SceneFigureAngle:
    rep #$20
    stz.b scene_scratch
    txa
    bpl .L1
    eor.w #$FFFF
    inc a
    tax
    inc.b scene_scratch
.L1:
    stz.b scene_scratch+2
    tya
    bpl .L2
    eor.w #$FFFF
    inc a
    tay
    inc.b scene_scratch+2
.L2:
    tya
    and.w #$00FF
    xba
    sta.w WRDIVL
    txa
    dec a
    bmi .L3
    bne .L5
.L3:
    lda.b scene_scratch+2
    bne .L4
    lda.w #$0300
    rts
.L4:
    lda.w #$0100
    rts
.L5:
    sep #$20
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    rep #$20
    ldy.w #$0002
    lda.w RDDIVL
    phb
    phk
    plb
.L6:
    cmp.w tangent_table,y
    bcc .L7
    iny
    iny
    cpy.w #$0080
    bne .L6
.L7:
    plb
    dey
    dey
    lda.b scene_scratch
    eor.b scene_scratch+2
    beq .L9
    tya
    asl a
    ldx.b scene_scratch+2
    bne .L8
    sec
    sbc.w #$0400
    eor.w #$FFFF
    inc a
    rts
.L8:
    sec
    sbc.w #$0200
    eor.w #$FFFF
    inc a
    rts
.L9:
    lda.b scene_scratch
    and.b scene_scratch+2
    bne .L10
    tya
    asl a
    clc
    adc.w #$0200
    rts
.L10:
    tya
    asl a
    rts

; @routine 7E:6E42 SceneFigureBuildPicture
; WHAT IT DOES: Builds the picture of a figure's pose, 16 tiles, in work RAM.
; HOW: Two tables of long addresses, one for the lists of tiles and one for the tiles themselves, are looked
; up by the character. The tiles' address and bank are written into the copying routine's instructions, which
; then runs 16 times.
; WAITS: no.
; Entry: pose how far into the character's lists the pose's own begins, character three times its number,
; target where the tiles go. Exit: nothing.
    %ram_at($7E6E42, $7E6DD2)
SceneFigureBuildPicture:
    clc
    adc.l figure_layouts_table,x
    sta.b figure_list_pointer
    lda.l figure_tiles_table,x
    sta.l figure_tiles_plain
    sta.l figure_tiles_turned
    sep #$20
    lda.l figure_layouts_table+2,x
    sta.b figure_list_pointer_bank
    lda.l figure_tiles_table+2,x
    sta.l figure_tiles_plain_bank
    sta.l figure_tiles_turned_bank
    stz.w WMADDH
    rep #$20
    sty.w WMADDL
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile
    jsr.w SceneFigureCopyTile

; @routine 7E:6E9E SceneFigureCopyTile
; WHAT IT DOES: Copies the next tile of a figure's picture to work RAM, turned left to right if the list says
; so.
; HOW: The list's word is the tile's number, with bit 14 for the turn. A plain tile is one block move; a
; turned one has every byte looked up in a table of mirrored bytes. A bit shifted out of the number is
; carried into the address.
; WAITS: no.
; Entry: target where the tile goes. Exit: the place after it.
    %ram_at($7E6E9E, $7E6E2E)
SceneFigureCopyTile:
    lda.b [figure_list_pointer]
    inc.b figure_list_pointer
    inc.b figure_list_pointer
    asl a
    asl a
    bcs .L1
    asl a
    asl a
    asl a
    adc.w #$0000
    tax
    lda.w #$001F
    mvn $00,$00
    rts
.L1:
    asl a
    asl a
    asl a
    adc.w #$0000
    sty.w WMADDL
    sty.b scene_scratch
    tay
    pea.w $0000
    plb
    lda.w #$2100
    tcd
    xba
    sep #$20
    lda.w by_address,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+1,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+2,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+3,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+4,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+5,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+6,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+7,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+8,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+9,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+10,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+11,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+12,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+13,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+14,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+15,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+16,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+17,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+18,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+19,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+20,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+21,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+22,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+23,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+24,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+25,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+26,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+27,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+28,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+29,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+30,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    lda.w by_address+31,y
    tax
    lda.l mirrored_bytes,x
    sta.b WMDATA
    plb
    rep #$21
    lda.w #$0000
    tcd
    lda.b scene_scratch
    adc.w #$0020
    sta.w WMADDL
    tay
    rts
