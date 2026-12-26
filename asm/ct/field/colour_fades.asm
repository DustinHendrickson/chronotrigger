; Fades of a run of colours: toward black or toward white, to a level that is then kept, or up and down
; without end. They belong to the slots of moving colours. The slot's byte 3 is how far the level moves
; each time, 6 says which of red, green and blue take part, 7 is the level and 8 where it ends (for the
; endless ones, how strong they are). The level goes into the first factor of the multiplier, where the
; routines for the colours find it.

; @routine FD:E57C FieldDarkWave
; WHAT IT DOES: Lets a run of colours grow darker and lighter again without end.
; HOW: The level runs up and down, is weakened by the slot's strength and turned round, so that the colours
; are full at one end.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE57C, $FDE57C)
FieldDarkWave:
    phy
    lda.w palette_slot_level,y
    clc
    adc.w palette_slot_step,y
    sta.w palette_slot_level,y
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    asl a
    sta.w WRMPYA
    lda.w palette_slot_end_level,y
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    eor.b #$FF
    inc a
    sta.w WRMPYA
    bra FieldDarkenColours

; @routine FD:E5A4 FieldDarkToLevel
; WHAT IT DOES: Fades a run of colours toward black, or back from it, until a level is reached.
; HOW: 255 is nearly the full colour, 0 is black. Past 255 the plain colours are shown and the slot is
; free; at the end level, or past 0, the slot is free too. With the top bit set in the frames of a step,
; that number itself is the level.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE5A4, $FDE5A4)
FieldDarkToLevel:
    phy
    lda.w palette_slot_frames,y
    bmi .L3
    lda.w palette_slot_level,y
    cmp.w palette_slot_end_level,y
    bcs .L1
    adc.w palette_slot_step,y
    bcs FieldEndDarkFade
    cmp.w palette_slot_end_level,y
    bcc .L3
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_end_level,y
    bra .L3
.L1:
    sbc.w palette_slot_step,y
    bcc .L2
    cmp.w palette_slot_end_level,y
    bcs .L3
.L2:
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_end_level,y
.L3:
    sta.w palette_slot_level,y
    lda.w palette_slot_level,y
    sta.w WRMPYA

; @routine FD:E5E1 FieldDarkenColours
; WHAT IT DOES: Shows a run of colours darkened to the level in the multiplier.
; HOW: The slot says which parts take part: 0 all, 1 green and blue, 2 red and blue, 3 blue, 4 red and
; green, 5 green, anything else red. A routine for each.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
; the slot once more as the original keeps it. Exit: nothing.
    %at($FDE5E1, $FDE5E1)
FieldDarkenColours:
    lda.w palette_slot_first,y
    rep #$20
    asl a
    tax
    lda.w #$0000
    sep #$20
    lda.w palette_slot_parts,y
    bne .L1
    jsr.w FieldDarkenAll
    ply
    rts
.L1:
    dec a
    bne .L2
    jsr.w FieldDarkenGreenBlue
    ply
    rts
.L2:
    dec a
    bne .L3
    jsr.w FieldDarkenRedBlue
    ply
    rts
.L3:
    dec a
    bne .L4
    jsr.w FieldDarkenBlue
    ply
    rts
.L4:
    dec a
    bne .L5
    jsr.w FieldDarkenRedGreen
    ply
    rts
.L5:
    dec a
    bne .L6
    jsr.w FieldDarkenGreen
    ply
    rts
.L6:
    jsr.w FieldDarkenRed
    ply
    rts

; @routine FD:E624 FieldEndDarkFade
; WHAT IT DOES: Ends a fade that has come back from black: the colours are shown as they are.
; HOW: Frees the slot and copies the run from the plain palette to the shown one. A number of colours of 0
; would mean 65536.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
; the slot once more as the original keeps it. Exit: nothing.
    %at($FDE624, $FDE624)
FieldEndDarkFade:
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_first,y
    rep #$20
    asl a
    tax
    lda.w #$0000
    sep #$20
    lda.w palette_slot_count,y
    tay
    rep #$20
.L1:
    lda.l screen_palettes,x
    sta.l shown_palettes,x
    inx
    inx
    dey
    bne .L1
    lda.w #$0000
    sep #$20
    ply
    rts

; @routine FD:E807 FieldLightWave
; WHAT IT DOES: Lets a run of colours grow lighter and darker again without end.
; HOW: The level runs up and down and is weakened by the slot's strength.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE807, $FDE807)
FieldLightWave:
    phy
    lda.w palette_slot_level,y
    clc
    adc.w palette_slot_step,y
    sta.w palette_slot_level,y
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    asl a
    sta.w WRMPYA
    lda.w palette_slot_end_level,y
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.w WRMPYA
    bra FieldLightenColours

; @routine FD:E82C FieldLightToLevel
; WHAT IT DOES: Fades a run of colours toward white, or back from it, until a level is reached.
; HOW: 0 is the plain colour, 255 nearly white. Past 0 the plain colours are shown and the slot is free; at
; the end level, or past 255, the slot is free too. With the top bit set in the frames of a step, that
; number itself is the level.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), and the slot.
; Exit: nothing.
    %at($FDE82C, $FDE82C)
FieldLightToLevel:
    phy
    lda.w palette_slot_frames,y
    bmi .L3
    lda.w palette_slot_level,y
    cmp.w palette_slot_end_level,y
    bcs .L2
    adc.w palette_slot_step,y
    bcs .L1
    cmp.w palette_slot_end_level,y
    bcc .L3
.L1:
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_end_level,y
    bra .L3
.L2:
    sbc.w palette_slot_step,y
    bcc FieldEndLightFade
    cmp.w palette_slot_end_level,y
    bcs .L3
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_end_level,y
.L3:
    sta.w palette_slot_level,y
    lda.w palette_slot_level,y
    sta.w WRMPYA

; @routine FD:E869 FieldLightenColours
; WHAT IT DOES: Shows a run of colours lightened to the level in the multiplier.
; HOW: The slot says which parts take part: 0 all, 1 red, 2 green, 3 red and green, 4 blue, 5 red and blue,
; anything else green and blue. A routine for each. The numbers mean other parts than they do for
; darkening.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
; the slot once more as the original keeps it. Exit: nothing.
    %at($FDE869, $FDE869)
FieldLightenColours:
    lda.w palette_slot_first,y
    rep #$20
    asl a
    tax
    lda.w #$0000
    sep #$20
    lda.w palette_slot_parts,y
    bne .L1
    jsr.w FieldLightenAll
    ply
    rts
.L1:
    dec a
    bne .L2
    jsr.w FieldLightenRed
    ply
    rts
.L2:
    dec a
    bne .L3
    jsr.w FieldLightenGreen
    ply
    rts
.L3:
    dec a
    bne .L4
    jsr.w FieldLightenRedGreen
    ply
    rts
.L4:
    dec a
    bne .L5
    jsr.w FieldLightenBlue
    ply
    rts
.L5:
    dec a
    bne .L6
    jsr.w FieldLightenRedBlue
    ply
    rts
.L6:
    jsr.w FieldLightenGreenBlue
    ply
    rts

; @routine FD:E8AC FieldEndLightFade
; WHAT IT DOES: Ends a fade that has come back from white: the colours are shown as they are.
; HOW: The same as at the end of a fade from black.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of the first colour (it is 0), the slot, and
; the slot once more as the original keeps it. Exit: nothing.
    %at($FDE8AC, $FDE8AC)
FieldEndLightFade:
    lda.b #$00
    sta.w palette_slot_kind,y
    lda.w palette_slot_first,y
    rep #$20
    asl a
    tax
    lda.w #$0000
    sep #$20
    lda.w palette_slot_count,y
    tay
    rep #$20
.L1:
    lda.l screen_palettes,x
    sta.l shown_palettes,x
    inx
    inx
    dey
    bne .L1
    lda.w #$0000
    sep #$20
    ply
    rts
