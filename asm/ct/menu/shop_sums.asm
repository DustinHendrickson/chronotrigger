; The shop's sums with money: how many can be bought, what several cost, and the purse with its limit.

; @routine C2:FCB2 ShopBuyMost
; WHAT IT DOES: Gets ready to choose how many pieces to buy, and works out how many the money is enough for.
; HOW: Takes the item's price from the shop's table and divides the money by it.
; WAITS: no.
; Entry: the item's number. Exit: one piece is chosen; price and sum are set; the quotient is in work RAM.
    %at($C2FCB2, $C2FD91)
ShopBuyMost:
    php
    sep #$20
    lda.b #$01
    sta.w pieces_chosen
    stz.w trade_sum+2
    tdc
    lda.w item_chosen
    rep #$30
    asl a
    tax
    lda.w shop_prices_or_name_lines,x
    sta.w trade_sum
    sta.w piece_price
    sta.b menu_work+4
    lda.w party_money
    sta.b menu_work
    sep #$20
    lda.w party_money+2
    sta.b menu_work+2
    jsr.w ShopDivide
    plp
    rts

; @routine C2:FCE1 ShopSellMost
; WHAT IT DOES: Gets ready to choose how many pieces to sell, and works out how many the purse has room for.
; HOW: The shop pays half the item's value, rounded up. What is missing to 9999999 is divided by that. With
; more than that in the purse nothing is divided and the old quotient stays.
; WAITS: no.
; Entry: the item's number. Exit: one piece is chosen; price and sum are set; the quotient is in work RAM.
    %at($C2FCE1, $C2FDC0)
ShopSellMost:
    php
    sep #$20
    lda.b #$01
    sta.w pieces_chosen
    stz.w trade_sum+2
    tdc
    lda.w item_chosen
    rep #$30
    asl a
    tax
    lda.w item_values,x
    lsr a
    adc.b menu_zero
    sta.w trade_sum
    sta.w piece_price
    sta.b menu_work+4
    stz.b menu_work
    lda.w #$967F
    sec
    sbc.w party_money
    sta.b menu_work
    sep #$20
    lda.b #$98
    sbc.w party_money+2
    sta.b menu_work+2
    bcc .L1
    jsr.w ShopDivide
.L1:
    plp
    rts

; @routine C2:FD1D ShopDivide
; WHAT IT DOES: Divides an amount of money by a price.
; HOW: Bit by bit, 24 times: the amount moves up into the rest, the price is taken off when it fits, and each
; result bit comes in from below. The byte under the amount is moved along with it; what was in it does not
; matter for the quotient's upper three bytes.
; WAITS: no.
; Entry: the amount (24 bits) and the price (16 bits) in the first work bytes. Exit: the quotient where the
; amount was copied to, the rest behind it.
    %at($C2FD1D, $C2FDFC)
ShopDivide:
    php
    rep #$30
    lda.b menu_work
    sta.b shop_quotient+1
    lda.b menu_work+2
    sta.b shop_quotient+3
    stz.b shop_division_rest
    stz.b shop_division_rest+2
    ldx.w #$0018
    asl.b shop_quotient
    rol.b shop_quotient+2
.L1:
    rol.b shop_division_rest
    rol.b shop_division_rest+2
    lda.b shop_division_rest+2
    bne .L2
    lda.b shop_division_rest
    cmp.b menu_work+4
    bcc .L3
.L2:
    lda.b shop_division_rest
    sec
    sbc.b menu_work+4
    sta.b shop_division_rest
    lda.b shop_division_rest+2
    sbc.w #$0000
    sta.b shop_division_rest+2
.L3:
    rol.b shop_quotient
    rol.b shop_quotient+2
    dex
    bne .L1
    plp
    rts

; @routine C2:FD58 ShopMultiplyWord
; WHAT IT DOES: Multiplies a number of several bytes by a word.
; HOW: By the low byte first, then by the high byte, whose products are added one place further up.
; WAITS: no.
; Entry: the word in the first two work bytes, the number behind them with its length in bytes before it.
; Exit: the product, up to four bytes.
    %at($C2FD58, $C2FE37)
ShopMultiplyWord:
    php
    jsr.w ShopMultiplyByte
    sep #$30
    lda.b menu_work+1
    sta.l WRMPYA
    ldy.b #$01
    bra ShopMultiplyAdd

; @routine C2:FD68 ShopMultiplyByte
; WHAT IT DOES: Multiplies a number of several bytes by a byte.
; HOW: Clears the product and goes on into the adding up.
; WAITS: no.
; Entry: the byte, the number's length and the number in the first work bytes. Exit: the product.
    %at($C2FD68, $C2FE47)
ShopMultiplyByte:
    php
    rep #$30
    ldy.b menu_zero
    stz.b shop_product
    stz.b row_below_or_product_middle
    sep #$30
    lda.b menu_work
    sta.l WRMPYA

; @routine C2:FD79 ShopMultiplyAdd
; WHAT IT DOES: Adds the products of a number's bytes with one byte to the result.
; HOW: The hardware multiplies; each product of two bytes is added one place further up than the one before.
; A carry out of such a sum is lost.
; WAITS: no.
; Entry: the place in the result to begin at; the hardware has the first factor; the number and its length.
; Exit: the sum in the result.
    %at($C2FD79, $C2FE58)
ShopMultiplyAdd:
    ldx.b menu_zero
.L1:
    sep #$20
    lda.b menu_work+4,x
    sta.l WRMPYB
    rep #$21
    lda.w shop_product,y
    adc.l RDMPYL
    sta.w shop_product,y
    iny
    inx
    cpx.b menu_work+2
    bne .L1
    plp
    rts

; @routine C2:FD97 ShopMoneyAdd
; WHAT IT DOES: Puts what the shop pays into the purse.
; HOW: Adds the sum of the sale; past 24 bits the purse is made full. Then its limit is kept.
; WAITS: no.
; Entry: the sum of the sale. Exit: the purse holds at most 9999999.
    %at($C2FD97, $C2FE76)
ShopMoneyAdd:
    php
    rep #$20
    lda.w party_money
    clc
    adc.w trade_sum
    sta.w party_money
    sep #$20
    lda.w party_money+2
    adc.w trade_sum+2
    sta.w party_money+2
    bcc .L1
    lda.b #$98
    sta.w party_money+2
.L1:
    jsr.w ShopMoneyLimit
    plp
    rts

; @routine C2:FDBB ShopMoneyTake
; WHAT IT DOES: Takes the sum of a purchase from the purse.
; HOW: Below zero the high byte would be set to that of the greatest amount, which is no good answer: the
; purse would be nearly full. The shop does not let it come to that.
; WAITS: no.
; Entry: the sum of the purchase. Exit: the purse.
    %at($C2FDBB, $C2FE9A)
ShopMoneyTake:
    php
    rep #$20
    lda.w party_money
    sec
    sbc.w trade_sum
    sta.w party_money
    sep #$20
    lda.w party_money+2
    sbc.w trade_sum+2
    sta.w party_money+2
    bcs .L1
    lda.b #$98
    sta.w party_money+2
.L1:
    jsr.w ShopMoneyLimit
    plp
    rts

; @routine C2:FDDF ShopMoneyLimit
; WHAT IT DOES: Keeps the purse at 9999999 at most.
; HOW: Compares the high byte, then the low word, and writes the limit.
; WAITS: no.
; Entry: nothing. Exit: the purse holds at most 9999999.
    %at($C2FDDF, $C2FEBE)
ShopMoneyLimit:
    php
    sep #$30
    ldx.b #$00
    lda.w party_money+2
    cmp.b #$98
    rep #$20
    beq .L1
    bcs .L2
    plp
    rts
.L1:
    lda.w party_money
    cmp.w #$967F
    bcc .L3
.L2:
    lda.w #$967F
    sta.w party_money
    sep #$20
    lda.b #$98
    sta.w party_money+2
    ldx.b #$FF
.L3:
    plp
    rts
