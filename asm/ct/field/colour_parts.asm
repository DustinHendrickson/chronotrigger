; The sums behind the fades: they darken or lighten some of the three parts of a run of colours and write
; the outcome to the palette that is shown. The level is in the first factor of the multiplier already. A
; colour is 5 bits of red, 5 of green, 5 of blue, from the lowest bit up.

; @routine FD:E64F FieldDarkenAll
; WHAT IT DOES: Darkens red, green and blue of a run of colours.
; HOW: Each part times the level, by 256. A number of colours of 0 would mean 65536, here and in the
; routines after it.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE64F, $FDE64F)
FieldDarkenAll:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    xba
    lda.l screen_palettes,x
    and.b #$1F
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E6A1 FieldDarkenBlue
; WHAT IT DOES: Darkens the blue of a run of colours.
; HOW: Blue times the level, by 256; red and green stay.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE6A1, $FDE6A1)
FieldDarkenBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    xba
    rep #$20
    and.w #$7C00
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03FF
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E6D1 FieldDarkenGreen
; WHAT IT DOES: Darkens the green of a run of colours.
; HOW: Green times the level, by 256; red and blue stay.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE6D1, $FDE6D1)
FieldDarkenGreen:
    lda.w palette_slot_count,y
    tay
.L1:
    rep #$20
    lda.l screen_palettes,x
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E708 FieldDarkenRed
; WHAT IT DOES: Darkens the red of a run of colours.
; HOW: Red times the level, by 256; green and blue stay.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE708, $FDE708)
FieldDarkenRed:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes,x
    and.b #$1F
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    rep #$20
    and.w #$001F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$7FE0
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    lda.b #$00
    xba
    rts

; @routine FD:E73A FieldDarkenRedBlue
; WHAT IT DOES: Darkens red and blue of a run of colours.
; HOW: Both times the level, by 256; green stays.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE73A, $FDE73A)
FieldDarkenRedBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    xba
    lda.l screen_palettes,x
    and.b #$1F
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E779 FieldDarkenRedGreen
; WHAT IT DOES: Darkens red and green of a run of colours.
; HOW: Both times the level, by 256; blue stays.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE779, $FDE779)
FieldDarkenRedGreen:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    xba
    lda.l screen_palettes,x
    and.b #$1F
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E7C0 FieldDarkenGreenBlue
; WHAT IT DOES: Darkens green and blue of a run of colours.
; HOW: Both times the level, by 256; red stays.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE7C0, $FDE7C0)
FieldDarkenGreenBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    xba
    lda.l screen_palettes,x
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E8D7 FieldLightenAll
; WHAT IT DOES: Lightens red, green and blue of a run of colours toward white.
; HOW: To each part comes what it lacks to its full value, times the level, by 256. A number of colours of
; 0 would mean 65536, here and in the routines after it.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE8D7, $FDE8D7)
FieldLightenAll:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.b effect_scratch_colour+1
    eor.b #$7C
    sta.w WRMPYB
    lda.b effect_scratch_colour+1
    clc
    adc.w RDMPYH
    xba
    lda.l screen_palettes,x
    and.b #$1F
    sta.b effect_scratch_colour
    eor.b #$1F
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.b effect_scratch_word
    eor.b #$F8
    sta.w WRMPYB
    lda.b effect_scratch_word
    clc
    adc.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E935 FieldLightenBlue
; WHAT IT DOES: Lightens the blue of a run of colours.
; HOW: To blue comes what it lacks to its full value, times the level, by 256. Only the high byte of the
; shown colour is written: its low byte, red and part of green, stays as it was shown before.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE935, $FDE935)
FieldLightenBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.b effect_scratch_colour
    eor.b #$7C
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    and.b #$7C
    sta.b effect_scratch_colour
    lda.l screen_palettes+1,x
    and.b #$03
    ora.b effect_scratch_colour
    sta.l shown_palettes+1,x
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E962 FieldLightenRed
; WHAT IT DOES: Lightens the red of a run of colours.
; HOW: To red comes what it lacks to its full value, times the level, by 256. Only the low byte of the
; shown colour is written.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE962, $FDE962)
FieldLightenRed:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes,x
    and.b #$1F
    sta.b effect_scratch_colour
    eor.b #$1F
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    and.b #$1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.b #$E0
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E98F FieldLightenGreen
; WHAT IT DOES: Lightens the green of a run of colours.
; HOW: To green comes what it lacks to its full value, times the level, by 256; red and blue stay.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE98F, $FDE98F)
FieldLightenGreen:
    lda.w palette_slot_count,y
    tay
.L1:
    rep #$20
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.b effect_scratch_colour
    eor.b #$F8
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$7C1F
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:E9CA FieldLightenRedBlue
; WHAT IT DOES: Lightens red and blue of a run of colours.
; HOW: To each comes what it lacks to its full value, times the level, by 256; green stays.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDE9CA, $FDE9CA)
FieldLightenRedBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.b effect_scratch_colour
    eor.b #$7C
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    xba
    lda.l screen_palettes,x
    and.b #$1F
    sta.b effect_scratch_colour
    eor.b #$1F
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    rep #$20
    and.w #$7C1F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:EA11 FieldLightenGreenBlue
; WHAT IT DOES: Lightens green and blue of a run of colours. Red is lost.
; HOW: To each comes what it lacks to its full value, times the level, by 256. The original never puts red
; back in, so the colours show without any; blue and red together have it right.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDEA11, $FDEA11)
FieldLightenGreenBlue:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes+1,x
    and.b #$7C
    sta.b effect_scratch_colour
    eor.b #$7C
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    xba
    rep #$20
    and.w #$7C00
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.b effect_scratch_word
    eor.b #$F8
    sta.w WRMPYB
    lda.b effect_scratch_word
    clc
    adc.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts

; @routine FD:EA5C FieldLightenRedGreen
; WHAT IT DOES: Lightens red and green of a run of colours. Blue is lost.
; HOW: To each comes what it lacks to its full value, times the level, by 256. The original never puts blue
; back in, so the colours show without any.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the number of colours (it is 0), the offset of the
; first colour, and the slot. Exit: nothing.
    %at($FDEA5C, $FDEA5C)
FieldLightenRedGreen:
    lda.w palette_slot_count,y
    tay
.L1:
    lda.l screen_palettes,x
    and.b #$1F
    sta.b effect_scratch_colour
    eor.b #$1F
    sta.w WRMPYB
    lda.b effect_scratch_colour
    clc
    adc.w RDMPYH
    rep #$20
    and.w #$001F
    sta.b effect_scratch_colour
    lda.l screen_palettes,x
    and.w #$03E0
    lsr a
    lsr a
    sep #$20
    sta.b effect_scratch_word
    eor.b #$F8
    sta.w WRMPYB
    lda.b effect_scratch_word
    clc
    adc.w RDMPYH
    and.b #$F8
    rep #$20
    asl a
    asl a
    ora.b effect_scratch_colour
    sta.l shown_palettes,x
    sep #$20
    inx
    inx
    dey
    bne .L1
    rts
