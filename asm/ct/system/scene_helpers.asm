; Small services for the scene program: a product, a search for a divisor, block moves out of the ROM, and
; the writer of its copy routine.

; @routine C3:094C SceneMultiplySigned
; WHAT IT DOES: Multiplies a signed word by a signed byte.
; HOW: Two products of the hardware on the numbers without their signs, added, then turned round if the signs
; differ. The product's third byte is not cleared before the sum, so what stood there is added to it: an
; original slip.
; WAITS: no.
; Entry: the word and the byte in work RAM. Exit: the product there, four bytes; the low byte of the first
; product.
    %at($C3094C, $C3098D)
SceneMultiplySigned:
    php
    sep #$20
    lda.b system_scene_scratch+1
    eor.b system_scene_scratch+2
    php
    lda.b system_scene_scratch+2
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    sta.w WRMPYA
    rep #$20
    lda.b system_scene_scratch
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sep #$20
    sta.w WRMPYB
    stz.b system_scene_scratch+7
    xba
    ldx.w RDMPYL
    sta.w WRMPYB
    stx.b system_scene_scratch+4
    rep #$21
    lda.w RDMPYL
    adc.b system_scene_scratch+5
    sta.b system_scene_scratch+5
    plp
    bpl .L3
    rep #$21
    lda.b system_scene_scratch+4
    eor.w #$FFFF
    adc.w #$0001
    sta.b system_scene_scratch+4
    lda.b system_scene_scratch+6
    eor.w #$FFFF
    adc.w #$0000
    sta.b system_scene_scratch+6
.L3:
    plp
    rtl

; @routine C3:099C SceneCopyFromRom
; WHAT IT DOES: Copies data of bank $FE to work RAM bank $7E.
; HOW: A block move.
; WAITS: no.
; Entry: count the bytes less one, from and to the places. Exit: the place after the last byte written.
    %at($C3099C, $C309DD)
SceneCopyFromRom:
    mvn $7E,$FE
    rtl

; @routine C3:09A0 SceneCopyFromRomToSecondBank
; WHAT IT DOES: Copies data of bank $FE to work RAM bank $7F.
; HOW: A block move.
; WAITS: no.
; Entry: count the bytes less one, from and to the places. Exit: the place after the last byte written.
    %at($C309A0, $C309E1)
SceneCopyFromRomToSecondBank:
    mvn $7F,$FE
    rtl

; @routine C3:09E9 SceneWriteCopyRoutine
; WHAT IT DOES: Writes the scene program's fastest routine: 1024 loads and stores in a row that put a drawn
; picture of 64 by 64 points into the order of sprite tiles.
; HOW: The instructions go out through the work RAM port. The addresses run over the eight rows of tiles in
; an order from a small table, the eight tiles of a row, the two pairs of planes and the eight lines of a
; tile. The stores use one byte each: before every 128th, instructions that move the direct page on to the
; next 256 bytes. A return ends it.
; WAITS: no.
; Entry: page_and_place the first store's page in the high byte and its place in the low; picture where the
; drawn picture lies; the port already at the place the routine goes to. Exit: nothing.
    %at($C309E9, $C30A2A)
SceneWriteCopyRoutine:
    rep #$20
    lda.w #$0000
    tcd
    stx.b system_scene_scratch+10
    sty.b system_scene_scratch+8
    tay
    sta.b system_scene_scratch
    sta.b system_scene_scratch+2
    sta.b system_scene_scratch+4
    sta.b system_scene_scratch+6
    sep #$20
    pha
    plb
.L1:
    rep #$20
    phx
    tyx
    lda.l copy_routine_rows,x
    sta.b system_scene_scratch
    plx
    sep #$20
    phy
    stz.b system_scene_scratch+2
    ldy.w #$0008
.L2:
    phy
    stz.b system_scene_scratch+4
    ldy.w #$0002
.L3:
    phy
    stz.b system_scene_scratch+6
    ldy.w #$0008
.L4:
    txa
    bne .L5
    lda.b #$A9
    sta.w WMDATA
    tdc
    sta.w WMDATA
    lda.b system_scene_scratch+11
    sta.w WMDATA
    inc.b system_scene_scratch+11
    lda.b #$5B
    sta.w WMDATA
.L5:
    lda.b #$AD
    sta.w WMDATA
    rep #$20
    lda.b system_scene_scratch
    clc
    adc.b system_scene_scratch+2
    clc
    adc.b system_scene_scratch+4
    clc
    adc.b system_scene_scratch+6
    clc
    adc.b system_scene_scratch+8
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b #$85
    sta.w WMDATA
    txa
    sta.w WMDATA
    inx
    inx
    lda.b system_scene_scratch+6
    clc
    adc.b #$20
    sta.b system_scene_scratch+6
    dey
    bne .L4
    ply
    inc.b system_scene_scratch+4
    inc.b system_scene_scratch+4
    dey
    bne .L3
    ply
    lda.b system_scene_scratch+2
    clc
    adc.b #$04
    sta.b system_scene_scratch+2
    dey
    bne .L2
    ply
    iny
    iny
    cpy.w #$0010
    beq .L6
    jmp.w .L1
.L6:
    lda.b #$60
    sta.w WMDATA
    rtl

; @routine C3:0E29 SceneFindDivisor
; WHAT IT DOES: Finds the first divisor that makes a quotient small enough: on which line of the race's road
; a distance lies.
; HOW: Tries one divisor after the other. Each quotient read is that of the divisor before, whose division
; has ended meanwhile, so the result is one past the one that was found.
; WAITS: no.
; Entry: divisor the one before the first to try, its division under way; the limit in work RAM. Exit: the
; last divisor given out, carry clear.
    %at($C30E29, $C30E6A)
SceneFindDivisor:
    nop
    nop
    inx
    lda.b RDDIVL
    stx.b WRDIVB
    cmp.w system_scene_scratch+4
    bcs SceneFindDivisor
    rtl
