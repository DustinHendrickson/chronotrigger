; The two tile maps of the field's text window, made in a work area before they go to video memory: the
; frame, and the lettering that lies over it.

; @routine C0:29F7 FieldMakeWindowFrame
; WHAT IT DOES: Makes the tile map of the text window's frame and background, ten lines of 32 squares.
; HOW: Written through the work RAM port. A top line, twice two pairs of inside lines, and a bottom line.
; The background's pattern is two by two tiles and comes in two sets, $300 tiles apart; the sets change
; places like a chessboard.
; WAITS: no.
; Entry: nothing. Exit: the map lies at $7E:F000.
    %at($C029F7, $C029F7)
FieldMakeWindowFrame:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$F000
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    lda.b #$F0
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$000F
.L1:
    lda.b #$F1
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F2
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    dex
    bne .L1
    lda.b #$F3
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldy.w #$0002
.L2:
    lda.b #$F4
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$0007
.L3:
    lda.b #$FC
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FC
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    dex
    bne .L3
    lda.b #$FC
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F5
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F6
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$0007
.L4:
    lda.b #$FE
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FE
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    dex
    bne .L4
    lda.b #$FE
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F7
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F4
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$0007
.L5:
    lda.b #$FC
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FC
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    dex
    bne .L5
    lda.b #$FC
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FD
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$F5
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$F6
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$0007
.L6:
    lda.b #$FE
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FE
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    dex
    bne .L6
    lda.b #$FE
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$FF
    sta.b WMDATA
    lda.b #$23
    sta.b WMDATA
    lda.b #$F7
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    dey
    beq .L7
    brl .L2
.L7:
    lda.b #$F8
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    ldx.w #$000F
.L8:
    lda.b #$F9
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    lda.b #$FA
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    dex
    bne .L8
    lda.b #$FB
    sta.b WMDATA
    lda.b #$20
    sta.b WMDATA
    pld
    rtl

; @routine C0:2B78 FieldMakeLetterMap
; WHAT IT DOES: Makes the tile map in which the letters of the text window appear, eight lines of 32
; squares.
; HOW: Every square has a tile of its own, so that letters can be drawn anywhere in them. The first line
; has the tiles $00 to $0F and $20 to $2F, the second $10 to $1F and $30 to $3F, and so on: under each tile
; lies the one that is 16 further.
; WAITS: no.
; Entry: nothing. Exit: the map lies at $7E:F000.
    %at($C02B78, $C02B78)
FieldMakeLetterMap:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$F000
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    sep #$10
    ldy.b #$29
    lda.b #$0F
    sta.w field_scratch_word
    lda.b #$00
    jsr.w FieldPutTileRun
    lda.b #$2F
    sta.w field_scratch_word
    lda.b #$20
    jsr.w FieldPutTileRun
    lda.b #$1F
    sta.w field_scratch_word
    lda.b #$10
    jsr.w FieldPutTileRun
    lda.b #$3F
    sta.w field_scratch_word
    lda.b #$30
    jsr.w FieldPutTileRun
    lda.b #$4F
    sta.w field_scratch_word
    lda.b #$40
    jsr.w FieldPutTileRun
    lda.b #$6F
    sta.w field_scratch_word
    lda.b #$60
    jsr.w FieldPutTileRun
    lda.b #$5F
    sta.w field_scratch_word
    lda.b #$50
    jsr.w FieldPutTileRun
    lda.b #$7F
    sta.w field_scratch_word
    lda.b #$70
    jsr.w FieldPutTileRun
    lda.b #$8F
    sta.w field_scratch_word
    lda.b #$80
    jsr.w FieldPutTileRun
    lda.b #$AF
    sta.w field_scratch_word
    lda.b #$A0
    jsr.w FieldPutTileRun
    lda.b #$9F
    sta.w field_scratch_word
    lda.b #$90
    jsr.w FieldPutTileRun
    lda.b #$BF
    sta.w field_scratch_word
    lda.b #$B0
    jsr.w FieldPutTileRun
    lda.b #$CF
    sta.w field_scratch_word
    lda.b #$C0
    jsr.w FieldPutTileRun
    lda.b #$EF
    sta.w field_scratch_word
    lda.b #$E0
    jsr.w FieldPutTileRun
    lda.b #$DF
    sta.w field_scratch_word
    lda.b #$D0
    jsr.w FieldPutTileRun
    lda.b #$FF
    sta.w field_scratch_word
    lda.b #$F0
    jsr.w FieldPutTileRun
    rep #$10
    pld
    rtl

; @routine C0:2C32 FieldPutTileRun
; WHAT IT DOES: Writes tiles with rising numbers into a tile map, all drawn the same way.
; HOW: Through the work RAM port, up to and with the last number; the last is written after the loop.
; WAITS: no.
; Entry: a = the first tile, y = how they are drawn; the last tile in the scratch byte.
; Exit: nothing.
    %at($C02C32, $C02C32)
FieldPutTileRun:
    sta.b WMDATA
    sty.b WMDATA
    inc a
    cmp.w field_scratch_word
    bne FieldPutTileRun
    sta.b WMDATA
    sty.b WMDATA
    rts
