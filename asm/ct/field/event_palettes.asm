; Event commands that change colours: another palette for an object, and the palette effects that run by
; themselves.

; @routine C0:3711 EventObjectPalette
; WHAT IT DOES: Event command $33: gives the object at work one of the eight sprite palettes and loads its
; colours there.
; HOW: Notes the palette with the object, then copies the object's 12 colours from the ROM into both sets
; of colours.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the copy leaves it, carry set.
    %at($C03711, $C03711)
EventObjectPalette:
    lda.b #$80
    tsb.b field_state_switches
    tyx
    inx
    lda.l script_data,x
    inx
    stx.b script_position_kept
    asl a
    and.b #$0E
    ldx.b current_object
    sta.w object_palette,x
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    inc a
    inc a
    clc
    adc.w #$2100
    tay
    phb
    phy
    lda.w object_colours_address,x
    tax
    phx
    lda.w #$0017
    mvn $7E,$E4
    plx
    pla
    clc
    adc.w #$0200
    tay
    lda.w #$0017
    mvn $7E,$E4
    plb
    sep #$20
    ldx.b script_position_kept
    sec
    rts

; @routine C0:4892 EventObjectPaletteEffect
; WHAT IT DOES: Event command $88: starts or stops a palette effect on the colours of the object at work,
; or sets some of them.
; HOW: The second byte is the kind. 0 stops the effect the object has and loads its palette again. $20 and
; $30 let colours change places; the next byte has the first colour within the palette and how many, the
; one after it the frames from step to step, and the effect's place in the list is kept with the object.
; $40 to $5F are fades, with one byte more, for the strength at the start and at the end. $80 to $8F set
; colours from that number on, out of the script. Any other kind is passed over as two bytes. If all eight
; places are taken the command is passed over, but the object is done for the frame.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it; carry clear if
; the list was full.
    %at($C04892, $C04892)
EventObjectPaletteEffect:
    sty.b script_position_kept
    tyx
    inx
    lda.l script_data,x
    beq .L4
    sta.b field_scratch_word
    cmp.b #$20
    beq .L6
    cmp.b #$30
    beq .L6
    and.b #$F0
    cmp.b #$40
    bne .L1
    brl .L8
.L1:
    cmp.b #$50
    bne .L2
    brl .L8
.L2:
    cmp.b #$80
    bne .L3
    brl .L10
.L3:
    inx
    sec
    rts
.L4:
    ldx.b current_object
    rep #$20
    lda.l object_colour_effect,x
    bmi .L5
    tay
    lda.w #$FFFF
    sta.l object_colour_effect,x
    sep #$20
    lda.b #$00
    sta.w palette_slot_kind,y
    ldx.b current_object
    lda.w object_palette,x
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    inc a
    inc a
    clc
    adc.w #$2100
    tay
    phb
    phy
    lda.w object_colours_address,x
    tax
    phx
    lda.w #$0017
    mvn $7E,$E4
    plx
    pla
    clc
    adc.w #$0200
    tay
    lda.w #$0017
    mvn $7E,$E4
    plb
    sep #$20
    ldx.b script_position_kept
    inx
    inx
    sec
    rts
.L5:
    sep #$20
    ldx.b script_position_kept
    inx
    inx
    sec
    rts
.L6:
    jsr.w EventFindPaletteEffect
    bcc .L7
    ldx.b script_position_kept
    inx
    inx
    inx
    inx
    clc
    rts
.L7:
    rep #$20
    tya
    ldx.b current_object
    sta.l object_colour_effect,x
    sep #$20
    lda.b field_scratch_word
    sta.w palette_slot_kind,y
    ldx.b current_object
    lda.w object_palette,x
    asl a
    asl a
    asl a
    clc
    adc.b #$80
    sta.b field_scratch_count
    ldx.b script_position_kept
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    sta.w palette_slot_frames,y
    lda.b #$00
    sta.w palette_slot_clock,y
    inx
    lda.b field_scratch_word
    and.b #$0F
    sta.w palette_slot_count,y
    lda.b field_scratch_word
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b field_scratch_count
    sta.w palette_slot_first,y
    sec
    rts
.L8:
    jsr.w EventFindPaletteEffect
    bcc .L9
    ldx.b script_position_kept
    inx
    inx
    inx
    inx
    inx
    clc
    rts
.L9:
    lda.b field_scratch_word
    and.b #$F0
    sta.w palette_slot_kind,y
    lda.b field_scratch_word
    and.b #$0F
    sta.w palette_slot_parts,y
    ldx.b current_object
    lda.w object_palette,x
    asl a
    asl a
    asl a
    clc
    adc.b #$80
    sta.b field_scratch_count
    ldx.b script_position_kept
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    inx
    lda.l script_data,x
    sta.w palette_slot_frames,y
    lda.b #$00
    sta.w palette_slot_clock,y
    lda.b #$08
    sta.w palette_slot_step,y
    inx
    lda.b field_scratch_word
    and.b #$0F
    sta.w palette_slot_count,y
    lda.b field_scratch_word
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.b field_scratch_count
    sta.w palette_slot_first,y
    lda.b field_scratch_row
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    lda.b field_scratch_row
    and.b #$F0
    ora.b field_scratch_word
    sta.w palette_slot_level,y
    lda.b field_scratch_row
    and.b #$0F
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.b field_scratch_row
    and.b #$0F
    ora.b field_scratch_word
    sta.w palette_slot_end_level,y
    sec
    rts
.L10:
    ldx.b current_object
    lda.w object_palette,x
    asl a
    asl a
    asl a
    clc
    adc.b #$80
    sta.b field_scratch_count
    lda.b field_scratch_word
    and.b #$0F
    ora.b field_scratch_count
    rep #$20
    and.w #$00FF
    asl a
    sta.b field_scratch_row
    clc
    adc.w #$2200
    tay
    ldx.b script_position_kept
    inx
    inx
    lda.l script_data,x
    dec a
    dec a
    dec a
    sta.b field_scratch_c1
    inx
    inx
    txa
    clc
    adc.w #$2001
    sta.b field_scratch_count
    tax
    lda.b field_scratch_c1
    phb
    mvn $7E,$7F
    lda.b field_scratch_row
    clc
    adc.w #$2000
    tay
    ldx.b field_scratch_count
    lda.b field_scratch_c1
    mvn $7E,$7F
    plb
    txa
    sec
    sbc.w #$2001
    tax
    sep #$20
    sec
    rts

; @routine C0:4A4E EventPaletteEffect
; WHAT IT DOES: Event command $2E: starts a fade on any colours of the screen, or sets some of them.
; HOW: The same as the kinds $40 to $5F and $80 of the command for an object's own colours, but the first
; colour and the number of colours are bytes of the command. Any other kind is passed over as two bytes, a
; full list as the whole command.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it; carry clear if
; the list was full.
    %at($C04A4E, $C04A4E)
EventPaletteEffect:
    sty.b script_position_kept
    tyx
    inx
    lda.l script_data,x
    sta.b field_scratch_word
    and.b #$F0
    cmp.b #$40
    bne .L1
    brl .L4
.L1:
    cmp.b #$50
    bne .L2
    brl .L4
.L2:
    cmp.b #$80
    bne .L3
    brl .L6
.L3:
    inx
    sec
    rts
.L4:
    jsr.w EventFindPaletteEffect
    bcc .L5
    ldx.b script_position_kept
    inx
    inx
    inx
    inx
    inx
    inx
    clc
    rts
.L5:
    lda.b field_scratch_word
    and.b #$F0
    sta.w palette_slot_kind,y
    lda.b field_scratch_word
    and.b #$0F
    sta.w palette_slot_parts,y
    ldx.b script_position_kept
    inx
    inx
    lda.l script_data,x
    sta.w palette_slot_first,y
    inx
    lda.l script_data,x
    sta.w palette_slot_count,y
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    inx
    lda.l script_data,x
    sta.w palette_slot_frames,y
    lda.b #$00
    sta.w palette_slot_clock,y
    lda.b #$08
    sta.w palette_slot_step,y
    inx
    lda.b field_scratch_row
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    lda.b field_scratch_row
    and.b #$F0
    ora.b field_scratch_word
    sta.w palette_slot_level,y
    lda.b field_scratch_row
    and.b #$0F
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.b field_scratch_row
    and.b #$0F
    ora.b field_scratch_word
    sta.w palette_slot_end_level,y
    sec
    rts
.L6:
    ldx.b script_position_kept
    inx
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    sta.b field_scratch_row
    clc
    adc.w #$2200
    tay
    inx
    lda.l script_data,x
    dec a
    dec a
    dec a
    sta.b field_scratch_c1
    inx
    inx
    txa
    clc
    adc.w #$2001
    sta.b field_scratch_count
    tax
    lda.b field_scratch_c1
    phb
    mvn $7E,$7F
    lda.b field_scratch_row
    clc
    adc.w #$2000
    tay
    ldx.b field_scratch_count
    lda.b field_scratch_c1
    mvn $7E,$7F
    plb
    txa
    sec
    sbc.w #$2001
    tax
    sep #$20
    sec
    rts

; @routine C0:4B2C EventFindPaletteEffect
; WHAT IT DOES: Looks for a free place in the list of palette effects.
; HOW: Eight places of 12 bytes; one is free when its kind is 0.
; WAITS: no.
; Entry: nothing. Exit: y = the place and carry clear, or carry set when all are taken.
    %at($C04B2C, $C04B2C)
EventFindPaletteEffect:
    ldy.w #$0000
.L1:
    lda.w palette_slot_kind,y
    beq .L2
    rep #$20
    tya
    clc
    adc.w #$000C
    tay
    sep #$20
    cpy.w #$0060
    bcs .L3
    bra .L1
.L2:
    clc
    rts
.L3:
    sec
    rts
