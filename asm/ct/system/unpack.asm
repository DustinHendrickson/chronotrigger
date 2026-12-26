; The unpacker: every packed picture, map, table and program of the game goes through it.

; @routine C3:0557 SystemUnpackData
; WHAT IT DOES: Unpacks one piece of the game's packed data into work RAM.
; HOW: The data begins with the offset of its closing byte, whose top bits choose between two shapes of run.
; Then come groups of eight pieces, each led by a byte of flags, lowest bit first: a clear bit is a plain
; byte, a set one a run copied from what is already unpacked, two bytes with its distance and its length less
; three. A flag byte of 0 is eight plain bytes. At the closing byte, a count other than 0 says that one more,
; shorter group follows, and the next word where that one ends; a count of 0 is the end. Plain bytes go
; through the work RAM port and runs as a block move, after which the port is set again. The original has the
; loop four times, for the two banks and the two shapes of run.
; WAITS: no.
; Entry: the data's 24-bit address, the address it is to go to and its bank (0 for $7E, 1 for $7F) in work
; RAM. Exit: the length unpacked in work RAM; the registers are kept.
    %at($C30557, $C30598)
SystemUnpackData:
    phb
    phd
    php
    rep #$30
    pha
    phx
    phy
    lda.w #$0300
    tcd
    lda.b unpack_source
    inc a
    inc a
    tax
    clc
    adc.b [unpack_source]
    sta.b unpack_part_end
    lda.b unpack_target
    sta.l WMADDL
    tay
    sep #$20
    stz.b unpack_run_length+1
    lda.b unpack_source_bank
    pha
    plb
    lda.b (unpack_part_end)
    and.b #$C0
    bne .L1
    lda.b unpack_target_bank
    sta.l WMADDH
    lsr a
    bcc .L4
    jmp.w .L11
.L1:
    lda.b unpack_target_bank
    sta.l WMADDH
    lsr a
    bcc .L2
    jmp.w .L25
.L2:
    jmp.w .L18
.L3:
    lda.w by_address+1,x
    sta.l WMDATA
    lda.w by_address+2,x
    sta.l WMDATA
    lda.w by_address+3,x
    sta.l WMDATA
    lda.w by_address+4,x
    sta.l WMDATA
    lda.w by_address+5,x
    sta.l WMDATA
    lda.w by_address+6,x
    sta.l WMDATA
    lda.w by_address+7,x
    sta.l WMDATA
    lda.w frame_count,x
    sta.l WMDATA
    rep #$21
    txa
    adc.w #$0009
    tax
    tya
    adc.w #$0008
    tay
    sep #$20
    bra .L5
.L4:
    lda.b #$08
    sta.b unpack_pieces_left
.L5:
    cpx.b unpack_part_end
    beq .L8
    lda.w by_address,x
    beq .L3
    inx
    lsr a
    sta.b unpack_flags
    bcs .L7
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
.L6:
    dec.b unpack_pieces_left
    beq .L4
    lsr.b unpack_flags
    bcs .L7
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
    bra .L6
.L7:
    lda.w by_address+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    inc a
    sta.b unpack_run_length
    rep #$20
    lda.w by_address,x
    and.w #$0FFF
    sta.b unpack_run_back
    tya
    sec
    sbc.b unpack_run_back
    stx.b unpack_run_back
    tax
    lda.b unpack_run_length
    phb
    mvn $7E,$7E
    plb
    tya
    sta.l WMADDL
    sep #$20
    ldx.b unpack_run_back
    inx
    inx
    bra .L6
.L8:
    lda.w by_address,x
    and.b #$3F
    beq .L9
    sta.b unpack_pieces_left
    rep #$21
    lda.w by_address+1,x
    adc.b unpack_source
    sta.b unpack_part_end
    inx
    inx
    inx
    sep #$20
    bra .L5
.L9:
    jmp.w .L30
.L10:
    lda.w by_address+1,x
    sta.l WMDATA
    lda.w by_address+2,x
    sta.l WMDATA
    lda.w by_address+3,x
    sta.l WMDATA
    lda.w by_address+4,x
    sta.l WMDATA
    lda.w by_address+5,x
    sta.l WMDATA
    lda.w by_address+6,x
    sta.l WMDATA
    lda.w by_address+7,x
    sta.l WMDATA
    lda.w frame_count,x
    sta.l WMDATA
    rep #$21
    txa
    adc.w #$0009
    tax
    tya
    adc.w #$0008
    tay
    sep #$20
    bra .L12
.L11:
    lda.b #$08
    sta.b unpack_pieces_left
.L12:
    cpx.b unpack_part_end
    beq .L15
    lda.w by_address,x
    beq .L10
    inx
    lsr a
    sta.b unpack_flags
    bcs .L14
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
.L13:
    dec.b unpack_pieces_left
    beq .L11
    lsr.b unpack_flags
    bcs .L14
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
    bra .L13
.L14:
    lda.w by_address+1,x
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    inc a
    sta.b unpack_run_length
    rep #$20
    lda.w by_address,x
    and.w #$0FFF
    sta.b unpack_run_back
    tya
    sec
    sbc.b unpack_run_back
    stx.b unpack_run_back
    tax
    lda.b unpack_run_length
    phb
    mvn $7F,$7F
    plb
    tya
    sta.l WMADDL
    sep #$20
    ldx.b unpack_run_back
    inx
    inx
    bra .L13
.L15:
    lda.w by_address,x
    and.b #$3F
    beq .L16
    sta.b unpack_pieces_left
    rep #$21
    lda.w by_address+1,x
    adc.b unpack_source
    sta.b unpack_part_end
    inx
    inx
    inx
    sep #$20
    bra .L12
.L16:
    jmp.w .L30
.L17:
    lda.w by_address+1,x
    sta.l WMDATA
    lda.w by_address+2,x
    sta.l WMDATA
    lda.w by_address+3,x
    sta.l WMDATA
    lda.w by_address+4,x
    sta.l WMDATA
    lda.w by_address+5,x
    sta.l WMDATA
    lda.w by_address+6,x
    sta.l WMDATA
    lda.w by_address+7,x
    sta.l WMDATA
    lda.w frame_count,x
    sta.l WMDATA
    rep #$21
    txa
    adc.w #$0009
    tax
    tya
    adc.w #$0008
    tay
    sep #$20
    bra .L19
.L18:
    lda.b #$08
    sta.b unpack_pieces_left
.L19:
    cpx.b unpack_part_end
    beq .L22
    lda.w by_address,x
    beq .L17
    inx
    lsr a
    sta.b unpack_flags
    bcs .L21
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
.L20:
    dec.b unpack_pieces_left
    beq .L18
    lsr.b unpack_flags
    bcs .L21
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
    bra .L20
.L21:
    lda.w by_address+1,x
    lsr a
    lsr a
    lsr a
    inc a
    inc a
    sta.b unpack_run_length
    rep #$20
    lda.w by_address,x
    and.w #$07FF
    sta.b unpack_run_back
    tya
    sec
    sbc.b unpack_run_back
    stx.b unpack_run_back
    tax
    lda.b unpack_run_length
    phb
    mvn $7E,$7E
    plb
    tya
    sta.l WMADDL
    sep #$20
    ldx.b unpack_run_back
    inx
    inx
    bra .L20
.L22:
    lda.w by_address,x
    and.b #$3F
    beq .L23
    sta.b unpack_pieces_left
    rep #$21
    lda.w by_address+1,x
    adc.b unpack_source
    sta.b unpack_part_end
    inx
    inx
    inx
    sep #$20
    bra .L19
.L23:
    jmp.w .L30
.L24:
    lda.w by_address+1,x
    sta.l WMDATA
    lda.w by_address+2,x
    sta.l WMDATA
    lda.w by_address+3,x
    sta.l WMDATA
    lda.w by_address+4,x
    sta.l WMDATA
    lda.w by_address+5,x
    sta.l WMDATA
    lda.w by_address+6,x
    sta.l WMDATA
    lda.w by_address+7,x
    sta.l WMDATA
    lda.w frame_count,x
    sta.l WMDATA
    rep #$21
    txa
    adc.w #$0009
    tax
    tya
    adc.w #$0008
    tay
    sep #$20
    bra .L26
.L25:
    lda.b #$08
    sta.b unpack_pieces_left
.L26:
    cpx.b unpack_part_end
    beq .L29
    lda.w by_address,x
    beq .L24
    inx
    lsr a
    sta.b unpack_flags
    bcs .L28
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
.L27:
    dec.b unpack_pieces_left
    beq .L25
    lsr.b unpack_flags
    bcs .L28
    lda.w by_address,x
    sta.l WMDATA
    iny
    inx
    bra .L27
.L28:
    lda.w by_address+1,x
    lsr a
    lsr a
    lsr a
    inc a
    inc a
    sta.b unpack_run_length
    rep #$20
    lda.w by_address,x
    and.w #$07FF
    sta.b unpack_run_back
    tya
    sec
    sbc.b unpack_run_back
    stx.b unpack_run_back
    tax
    lda.b unpack_run_length
    phb
    mvn $7F,$7F
    plb
    tya
    sta.l WMADDL
    sep #$20
    ldx.b unpack_run_back
    inx
    inx
    bra .L27
.L29:
    lda.w by_address,x
    and.b #$3F
    beq .L30
    sta.b unpack_pieces_left
    rep #$21
    lda.w by_address+1,x
    adc.b unpack_source
    sta.b unpack_part_end
    inx
    inx
    inx
    sep #$20
    bra .L26
.L30:
    rep #$20
    tya
    sec
    sbc.b unpack_target
    sta.b unpacked_size
    ply
    plx
    pla
    plp
    pld
    plb
    rtl
