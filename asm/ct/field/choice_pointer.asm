; choice_pointer.c: the pointer beside the lines of the text window when the
; player has to choose. It is two by two tiles at the left edge of one of the
; four lines; the other lines get back the letters' tiles that stand there.
; A copy of the same small routines from an older state of the game is left
; over at the end.

; @routine C0:F05E FieldShowChoicePointer
; WHAT IT DOES: Shows the pointer at the line of the text window that is chosen now, and
; takes it away from the others.
; HOW: Lines 0 to 3 have the pointer. Any other number means that the choice is made: all
; four lines get their letters back, and the number is set so that this is not done again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F05E, $C0F05E)
FieldShowChoicePointer:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.b #$80
    sta.b VMAIN
    lda.w choice_line
    beq .L1
    dec a
    beq .L5
    dec a
    beq .L4
    dec a
    beq .L2
    jsr.w FieldClearChoiceLine1
    jsr.w FieldClearChoiceLine2
    jsr.w FieldClearChoiceLine3
    jsr.w FieldClearChoiceLine4
    pld
    lda.b #$80
    sta.b choice_line
    rts
.L1:
    jsr.w FieldClearChoiceLine2
    jsr.w FieldClearChoiceLine3
    jsr.w FieldClearChoiceLine4
    ldx.w #$1C02
    stx.b VMADDL
    ldx.w #$28FC
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1C22
    stx.b VMADDL
    ldx.w #$28FE
    bra .L3
.L2:
    jsr.w FieldClearChoiceLine1
    jsr.w FieldClearChoiceLine2
    jsr.w FieldClearChoiceLine3
    ldx.w #$1CC2
    stx.b VMADDL
    ldx.w #$28FC
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1CE2
    stx.b VMADDL
    ldx.w #$28FE
.L3:
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    pld
    rts
.L4:
    jsr.w FieldClearChoiceLine1
    jsr.w FieldClearChoiceLine2
    jsr.w FieldClearChoiceLine4
    ldx.w #$1C82
    stx.b VMADDL
    ldx.w #$28FC
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1CA2
    stx.b VMADDL
    ldx.w #$28FE
    bra .L3
.L5:
    jsr.w FieldClearChoiceLine1
    jsr.w FieldClearChoiceLine3
    jsr.w FieldClearChoiceLine4
    ldx.w #$1C42
    stx.b VMADDL
    ldx.w #$28FC
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1C62
    stx.b VMADDL
    ldx.w #$28FE
    bra .L3

; @routine C0:F110 FieldClearChoiceLine4
; WHAT IT DOES: Gives the start of the window's fourth line its letters back.
; HOW: Two tiles above two; the tile numbers follow the letters' layout.
; WAITS: no.
; Entry: the video RAM port counts by words. Exit: nothing.
    %at($C0F110, $C0F110)
FieldClearChoiceLine4:
    ldx.w #$1CC2
    stx.b VMADDL
    ldx.w #$29C2
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1CE2
    stx.b VMADDL
    ldx.w #$29D2

; @routine C0:F125 FieldPutLowerPair
; WHAT IT DOES: Writes the lower two tiles of a line's start in the text window.
; HOW: A tile and the one after it, to the video RAM port. The four routines that clear a
; line all end here.
; WAITS: no.
; Entry: X the first tile, the port at its place. Exit: nothing.
    %at($C0F125, $C0F125)
FieldPutLowerPair:
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    rts

; @routine C0:F12B FieldClearChoiceLine3
; WHAT IT DOES: Gives the start of the window's third line its letters back.
; HOW: As for the fourth line.
; WAITS: no.
; Entry: the video RAM port counts by words. Exit: nothing.
    %at($C0F12B, $C0F12B)
FieldClearChoiceLine3:
    ldx.w #$1C82
    stx.b VMADDL
    ldx.w #$2982
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1CA2
    stx.b VMADDL
    ldx.w #$2992
    bra FieldPutLowerPair

; @routine C0:F142 FieldClearChoiceLine2
; WHAT IT DOES: Gives the start of the window's second line its letters back.
; HOW: As for the fourth line.
; WAITS: no.
; Entry: the video RAM port counts by words. Exit: nothing.
    %at($C0F142, $C0F142)
FieldClearChoiceLine2:
    ldx.w #$1C42
    stx.b VMADDL
    ldx.w #$2942
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1C62
    stx.b VMADDL
    ldx.w #$2952
    bra FieldPutLowerPair

; @routine C0:F159 FieldClearChoiceLine1
; WHAT IT DOES: Gives the start of the window's first line its letters back.
; HOW: As for the fourth line.
; WAITS: no.
; Entry: the video RAM port counts by words. Exit: nothing.
    %at($C0F159, $C0F159)
FieldClearChoiceLine1:
    ldx.w #$1C02
    stx.b VMADDL
    ldx.w #$2902
    stx.b VMDATAL
    inx
    stx.b VMDATAL
    ldx.w #$1C22
    stx.b VMADDL
    ldx.w #$2912
    bra FieldPutLowerPair

; @routine C0:F18B FieldOldClearChoiceLine4
; WHAT IT DOES: A leftover copy of the routine that clears the fourth line. Nothing is
; known to call it.
; HOW: The same values; without the direct page of the ports they go to work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F18B, $C0F18B)
FieldOldClearChoiceLine4:
    ldx.w #$1CC2
    stx.b stray_port_address
    ldx.w #$29C2
    stx.b stray_port_data
    inx
    stx.b stray_port_data
    ldx.w #$1CE2
    stx.b stray_port_address
    ldx.w #$29D2

; @routine C0:F1A0 FieldOldPutLowerPair
; WHAT IT DOES: The end of the leftover copies: a tile and the one after it. Only they
; come here.
; HOW: Both are written to the same place.
; WAITS: no.
; Entry: X the first tile. Exit: nothing.
    %at($C0F1A0, $C0F1A0)
FieldOldPutLowerPair:
    stx.b stray_port_data
    inx
    stx.b stray_port_data
    rts

; @routine C0:F1A6 FieldOldClearChoiceLine3
; WHAT IT DOES: A leftover copy of the routine that clears the third line. Nothing is
; known to call it.
; HOW: The same values; without the direct page of the ports they go to work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F1A6, $C0F1A6)
FieldOldClearChoiceLine3:
    ldx.w #$1C82
    stx.b stray_port_address
    ldx.w #$2982
    stx.b stray_port_data
    inx
    stx.b stray_port_data
    ldx.w #$1CA2
    stx.b stray_port_address
    ldx.w #$2992
    bra FieldOldPutLowerPair

; @routine C0:F1BD FieldOldClearChoiceLine2
; WHAT IT DOES: A leftover copy of the routine that clears the second line. Nothing is
; known to call it.
; HOW: The same values; without the direct page of the ports they go to work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F1BD, $C0F1BD)
FieldOldClearChoiceLine2:
    ldx.w #$1C42
    stx.b stray_port_address
    ldx.w #$2942
    stx.b stray_port_data
    inx
    stx.b stray_port_data
    ldx.w #$1C62
    stx.b stray_port_address
    ldx.w #$2952
    bra FieldOldPutLowerPair

; @routine C0:F1D4 FieldOldClearChoiceLine1
; WHAT IT DOES: A leftover copy of the routine that clears the first line. Nothing is
; known to call it.
; HOW: The same values; without the direct page of the ports they go to work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0F1D4, $C0F1D4)
FieldOldClearChoiceLine1:
    ldx.w #$1C02
    stx.b stray_port_address
    ldx.w #$2902
    stx.b stray_port_data
    inx
    stx.b stray_port_data
    ldx.w #$1C22
    stx.b stray_port_address
    ldx.w #$2912
    bra FieldOldPutLowerPair
