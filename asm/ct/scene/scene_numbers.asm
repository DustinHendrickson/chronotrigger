; The scenes' arithmetic: products, quotients, a square root, sine and cosine, random numbers.

; @routine 7E:31BF SceneMultiply
; WHAT IT DOES: Multiplies two words into four bytes, without sign.
; HOW: Four products of the hardware, added with their carries; while one is under way the next numbers are
; fetched. The byte after the product takes part in the carries, so if its top bit is set the product comes
; out 256 too large, and it is changed: an original slip.
; WAITS: no.
; Entry: the factors on the caller's page. Exit: the product after them.
    %ram_at($7E31BF, $7E31BF)
SceneMultiply:
    php
    phb
    phx
    phy
    sep #$10
    ldy.b #$00
    phy
    plb
    ldx.b scene_scratch+2
    ldy.b scene_scratch
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b scene_scratch+1
    stz.b scene_scratch+6
    lda.w RDMPYL
    sty.w WRMPYB
    sta.b scene_scratch+4
    ldx.b scene_scratch+3
    ldy.b scene_scratch
    lda.w RDMPYL
    stx.w WRMPYA
    sty.w WRMPYB
    ldy.b scene_scratch+1
    clc
    adc.w RDMPYL
    rol.b scene_scratch+7
    sty.w WRMPYB
    adc.b scene_scratch+5
    sta.b scene_scratch+5
    lda.w RDMPYL
    adc.b scene_scratch+6
    sta.b scene_scratch+6
    rep #$10
    ply
    plx
    plb
    plp
    rts

; @routine 7E:3209 SceneDivide
; WHAT IT DOES: Divides a word by a word, without sign.
; HOW: Sixteen steps of long division, written out in the original.
; WAITS: no.
; Entry: number what is divided; the divisor in work RAM. Exit: the quotient in work RAM.
    %ram_at($7E3209, $7E3209)
SceneDivide:
    sta.b scene_scratch
    lda.w #$0000
    sta.b scene_scratch+4
    clc
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L1
    adc.b scene_scratch+2
    clc
.L1:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L2
    adc.b scene_scratch+2
    clc
.L2:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L3
    adc.b scene_scratch+2
    clc
.L3:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L4
    adc.b scene_scratch+2
    clc
.L4:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L5
    adc.b scene_scratch+2
    clc
.L5:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L6
    adc.b scene_scratch+2
    clc
.L6:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L7
    adc.b scene_scratch+2
    clc
.L7:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L8
    adc.b scene_scratch+2
    clc
.L8:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L9
    adc.b scene_scratch+2
    clc
.L9:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L10
    adc.b scene_scratch+2
    clc
.L10:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L11
    adc.b scene_scratch+2
    clc
.L11:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L12
    adc.b scene_scratch+2
    clc
.L12:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L13
    adc.b scene_scratch+2
    clc
.L13:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L14
    adc.b scene_scratch+2
    clc
.L14:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L15
    adc.b scene_scratch+2
    clc
.L15:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sec
    sbc.b scene_scratch+2
    bcs .L16
    adc.b scene_scratch+2
    clc
.L16:
    rol.b scene_scratch+4
    rts

; @routine 7E:32E2 SceneDivideHighByte
; WHAT IT DOES: Divides 256 times the high byte of a word by a word: a quotient with 8 bits of fraction.
; HOW: Sixteen steps of long division, written out in the original, the last eight of which only bring in
; zeros. The divisor is kept one smaller, so that the carry that is usually clear needs no setting before
; each subtraction.
; WAITS: no.
; Entry: number, whose high byte is divided; carry any; the divisor in work RAM. Exit: the quotient in work
; RAM, and the last carry.
    %ram_at($7E32E2, $7E32E2)
SceneDivideHighByte:
    sta.b scene_scratch
    lda.b scene_scratch+2
    dec a
    sta.b scene_scratch+8
    lda.w #$0000
    sta.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L1
    adc.b scene_scratch+2
    clc
.L1:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L2
    adc.b scene_scratch+2
    clc
.L2:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L3
    adc.b scene_scratch+2
    clc
.L3:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L4
    adc.b scene_scratch+2
    clc
.L4:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L5
    adc.b scene_scratch+2
    clc
.L5:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L6
    adc.b scene_scratch+2
    clc
.L6:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L7
    adc.b scene_scratch+2
    clc
.L7:
    rol.b scene_scratch+4
    rol.b scene_scratch
    rol a
    sbc.b scene_scratch+8
    bcs .L8
    adc.b scene_scratch+2
    clc
.L8:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L9
    adc.b scene_scratch+2
    clc
.L9:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L10
    adc.b scene_scratch+2
    clc
.L10:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L11
    adc.b scene_scratch+2
    clc
.L11:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L12
    adc.b scene_scratch+2
    clc
.L12:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L13
    adc.b scene_scratch+2
    clc
.L13:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L14
    adc.b scene_scratch+2
    clc
.L14:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L15
    adc.b scene_scratch+2
    clc
.L15:
    rol.b scene_scratch+4
    asl a
    sbc.b scene_scratch+8
    bcs .L16
    adc.b scene_scratch+2
    clc
.L16:
    rol.b scene_scratch+4
    rts

; @routine 7E:339F SceneDivideLong
; WHAT IT DOES: Divides four bytes by four bytes, without sign.
; HOW: Thirty-two steps of long division, all of it in work RAM.
; WAITS: no.
; Entry: carry any; what is divided and the divisor in work RAM. Exit: the quotient and the rest there.
    %ram_at($7E339F, $7E339F)
SceneDivideLong:
    stz.b scene_scratch+10
    stz.b scene_scratch+8
    stz.b scene_scratch+14
    stz.b scene_scratch+12
    ldx.w #$0020
.L1:
    rol.b scene_scratch
    rol.b scene_scratch+2
    rol.b scene_scratch+12
    rol.b scene_scratch+14
    sec
    lda.b scene_scratch+12
    sbc.b scene_scratch+4
    sta.b scene_scratch+12
    lda.b scene_scratch+14
    sbc.b scene_scratch+6
    sta.b scene_scratch+14
    bcs .L2
    lda.b scene_scratch+12
    adc.b scene_scratch+4
    sta.b scene_scratch+12
    lda.b scene_scratch+14
    adc.b scene_scratch+6
    sta.b scene_scratch+14
    clc
.L2:
    rol.b scene_scratch+8
    rol.b scene_scratch+10
    dex
    bne .L1
    rts

; @routine 7E:33D6 SceneMultiplySignedWords
; WHAT IT DOES: Multiplies two words into four bytes, with sign.
; HOW: Takes the signs off, multiplies, and turns the product round if they differed.
; WAITS: no.
; Entry: the factors on the caller's page. Exit: the product after them; the factors are left without sign.
    %ram_at($7E33D6, $7E33D6)
SceneMultiplySignedWords:
    php
    lda.b scene_scratch
    eor.b scene_scratch+2
    php
    lda.b scene_scratch
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b scene_scratch
    lda.b scene_scratch+2
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    plp
    bpl .L3
    clc
    lda.b scene_scratch+4
    eor.w #$FFFF
    adc.w #$0001
    sta.b scene_scratch+4
    lda.b scene_scratch+6
    eor.w #$FFFF
    adc.w #$0000
    sta.b scene_scratch+6
.L3:
    plp
    rts

; @routine 7E:340D SceneDivideSigned
; WHAT IT DOES: Was meant to divide a word by a word with sign. Nothing found calls it.
; HOW: Takes the signs off and divides. When they differed it takes the sign off the quotient and the word
; after it instead of giving them one, so the result is never negative: an original slip.
; WAITS: no.
; Entry: both numbers in work RAM. Exit: the quotient there.
    %ram_at($7E340D, $7E340D)
SceneDivideSigned:
    php
    lda.b scene_scratch
    eor.b scene_scratch+2
    php
    lda.b scene_scratch+2
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b scene_scratch+2
    lda.b scene_scratch
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    jsr.w SceneDivide
    lda.b scene_scratch+6
    plp
    bpl .L5
    lda.b scene_scratch+4
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b scene_scratch+4
    lda.b scene_scratch+6
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b scene_scratch+6
.L5:
    plp
    rts

; @routine 7E:3443 SceneRandom
; WHAT IT DOES: Gives a random number.
; HOW: The door to the generator in the ROM. Entered with 16-bit registers it hands them on as they are.
; WAITS: no.
; Entry: number and noise any numbers, carry any, the caller's data bank. Exit: the number and the last
; carry.
    %ram_at($7E3443, $7E3443)
SceneRandom:
    jsl SystemRandom
    rts

; @routine 7E:3448 SceneRandomByte
; WHAT IT DOES: Gives the next number of a fixed row of 256 random ones.
; HOW: Counts a place up and reads the table in bank $C0 there.
; WAITS: no.
; Entry: nothing. Exit: the number.
    %ram_at($7E3448, $7E3448)
SceneRandomByte:
    php
    phx
    sep #$20
    tdc
    xba
    lda.l bank0(random_place)
    inc a
    and.b #$FF
    sta.l bank0(random_place)
    tax
    lda.l random_numbers,x
    plx
    plp
    rts

; @routine 7E:3461 SceneCosine
; WHAT IT DOES: The cosine of an angle, times 255 or so.
; HOW: The sine a quarter turn on.
; WAITS: no.
; Entry: angle, 1024 to a turn. Exit: the cosine, whether the angle looked up lies in the second half turn,
; and whether the cosine is negative.
    %ram_at($7E3461, $7E3461)
SceneCosine:
    clc
    adc.w #$0100

; @routine 7E:3465 SceneSine
; WHAT IT DOES: The sine of an angle, times 255 or so.
; HOW: A table of 1024 sizes without sign; the first half turn is the negative one here.
; WAITS: no.
; Entry: angle, 1024 to a turn. Exit: the sine, whether the angle lies in the second half turn, and whether
; the sine is negative.
    %ram_at($7E3465, $7E3465)
SceneSine:
    and.w #$03FF
    tax
    lda.l fine_sine_table,x
    and.w #$00FF
    cpx.w #$0200
    bcs .L1
    eor.w #$FFFF
    inc a
.L1:
    rts

; @routine 7E:34FB SceneSquareRoot
; WHAT IT DOES: The square root of a word.
; HOW: Takes 0, 0, 1, 1, 2, 2 and so on away until there is no more to take. Up to n that is n times n + 1,
; close enough to a square.
; WAITS: no.
; Entry: number; carry the last one. Exit: the root in work RAM.
    %ram_at($7E34FB, $7E34FB)
SceneSquareRoot:
    stz.b scene_scratch
.L1:
    sbc.b scene_scratch
    bcc .L2
    sbc.b scene_scratch
    bcc .L2
    inc.b scene_scratch
    bra .L1
.L2:
    rts
