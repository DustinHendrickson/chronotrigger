; Drawing one letter of a text into tiles in work RAM.
; A letter is 12 rows of up to 12 dots in four colours.

; @routine C2:5DC4 WorldTextDrawLetter
; WHAT IT DOES: Draws one letter where the text's pen stands, and moves the pen on by the letter's width.
; HOW: The font is in two parts: 8 dots of every letter, and the 4 dots on their right, of which
; two letters share a byte. The pen counts dots: its low three bits are the shift inside a
; tile, the rest the tile. The rows go 8 dots down into the picture. The low four bits of the
; text's style choose tiles of 16 or 32 bytes. The US version has a table of widths, from
; letter $A0 on; it is read for smaller numbers too, 256 further on. In the Japanese version every letter is
; 12 dots wide.
; WAITS: no.
; Entry: the glyph's number and the pen are noted. Exit: A, whose high byte is 0.
    %at($C25DC4, $C25D88)
WorldTextDrawLetter:
    rep #$20
    lda.b text_letter
    asl a
    asl a
    asl a
    sta.b text_long_step
    asl a
    adc.b text_long_step
    clc
    adc.w #$2060
    sta.b text_font_wide_part
    lda.b text_letter
    lsr a
    asl a
    asl a
    asl a
    sta.b text_long_step
    asl a
    adc.b text_long_step
    clc
    adc.w #ver($3860,$6860)
    sta.b text_font_narrow_part
    lda.b text_pixel_x
    and.w #$0007
    sta.b text_insert_value_high
    lda.b text_letters_pointer
    clc
    adc.w #$0008
    sta.b text_draw_place
    sep #$20
    lda.b text_letters_pointer_bank
    sta.b text_draw_place+2
    lda.b #$FF
    sta.b text_font_wide_part+2
    sta.b text_font_narrow_part+2
    lda.b text_pixel_x
    and.b #$F8
    lsr a
    lsr a
    sta.b text_tile_index
    stz.b text_tile_index+1
    lda.b text_letter
    sta.b text_letter_low
    lda.b text_manner
    and.b #$0F
    bne .L1
    jsr.w WorldTextDrawRows
if !JP == 0
    bra .L2
else
    bra .L3
endif
.L1:
    jsr.w WorldTextDrawRowsDeep
if !JP == 0
.L2:
    lda.b #$00
    xba
    sec
    lda.b text_letter
    sbc.b #$A0
    tax
endif
.L3:
    clc
if !JP == 0
    lda.l text_letter_widths,x
    adc.b text_pixel_x
else
    lda.b text_pixel_x
    adc.b #$0C
endif
    sta.b text_pixel_x
    inc.b text_letters_in_line
    lda.b #$00
    xba
    rts

; @routine C2:5E36 WorldTextDrawRows
; WHAT IT DOES: Draws the 12 rows of a letter into tiles of four colours.
; HOW: Four rows into the lower half of a tile, then on to the tile below, a line of 16 tiles
; further on, and eight more. A row is two bytes, one for each bit of the colour.
; WAITS: no.
; Entry: the places in the font and the picture are noted. Exit: nothing.
    %at($C25E36, $C25DEF)
WorldTextDrawRows:
    phb
    lda.b #$C2
    pha
    plb
    lda.b #$04
    sta.b text_insert_value
    stz.b text_digits_made
    stz.b text_letter_row_high
.L1:
    jsr.w WorldTextDrawRow
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    jsr.w WorldTextDrawRow
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    dec.b text_insert_value
    bne .L1
    rep #$20
    lda.b text_draw_place
    clc
    adc.w #$00F0
    sta.b text_draw_place
    sep #$20
    lda.b #$08
    sta.b text_insert_value
.L2:
    jsr.w WorldTextDrawRow
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    jsr.w WorldTextDrawRow
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    dec.b text_insert_value
    bne .L2
    plb
    rts

; @routine C2:5E89 WorldTextDrawRow
; WHAT IT DOES: Draws one byte row of a letter into tiles of four colours.
; HOW: Puts the letter's 12 dots together, takes the high or the low half of the shared byte
; by the letter's number, and leaves the shifting to one of eight routines.
; WAITS: no.
; Entry: the places in the font and the picture are noted. Exit: nothing.
    %at($C25E89, $C25E42)
WorldTextDrawRow:
    ldy.b text_digits_made
    lda.b [text_font_wide_part],y
    xba
    lda.b text_letter_low
    lsr a
    bcc .L1
    lda.b [text_font_narrow_part],y
    asl a
    asl a
    asl a
    asl a
    bra .L2
.L1:
    lda.b [text_font_narrow_part],y
    and.b #$F0
.L2:
    rep #$20
    tay
    stz.b text_dots_over
    lda.b text_insert_value_high
    and.w #$00FF
    asl a
    tax
    tya
    jmp.w (WorldTextRowShift,x)

; @routine C2:5EBF WorldTextRowShift0
; WHAT IT DOES: Draws a row that begins at the edge of a tile.
; HOW: The right part first, then the left one; what was there is written over.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25EBF, $C25E78)
WorldTextRowShift0:
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_four_colours_next,x
    sta.b [text_draw_place],y
    ldy.w text_columns_four_colours,x
    xba
    sta.b [text_draw_place],y
    rts

; @routine C2:5ECF WorldTextRowShift4
; WHAT IT DOES: Draws a row that begins 4 dots into a tile.
; HOW: One shift, and on to the routine for 3.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25ECF, $C25E88)
WorldTextRowShift4:
    lsr a

; @routine C2:5ED0 WorldTextRowShift3
; WHAT IT DOES: Draws a row that begins 3 dots into a tile.
; HOW: One shift, and on to the routine for 2.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25ED0, $C25E89)
WorldTextRowShift3:
    lsr a

; @routine C2:5ED1 WorldTextRowShift2
; WHAT IT DOES: Draws a row that begins 2 dots into a tile.
; HOW: One shift, and on to the routine for 1.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25ED1, $C25E8A)
WorldTextRowShift2:
    lsr a

; @routine C2:5ED2 WorldTextRowShift1
; WHAT IT DOES: Draws a row that begins 1 dot into a tile, or further in after the shifts of
; the routines before it.
; HOW: The tile on the right is written over, the one on the left keeps the dots it has.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25ED2, $C25E8B)
WorldTextRowShift1:
    lsr a
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_four_colours_next,x
    sta.b [text_draw_place],y
    ldy.w text_columns_four_colours,x
    xba
    ora.b [text_draw_place],y
    sta.b [text_draw_place],y
    rts

; @routine C2:5EE5 WorldTextRowShift5
; WHAT IT DOES: Draws a row that begins 5 dots into a tile.
; HOW: Shifts to the left instead, three times in all, and starts a tile further on: one
; shift here, and on to the routine for 6.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25EE5, $C25E9E)
WorldTextRowShift5:
    asl a
    rol.b text_dots_over

; @routine C2:5EE8 WorldTextRowShift6
; WHAT IT DOES: Draws a row that begins 6 dots into a tile.
; HOW: One shift to the left, and on to the routine for 7.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25EE8, $C25EA1)
WorldTextRowShift6:
    asl a
    rol.b text_dots_over

; @routine C2:5EEB WorldTextRowShift7
; WHAT IT DOES: Draws a row that begins 7 dots into a tile, or less far in after the shifts of
; the routines before it.
; HOW: The row reaches into three tiles. The first keeps the dots it has.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25EEB, $C25EA4)
WorldTextRowShift7:
    asl a
    rol.b text_dots_over
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_four_colours_after,x
    sta.b [text_draw_place],y
    ldy.w text_columns_four_colours_next,x
    xba
    sta.b [text_draw_place],y
    ldy.w text_columns_four_colours,x
    lda.b text_dots_over
    ora.b [text_draw_place],y
    sta.b [text_draw_place],y
    rts

; @routine C2:5F07 WorldTextDrawRowsDeep
; WHAT IT DOES: Draws the 12 rows of a letter into tiles of 16 colours, of which it uses the first four.
; HOW: As for tiles of four colours, with a line of tiles twice as long.
; WAITS: no.
; Entry: the places in the font and the picture are noted. Exit: nothing.
    %at($C25F07, $C25EC0)
WorldTextDrawRowsDeep:
    phb
    lda.b #$C2
    pha
    plb
    lda.b #$04
    sta.b text_insert_value
    stz.b text_digits_made
    stz.b text_letter_row_high
.L1:
    jsr.w WorldTextDrawRowDeep
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    jsr.w WorldTextDrawRowDeep
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    dec.b text_insert_value
    bne .L1
    rep #$20
    clc
    lda.b text_draw_place
    adc.w #$01F0
    sta.b text_draw_place
    sep #$20
    lda.b #$08
    sta.b text_insert_value
.L2:
    jsr.w WorldTextDrawRowDeep
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    jsr.w WorldTextDrawRowDeep
    rep #$20
    inc.b text_digits_made
    inc.b text_draw_place
    sep #$20
    dec.b text_insert_value
    bne .L2
    plb
    rts

; @routine C2:5F5A WorldTextDrawRowDeep
; WHAT IT DOES: Draws one byte row of a letter into tiles of 16 colours.
; HOW: As for tiles of four colours, with eight routines of its own.
; WAITS: no.
; Entry: the places in the font and the picture are noted. Exit: nothing.
    %at($C25F5A, $C25F13)
WorldTextDrawRowDeep:
    ldy.b text_digits_made
    lda.b [text_font_wide_part],y
    xba
    lda.b text_letter_low
    lsr a
    bcc .L1
    lda.b [text_font_narrow_part],y
    asl a
    asl a
    asl a
    asl a
    bra .L2
.L1:
    lda.b [text_font_narrow_part],y
    and.b #$F0
.L2:
    rep #$20
    tay
    stz.b text_dots_over
    lda.b text_insert_value_high
    and.w #$00FF
    asl a
    tax
    tya
    jmp.w (WorldTextDeepShift,x)

; @routine C2:5F90 WorldTextDeepShift0
; WHAT IT DOES: Draws a row that begins at the edge of a tile of 16 colours.
; HOW: The right part first, then the left one; what was there is written over.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25F90, $C25F49)
WorldTextDeepShift0:
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_sixteen_colours_next,x
    sta.b [text_draw_place],y
    ldy.w text_columns_sixteen_colours,x
    xba
    sta.b [text_draw_place],y
    rts

; @routine C2:5FA0 WorldTextDeepShift4
; WHAT IT DOES: Draws a row that begins 4 dots into a tile of 16 colours.
; HOW: One shift, and on to the routine for 3.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FA0, $C25F59)
WorldTextDeepShift4:
    lsr a

; @routine C2:5FA1 WorldTextDeepShift3
; WHAT IT DOES: Draws a row that begins 3 dots into a tile of 16 colours.
; HOW: One shift, and on to the routine for 2.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FA1, $C25F5A)
WorldTextDeepShift3:
    lsr a

; @routine C2:5FA2 WorldTextDeepShift2
; WHAT IT DOES: Draws a row that begins 2 dots into a tile of 16 colours.
; HOW: One shift, and on to the routine for 1.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FA2, $C25F5B)
WorldTextDeepShift2:
    lsr a

; @routine C2:5FA3 WorldTextDeepShift1
; WHAT IT DOES: Draws a row that begins 1 dot into a tile of 16 colours, or further in after
; the shifts of the routines before it.
; HOW: The tile on the right is written over, the one on the left keeps the dots it has.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FA3, $C25F5C)
WorldTextDeepShift1:
    lsr a
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_sixteen_colours_next,x
    sta.b [text_draw_place],y
    ldy.w text_columns_sixteen_colours,x
    xba
    ora.b [text_draw_place],y
    sta.b [text_draw_place],y
    rts

; @routine C2:5FB6 WorldTextDeepShift5
; WHAT IT DOES: Draws a row that begins 5 dots into a tile of 16 colours.
; HOW: Shifts to the left instead, three times in all, and starts a tile further on: one
; shift here, and on to the routine for 6.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FB6, $C25F6F)
WorldTextDeepShift5:
    asl a
    rol.b text_dots_over

; @routine C2:5FB9 WorldTextDeepShift6
; WHAT IT DOES: Draws a row that begins 6 dots into a tile of 16 colours.
; HOW: One shift to the left, and on to the routine for 7.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FB9, $C25F72)
WorldTextDeepShift6:
    asl a
    rol.b text_dots_over

; @routine C2:5FBC WorldTextDeepShift7
; WHAT IT DOES: Draws a row that begins 7 dots into a tile of 16 colours, or less far in after
; the shifts of the routines before it.
; HOW: The row reaches into three tiles. The first keeps the dots it has.
; WAITS: no.
; Entry: A, the 12 dots. Exit: nothing.
    %at($C25FBC, $C25F75)
WorldTextDeepShift7:
    asl a
    rol.b text_dots_over
    sep #$20
    ldx.b text_tile_index
    ldy.w text_columns_sixteen_colours_after,x
    sta.b [text_draw_place],y
    ldy.w text_columns_sixteen_colours_next,x
    xba
    sta.b [text_draw_place],y
    ldy.w text_columns_sixteen_colours,x
    lda.b text_dots_over
    ora.b [text_draw_place],y
    sta.b [text_draw_place],y
    rts

; The jump table of WorldTextDrawRow.
    %at($C25EAF, $C25E68)
WorldTextRowShift:
    dw lo16(WorldTextRowShift0)
    dw lo16(WorldTextRowShift1)
    dw lo16(WorldTextRowShift2)
    dw lo16(WorldTextRowShift3)
    dw lo16(WorldTextRowShift4)
    dw lo16(WorldTextRowShift5)
    dw lo16(WorldTextRowShift6)
    dw lo16(WorldTextRowShift7)

; The jump table of WorldTextDrawRowDeep.
    %at($C25F80, $C25F39)
WorldTextDeepShift:
    dw lo16(WorldTextDeepShift0)
    dw lo16(WorldTextDeepShift1)
    dw lo16(WorldTextDeepShift2)
    dw lo16(WorldTextDeepShift3)
    dw lo16(WorldTextDeepShift4)
    dw lo16(WorldTextDeepShift5)
    dw lo16(WorldTextDeepShift6)
    dw lo16(WorldTextDeepShift7)
