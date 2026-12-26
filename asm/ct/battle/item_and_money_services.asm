; Services for the rest of the game: items in the bag, and the party's money.

; @routine C1:CFC2 BattleItemMoneyService
; WHAT IT DOES: Carries out one of six services with items or money, for the field and events.
; HOW: The number picks the routine: 0 is an item in the bag, 1 add one, 2 take one away, 3 is there enough
; money, 4 add money, 5 pay. Bank, direct page and register widths of the caller are kept.
; WAITS: no.
; Entry: a the service, y the item or the amount. Exit: a the routine's answer.
    %at($C1CFC2, $C1CFC2)
BattleItemMoneyService:
    php
    rep #$30
    phx
    phd
    phb
    sep #$20
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    ldx.w #$0000
    phx
    pld
    and.w #$00FF
    asl a
    tax
    lda.w #$0000
    sep #$20
    jsr.w (BattleItemMoneyTask,x)
    plb
    pld
    plx
    plp
    rtl

; @routine C1:CFE9 BattleHasItem
; WHAT IT DOES: Tells whether an item is in the bag.
; HOW: Looks through all 256 places.
; WAITS: no.
; Entry: y the item. Exit: a the item, or 0 if it is not there or y was 0.
    %at($C1CFE9, $C1CFE9)
BattleHasItem:
    sty.w service_argument
    cpy.w #$0000
    beq .L2
    ldx.w #$0000
.L1:
    lda.w bag_items,x
    cmp.w service_argument
    beq .L3
    inx
    cpx.w #$0100
    bcc .L1
.L2:
    lda.b #$00
.L3:
    rts

; @routine C1:D005 BattleAddItem
; WHAT IT DOES: Puts one of an item into the bag.
; HOW: The first empty place is noted while the bag is looked through. An item that is there counts one more,
; up to 99; a new one goes into the empty place. In a full bag a new one would overwrite the first place.
; WAITS: no.
; Entry: y the item. Exit: a how many there are now, or 0 if none was added.
    %at($C1D005, $C1D005)
BattleAddItem:
    sty.w service_argument
    cpy.w #$0000
    beq .L4
    ldx.w #$0000
    stx.w service_place_or_rest
    stz.w service_place_found
.L1:
    lda.w bag_items,x
    bne .L2
    lda.w service_place_found
    bne .L2
    stx.w service_place_or_rest
    inc.w service_place_found
.L2:
    lda.w bag_items,x
    cmp.w service_argument
    beq .L3
    inx
    cpx.w #$0100
    bcc .L1
    ldx.w service_place_or_rest
    lda.w service_argument
    sta.w bag_items,x
    lda.w bag_counts,x
    inc a
    sta.w bag_counts,x
    bra .L5
.L3:
    lda.w bag_counts,x
    cmp.b #$63
    bcs .L4
    inc a
    sta.w bag_counts,x
    bra .L5
.L4:
    lda.b #$00
.L5:
    rts

; @routine C1:D056 BattleTakeItem
; WHAT IT DOES: Takes one of an item out of the bag.
; HOW: With the last one gone the place is emptied.
; WAITS: no.
; Entry: y the item. Exit: a how many are left, 255 if that was the last, 0 if there was none.
    %at($C1D056, $C1D056)
BattleTakeItem:
    sty.w service_argument
    cpy.w #$0000
    beq .L3
    ldx.w #$0000
.L1:
    lda.w bag_items,x
    cmp.w service_argument
    beq .L2
    inx
    cpx.w #$0100
    bcc .L1
    bra .L3
.L2:
    lda.w bag_counts,x
    beq .L3
    dec a
    sta.w bag_counts,x
    bne .L4
    sta.w bag_items,x
    lda.b #$FF
    bra .L4
.L3:
    lda.b #$00
.L4:
    rts

; @routine C1:D086 BattleCanPay
; WHAT IT DOES: Tells whether the party has an amount of money.
; HOW: Enough if the lower 16 bits of the money hold it, or if there is anything above them.
; WAITS: no.
; Entry: y the amount. Exit: a 255 for yes, 0 for no.
    %at($C1D086, $C1D086)
BattleCanPay:
    sty.w service_argument
    cpy.w #$0000
    beq .L1
    ldx.w party_money
    cpx.w service_argument
    bcs .L1
    lda.w party_money+2
    bne .L1
    lda.b #$00
    bra .L2
.L1:
    lda.b #$FF
.L2:
    rts

; @routine C1:D0A2 BattleAddMoney
; WHAT IT DOES: Adds an amount to the party's money, up to 9,999,999.
; HOW: A sum of 24 bits. If it goes over the limit it is set to that and the answer is 0.
; WAITS: no.
; Entry: y the amount. Exit: a 255, or 0 if the limit was reached.
    %at($C1D0A2, $C1D0A2)
BattleAddMoney:
    sty.w service_argument
    cpy.w #$0000
    beq .L2
    rep #$20
    lda.w party_money
    clc
    adc.w service_argument
    sta.w party_money
    bcc .L1
    lda.w #$0000
    sep #$20
    inc.w party_money+2
.L1:
    sep #$20
    lda.w party_money+2
    cmp.b #$98
    bcc .L2
    lda.b #$98
    sta.w party_money+2
    rep #$20
    lda.w party_money
    cmp.w #$9680
    bcc .L2
    lda.w #$967F
    sta.w party_money
    lda.w #$0000
    sep #$20
    bra .L3
.L2:
    sep #$20
    lda.b #$00
    xba
    lda.b #$FF
.L3:
    rts

; @routine C1:D0ED BattlePay
; WHAT IT DOES: Takes an amount from the party's money if there is enough.
; HOW: The difference is kept aside; if it had to borrow and nothing is above the lower 16 bits, the money
; stays.
; WAITS: no.
; Entry: y the amount. Exit: a 255 if paid, 0 if not.
    %at($C1D0ED, $C1D0ED)
BattlePay:
    sty.w service_argument
    cpy.w #$0000
    beq .L3
    rep #$20
    lda.w party_money
    sec
    sbc.w service_argument
    sta.w service_place_or_rest
    bcs .L2
    lda.w #$0000
    sep #$20
    lda.w party_money+2
    beq .L1
    dec.w party_money+2
    bra .L2
.L1:
    lda.b #$00
    bra .L4
.L2:
    rep #$20
    lda.w service_place_or_rest
    sta.w party_money
    lda.w #$0000
    sep #$20
.L3:
    lda.b #$FF
.L4:
    rts

; The jump table of BattleItemMoneyService.
    %at($C1D126, $C1D126)
BattleItemMoneyTask:
    dw lo16(BattleHasItem)
    dw lo16(BattleAddItem)
    dw lo16(BattleTakeItem)
    dw lo16(BattleCanPay)
    dw lo16(BattleAddMoney)
    dw lo16(BattlePay)
