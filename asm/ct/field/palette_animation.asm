; Moving colours. Twelve slots of twelve bytes each run one effect on a run of colours: colours that turn
; round, colours that go through a list of pictures, and fades to black or white. Two palettes lie in work
; RAM, 256 colours each: the plain one, and behind it the one that is shown. The field, the world map and
; the scenes all use this.
; 
; A slot: kind in the high 4 bits with the number of steps less one in the low 4, first colour, number of
; colours, step, clock, frames a step, then what the kind needs.

; @routine FD:E275 FieldClearPaletteSlots
; WHAT IT DOES: Stops all moving colours.
; HOW: Clears the kind of each of the twelve slots.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDE275, $FDE275)
FieldClearPaletteSlots:
    php
    phb
    lda.b #$00
    pha
    plb
    sep #$20
    sep #$10
    ldy.b #$00
.L1:
    lda.b #$00
    sta.w palette_slot_kind,y
    tya
    clc
    adc.b #$0C
    tay
    cmp.b #$90
    bne .L1
    plb
    plp
    rtl

; @routine FD:E292 FieldLoadPaletteAnimations
; WHAT IT DOES: Gets the moving colours of the map that was just entered ready.
; HOW: The map's record names a script with six entries, for the first six slots; the other six are
; cleared. An entry of one byte below $10 leaves its slot empty. Kinds 1 and 8 bring the frames of a step,
; the address of their colours and one byte more; kind 8 also a list of picture numbers, which stays in the
; ROM. The original sets the port of work RAM too, though it does not use it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDE292, $FDE292)
FieldLoadPaletteAnimations:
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
    lda.l place_colours_number,x
    asl a
    tax
    rep #$20
    lda.l moving_colour_script_offsets,x
    tax
    lda.w #$0520
    sta.w WMADDL
    lda.w #$000C
    sta.b effect_pointer
    sep #$20
    lda.b #$00
    sta.w WMADDH
    ldy.w #$0000
.L1:
    lda.l moving_colour_scripts,x
    and.b #$F0
    beq .L2
    cmp.b #$10
    beq .L3
    cmp.b #$80
    beq .L3
    lda.l moving_colour_scripts,x
    sta.w palette_slot_kind,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_first,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_count,y
    inx
    lda.b #$00
    sta.w palette_slot_step,y
    sta.w palette_slot_clock,y
    lda.l moving_colour_scripts,x
    sta.w palette_slot_frames,y
    inx
    bra .L4
.L2:
    inx
    sta.w palette_slot_kind,y
    bra .L4
.L3:
    pha
    lda.l moving_colour_scripts,x
    sta.w palette_slot_kind,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_first,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_count,y
    inx
    lda.b #$00
    sta.w palette_slot_step,y
    sta.w palette_slot_clock,y
    lda.l moving_colour_scripts,x
    sta.w palette_slot_frames,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_parts,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_level,y
    inx
    lda.l moving_colour_scripts,x
    sta.w palette_slot_end_level,y
    inx
    pla
    cmp.b #$80
    bne .L4
    rep #$21
    txa
    adc.w #$FA77
    sta.w palette_slot_list,y
    lda.w #$0000
    sep #$20
    lda.b #$FD
    sta.w palette_slot_list_bank,y
    lda.w palette_slot_kind,y
    and.b #$0F
    sta.b effect_scratch_word
    stz.b effect_scratch_word+1
    rep #$20
    txa
    sec
    adc.b effect_scratch_word
    tax
    lda.w #$0000
    sep #$20
.L4:
    tya
    clc
    adc.b #$0C
    tay
    cmp.b #$48
    beq .L5
    jmp.w .L1
.L5:
    lda.b #$00
    sta.w palette_slot_kind,y
    sta.w palette_slots_rest,y
    sta.w palette_slots_rest+12,y
    sta.w palette_slots_rest+24,y
    sta.w palette_slots_rest+36,y
    sta.w palette_slots_rest+48,y
    plb
    pld
    plp
    rtl

; @routine FD:E39C FieldMoveColours
; WHAT IT DOES: Moves all colours that move, once a frame.
; HOW: Each of the twelve slots counts frames; when its clock comes round, its step goes on and the
; routine of its kind works on the shown palette.
; WAITS: no.
; Entry: nothing. Exit: the accumulator's high byte 0; the second index register behind the last slot.
    %at($FDE39C, $FDE39C)
FieldMoveColours:
    phb
    phd
    tdc
    pha
    plb
    ldx.w #$0500
    phx
    pld
    lda.b #$00
    xba
    ldy.w #$0000
.L1:
    lda.w palette_slot_clock,y
    inc a
    sta.w palette_slot_clock,y
    cmp.w palette_slot_frames,y
    bne .L11
    lda.b #$00
    sta.w palette_slot_clock,y
    lda.w palette_slot_kind,y
    and.b #$F0
    cmp.b #$10
    beq .L2
    cmp.b #$80
    bne .L3
.L2:
    lda.w palette_slot_step,y
    inc a
    sta.w palette_slot_step,y
    lda.w palette_slot_kind,y
    and.b #$0F
    inc a
    cmp.w palette_slot_step,y
    bne .L3
    lda.b #$00
    sta.w palette_slot_step,y
.L3:
    lda.w palette_slot_kind,y
    lsr a
    lsr a
    lsr a
    lsr a
    beq .L11
    dec a
    bne .L4
    jsr.w FieldColoursInOrder
    bra .L11
.L4:
    dec a
    bne .L5
    jsr.w FieldTurnColoursLeft
    bra .L11
.L5:
    dec a
    bne .L6
    jsr.w FieldTurnColoursRight
    bra .L11
.L6:
    dec a
    bne .L7
    jsr.w FieldLightToLevel
    bra .L11
.L7:
    dec a
    bne .L8
    jsr.w FieldDarkToLevel
    bra .L11
.L8:
    dec a
    bne .L9
    jsr.w FieldLightWave
    bra .L11
.L9:
    dec a
    bne .L10
    jsr.w FieldDarkWave
    bra .L11
.L10:
    jsr.w FieldColoursByList
.L11:
    lda.b #$00
    xba
    tya
    clc
    adc.b #$0C
    tay
    cmp.b #$90
    beq .L12
    jmp.w .L1
.L12:
    pld
    plb
    rtl

; @routine FD:E437 FieldColoursInOrder
; WHAT IT DOES: Shows the next picture of a slot's colours, for colours that go through their pictures in
; order.
; HOW: The step times the size of a picture, from the address in the slot. A number of colours of 0 would
; mean 65536.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the place of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE437, $FDE437)
FieldColoursInOrder:
    lda.w palette_slot_first,y
    rep #$21
    asl a
    clc
    adc.w #$2200
    sta.b effect_pointer
    lda.w #$0000
    sep #$20
    lda.b #$7E
    sta.b effect_pointer+2
    lda.w palette_slot_step,y
    sta.w WRMPYA
    lda.w palette_slot_count,y
    asl a
    sta.w WRMPYB
    nop
    rep #$21
    lda.w palette_slot_parts,y
    adc.w RDMPYL
    tax
    lda.w #$0000
    sep #$20
    phy
    lda.w palette_slot_count,y
    tay
    rep #$20
.L1:
    lda.l place_records,x
    sta.b [effect_pointer]
    inc.b effect_pointer
    inc.b effect_pointer
    inx
    inx
    dey
    bne .L1
    sep #$20
    lda.b #$00
    xba
    ply
    rts

; @routine FD:E485 FieldColoursByList
; WHAT IT DOES: Shows the next picture of a slot's colours, for colours whose pictures come in the order of
; a list.
; HOW: The step picks a number from the slot's list, and that picture is copied.
; WAITS: no.
; Entry: the accumulator, whose high byte is added to the place in the list (it is 0), and the slot. Exit:
; nothing.
    %at($FDE485, $FDE485)
FieldColoursByList:
    lda.w palette_slot_step,y
    rep #$21
    adc.w palette_slot_list,y
    sta.b effect_pointer
    lda.w #$0000
    sep #$20
    lda.w palette_slot_list_bank,y
    sta.b effect_pointer+2
    lda.b [effect_pointer]
    pha
    lda.w palette_slot_first,y
    rep #$21
    asl a
    clc
    adc.w #$2200
    sta.b effect_pointer
    lda.w #$0000
    sep #$20
    lda.b #$7E
    sta.b effect_pointer+2
    pla
    sta.w WRMPYA
    lda.w palette_slot_count,y
    asl a
    sta.w WRMPYB
    nop
    rep #$21
    lda.w palette_slot_parts,y
    adc.w RDMPYL
    tax
    lda.w #$0000
    sep #$20
    phy
    lda.w palette_slot_count,y
    tay
    rep #$20
.L1:
    lda.l place_records,x
    sta.b [effect_pointer]
    inc.b effect_pointer
    inc.b effect_pointer
    inx
    inx
    dey
    bne .L1
    sep #$20
    lda.b #$00
    xba
    ply
    rts

; @routine FD:E4E8 FieldTurnColoursRight
; WHAT IT DOES: Moves a run of colours one place on, the last to the front, in both palettes.
; HOW: Goes down from the last colour. The run is one colour longer than the slot's number says: the colour
; behind the counted ones turns too.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE4E8, $FDE4E8)
FieldTurnColoursRight:
    lda.w palette_slot_count,y
    asl a
    sta.b effect_scratch_size
    stz.b effect_scratch_size+1
    lda.w palette_slot_first,y
    rep #$21
    asl a
    sta.b effect_scratch_end
    adc.b effect_scratch_size
    tax
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w screen_palettes,x
    sta.b effect_scratch_colour
    lda.w shown_palettes,x
    sta.b effect_scratch_word
.L1:
    lda.w screen_palettes-2,x
    sta.w screen_palettes,x
    lda.w shown_palettes-2,x
    sta.w shown_palettes,x
    dex
    dex
    cpx.b effect_scratch_end
    bne .L1
    lda.b effect_scratch_colour
    sta.w screen_palettes,x
    lda.b effect_scratch_word
    sta.w shown_palettes,x
    lda.w #$0000
    sep #$20
    tdc
    pha
    plb
    rts

; @routine FD:E532 FieldTurnColoursLeft
; WHAT IT DOES: Moves a run of colours one place back, the first to the end, in both palettes.
; HOW: Goes up from the first colour. As the other way round, the run is one colour longer than the slot's
; number says.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE532, $FDE532)
FieldTurnColoursLeft:
    lda.w palette_slot_count,y
    asl a
    sta.b effect_scratch_size
    stz.b effect_scratch_size+1
    lda.w palette_slot_first,y
    rep #$21
    asl a
    tax
    adc.b effect_scratch_size
    sta.b effect_scratch_end
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w screen_palettes,x
    sta.b effect_scratch_colour
    lda.w shown_palettes,x
    sta.b effect_scratch_word
.L1:
    lda.w window_colours,x
    sta.w screen_palettes,x
    lda.w shown_palettes+2,x
    sta.w shown_palettes,x
    inx
    inx
    cpx.b effect_scratch_end
    bne .L1
    lda.b effect_scratch_colour
    sta.w screen_palettes,x
    lda.b effect_scratch_word
    sta.w shown_palettes,x
    lda.w #$0000
    sep #$20
    tdc
    pha
    plb
    rts

; @routine FD:FFEE FieldClearPaletteSlotsEntry
; WHAT IT DOES: The bank's entry for other banks to the routine that stops all moving colours.
; HOW: Goes straight on to it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDFFEE, $FDFFEE)
FieldClearPaletteSlotsEntry:
    jmp.w FieldClearPaletteSlots

; @routine FD:FFF4 FieldLoadPaletteAnimationsEntry
; WHAT IT DOES: The bank's entry for other banks to the routine that gets a map's moving colours ready.
; HOW: Goes straight on to it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDFFF4, $FDFFF4)
FieldLoadPaletteAnimationsEntry:
    jmp.w FieldLoadPaletteAnimations

; @routine FD:FFF7 FieldMoveColoursEntry
; WHAT IT DOES: The bank's entry for other banks to the routine that moves all colours that move.
; HOW: Goes straight on to it.
; WAITS: no.
; Entry: nothing. Exit: what that routine hands back.
    %at($FDFFF7, $FDFFF7)
FieldMoveColoursEntry:
    jmp.w FieldMoveColours
