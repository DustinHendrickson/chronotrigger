; The moving tiles of a map. A map has up to twelve such places in video memory. Each goes
; through eight pictures of four tiles, and each picture has its own time to stand.

; @routine FD:DE98 FieldLoadTileAnimations
; WHAT IT DOES: Gets the moving tiles of the map that was just entered ready.
; HOW: The map's record names its set of tiles, and the set a script: for each of twelve slots a byte with
; the number of pictures (2, 4 or 8) or $80 for none, the place in video memory, the speeds and the
; addresses of the pictures. Two or four pictures are repeated so that every slot has a list of eight. The
; lists go through the port of work RAM one behind the other. An empty slot sends nothing, so slots after
; it would find their lists one place too low.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDDE98, $FDDE98)
FieldLoadTileAnimations:
    php
    phd
    phb
    lda.b #$00
    pha
    plb
    rep #$10
    sep #$20
    ldx.w #$0500
    phx
    pld
    lda.b #$00
    xba
    ldx.w place_record_offset
    lda.l place_tile_set_number,x
    and.b #$3F
    asl a
    tax
    rep #$20
    lda.l moving_tile_script_offsets,x
    tax
    lda.w #$0400
    sta.w WMADDL
    lda.w #$000C
    sta.b effect_pointer
    sep #$20
    lda.b #$7F
    sta.w WMADDH
    ldy.w #$0000
.L1:
    lda.l moving_tile_scripts,x
    inx
    cmp.b #$80
    bne .L2
    lda.b #$80
    sta.w tile_slot_place+1,y
    jmp.w .L13
.L2:
    sta.w tile_slot_clock,y
    lda.l moving_tile_scripts,x
    sta.w tile_slot_place,y
    inx
    lda.l moving_tile_scripts,x
    sta.w tile_slot_place+1,y
    inx
    lda.b #$7F
    sta.w tile_slot_bank,y
    lda.w tile_slot_clock,y
    cmp.b #$02
    bne .L5
    lda.b #$00
    sta.w tile_slot_clock,y
    sta.w tile_slot_clock+1,y
    lda.b #$04
    sta.b effect_scratch_end
.L3:
    rep #$20
    lda.l moving_tile_scripts,x
    and.w #$00FF
    asl a
    asl a
    xba
    sta.w WMDATA-1
    xba
    sta.w WMDATA-1
    lda.l moving_tile_scripts+1,x
    and.w #$00FF
    asl a
    asl a
    xba
    sta.w WMDATA-1
    xba
    sta.w WMDATA-1
    sep #$20
    dec.b effect_scratch_end
    bne .L3
    inx
    inx
    lda.b #$04
    sta.b effect_scratch_end
.L4:
    lda.l moving_tile_scripts,x
    sta.w WMDATA
    lda.l moving_tile_scripts+1,x
    sta.w WMDATA
    lda.l moving_tile_scripts+2,x
    sta.w WMDATA
    lda.l moving_tile_scripts+3,x
    sta.w WMDATA
    dec.b effect_scratch_end
    bne .L4
    inx
    inx
    inx
    inx
    jmp.w .L13
.L5:
    cmp.b #$04
    bne .L10
    lda.b #$00
    sta.w tile_slot_clock,y
    sta.w tile_slot_clock+1,y
    lda.b #$08
    sta.b effect_scratch_end
.L6:
    phx
.L7:
    rep #$20
    lda.l moving_tile_scripts,x
    inx
    and.w #$00FF
    asl a
    asl a
    xba
    sta.w WMDATA-1
    xba
    sta.w WMDATA-1
    sep #$20
    dec.b effect_scratch_end
    lda.b effect_scratch_end
    and.b #$03
    bne .L7
    plx
    lda.b effect_scratch_end
    bne .L6
    inx
    inx
    inx
    inx
    lda.b #$08
    sta.b effect_scratch_end
.L8:
    phx
.L9:
    lda.l moving_tile_scripts,x
    sta.w WMDATA
    inx
    lda.l moving_tile_scripts,x
    sta.w WMDATA
    inx
    dec.b effect_scratch_end
    lda.b effect_scratch_end
    and.b #$03
    bne .L9
    plx
    lda.b effect_scratch_end
    bne .L8
    rep #$21
    txa
    adc.w #$0008
    tax
    lda.w #$0000
    sep #$20
    jmp.w .L13
.L10:
    lda.b #$00
    sta.w tile_slot_clock,y
    sta.w tile_slot_clock+1,y
    lda.b #$08
    sta.b effect_scratch_end
.L11:
    rep #$20
    lda.l moving_tile_scripts,x
    and.w #$00FF
    asl a
    asl a
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    inx
    dec.b effect_scratch_end
    bne .L11
    lda.b #$08
    sta.b effect_scratch_end
.L12:
    lda.l moving_tile_scripts,x
    sta.w WMDATA
    lda.l moving_tile_scripts+1,x
    sta.w WMDATA
    inx
    inx
    dec.b effect_scratch_end
    bne .L12
.L13:
    rep #$21
    tya
    adc.w #$0005
    tay
    lda.w #$0000
    sep #$20
    dec.b effect_pointer
    beq .L14
    jmp.w .L1
.L14:
    plb
    pld
    plp
    rtl

; @routine FD:E022 FieldMoveTiles
; WHAT IT DOES: Copies the present picture of the map's moving tiles into video memory.
; HOW: Called while the picture is dark; half of the twelve slots in one frame, the other half in the next.
; Bits 9 to 11 of a slot's clock are the step; the clock goes on by the speed of the step. Channel 7 copies
; 128 bytes, four tiles. A slot whose place in video memory has the top bit set is not used.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDE022, $FDE022)
FieldMoveTiles:
    php
    phd
    phb
    lda.b #$00
    pha
    plb
    lda.b #$80
    sta.w VMAIN
    lda.b #$41
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0500
    phx
    pld
    inc.b moving_tiles_turn
    sep #$10
    ldy.b #$80
    lda.b moving_tiles_turn
    lsr a
    bcc .L1
    jmp.w .L8
.L1:
    rep #$21
    lda.b tile_slot_place
    bmi .L2
    sta.w VMADDL
    lda.b tile_slot_clock
    and.w #$0E00
    xba
    tax
    lda.b tile_slot_clock
    clc
    adc.l tile_slot_speeds,x
    sta.b tile_slot_clock
    lda.l tile_slot_pictures,x
    sta.w A1T7L
    ldx.b tile_slot_bank
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L2:
    lda.b tile_slots_rest+2
    bmi .L3
    sta.w VMADDL
    lda.b tile_slots_rest
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest
    clc
    adc.l tile_slot_lists_rest,x
    sta.b tile_slots_rest
    lda.l tile_slot_lists_rest+16,x
    sta.w A1T7L
    ldx.b tile_slots_rest+4
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L3:
    lda.b tile_slots_rest+7
    bmi .L4
    sta.w VMADDL
    lda.b tile_slots_rest+5
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+5
    clc
    adc.l tile_slot_lists_rest+32,x
    sta.b tile_slots_rest+5
    lda.l tile_slot_lists_rest+48,x
    sta.w A1T7L
    ldx.b tile_slots_rest+9
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L4:
    lda.b tile_slots_rest+12
    bmi .L5
    sta.w VMADDL
    lda.b tile_slots_rest+10
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+10
    clc
    adc.l tile_slot_lists_rest+64,x
    sta.b tile_slots_rest+10
    lda.l tile_slot_lists_rest+80,x
    sta.w A1T7L
    ldx.b tile_slots_rest+14
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L5:
    lda.b tile_slots_rest+17
    bmi .L6
    sta.w VMADDL
    lda.b tile_slots_rest+15
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+15
    clc
    adc.l tile_slot_lists_rest+96,x
    sta.b tile_slots_rest+15
    lda.l tile_slot_lists_rest+112,x
    sta.w A1T7L
    ldx.b tile_slots_rest+19
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L6:
    lda.b tile_slots_rest+22
    bmi .L7
    sta.w VMADDL
    lda.b tile_slots_rest+20
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+20
    clc
    adc.l tile_slot_lists_rest+128,x
    sta.b tile_slots_rest+20
    lda.l tile_slot_lists_rest+144,x
    sta.w A1T7L
    ldx.b tile_slots_rest+24
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L7:
    lda.w #$0000
    sep #$20
    rep #$10
    plb
    pld
    plp
    rtl
.L8:
    rep #$21
    lda.b tile_slots_rest+27
    bmi .L9
    sta.w VMADDL
    lda.b tile_slots_rest+25
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+25
    clc
    adc.l tile_slot_lists_rest+160,x
    sta.b tile_slots_rest+25
    lda.l tile_slot_lists_rest+176,x
    sta.w A1T7L
    ldx.b tile_slots_rest+29
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L9:
    lda.b tile_slots_rest+32
    bmi .L10
    sta.w VMADDL
    lda.b tile_slots_rest+30
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+30
    clc
    adc.l tile_slot_lists_rest+192,x
    sta.b tile_slots_rest+30
    lda.l tile_slot_lists_rest+208,x
    sta.w A1T7L
    ldx.b tile_slots_rest+34
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L10:
    lda.b tile_slots_rest+37
    bmi .L11
    sta.w VMADDL
    lda.b tile_slots_rest+35
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+35
    clc
    adc.l tile_slot_lists_rest+224,x
    sta.b tile_slots_rest+35
    lda.l tile_slot_lists_rest+240,x
    sta.w A1T7L
    ldx.b tile_slots_rest+39
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L11:
    lda.b tile_slots_rest+42
    bmi .L12
    sta.w VMADDL
    lda.b tile_slots_rest+40
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+40
    clc
    adc.l tile_slot_lists_rest+256,x
    sta.b tile_slots_rest+40
    lda.l tile_slot_lists_rest+272,x
    sta.w A1T7L
    ldx.b tile_slots_rest+44
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L12:
    lda.b tile_slots_rest+47
    bmi .L13
    sta.w VMADDL
    lda.b tile_slots_rest+45
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+45
    clc
    adc.l tile_slot_lists_rest+288,x
    sta.b tile_slots_rest+45
    lda.l tile_slot_lists_rest+304,x
    sta.w A1T7L
    ldx.b tile_slots_rest+49
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L13:
    lda.b tile_slots_rest+52
    bmi .L14
    sta.w VMADDL
    lda.b tile_slots_rest+50
    and.w #$0E00
    xba
    tax
    lda.b tile_slots_rest+50
    clc
    adc.l tile_slot_lists_rest+320,x
    sta.b tile_slots_rest+50
    lda.l tile_slot_lists_rest+336,x
    sta.w A1T7L
    ldx.b tile_slots_rest+54
    stx.w A1B7
    stz.w DAS7L
    sty.w DAS7L
    sty.w MDMAEN
.L14:
    lda.w #$0000
    sep #$20
    rep #$10
    plb
    pld
    plp
    rtl

; @routine FD:FFFA FieldLoadTileAnimationsEntry
; WHAT IT DOES: The bank's entry for other banks to the routine that gets a map's moving tiles ready.
; HOW: Goes straight on to it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDFFFA, $FDFFFA)
FieldLoadTileAnimationsEntry:
    jmp.w FieldLoadTileAnimations

; @routine FD:FFFD FieldMoveTilesEntry
; WHAT IT DOES: The bank's entry for other banks to the routine that copies the moving tiles into video
; memory.
; HOW: Goes straight on to it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDFFFD, $FDFFFD)
FieldMoveTilesEntry:
    jmp.w FieldMoveTiles
