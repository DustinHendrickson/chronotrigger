; Arithmetic of the full-screen effects: a division and a multiplication of words, sines and cosines
; times a size, and the turning of a point in space by three angles.
; 
; Angles go 256 to the circle. The sine table holds only sizes; the sign comes from the angle's top
; bit. The factors go to the multiplier of the hardware and the result is the product's upper byte.

; @routine CD:3BAB BattleGfxDivideWords
; WHAT IT DOES: Divides one word by another.
; HOW: Sixteen steps of long division, bit by bit. If either word is 0 the result is 0.
; WAITS: no.
; Entry: the word to divide and the divisor in scratch words; the carry, which only ends up in the
; used-up dividend. Exit: the quotient and the remainder in two more.
    %at($CD3BAB, $CD3BAB)
BattleGfxDivideWords:
    stz.b result_or_point_distance_x
    stz.b remainder_or_point_distance_y
    lda.b factor_or_from_point_x
    beq .L3
    lda.b factor_or_to_point_x
    beq .L3
    ldx.w #$0010
.L1:
    rol.b factor_or_from_point_x
    rol.b remainder_or_point_distance_y
    sec
    lda.b remainder_or_point_distance_y
    sbc.b factor_or_to_point_x
    sta.b remainder_or_point_distance_y
    bcs .L2
    lda.b remainder_or_point_distance_y
    adc.b factor_or_to_point_x
    sta.b remainder_or_point_distance_y
    clc
.L2:
    rol.b result_or_point_distance_x
    dex
    bne .L1
.L3:
    rts

; @routine CD:3BD4 BattleGfxMultiplyByWord
; WHAT IT DOES: Multiplies a byte by a word.
; HOW: Two products of the hardware, the second added one byte further up.
; WAITS: no.
; Entry: the byte and the word in scratch words. Exit: the product, three bytes long, in the scratch
; bytes behind them.
    %at($CD3BD4, $CD3BD4)
BattleGfxMultiplyByWord:
    lda.b factor_or_from_point_x
    sta.l WRMPYA
    lda.b factor_or_to_point_x
    sta.l WRMPYB
    stz.b remainder_or_point_distance_y
    rep #$21
    lda.l RDMPYL
    tax
    lda.b to_point_y
    sta.l WRMPYB
    stx.b result_or_point_distance_x
    lda.b result_or_point_distance_x+1
    adc.l RDMPYL
    sta.b result_or_point_distance_x+1
    tdc
    sep #$20
    rts

; @routine CD:3BFD BattleGfxEffectCosineTimes
; WHAT IT DOES: A cosine times a size.
; HOW: The sine a quarter turn on; runs on into it.
; WAITS: no.
; Entry: the angle, the size with its sign. Exit: the product with its sign.
    %at($CD3BFD, $CD3BFD)
BattleGfxEffectCosineTimes:
    clc
    adc.b #$40

; @routine CD:3C00 BattleGfxEffectSineTimes
; WHAT IT DOES: A sine times a size.
; HOW: Multiplies the sizes without signs and negates the result if just one of the two is negative.
; WAITS: for the multiplier, with a few instructions that do nothing.
; Entry: the angle, the size with its sign. Exit: the product with its sign.
    %at($CD3C00, $CD3C00)
BattleGfxEffectSineTimes:
    tax
    bpl .L2
    lda.l sine_sizes,x
    sta.l WRMPYA
    tya
    bpl .L1
    eor.b #$FF
    inc a
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    rts
.L1:
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L2:
    lda.l sine_sizes,x
    sta.l WRMPYA
    tya
    bpl .L3
    eor.b #$FF
    inc a
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L3:
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    rts

; @routine CD:3C55 BattleGfxStartCosine
; WHAT IT DOES: Starts the multiplication of a cosine with a size.
; HOW: The sine a quarter turn on; runs on into it.
; WAITS: no; the caller fetches the product.
; Entry: the angle, the size with its sign. Exit: whether the product has to be negated.
    %at($CD3C55, $CD3C55)
BattleGfxStartCosine:
    clc
    adc.b #$40

; @routine CD:3C58 BattleGfxStartSine
; WHAT IT DOES: Starts the multiplication of a sine with a size.
; HOW: The sizes go to the multiplier without their signs.
; WAITS: no; the caller fetches the product.
; Entry: the angle, the size with its sign. Exit: whether the product has to be negated.
    %at($CD3C58, $CD3C58)
BattleGfxStartSine:
    tax
    bpl .L2
    lda.l sine_sizes,x
    sta.l WRMPYA
    tya
    bpl .L1
    eor.b #$FF
    inc a
    sta.l WRMPYB
    clc
    rts
.L1:
    sta.l WRMPYB
    sec
    rts
.L2:
    lda.l sine_sizes,x
    sta.l WRMPYA
    tya
    bpl .L3
    eor.b #$FF
    inc a
    sta.l WRMPYB
    sec
    rts
.L3:
    sta.l WRMPYB
    clc
    rts

; @routine CD:3C8F BattleGfxTurnPoint
; WHAT IT DOES: Turns a point in space round the three axes, one after the other.
; HOW: Each turn changes two of the three coordinates: across and depth by the second
; angle, down and depth by the first, across and down by the third. The upper bytes of the products
; are added, so each turn loses a little.
; WAITS: no.
; Entry: the point's across, down and depth in work RAM, the three angles in scratch bytes.
; Exit: nothing; the turned point is in work RAM.
    %at($CD3C8F, $CD3C8F)
BattleGfxTurnPoint:
    ldy.w point_x
    lda.b screen_scratch+6
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L1
    eor.b #$FF
    inc a
.L1:
    sta.b screen_scratch+2
    ldy.w point_depth
    lda.b screen_scratch+6
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L2
    eor.b #$FF
    inc a
    clc
.L2:
    adc.b screen_scratch+2
    sta.w turned_x
    lda.w point_y
    sta.w turned_y
    lda.w point_x
    eor.b #$FF
    inc a
    tay
    lda.b screen_scratch+6
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L3
    eor.b #$FF
    inc a
.L3:
    sta.b screen_scratch+2
    ldy.w point_depth
    lda.b screen_scratch+6
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L4
    eor.b #$FF
    inc a
    clc
.L4:
    adc.b screen_scratch+2
    sta.w turned_depth
    ldy.w turned_depth
    lda.b screen_scratch+4
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L5
    eor.b #$FF
    inc a
.L5:
    sta.b screen_scratch+2
    ldy.w turned_y
    lda.b screen_scratch+4
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L6
    eor.b #$FF
    inc a
.L6:
    sec
    sbc.b screen_scratch+2
    sta.w turned_y
    lda.b screen_scratch+4
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L7
    eor.b #$FF
    inc a
.L7:
    sta.b screen_scratch+2
    ldy.w turned_depth
    lda.b screen_scratch+4
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L8
    eor.b #$FF
    inc a
    clc
.L8:
    adc.b screen_scratch+2
    sta.w turned_depth
    ldy.w turned_x
    lda.b screen_scratch+8
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L9
    eor.b #$FF
    inc a
.L9:
    sta.b screen_scratch+2
    ldy.w turned_y
    lda.b screen_scratch+8
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L10
    eor.b #$FF
    inc a
    clc
.L10:
    adc.b screen_scratch+2
    sta.w turned_y
    lda.b screen_scratch+8
    jsr.w BattleGfxStartSine
    lda.l RDMPYH
    bcc .L11
    eor.b #$FF
    inc a
.L11:
    sta.b screen_scratch+2
    ldy.w turned_x
    lda.b screen_scratch+8
    jsr.w BattleGfxStartCosine
    lda.l RDMPYH
    bcc .L12
    eor.b #$FF
    inc a
.L12:
    sec
    sbc.b screen_scratch+2
    sta.w turned_x
    rts

; @routine CD:3D90 BattleGfxHalfSine
; WHAT IT DOES: Half a sine times a distance.
; HOW: The sine is halved, so that a whole distance gives half of it as the greatest result.
; WAITS: for the multiplier, with instructions that do other work.
; Entry: the angle; the distance in a scratch byte. Exit: the product with its sign.
    %at($CD3D90, $CD3D90)
BattleGfxHalfSine:
    phx
    tax
    bpl .L1
    lda.l sine_sizes,x
    lsr a
    sta.l WRMPYA
    lda.b screen_scratch+2
    sta.l WRMPYB
    plx
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L1:
    lda.l sine_sizes,x
    lsr a
    sta.l WRMPYA
    lda.b screen_scratch+2
    sta.l WRMPYB
    plx
    nop
    lda.l RDMPYH
    rts

; @routine CD:3DC3 BattleGfxSqueezedSine
; WHAT IT DOES: Half a sine times a distance, made smaller by the sine of a second angle.
; HOW: Two multiplications, the upper byte of the first going into the second. The second angle's sign
; does not count.
; WAITS: for the multiplier, with a few instructions that do nothing.
; Entry: the angle; the second angle and the distance in scratch bytes. Exit: the product with
; the sign of the first angle.
    %at($CD3DC3, $CD3DC3)
BattleGfxSqueezedSine:
    phx
    tay
    lda.b screen_scratch
    tax
    lda.l sine_sizes,x
    sta.b screen_scratch+4
    tyx
    bpl .L1
    lda.l sine_sizes,x
    lsr a
    sta.l WRMPYA
    lda.b screen_scratch+2
    sta.l WRMPYB
    plx
    lda.l RDMPYH
    sta.l WRMPYA
    lda.b screen_scratch+4
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    rts
.L1:
    lda.l sine_sizes,x
    lsr a
    sta.l WRMPYA
    lda.b screen_scratch+2
    sta.l WRMPYB
    plx
    nop
    lda.l RDMPYH
    sta.l WRMPYA
    lda.b screen_scratch+4
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    rts

; @routine CD:3E21 BattleGfxEffectMultiplyBytes
; WHAT IT DOES: Multiplies two bytes. Nothing in the game calls it.
; HOW: The hardware multiplies.
; WAITS: no.
; Entry: the two bytes in scratch bytes. Exit: the product in a scratch word.
    %at($CD3E21, $CD3E21)
BattleGfxEffectMultiplyBytes:
    lda.b screen_scratch
    sta.l WRMPYA
    lda.b screen_scratch+2
    sta.l WRMPYB
    rep #$20
    rep #$20
    lda.l RDMPYL
    sta.b screen_scratch+4
    tdc
    sep #$20
    rts
