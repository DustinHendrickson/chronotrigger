; Numbers in the menus' texts: decimal, hexadecimal, the time played; and the names of items.

; @routine C2:F114 MenuNumberWrite
; WHAT IT DOES: Writes a number from memory in decimal digits.
; HOW: Turns it into decimal digits, then writes as many as are asked for.
; WAITS: no.
; Entry: how has the bytes of the number in bits 0 and 1, bit 3 to leave a blank for a 0 even in the last
; place, the digits less one in bits 4 to 6, bit 7 to write leading zeros, and the number's bank in the high
; byte; at is the place in the tile map, number the offset in the bank. Exit: the high byte of A is 0; the
; place behind the last digit.
    %at($C2F114, $C2F25E)
MenuNumberWrite:
    phb
    php
    rep #$30
    pha
    plb
    plb
    stx.b number_place
    sep #$20
    pha
    and.b #$03
    sta.b number_count
    stz.b number_count+1
    jsr.w MenuNumberToDecimal
    pla
    eor.b #$80
    sta.b number_format
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.b number_length
    phy
    jsr.w MenuDigitsWrite
    tyx
    ply
    plp
    plb
    rts

; @routine C2:F13F MenuNumberToDecimal
; WHAT IT DOES: Turns a binary number of up to three bytes into eight decimal digits.
; HOW: For every bit that is set its value is added from a table of the powers of 2, in the processor's
; decimal mode.
; WAITS: no.
; Entry: the number's offset and bank; how many bytes. Exit: the digits, two in a byte, the lowest first; the
; count is 0.
    %at($C2F13F, $C2F289)
MenuNumberToDecimal:
    php
    rep #$30
    stz.b block_width
    stz.b block_height
    ldx.b menu_zero
.L1:
    phy
    lda.w menu_work,y
    and.w #$00FF
    sta.b number_length
    ldy.w #$0008
.L2:
    lsr.b number_length
    bcc .L3
    sed
    clc
    lda.l bit_values_decimal,x
    adc.b block_width
    sta.b block_width
    lda.l bit_values_decimal+2,x
    adc.b block_height
    sta.b block_height
    cld
.L3:
    inx
    inx
    inx
    inx
    dey
    bne .L2
    ply
    iny
    dec.b number_count
    bne .L1
    plp
    rts

; @routine C2:F1DA MenuDigitsWrite
; WHAT IT DOES: Writes the decimal digits, the highest first.
; HOW: Begins in the middle of a byte when the number of digits is odd. At the last byte leading blanks end,
; unless bit 3 of the format says otherwise, so that a 0 shows.
; WAITS: no.
; Entry: the digits, how many less one, the format, the place in the tile map. Exit: the high byte of A is 0;
; the place behind the last digit.
    %at($C2F1DA, $C2F324)
MenuDigitsWrite:
    sep #$20
    pea.w $7E7E
    plb
    plb
    ldy.b number_place
    lda.b #$00
    xba
    lda.b number_length
    lsr a
    tax
    bcc .L2
.L1:
    lda.b block_width,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MenuDigitWrite
.L2:
    cpx.w #$0000
    bne .L3
    lda.b number_format
    and.b #$08
    bne .L3
    stz.b number_format
.L3:
    lda.b block_width,x
    jsr.w MenuDigitWrite
    dex
    bpl .L1
    rts

; @routine C2:F20B MenuDigitWrite
; WHAT IT DOES: Writes a decimal digit, or a blank for a leading zero.
; HOW: Bit 7 of the format is set as long as nothing but zeros has come and they are not to be shown.
; WAITS: no.
; Entry: the digit in the low four bits; the place in the tile map. Exit: the next place.
    %at($C2F20B, $C2F355)
MenuDigitWrite:
    and.b #$0F
    bne .L1
    bit.b number_format
    bpl .L1
    lda.b #$FF
    bra .L2
.L1:
    stz.b number_format
    clc
if !JP == 0
    adc.b #$D4
else
    adc.b #$73
endif
.L2:
    sta.w menu_work,y
    lda.b letter_attributes
    sta.w menu_work+1,y
    iny
    iny
    rts

; @routine C2:F227 MenuHexWrite
; WHAT IT DOES: Writes a number of up to four bytes in hexadecimal digits.
; HOW: Copies the number to the place of the decimal digits and writes from there.
; WAITS: no.
; Entry: how has the digits less one in the low byte and the number's bank in the high byte; at is the place
; in the tile map, number the offset in the bank. Exit: the place behind the last digit.
    %at($C2F227, $C2F371)
MenuHexWrite:
    phy
    phb
    php
    rep #$30
    pha
    plb
    plb
    stx.b number_place
    sta.b number_length
    lda.w menu_work,y
    sta.b block_width
    lda.w menu_work+2,y
    sta.b block_height
    pea.w $7E7E
    plb
    plb
    ldy.b number_place
    jsr.w MenuHexDigitsWrite
    tyx
    plp
    plb
    ply
    rts

; @routine C2:F24C MenuHexDigitsWrite
; WHAT IT DOES: Writes the hexadecimal digits, the highest first, zeros and all.
; HOW: Begins in the middle of a byte when the number of digits is odd.
; WAITS: no.
; Entry: the place in the tile map; the number, how many digits less one. Exit: the place behind the last
; digit.
    %at($C2F24C, $C2F396)
MenuHexDigitsWrite:
    php
    sep #$20
    tdc
    lda.b number_length
    lsr a
    tax
    bcc .L2
.L1:
    lda.b block_width,x
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w MenuHexDigitWrite
.L2:
    lda.b block_width,x
    jsr.w MenuHexDigitWrite
    dex
    bpl .L1
    plp
    rts

; @routine C2:F269 MenuHexDigitWrite
; WHAT IT DOES: Writes a hexadecimal digit.
; HOW: A table gives the tiles. It is the Japanese version's in both: in the American letters they are not
; digits.
; WAITS: no.
; Entry: the digit in the low four bits, a high byte of 0; the place in the tile map. Exit: the next place.
    %at($C2F269, $C2F3B3)
MenuHexDigitWrite:
    phx
    and.b #$0F
    tax
    lda.l hex_digit_tiles,x
    sta.w menu_work,y
    lda.b letter_attributes
    sta.w menu_work+1,y
    iny
    iny
    plx
    rts

; @routine C2:F28D MenuTimeWrite
; WHAT IT DOES: Writes the time played: hours and minutes with a mark between them.
; HOW: The clock is kept in single decimal digits: minutes, tens of them, hours, tens, hundreds. From a
; hundred hours on it shows 99 and 59. The two numbers go through the common number writer, two digits each.
; WAITS: no.
; Entry: the place in the tile map; the clock's offset in work RAM. Exit: the high byte is 0.
    %at($C2F28D, $C2F3D7)
MenuTimeWrite:
    php
    sep #$20
    lda.b #$63
    sta.b menu_work_22
    lda.b #$3B
    sta.b menu_work_22+1
    lda.w menu_work+4,y
    bne .L1
    jsr.w MenuTimeTwoDigits
    sta.b menu_work_22+1
    jsr.w MenuTimeTwoDigits
    sta.b menu_work_22
.L1:
    rep #$20
    ldy.w #$0022
    lda.w #$7E91
    jsr.w MenuNumberWrite
    lda.b text_tile
    and.w #$FF00
    ora.w #$002D
    sta.w menu_work,x
    inx
    inx
    rep #$20
    ldy.w #$0023
    lda.w #$7E91
    jsr.w MenuNumberWrite
    plp
    rts

; @routine C2:F2CC MenuTimeTwoDigits
; WHAT IT DOES: Makes a number of two of the clock's digits.
; HOW: The second digit times 10, plus the first.
; WAITS: no.
; Entry: the first digit's offset in work RAM. Exit: the number; the offset behind the two.
    %at($C2F2CC, $C2F416)
MenuTimeTwoDigits:
    lda.w menu_work+1,y
    asl a
    sta.b block_width
    asl a
    asl a
    adc.b block_width
    adc.w menu_work,y
    iny
    iny
    rts

; @routine C2:F2DC MenuItemNameWrite
; WHAT IT DOES: Writes an item's name.
; HOW: Finds the name and writes it as a text of its full length.
; WAITS: no.
; Entry: the item's number, the place in the tile map. Exit: the place behind the name.
    %at($C2F2DC, $C2F426)
MenuItemNameWrite:
    jsr.w MenuItemNameFind
    jmp.w MenuTextWrite

; @routine C2:F2E2 MenuItemNameFind
; WHAT IT DOES: Finds an item's name.
; HOW: The menu keeps a table of the names' offsets in work RAM.
; WAITS: no.
; Entry: the item's number. Exit: the names' bank in the high byte and their length in the low one; the
; name's offset.
    %at($C2F2E2, $C2F42C)
MenuItemNameFind:
    php
    rep #$30
    and.w #$00FF
    asl a
    tay
    lda.w item_names,y
    tay
    lda.w #ver($CC0B,$CC09)
    plp
    rts
