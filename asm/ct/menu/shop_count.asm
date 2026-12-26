; How many of a ware: opening and closing that window, and counting up and down with the price that belongs
; to it.

; @routine C2:DA01 ShopCountMove
; WHAT IT DOES: Changes how many are to be bought or sold when a direction is pressed.
; HOW: Right and left by one, up and down by ten, through a table. The sum changes with it by a multiple of
; the price for one.
; WAITS: no.
; Entry: the direction at $0D1E, the price for one at $1047. Exit: the number at $04CB, the sum at $1044.
    %at($C2DA01, $C2DAAA)
ShopCountMove:
    php
    rep #$30
    lda.w piece_price
    sta.b menu_work+4
    stz.b menu_work+6
    lda.w #$0003
    sta.b menu_work+2
    sep #$30
    lda.b #$FF
    sta.w cursor_stays
    lda.w direction_number
    bmi .L1
    asl a
    tax
    lda.w pieces_chosen
    sta.b member_before
    jsr.w (ShopCountDirectionTable,x)
    jsr.w ShopCountWrite
    lda.b member_before
    cmp.w pieces_chosen
    beq .L1
    jsr.w MenuCursorSound
.L1:
    plp
    rts

; @routine C2:DA3D ShopCountOneMore
; WHAT IT DOES: One more, if the limit is not reached.
; HOW: The limit is the first number that is too many.
; WAITS: no.
; Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
    %at($C2DA3D, $C2DAE6)
ShopCountOneMore:
    lda.b #$01
    sta.b menu_work
    lda.w pieces_chosen
    inc a
    cmp.w item_count_shown
    bcs ShopCountStays
    sta.w pieces_chosen
    bra ShopSumMore

; @routine C2:DA4F ShopCountStays
; WHAT IT DOES: Nothing: the number is at its limit and stays.
; HOW: Only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2DA4F, $C2DAF8)
ShopCountStays:
    rts

; @routine C2:DA50 ShopCountOneLess
; WHAT IT DOES: One less, but never none.
; HOW: The sum goes down by the price for one.
; WAITS: no.
; Entry: the number at $04CB. Exit: the number and the sum.
    %at($C2DA50, $C2DAF9)
ShopCountOneLess:
    lda.b #$01
    sta.b menu_work
    lda.w pieces_chosen
    dec a
    beq ShopCountStays
    cmp.w item_count_shown
    bcs ShopCountStays
    sta.w pieces_chosen
    bra ShopSumLess

; @routine C2:DA64 ShopCountTenMore
; WHAT IT DOES: Ten more, or as many as the limit still allows.
; HOW: The step that is really made is what the price is multiplied by.
; WAITS: no.
; Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
    %at($C2DA64, $C2DB0D)
ShopCountTenMore:
    lda.b #$0A
    sta.b menu_work
    clc
    adc.w pieces_chosen
    cmp.w item_count_shown
    bcc .L1
    lda.w item_count_shown
    dec a
    sbc.w pieces_chosen
    sta.b menu_work
    lda.w item_count_shown
    dec a
.L1:
    sta.w pieces_chosen
    bra ShopSumMore

; @routine C2:DA83 ShopCountTenLess
; WHAT IT DOES: Ten less, or down to one.
; HOW: A number that has gone below zero is seen by being above the limit.
; WAITS: no.
; Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
    %at($C2DA83, $C2DB2C)
ShopCountTenLess:
    lda.b #$0A
    sta.b menu_work
    lda.w pieces_chosen
    clc
    adc.b #$F6
    beq .L1
    cmp.w item_count_shown
    bcc .L2
.L1:
    lda.w pieces_chosen
    dec a
    sta.b menu_work
    lda.b #$01
.L2:
    sta.w pieces_chosen

; @routine C2:DA9F ShopSumLess
; WHAT IT DOES: Takes a step's price off the sum.
; HOW: Makes the price for one a negative number of three bytes and goes on into the adding.
; WAITS: no.
; Entry: the price for one at $04, the step at $00. Exit: the sum at $1044.
    %at($C2DA9F, $C2DB48)
ShopSumLess:
    rep #$20
    lda.b menu_work+4
    eor.w #$FFFF
    inc a
    sta.b menu_work+4
    sep #$20
    beq .L1
    lda.b #$FF
.L1:
    sta.b menu_work+6

; @routine C2:DAB1 ShopSumMore
; WHAT IT DOES: Adds a step's price to the sum.
; HOW: The price for one times the step, three bytes.
; WAITS: no.
; Entry: the price for one at $04, the step at $00. Exit: the sum at $1044.
    %at($C2DAB1, $C2DB5A)
ShopSumMore:
    jsr.w ShopMultiplyByte
    rep #$20
    lda.w trade_sum
    clc
    adc.b shop_product
    sta.w trade_sum
    sep #$20
    lda.w trade_sum+2
    adc.b row_below_or_product_middle
    sta.w trade_sum+2
    rts

; @routine C2:DF76 ShopCountOpen
; WHAT IT DOES: Opens the window in which it is chosen how many.
; HOW: The ware's name goes into it with the number and the sum; which window list is drawn last depends on
; the class of the ware.
; WAITS: no.
; Entry: the ware at $04C9. Exit: nothing.
    %at($C2DF76, $C2E021)
ShopCountOpen:
    php
    sep #$30
    ldx.w item_chosen
    lda.w item_strengths,x
    sta.w text_values
    lda.b menu_cursor
    sta.b list_scroll_first
    lda.b #$0A
    sta.b menu_cursor
    rep #$30
    lda.w #$216F
    sta.w column_shifts_down+24
    ldx.w #$5D5A
    ldy.w #$5D5C
    lda.w #ver($001D,$001B)
    mvn $7E,$7E
    ldx.w #$3BDE
    lda.w item_chosen
    jsr.w MenuItemNameWrite
    jsr.w ShopCountWrite
    lda.w item_chosen
    jsr.w MenuItemClass
    lda.w item_class
    asl a
    tax
    lda.l item_class_windows,x
    tax
    jsr.w MenuCommandsRun
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:DFCF ShopCountClose
; WHAT IT DOES: Closes the window in which it was chosen how many, and writes the money as it is now.
; HOW: The cursor goes back to the ware, and the ware is shown anew in the next frame.
; WAITS: no.
; Entry: the cursor's place at $7F. Exit: nothing.
    %at($C2DFCF, $C2E07A)
ShopCountClose:
    php
    lda.b list_scroll_first
    sta.b menu_cursor
    rep #$30
    stz.w column_shifts_down+24
    ldx.w #$5D5A
    ldy.w #$5D5C
    lda.w #ver($001D,$001B)
    mvn $7E,$7E
    sta.b member_before
    ldx.w #$3046
    ldy.w #$2C53
    lda.w #$7E63
    jsr.w MenuNumberWrite
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E001 ShopCountWrite
; WHAT IT DOES: Writes how many are chosen and what they cost.
; HOW: A window list has both numbers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2E001, $C2E0AC)
ShopCountWrite:
    php
    rep #$30
    ldx.w #ver($C2DE,$C11D)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E012 ShopNoExplanation
; WHAT IT DOES: Empties the line that explains an item.
; HOW: Shows the explanation of item 0. With 16-bit registers it does the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2E012, $C2E0BD)
ShopNoExplanation:
    lda.b menu_zero
    jmp.w MenuHelpShow

; The jump table of ShopCountMove.
    %at($C2DA35, $C2DADE)
ShopCountDirectionTable:
    dw lo16(ShopCountOneMore)
    dw lo16(ShopCountOneLess)
    dw lo16(ShopCountTenLess)
    dw lo16(ShopCountTenMore)
