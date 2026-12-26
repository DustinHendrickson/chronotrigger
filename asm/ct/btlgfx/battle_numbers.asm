; The battle display's sums: multiply, divide and shifts, numbers into digits, sine and angles,
; and the splitting of text into letters and the marks that stand above them.

; @routine C1:0089 BattleGfxMultiply
; WHAT IT DOES: Multiplies two bytes.
; HOW: The machine's multiplier. The two bytes also go to a pair of shadow places, so that an
; interrupt that multiplies can put them back.
; WAITS: no.
; Entry: the two bytes and the product have places of their own in work RAM. Exit: 0.
    %at($C10089, $C10089)
BattleGfxMultiply:
    lda.b byte_factor_1
    sta.b irq_kept_factor_a
    sta.l WRMPYA
    lda.b byte_factor_2
    sta.b irq_kept_factor_b
    sta.l WRMPYB
    rep #$20
    nop
    nop
    lda.l RDMPYL
    sta.b byte_product
    tdc
    sep #$20
    rts

; @routine C1:00A7 BattleGfxMultiplyWord
; WHAT IT DOES: Multiplies a word by a byte, giving three bytes.
; HOW: Two turns of the machine's multiplier: the low byte's product goes down first, then the
; high byte's is added one place up. The factors also go to the interrupt's shadow places.
; WAITS: no.
; Entry: the byte, the word and the product have places of their own. Exit: 0, and the low byte's
; product.
    %at($C100A7, $C100A7)
BattleGfxMultiplyWord:
    phb
    tdc
    pha
    plb
    lda.b product_factor_byte
    sta.b irq_kept_factor_a
    sta.w WRMPYA
    lda.b product_factor_word
    sta.b irq_kept_factor_b
    sta.w WRMPYB
    php
    lda.b product_factor_word+1
    stz.b word_product+2
    ldx.w RDMPYL
    sta.b irq_kept_factor_b
    sta.w WRMPYB
    stx.b word_product
    rep #$21
    lda.b word_product+1
    adc.w RDMPYL
    sta.b word_product+1
    tdc
    plp
    sep #$20
    plb
    rts

; @routine C1:00D7 BattleGfxDivide
; WHAT IT DOES: Divides a word by a byte.
; HOW: The machine's divider. A flag is up meanwhile, and the three bytes go to shadow places as
; well, for an interrupt that divides.
; WAITS: no.
; Entry: dividend, divisor, quotient and remainder have places of their own. Exit: 0.
    %at($C100D7, $C100D7)
BattleGfxDivide:
    inc.w irq_kept_sum_divides
    lda.b dividend
    sta.b irq_kept_dividend
    sta.l WRDIVL
    lda.b dividend+1
    sta.b irq_kept_dividend+1
    sta.l WRDIVH
    lda.b division_divisor
    sta.b irq_kept_divisor
    sta.l WRDIVB
    rep #$20
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDDIVL
    sta.b division_quotient
    lda.l RDMPYL
    sta.b division_rest
    tdc
    sep #$20
    stz.w irq_kept_sum_divides
    rts

; @routine C1:010D BattleGfxTimes256
; WHAT IT DOES: Shifts a word up by eight places.
; HOW: One place here, the others in the routines it runs on into.
; WAITS: no.
; Entry: the word. Exit: the word times 256.
    %at($C1010D, $C1010D)
BattleGfxTimes256:
    asl a

; @routine C1:010E BattleGfxTimes128
; WHAT IT DOES: Shifts a word up by seven places.
; HOW: Three places here, four in the routines it runs on into.
; WAITS: no.
; Entry: the word. Exit: the word times 128.
    %at($C1010E, $C1010E)
BattleGfxTimes128:
    asl a
    asl a
    asl a

; @routine C1:0111 BattleGfxTimes16
; WHAT IT DOES: Shifts a byte up by four places.
; HOW: One place here, three in the next routine. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the byte. Exit: the byte times 16.
    %at($C10111, $C10111)
BattleGfxTimes16:
    asl a

; @routine C1:0112 BattleGfxTimes8
; WHAT IT DOES: Shifts a byte up by three places.
; HOW: Three shifts. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the byte. Exit: the byte times 8.
    %at($C10112, $C10112)
BattleGfxTimes8:
    asl a
    asl a
    asl a
    rts

; @routine C1:0116 BattleGfxHighByte
; WHAT IT DOES: Shifts a word down by eight places.
; HOW: Two places here, six in the routines it runs on into.
; WAITS: no.
; Entry: the word. Exit: its high byte, and the last bit shifted out as the carry.
    %at($C10116, $C10116)
BattleGfxHighByte:
    lsr a
    lsr a

; @routine C1:0118 BattleGfxOver64
; WHAT IT DOES: Shifts a byte down by six places.
; HOW: One place here, five in the next routines. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the number. Exit: the number over 64, and the last bit shifted out as the carry.
    %at($C10118, $C10118)
BattleGfxOver64:
    lsr a

; @routine C1:0119 BattleGfxOver32
; WHAT IT DOES: Shifts a byte down by five places.
; HOW: One place here, four in the next routines. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the number. Exit: the number over 32, and the last bit shifted out as the carry.
    %at($C10119, $C10119)
BattleGfxOver32:
    lsr a

; @routine C1:011A BattleGfxOver16
; WHAT IT DOES: Shifts a byte down by four places.
; HOW: One place here, three in the next routine. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the number. Exit: the number over 16, and the last bit shifted out as the carry.
    %at($C1011A, $C1011A)
BattleGfxOver16:
    lsr a

; @routine C1:011B BattleGfxOver8
; WHAT IT DOES: Shifts a byte down by three places.
; HOW: Three shifts. With a 16-bit A it does the same to a word.
; WAITS: no.
; Entry: the number. Exit: the number over 8, and the last bit shifted out as the carry.
    %at($C1011B, $C1011B)
BattleGfxOver8:
    lsr a
    lsr a
    lsr a
    rts

; @routine C1:011F BattleGfxThreeDigits
; WHAT IT DOES: Turns a number into the characters of three digits, for the panel and the menus.
; HOW: Takes off hundreds and tens until it goes below nothing, then puts the last one back.
; The characters come from a table of digits; the place before the hundreds is made blank.
; WAITS: no.
; Entry: the number has a place of its own, which this uses up. Exit: nothing.
    %at($C1011F, $C1011F)
BattleGfxThreeDigits:
    phx
    tdc
    tax
.L1:
    sec
    lda.w number_to_print
    sbc.w #$0064
    sta.w number_to_print
    inx
    bcs .L1
    clc
    lda.w number_to_print
    adc.w #$0064
    sta.w number_to_print
    dex
    phx
    tdc
    tax
.L2:
    sec
    lda.w number_to_print
    sbc.w #$000A
    sta.w number_to_print
    inx
    bcs .L2
    clc
    lda.w number_to_print
    adc.w #$000A
    dex
    phx
    sep #$20
    tax
    lda.l digit_tiles,x
    sta.w printed_digits+3
    plx
    lda.l digit_tiles,x
    sta.w printed_digits+2
    plx
    lda.l digit_tiles,x
    sta.w printed_digits+1
    lda.b #$FF
    sta.w printed_digits
    plx
    rts

; @routine C1:0174 BattleGfxTwoDigits
; WHAT IT DOES: Turns a number into the characters of two digits.
; HOW: Takes off tens until it goes below nothing, then puts the last one back. The two places
; before the tens are made blank.
; WAITS: no.
; Entry: the number has a place of its own, which this uses up. Exit: 0.
    %at($C10174, $C10174)
BattleGfxTwoDigits:
    phx
    tdc
    tax
.L1:
    sec
    lda.w number_to_print
    sbc.w #$000A
    sta.w number_to_print
    inx
    bcs .L1
    clc
    lda.w number_to_print
    adc.w #$000A
    dex
    phx
    sep #$20
    tax
    lda.l digit_tiles,x
    sta.w printed_digits+3
    plx
    lda.l digit_tiles,x
    sta.w printed_digits+2
    lda.b #$FF
    sta.w printed_digits+1
    sta.w printed_digits
    plx
    rts

; @routine C1:01A9 BattleGfxSplitMarks
; WHAT IT DOES: Splits a name of up to 16 letters into two rows: the letters, and the marks that
; stand above them. The kana with two small strokes or a small ring have codes of their own; they
; become the plain kana and the mark.
; HOW: The name is copied aside and both rows are cleared to blanks. Codes from $40 to $68 are
; letters with strokes, $69 to $72 those with a ring, all others stand alone. A 0 ends the name.
; WAITS: no.
; Entry: the name lies in the row of letters. Exit: 0.
    %at($C101A9, $C101A9)
BattleGfxSplitMarks:
    rep #$20
    ldx.w #$94A0
    ldy.w #$94C0
    lda.w #$000F
    mvn $7E,$7E
    ldx.w #$001E
.L1:
    sta.w text_letters,x
    dex
    dex
    bpl .L1
    tdc
    tax
    sep #$20
.L2:
    lda.w text_copy,x
    beq .L6
    cmp.b #$73
    bcs .L4
    cmp.b #$69
    bcs .L3
    cmp.b #$40
    bcc .L4
    clc
    adc.b #$40
    sta.w text_letters,x
    lda.b #$71
    bra .L5
.L3:
    clc
    adc.b #$17
    sta.w text_letters,x
    lda.b #$72
    bra .L5
.L4:
    sta.w text_letters,x
    lda.b #$FF
.L5:
    sta.w text_marks,x
    inx
    cpx.w #$0010
    bne .L2
.L6:
    rts

; @routine C1:01F9 BattleGfxSineTimes
; WHAT IT DOES: Works out the sine of an angle times a distance: how far to go down for a step of
; that length. With the angle a quarter turn on it is how far to go across.
; HOW: A turn has 256 parts. The table is looked up at four times the angle, and its number is
; made negative for the second half turn. The product's middle byte is the answer.
; WAITS: no.
; Entry: a, the angle in its low byte; the distance has a place of its own. Exit: the answer in
; the low byte, and what the multiplication leaves of X.
    %at($C101F9, $C101F9)
BattleGfxSineTimes:
    rep #$20
    asl a
    asl a
    and.w #$03FF
    tax
    lda.l fine_sine_table,x
    and.w #$00FF
    cpx.w #$0200
    bcc .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b product_factor_word
    lda.b byte_factor_2
    and.w #$00FF
    sta.b product_factor_byte
    sep #$20
    jsr.w BattleGfxMultiplyWord
    lda.b word_product+1
    rts

; @routine C1:0222 BattleGfxAngleBetween
; WHAT IT DOES: Finds the angle from one point of the screen to another, in 256 parts of a turn.
; HOW: The size of both differences, in steps of eight dots, picks an angle within a quarter turn
; from a table of 32 by 32; their signs say which quarter it is.
; WAITS: no.
; Entry: the two points have places of their own. Exit: the angle, which is kept as well.
    %at($C10222, $C10222)
BattleGfxAngleBetween:
    sec
    lda.b way_start_x
    sbc.b way_end_x
    sta.b way_difference_x
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_x+1
    sec
    lda.b way_start_y
    sbc.b way_end_y
    sta.b way_difference_y
    lda.b #$00
    sbc.b #$00
    sta.b way_difference_y+1
    lda.b way_difference_x
    eor.b way_difference_x+1
    sec
    sbc.b way_difference_x+1
    sta.b way_length_x
    stz.b way_length_x+1
    lda.b way_difference_y
    eor.b way_difference_y+1
    sec
    sbc.b way_difference_y+1
    sta.b way_length_y
    stz.b way_length_y+1
    rep #$20
    lda.b way_length_x
    lsr a
    lsr a
    lsr a
    sta.b way_angle_work
    lda.b way_length_y
    and.w #$FFF8
    asl a
    asl a
    clc
    adc.b way_angle_work
    sta.b way_angle_work_2
    asl a
    tax
    tdc
    sep #$20
    ldx.b way_angle_work_2
    lda.l quarter_directions,x
    sta.b way_angle
    lda.b way_difference_x+1
    bmi .L2
    lda.b way_difference_y+1
    bmi .L1
    clc
    lda.b #$80
    adc.b way_angle
    sta.b way_angle
    rts
.L1:
    sec
    lda.b #$80
    sbc.b way_angle
    sta.b way_angle
    rts
.L2:
    lda.b way_difference_y+1
    bmi .L3
    tdc
    sec
    sbc.b way_angle
    sta.b way_angle
.L3:
    lda.b way_angle
    rts

; @routine C1:104E BattleGfxBlankZeros
; WHAT IT DOES: Makes the zeros at the front of a three digit number blank.
; HOW: The hundreds if they are 0; then the tens if they are 0 and the hundreds are blank.
; WAITS: no.
; Entry: the digits have places of their own. Exit: the carry of the last compare: false when a
; digit's code was below what it was compared with.
    %at($C1104E, $C10FD6)
BattleGfxBlankZeros:
    lda.w printed_digits+1
    cmp.b #$73
    bne .L1
    lda.b #$FF
    sta.w printed_digits+1
.L1:
    lda.w printed_digits+2
    cmp.b #$73
    bne .L2
    lda.w printed_digits+1
    cmp.b #$FF
    bne .L2
    lda.b #$FF
    sta.w printed_digits+2
.L2:
    rts
