; Numbers for the texts: taken apart into digits, and their leading zeros left out.

; @routine C2:5CC0 WorldTextHexPair
; WHAT IT DOES: Adds the two base 16 digits of a byte to the glyphs of a number.
; HOW: A table gives each digit's glyph; one whose number needs two bytes is written high byte
; first. The place in the list moves on with it.
; WAITS: no.
; Entry: the byte and the place in the list are noted. Exit: nothing.
    %at($C25CC0, $C25C95)
WorldTextHexPair:
    rep #$20
    lda.b text_digits_made
    and.w #$00F0
    lsr a
    lsr a
    lsr a
    tax
    lda.l text_hex_digit_letters,x
    ldx.b text_insert_value_high
    cmp.w #$0100
    bcc .L1
    xba
    sta.b text_digits,x
    inc.b text_insert_value_high
    inc.b text_insert_value_high
    bra .L2
.L1:
    sta.b text_digits,x
    inc.b text_insert_value_high
.L2:
    lda.b text_digits_made
    and.w #$000F
    asl a
    tax
    lda.l text_hex_digit_letters,x
    ldx.b text_insert_value_high
    cmp.w #$0100
    bcc .L3
    xba
    sta.b text_digits,x
    inc.b text_insert_value_high
    inc.b text_insert_value_high
    bra .L4
.L3:
    sta.b text_digits,x
    inc.b text_insert_value_high
.L4:
    rts

; @routine C2:5D56 WorldTextTrimEight
; WHAT IT DOES: Leaves out the leading zeros of a number of eight digits.
; HOW: While the first digit is 0 the others move to the front. After three it goes on in the
; routine for five digits. The last digit stays, even if it is 0.
; WAITS: no.
; Entry: the digits stand at $0240. Exit: A, how many are left.
    %at($C25D56, $C25D1A)
WorldTextTrimEight:
    sep #$20
    ldy.w #$0008
    lda.b text_digits
    bne WorldTextTrimCount
    lda.b text_digits+1
    sta.b text_digits
    ldx.b text_digits+2
    stx.b text_digits+1
    ldx.b text_digits+4
    stx.b text_digits+3
    ldx.b text_digits+6
    stx.b text_digits+5
    dey
    lda.b text_digits
    bne WorldTextTrimCount
    ldx.b text_digits+1
    stx.b text_digits
    ldx.b text_digits+3
    stx.b text_digits+2
    ldx.b text_digits+5
    stx.b text_digits+4
    dey
    lda.b text_digits
    bne WorldTextTrimCount
    lda.b text_digits+1
    sta.b text_digits
    ldx.b text_digits+2
    stx.b text_digits+1
    ldx.b text_digits+4
    stx.b text_digits+3

; @routine C2:5D91 WorldTextTrimFive
; WHAT IT DOES: Leaves out the leading zeros of a number of five digits.
; HOW: The same twice, and on in the routine for three digits.
; WAITS: no.
; Entry: the digits stand at $0240. Exit: A, how many are left.
    %at($C25D91, $C25D55)
WorldTextTrimFive:
    ldy.w #$0005
    lda.b text_digits
    bne WorldTextTrimCount
    ldx.b text_digits+1
    stx.b text_digits
    ldx.b text_digits+3
    stx.b text_digits+2
    dey
    lda.b text_digits
    bne WorldTextTrimCount
    lda.b text_digits+1
    sta.b text_digits
    ldx.b text_digits+2
    stx.b text_digits+1

; @routine C2:5DAD WorldTextTrimThree
; WHAT IT DOES: Leaves out the leading zeros of a number of three digits.
; HOW: The same twice. One digit always stays.
; WAITS: no.
; Entry: the digits stand at $0240. Exit: A, how many are left.
    %at($C25DAD, $C25D71)
WorldTextTrimThree:
    ldy.w #$0003
    lda.b text_digits
    bne WorldTextTrimCount
    ldx.b text_digits+1
    stx.b text_digits
    dey
    lda.b text_digits
    bne WorldTextTrimCount
    lda.b text_digits+1
    sta.b text_digits
    dey

; @routine C2:5DC2 WorldTextTrimCount
; WHAT IT DOES: Hands back how many digits are left.
; HOW: The common end of the three routines before it.
; WAITS: no.
; Entry: Y, the digits. Exit: A, the same.
    %at($C25DC2, $C25D86)
WorldTextTrimCount:
    tya
    rts

; @routine C2:614B WorldDivideByBits
; WHAT IT DOES: Finds one decimal digit of a number, or two: how often a step fits into it.
; HOW: Subtracts the step if it fits, shifts the answer into the result, halves the step and
; goes on for as many bits as asked. The step is begun at the digit's value times 8, 4 or 2.
; With a 16-bit A everything is a word: the number, the step and the result.
; WAITS: no.
; Entry: A, the number; Y, the bits; the step is noted. Exit: A, what is left; Y is 4, for the next digit.
    %at($C2614B, $C2609F)
WorldDivideByBits:
    stz.b text_digit_found
.L1:
    cmp.b text_insert_value_high
    bcc .L2
    sbc.b text_insert_value_high
.L2:
    rol.b text_digit_found
    lsr.b text_insert_value_high
    dey
    bne .L1
    ldy.w #$0004
    rts

; @routine C2:615E WorldTextDigitsOfByte
; WHAT IT DOES: Takes a byte apart into its three decimal digits.
; HOW: Two bits of answer for the hundreds, four for the tens; what is left is the units. Each
; answer is stored as a word, whose second byte the next one writes over.
; WAITS: no.
; Entry: the number is noted. Exit: nothing.
    %at($C2615E, $C260B2)
WorldTextDigitsOfByte:
    sep #$20
    lda.b text_insert_value
    ldy.w #$0002
    ldx.w #$00C8
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_digits_made
    ldx.w #$0050
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_letter_row_high
    sta.b text_letter_low
    rts

; @routine C2:6180 WorldTextDigitsOfWord
; WHAT IT DOES: Takes a 16-bit number apart into its five decimal digits.
; HOW: Three bits of answer for the ten thousands and four for each digit after it; what is left
; is the units.
; WAITS: no.
; Entry: the number is noted. Exit: nothing.
    %at($C26180, $C260D4)
WorldTextDigitsOfWord:
    rep #$20
    lda.b text_insert_value
    ldy.w #$0003
    ldx.w #$9C40
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_digits_made
    ldx.w #$1F40
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_letter_row_high
    ldx.w #$0320
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_letter_low
    ldx.w #$0050
    stx.b text_insert_value_high
    jsr.w WorldDivideByBits
    ldx.b text_digit_found
    stx.b text_dots_over
    sta.b text_dots_over+1
    tdc
    sep #$20
    rts

; @routine C2:61BD WorldTextDigitsOfLong
; WHAT IT DOES: Takes a 24-bit number apart into its eight decimal digits.
; HOW: One bit of answer for the ten millions and four for each digit after it; what is left is
; the units.
; WAITS: no.
; Entry: the number is noted. Exit: nothing.
    %at($C261BD, $C26111)
WorldTextDigitsOfLong:
    sep #$20
    ldy.w #$0001
    ldx.w #$9680
    stx.b text_long_step
    lda.b #$98
    sta.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_digits_made
    ldx.w #$1200
    stx.b text_long_step
    lda.b #$7A
    sta.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_letter_row_high
    ldx.w #$3500
    stx.b text_long_step
    lda.b #$0C
    sta.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_letter_low
    ldx.w #$3880
    stx.b text_long_step
    lda.b #$01
    sta.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_dots_over
    ldx.w #$1F40
    stx.b text_long_step
    stz.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_dots_over+1
    ldx.w #$0320
    stx.b text_long_step
    stz.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_digit_found
    ldx.w #$0050
    stx.b text_long_step
    stz.b text_tile_index
    jsr.w WorldDivideLongByBits
    ldx.b text_long_digit_found
    stx.b text_digit_found+1
    lda.b text_insert_value
    sta.b text_digits_made+7
    rts

; @routine C2:6231 WorldDivideLongByBits
; WHAT IT DOES: Finds one decimal digit of a 24-bit number.
; HOW: Tries whether the step fits, subtracts it if so, shifts the answer into the result, halves the
; step and goes on for as many bits as asked.
; WAITS: no.
; Entry: Y, the bits; the number and the step are noted. Exit: Y is 4, for the next digit.
    %at($C26231, $C26185)
WorldDivideLongByBits:
    stz.b text_long_digit_found
.L1:
    sec
    lda.b text_insert_value
    sbc.b text_long_step
    lda.b text_insert_value+1
    sbc.b text_long_step+1
    lda.b text_insert_value_high
    sbc.b text_tile_index
    bcc .L2
    lda.b text_insert_value
    sbc.b text_long_step
    sta.b text_insert_value
    lda.b text_insert_value+1
    sbc.b text_long_step+1
    sta.b text_insert_value+1
    lda.b text_insert_value_high
    sbc.b text_tile_index
    sta.b text_insert_value_high
.L2:
    rol.b text_long_digit_found
    lsr.b text_tile_index
    ror.b text_long_step+1
    ror.b text_long_step
    dey
    bne .L1
    ldy.w #$0004
    rts
