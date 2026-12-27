; The colours of the field. The first eight palettes are the background's, the last eight the sprites'.
; Each object that is drawn needs a sprite palette of its own colours; objects with the same colours share
; one, and are linked in a list. Two copies are kept: the colours as they should be, and the ones that are
; sent, which fades and flashes change.

; @routine C0:7084 MapLoadColours
; WHAT IT DOES: Fetches the background's colours of the place the player comes to.
; HOW: The place's record gives the number of the set, and the multiplier its offset. Seven palettes of 15
; colours go to palettes 1 to 7; the first colour of each is left alone. Only one of the two copies is
; written.
; WAITS: no.
; Entry: the place's record is chosen. Exit: nothing.
    %at($C07084, $C07084)
MapLoadColours:
    ldx.b place_record_offset
    lda.l place_colours_number,x
    sta.w WRMPYA
    lda.b #$D2
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.w #$24C0
    tax
    ldy.w #$2022
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    iny
    iny
    lda.w #$001D
    phb
    mvn $7E,$F6
    plb
    sep #$20
    rts

; @routine C0:70E9 MapLoadWindowColours
; WHAT IT DOES: Fetches the dialogue window's colours for the window design the player has chosen, and
; makes the copy of all colours that is sent to the screen.
; HOW: Eight designs of 16 bytes. 15 colours are copied to palette 0, more than a design has, and three of
; the ones past its end are then set to fixed greys. All 256 colours go to the second copy.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C070E9, $C070E9)
MapLoadWindowColours:
    lda.l window_design
    rep #$20
    and.w #$0007
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$B210
    inc a
    inc a
    tax
    ldy.w #$2002
    lda.w #$001D
    phb
    mvn $7E,$FF
    plb
    lda.w #$0C63
    sta.l window_dark_grey
    lda.w #$18C6
    sta.l window_middle_grey
    lda.w #$739C
    sta.l window_light_grey
    ldx.w #$2000
    ldy.w #$2200
    lda.w #$01FF
    phb
    mvn $7E,$7E
    plb
    sep #$20
    rts

; @routine C0:712E MapSendColours
; WHAT IT DOES: Sends all 256 colours to the picture unit.
; HOW: Channel 7, from the second copy.
; WAITS: no; the transfer holds the processor until it is over.
; Entry: the screen is off or in its vertical blank. Exit: nothing.
    %at($C0712E, $C0712E)
MapSendColours:
    lda.b #$00
    sta.w CGADD
    lda.b #$00
    sta.w DMAP7
    lda.b #$22
    sta.w BBAD7
    ldx.w #$2200
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:7155 ObjectPalettesFree
; WHAT IT DOES: Marks all eight sprite palettes as used by nobody.
; HOW: Eight bytes of $80.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07155, $C07155)
ObjectPalettesFree:
    lda.b #$80
    sta.w sprite_palette_owners
    sta.w sprite_palette_owners+1
    sta.w sprite_palette_owners+2
    sta.w sprite_palette_owners+3
    sta.w sprite_palette_owners+4
    sta.w sprite_palette_owners+5
    sta.w sprite_palette_owners+6
    sta.w sprite_palette_owners+7
    rts

; @routine C0:7170 ObjectTakePalette
; WHAT IT DOES: Gives the object at work a sprite palette with its colours.
; HOW: By the object's type: each of the party's three has a palette of his own, others look for one.
; Nothing is done while the switch that keeps all palettes as they are is on, nor for an object out of
; play.
; WAITS: no.
; Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
; means anything.
    %at($C07170, $C07170)
ObjectTakePalette:
    lda.b field_state_switches
    bmi .L1
    ldx.b current_object
    lda.w object_type,x
    bmi .L1
    asl a
    tax
    jsr.w (ObjectPaletteForType,x)
.L1:
    rts

; @routine C0:7199 ObjectTakePaletteFirst
; WHAT IT DOES: Gives the party's first member his palette, sprite palette 5.
; HOW: Leaves the rest to the common part.
; WAITS: no.
; Entry: the object, in work RAM. Exit: a; only its high byte means anything.
    %at($C07199, $C07199)
ObjectTakePaletteFirst:
    ldx.b #$05

; @routine C0:719B ObjectTakeOwnPalette
; WHAT IT DOES: Gives one of the party the palette that is meant for him.
; HOW: If it is free, his colours are written there. If an object with the same colours has it, the two are
; linked, but then the game goes on with that object's number where the palette's should be: it marks a
; wrong byte and writes the colours to the palette that number happens to give. If somebody else has it,
; nothing is done, and the routine returns with a still 16 bits wide.
; WAITS: no.
; Entry: x = the sprite palette; the object, in work RAM. Exit: a; only its high byte means anything.
    %at($C0719B, $C0719B)
ObjectTakeOwnPalette:
    lda.w sprite_palette_owners,x
    bpl .L3
    stx.b field_scratch_c3
    ldx.b current_object
    lda.b #$80
    sta.w palette_sharer_before,x
    sta.w palette_sharer_after,x
    lda.b current_object
    ldx.b field_scratch_c3
.L1:
    sta.w sprite_palette_owners,x
    txa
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
    sep #$30
    sec
    rts
.L2:
    clc
    rts
.L3:
    stx.b field_scratch_c3
    sta.b field_scratch_count
    tax
    rep #$20
    lda.w object_colours_address,x
    ldx.b current_object
    cmp.w object_colours_address,x
    bne .L2
    sep #$20
    lda.b field_scratch_count
    sta.w palette_sharer_before,x
    lda.b #$80
    sta.w palette_sharer_after,x
    txa
    ldx.b field_scratch_count
    sta.w palette_sharer_after,x
    bra .L1

; @routine C0:7212 ObjectTakePaletteSecond
; WHAT IT DOES: Gives the party's second member his palette, sprite palette 6.
; HOW: Leaves the rest to the common part.
; WAITS: no.
; Entry: the object, in work RAM. Exit: a; only its high byte means anything.
    %at($C07212, $C07212)
ObjectTakePaletteSecond:
    ldx.b #$06
    brl ObjectTakeOwnPalette

; @routine C0:7217 ObjectTakePaletteThird
; WHAT IT DOES: Gives the party's third member his palette, sprite palette 7.
; HOW: Leaves the rest to the common part.
; WAITS: no.
; Entry: the object, in work RAM. Exit: a; only its high byte means anything.
    %at($C07217, $C07217)
ObjectTakePaletteThird:
    ldx.b #$07
    brl ObjectTakeOwnPalette

; @routine C0:721C ObjectFindPalette
; WHAT IT DOES: Finds a sprite palette for a character who is not in the party.
; HOW: Looks through palettes 0 to 4: first for one with the same colours, then for a free one. If there is
; neither, the object is shown in whatever its palette number says.
; WAITS: no.
; Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
; means anything.
    %at($C0721C, $C0721C)
ObjectFindPalette:
    ldx.b #$00
.L1:
    lda.w sprite_palette_owners,x
    bpl .L6
    inx
    cpx.b #$05
    bmi .L1
.L2:
    ldx.b #$00
.L3:
    lda.w sprite_palette_owners,x
    bpl .L7
    stx.b field_scratch_c3
    ldx.b current_object
    lda.b #$80
    sta.w palette_sharer_before,x
    sta.w palette_sharer_after,x
    lda.b current_object
.L4:
    ldx.b field_scratch_c3
    sta.w sprite_palette_owners,x
    txa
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
    sep #$30
    sec
    rts
.L5:
    sep #$20
    ldx.b field_scratch_c3
    inx
    cpx.b #$05
    bmi .L1
    bra .L2
.L6:
    stx.b field_scratch_c3
    sta.b field_scratch_count
    tax
    rep #$20
    lda.w object_colours_address,x
    ldx.b current_object
    cmp.w object_colours_address,x
    bne .L5
    sep #$20
    lda.b field_scratch_count
    sta.w palette_sharer_before,x
    lda.b #$80
    sta.w palette_sharer_after,x
    txa
    ldx.b field_scratch_count
    sta.w palette_sharer_after,x
    bra .L4
.L7:
    inx
    cpx.b #$05
    bcs .L8
    brl .L3
.L8:
    clc
    rts

; @routine C0:72B4 ObjectFindEnemyPalette
; WHAT IT DOES: Finds a sprite palette for an enemy.
; HOW: As for other characters, but only among palettes 1 to 3.
; WAITS: no.
; Entry: the object, in work RAM; the high byte of a is only handed through. Exit: a; only its high byte
; means anything.
    %at($C072B4, $C072B4)
ObjectFindEnemyPalette:
    ldx.b #$01
.L1:
    lda.w sprite_palette_owners,x
    bpl .L6
    inx
    cpx.b #$04
    bmi .L1
.L2:
    ldx.b #$01
.L3:
    lda.w sprite_palette_owners,x
    bpl .L7
    stx.b field_scratch_c3
    ldx.b current_object
    lda.b #$80
    sta.w palette_sharer_before,x
    sta.w palette_sharer_after,x
    lda.b current_object
.L4:
    ldx.b field_scratch_c3
    sta.w sprite_palette_owners,x
    txa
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
    sep #$30
    sec
    rts
.L5:
    sep #$20
    ldx.b field_scratch_c3
    inx
    cpx.b #$04
    bmi .L1
    bra .L2
.L6:
    stx.b field_scratch_c3
    sta.b field_scratch_count
    tax
    rep #$20
    lda.w object_colours_address,x
    ldx.b current_object
    cmp.w object_colours_address,x
    bne .L5
    sep #$20
    lda.b field_scratch_count
    sta.w palette_sharer_before,x
    lda.b #$80
    sta.w palette_sharer_after,x
    txa
    ldx.b field_scratch_count
    sta.w palette_sharer_after,x
    bra .L4
.L7:
    inx
    cpx.b #$04
    bcs .L8
    brl .L3
.L8:
    clc
    rts

; @routine C0:734C ObjectReleasePalette
; WHAT IT DOES: Gives back the sprite palette of an object that is no longer drawn.
; HOW: Takes the object out of the list of those who share the palette. Each has a link to the one that
; came before it and to the one that came after; the last to come is the palette's owner. When nobody is
; left the palette is free. Nothing is done while the switch that keeps all palettes as they are is on.
; WAITS: no.
; Entry: the object, in work RAM. Exit: nothing.
    %at($C0734C, $C0734C)
ObjectReleasePalette:
    lda.b field_state_switches
    bmi .L1
    ldx.b current_object
    lda.w palette_sharer_after,x
    bpl .L3
    lda.w palette_sharer_before,x
    bmi .L2
    sta.b field_scratch_word
    lda.w object_palette,x
    lsr a
    tax
    lda.b field_scratch_word
    sta.w sprite_palette_owners,x
    tax
    lda.b #$80
    sta.w palette_sharer_after,x
.L1:
    sec
    rts
.L2:
    lda.w object_palette,x
    lsr a
    tax
    lda.b #$80
    sta.w sprite_palette_owners,x
    sec
    rts
.L3:
    sta.b field_scratch_word
    lda.w palette_sharer_before,x
    bmi .L4
    ldx.b field_scratch_word
    sta.w palette_sharer_before,x
    tax
    lda.b field_scratch_word
    sta.w palette_sharer_after,x
    sec
    rts
.L4:
    ldx.b field_scratch_word
    lda.b #$80
    sta.w palette_sharer_before,x
    sec
    rts

; The jump table of ObjectTakePalette.
    %at($C07181, $C07181)
ObjectPaletteForType:
    dw lo16(ObjectTakePaletteFirst)
    dw lo16(ObjectTakePaletteSecond)
    dw lo16(ObjectTakePaletteThird)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindEnemyPalette)
    dw lo16(ObjectFindEnemyPalette)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindPalette)
    dw lo16(ObjectFindPalette)
