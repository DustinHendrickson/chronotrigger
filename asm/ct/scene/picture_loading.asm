; Getting the scenes' pictures and tables out of the ROM and into shape in work RAM.

; @routine 7E:350E SceneSpreadPoints
; WHAT IT DOES: Turns a picture of 16 colours, two points a byte, into one of a byte a point.
; HOW: Pulls the packed bytes from the stack, which it has set to them, and writes both halves of each
; through the work RAM port, the lower one first. The stack's own place is kept meanwhile.
; WAITS: no.
; Entry: count the bytes. Exit: nothing.
    %ram_at($7E350E, $7E350E)
SceneSpreadPoints:
    sep #$20
    phd
    pea.w $2100
    pld
    tsx
    stx.w scene_scratch+14
    ldx.w #$0BFF
    txs
    ldx.w #$0200
    stx.b WMADDL
    lda.b #$7F
    sta.b WMADDH
.L1:
    pla
    tax
    and.b #$0F
    sta.b WMDATA
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b WMDATA
    dey
    bne .L1
    ldx.w scene_scratch+14
    txs
    pld
    rts

; @routine 7E:353C SceneSendPointsSpread
; WHAT IT DOES: Sends a picture of 16 colours, two points a byte, to video memory as a byte a point.
; HOW: Reads it through the work RAM port and writes both halves of each byte to the high port of video
; memory, the lower one first.
; WAITS: no; the light must be off.
; Entry: count the bytes; the place in video memory is set. Exit: nothing.
    %ram_at($7E353C, $7E353C)
SceneSendPointsSpread:
    sep #$20
    phd
    pea.w $2100
    pld
    ldx.w #$0200
    stx.b WMADDL
    lda.b #$7F
    sta.b WMADDH
.L1:
    lda.b WMDATA
    tax
    and.b #$0F
    sta.b VMDATAH
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b VMDATAH
    dey
    bne .L1
    pld
    rts

; @routine 7E:3691 SceneUnpack
; WHAT IT DOES: Unpacks one of the scenes' pieces of packed data.
; HOW: Takes its 24-bit address from the table at the start of bank $FE and calls the unpacker.
; WAITS: no.
; Entry: piece its place in the table, 3 for each; where it goes in work RAM. Exit: its length in work RAM.
    %ram_at($7E3691, $7E3691)
SceneUnpack:
    php
    rep #$20
    lda.l scene_data_table,x
    sta.l bank0(unpack_source)
    lda.l scene_data_table+1,x
    sta.l bank0(unpack_source)+1
    jsl SystemUnpackData
    plp
    rts

; @routine 7E:36AA SceneCopyPiece
; WHAT IT DOES: Copies one of the scenes' pieces of data that are not packed to work RAM.
; HOW: Its address in bank $FE comes from the same table as the packed ones. The bank that is set for the
; unpacker says which of the two banks of work RAM it goes to.
; WAITS: no.
; Entry: piece its place in the table, 3 for each; to where it goes; page the caller's page, on which its
; length stands. Exit: the place after it.
    %ram_at($7E36AA, $7E36AA)
SceneCopyPiece:
    php
    phb
    rep #$20
    lda.l scene_data_table,x
    tax
    lda.w unpack_target_high+1
    lsr a
    bcc .L1
    lda.b scene_scratch
    dec a
    jsl SceneCopyFromRomToSecondBank
    bra .L2
.L1:
    lda.b scene_scratch
    dec a
    jsl SceneCopyFromRom
.L2:
    plb
    plp
    rts

; @routine 7E:37A6 SceneDoubleTiles
; WHAT IT DOES: Writes each of the first 64 tiles of an unpacked picture twice in a row.
; HOW: Two block moves of 64 bytes for each, from the same place.
; WAITS: no.
; Entry: page the caller's page, on which the count stands. Exit: nothing.
    %ram_at($7E37A6, $7E37A6)
SceneDoubleTiles:
    phb
    rep #$20
    lda.w #$0040
    sta.b scene_scratch
    ldy.w #$2200
    ldx.w #$0200
.L1:
    phx
    lda.w #$003F
    mvn $7F,$7F
    plx
    lda.w #$003F
    mvn $7F,$7F
    dec.b scene_scratch
    bne .L1
    sep #$20
    plb
    rtl

; @routine 7E:37CA SceneSpaceTiles
; WHAT IT DOES: Writes the first 64 tiles of an unpacked picture with an empty one after each.
; HOW: A block move of 64 bytes, then a word of 0 that a second block move carries on over 64 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E37CA, $7E37CA)
SceneSpaceTiles:
    phb
    rep #$20
    lda.w #$0040
    sta.b scene_scratch
    ldy.w #$2200
    ldx.w #$0200
.L1:
    lda.w #$003F
    mvn $7F,$7F
    phx
    tyx
    iny
    stz.w second_bank_start,x
    lda.w #$003E
    mvn $7F,$7F
    plx
    dec.b scene_scratch
    bne .L1
    sep #$20
    plb
    rtl

; @routine 7E:38AF SceneCopyColours
; WHAT IT DOES: Makes the colours just unpacked those that are shown.
; HOW: Copies 256 colours to the place the vertical blank sends them from.
; WAITS: no.
; Entry: nothing. Exit: 0 and the place after the copy.
    %ram_at($7E38AF, $7E38AF)
SceneCopyColours:
    rep #$20
    phb
    ldx.w #$2000
    ldy.w #$2200
    lda.w #$01FF
    mvn $7E,$7E
    inc a
    plb
    sep #$20
    rts
