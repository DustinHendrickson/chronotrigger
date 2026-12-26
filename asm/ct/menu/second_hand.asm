; Tasks that keep a second pointing hand or a scroll bar on the screen beside what the screens do.

; @routine C2:89E4 MenuStartBagHand
; WHAT IT DOES: Leaves a blinking hand at the first of two things to be exchanged in the bag.
; HOW: Starts the task below, with no extra shift.
; WAITS: no.
; Entry: the row and the list's scroll at $0D9C. Exit: nothing.
    %at($C289E4, $C289E0)
MenuStartBagHand:
    rep #$30
    stz.w second_hand_shift
    lda.w #lo16(MenuBagHandTask)
    ldx.w #$0030
    jmp.w MenuTaskStart

; @routine C2:89F2 MenuBagHandTask
; WHAT IT DOES: The task that keeps the hand at the first thing.
; HOW: Draws it, once a frame.
; WAITS: one frame each time round.
; Entry: nothing. Exit: it does not come back; the bag's screen stops it.
    %at($C289F2, $C289EE)
MenuBagHandTask:
    jsr.w MenuDrawBagHand
    jsr.w MenuTaskPause
    bra MenuBagHandTask

; @routine C2:89FA MenuDrawBagHand
; WHAT IT DOES: Draws the hand at the first thing, if its row is on the screen.
; HOW: It is there only in every other four frames. The row is the one it was chosen at, moved by what the
; list has scrolled since; its place on the screen comes from the table for the hand, moved by the rest of a
; scroll.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C289FA, $C289F6)
MenuDrawBagHand:
    php
    rep #$10
    sep #$20
    jsr.w MenuBlink
    bcc .L1
    lda.w second_hand_scroll
    sec
    sbc.w bag_scroll
if !JP
    asl a
endif
    clc
    adc.w second_hand_row
if !JP == 0
    cmp.b #$0A
else
    cmp.b #$14
endif
    bcs .L1
    jsr.w MenuCursorEntry
    lda.w cursor_place_column,x
    inc a
    inc a
    sta.w sprite_table+116
    lda.w cursor_place_line,x
    dec a
    clc
    adc.w second_hand_shift
    sta.w sprite_table+117
    ldx.w #$2020
    stx.w sprite_table+118
.L1:
    plp
    rts

; @routine C2:8A31 MenuStartOrderHand
; WHAT IT DOES: Leaves a blinking hand at the first of two characters who are to change places.
; HOW: Keeps the look of the hand's sprite and starts the task below.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28A31, $C28A2E)
MenuStartOrderHand:
    php
    rep #$30
    lda.w sprite_table+114
    sta.w second_hand_look
    lda.w #lo16(MenuOrderHandTask)
    ldx.w #$0030
    jsr.w MenuTaskStart
    plp
    rts

; @routine C2:8A45 MenuOrderHandTask
; WHAT IT DOES: The task that keeps the hand at the first character.
; HOW: It is drawn in every other four frames, where the table for the hand has the row. The first three rows
; stand still. The others move with their list: 48 lines for each row it has scrolled, and the rest of a
; scroll; if that is off the screen the hand is not drawn.
; WAITS: one frame each time round.
; Entry: nothing. Exit: it does not come back; the screen stops it.
    %at($C28A45, $C28A42)
MenuOrderHandTask:
    sep #$20
    jsr.w MenuBlink
    bcs .L4
    tdc
    lda.w second_hand_row
    jsr.w MenuHandPlace
    sta.w sprite_table+116
    lda.w second_hand_row
    cmp.b #$03
    bcc .L3
    lda.b #$30
    sta.l WRMPYA
    lda.w second_hand_list_scroll
    sbc.b order_list_scroll
    sta.l WRMPYB
    xba
    bcc .L1
    clc
    adc.l RDMPYL
    bcc .L2
    bra .L4
.L1:
    adc.l RDMPYL
    bcs .L2
    cmp.b #$F0
    bcc .L4
.L2:
    clc
    adc.w second_hand_shift
    xba
.L3:
    xba
    sta.w sprite_table+117
    ldx.w second_hand_look
    stx.w sprite_table+118
.L4:
    jsr.w MenuTaskPause
    bra MenuOrderHandTask

; @routine C2:8A96 MenuUnusedReturn
; WHAT IT DOES: Nothing: two instructions nothing goes to.
; HOW: It would take the flags off the stack and return. Entered by a call it would return to a wrong place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28A96, $C28A93)
MenuUnusedReturn:
    plp
    rts

; @routine C2:8A98 MenuStartShopHand
; WHAT IT DOES: Leaves a blinking hand at the shop's choice.
; HOW: Keeps the look of the hand's sprite, has it blink every four frames and starts the task below.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28A98, $C28A95)
MenuStartShopHand:
    php
    rep #$30
    lda.w #$00FC
    sta.w second_hand_speed
    lda.w sprite_table+114
    sta.w second_hand_look
    lda.w #lo16(MenuShopHandTask)
    ldx.w #$0030
    jsr.w MenuTaskStart
    plp
    rts

; @routine C2:8AB2 MenuShopHandTask
; WHAT IT DOES: The task that keeps the hand at the shop's choice.
; HOW: Draws it, once a frame.
; WAITS: one frame each time round.
; Entry: nothing. Exit: it does not come back; the shop stops it.
    %at($C28AB2, $C28AAF)
MenuShopHandTask:
    jsr.w MenuDrawShopHand
    jsr.w MenuTaskPause
    bra MenuShopHandTask

; @routine C2:8ABA MenuDrawShopHand
; WHAT IT DOES: Draws the hand at the row in $0D9C.
; HOW: Only while the blinking shows it. $0DA6 says which bits of the count are cleared, so how fast it
; blinks.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28ABA, $C28AB7)
MenuDrawShopHand:
    php
    sep #$20
    jsr.w MenuBlinkAtSpeed
    bcs .L1
    lda.w second_hand_row
    jsr.w MenuHandPlace
    rep #$20
    sta.w sprite_table+116
    lda.w second_hand_look
    sta.w sprite_table+118
.L1:
    plp
    rts

; @routine C2:8AD5 MenuStartAllHands
; WHAT IT DOES: Shows a hand at every character, for something that works on the whole party.
; HOW: Starts the task below with three counts a frame apart, so that the hands blink one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28AD5, $C28AD2)
MenuStartAllHands:
    php
    rep #$30
    lda.w #lo16(MenuAllHandsTask)
    ldx.w #$0030
    jsr.w MenuTaskStart
    lda.w #$0103
    sta.w second_hand_clocks
    sep #$20
    lda.b #$02
    sta.w second_hand_clocks+2
    lda.b #$02
    sta.w second_hand_blink
    plp
    rts

; @routine C2:8AF5 MenuAllHandsTask
; WHAT IT DOES: The task that keeps a hand at every character.
; HOW: Draws them, once a frame.
; WAITS: one frame each time round.
; Entry: nothing. Exit: it does not come back; the screen stops it.
    %at($C28AF5, $C28AF2)
MenuAllHandsTask:
    jsr.w MenuDrawAllHands
    jsr.w MenuTaskPause
    bra MenuAllHandsTask

; @routine C2:8AFD MenuDrawAllHands
; WHAT IT DOES: Draws a blinking hand at each character of the active party.
; HOW: Each of the three has a count of its own; when it runs over, the hand's bit at $0DA0 changes. Those
; whose bit is 0 get the place of their row, beginning with the one at $0D9C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28AFD, $C28AFA)
MenuDrawAllHands:
    php
    rep #$30
    lda.w #$3020
    sta.w sprite_table+118
    sta.w sprite_table+122
    sta.w sprite_table+126
    sep #$20
    sta.w cursor_hidden
    lda.b #$FC
    trb.w second_hand_clocks
    trb.w second_hand_clocks+1
    trb.w second_hand_clocks+2
    lda.b #$00
    dec.w second_hand_clocks
    bpl .L1
    ora.b #$01
.L1:
    dec.w second_hand_clocks+1
    bpl .L2
    ora.b #$02
.L2:
    dec.w second_hand_clocks+2
    bpl .L3
    ora.b #$04
.L3:
    eor.w second_hand_blink
    sta.w second_hand_blink
    lda.w second_hand_row
    sta.b menu_work+4
    rep #$30
    lda.w second_hand_blink
    and.w #$00FF
    sta.b menu_work
    lda.b party_count
    and.w #$00FF
    sta.b menu_work+2
    ldy.b menu_zero
.L4:
    lsr.b menu_work
    bcs .L5
    lda.b menu_work+4
    jsr.w MenuHandPlace
    sta.w sprite_table+116,y
.L5:
    iny
    iny
    iny
    iny
    inc.b menu_work+4
    dec.b menu_work+2
    bne .L4
    plp
    rts

; @routine C2:8B69 MenuBlinkAtSpeed
; WHAT IT DOES: Tells whether something that blinks is to be hidden now, at a speed the screen chooses.
; HOW: The count is cut by the mask at $0DA6.
; WAITS: no.
; Entry: nothing. Exit: true if it is hidden.
    %at($C28B69, $C28B66)
MenuBlinkAtSpeed:
    lda.w second_hand_speed
    bra MenuBlinkCount

; @routine C2:8B6E MenuBlink
; WHAT IT DOES: Tells whether something that blinks every four frames is to be hidden now.
; HOW: The count is cut to 0 to 3.
; WAITS: no.
; Entry: nothing. Exit: the blinking's state.
    %at($C28B6E, $C28B6B)
MenuBlink:
    lda.b #$FC

; @routine C2:8B70 MenuBlinkCount
; WHAT IT DOES: Counts for the blinking of the second hand.
; HOW: The count loses the bits of the mask and goes down by one; when it runs below 0 the state at $0DA0
; turns.
; WAITS: no.
; Entry: mask, the bits to clear. Exit: the state, bit 0 of $0DA0.
    %at($C28B70, $C28B6D)
MenuBlinkCount:
    trb.w second_hand_clocks
    dec.w second_hand_clocks
    bpl .L1
    lda.w second_hand_blink
    eor.b #$01
    sta.w second_hand_blink
.L1:
    lda.w second_hand_blink
    lsr a
    rts

; @routine C2:8B85 MenuHandPlace
; WHAT IT DOES: Tells where the second hand stands for a row.
; HOW: The place in the table for the hand at $9380, two dots to the right and one line up. Entered with a
; wide accumulator it takes the word as it stands and adds 2 to it, so the line is not moved up there.
; WAITS: no.
; Entry: row. Exit: the column in the low byte, the line in the high one.
    %at($C28B85, $C28B82)
MenuHandPlace:
    jsr.w MenuCursorEntry
    lda.w cursor_place_line,x
    dec a
    xba
    lda.w cursor_place_column,x
    inc a
    inc a
    rts

; @routine C2:8B93 MenuStartScrollBar
; WHAT IT DOES: Starts the mark that shows how far a long list has been scrolled.
; HOW: Starts the task below and lets it draw.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28B93, $C28B90)
MenuStartScrollBar:
    php
    sep #$20
    stz.w scroll_bar_off
    rep #$30
    lda.w #lo16(MenuScrollBarTask)
    ldx.w #$0020
    jsr.w MenuTaskStart
    plp
    rts

; @routine C2:8BA6 MenuTimesFour
; WHAT IT DOES: Multiplies a number by four.
; HOW: With the multiplier.
; WAITS: no.
; Entry: the number. Exit: the low byte of the product.
    %at($C28BA6, $C28BA3)
MenuTimesFour:
    sta.l WRMPYA
    lda.b #$04
    sta.l WRMPYB
    xba
    xba
    nop
    lda.l RDMPYL
    rts

; @routine C2:8BB8 MenuScrollBarTask
; WHAT IT DOES: The task that shows with two blinking arrows how far a list has been scrolled and which way
; it goes on.
; HOW: Eight frames shown, eight frames not. The line is the list's position times the step at $0D98 (in
; lines and 256ths) from the first line at $0D93; the lower arrow stands eight lines further down, one more
; if the sum ran over. The upper is drawn only if something lies above, the lower only if something lies
; below.
; WAITS: one frame each time round.
; Entry: nothing. Exit: it does not come back; the screens stop it.
    %at($C28BB8, $C28BB5)
MenuScrollBarTask:
    sep #$20
    ldx.w #$E000
    txy
    lda.b #$F8
    trb.w scroll_bar_clock
    dec.w scroll_bar_clock
    bpl .L1
    lda.w scroll_bar_shown
    eor.b #$01
    sta.w scroll_bar_shown
.L1:
    lda.w scroll_bar_shown
    lsr a
    bcc .L3
    lda.w scroll_bar_off
    bne .L4
    lda.w scroll_bar_position
    sta.l WRMPYA
    lda.w scroll_bar_step_fraction
    sta.l WRMPYB
    lda.w scroll_bar_column
    sta.b menu_work
    sta.b menu_work+2
    lda.l RDMPYH
    pha
    lda.w scroll_bar_step
    sta.l WRMPYB
    pla
    clc
    adc.w scroll_bar_line
    adc.l RDMPYL
    sta.b menu_work+1
    adc.b #$08
    sta.b menu_work+3
    lda.w scroll_bar_end
    beq .L4
    lda.w scroll_bar_position
    beq .L2
    ldx.b menu_work
    stx.w sprite_table+120
.L2:
    cmp.w scroll_bar_end
    bcs .L3
    ldy.b menu_work+2
    sty.w sprite_table+124
.L3:
    ldx.w #$3022
    stx.w sprite_table+122
    ldx.w #$B022
    stx.w sprite_table+126
.L4:
    jsr.w MenuTaskPause
    jmp.w MenuScrollBarTask
