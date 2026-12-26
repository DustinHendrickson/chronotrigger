; The text window on the map: opening it, writing a text into it piece by piece, waiting for the button,
; choices, and closing it.

; @routine C0:1ADF FieldMoveChoice
; WHAT IT DOES: Moves the pointer of a choice in the text window with the pad, and takes the answer.
; HOW: The pointer goes round between the first and the last line that can be chosen. The button for
; confirming makes the choice; the line is kept as the answer and the pointer gets the number that
; removes it. Before and after the choice the button only lets a waiting text go on.
; WAITS: no.
; Entry: a: the state of the choice, not 0. Exit: nothing.
    %at($C01ADF, $C01ADF)
FieldMoveChoice:
    cmp.b #$01
    beq .L2
    cmp.b #$02
    bne .L1
    lda.w direction_pressed
    bit.b #$04
    bne .L4
    bit.b #$08
    bne .L7
    lda.w action_held
    bit.b #$80
    beq .L3
    lda.b #$03
    sta.b choice_state
    rts
.L1:
    lda.b choice_line
    bmi .L2
    cmp.b #$04
    beq .L2
    sta.b choice_answer
    lda.b #$04
    sta.b choice_line
.L2:
    lda.w action_pressed
    bit.b #$80
    beq .L3
    ldx.w #$0000
    stx.b dialogue_wait
.L3:
    rts
.L4:
    lda.b choice_line
    inc a
    cmp.b choice_last_line
    beq .L5
    bcs .L6
.L5:
    sta.b choice_line
    rts
.L6:
    lda.b choice_first_line
    bra .L5
.L7:
    lda.b choice_line
    beq .L8
    dec a
    cmp.b choice_first_line
    bcs .L5
.L8:
    lda.b choice_last_line
    bra .L5

; @routine C0:1F87 FieldRunTextWindow
; WHAT IT DOES: One frame of the text window: opening, writing, waiting, the next page, closing.
; HOW: A state byte counts the steps. The letters' tiles are cleared and sent in four frames, the window
; unrolls four lines a frame to $28, the text is written, and then the wait goes on until its count runs
; out or the button is pressed. If the text has more, the next line or a cleared window follows, else the
; window rolls up. A choice opens when the whole text is there, and its answer ends the wait. Without a
; side asked for, the window goes to the half of the screen where the speaker is not.
; WAITS: no; one call a frame.
; Entry: nothing. Exit: nothing.
    %at($C01F87, $C01F87)
FieldRunTextWindow:
    lda.b dialogue_step
    bne .L1
    rtl
.L1:
    dec a
    beq .L2
    dec a
    beq .L3
    dec a
    beq .L3
    dec a
    beq .L3
    dec a
    beq .L5
    dec a
    beq .L11
    dec a
    beq .L12
    dec a
    beq .L2
    dec a
    beq .L3
    dec a
    beq .L3
    dec a
    beq .L3
    dec a
    beq .L4
    dec a
    beq .L13
    rtl
.L2:
    jsr.w FieldClearLetters
    inc.b dialogue_step
    stz.b dialogue_line
    lda.b #$01
    sta.b letters_upload_wanted
    rtl
.L3:
    inc.b dialogue_step
    inc.b dialogue_line
    rtl
.L4:
    lda.b #$06
    sta.b dialogue_step
    jsr.w FieldWriteText
    rtl
.L5:
    lda.b dialogue_window_place
    bne .L10
    lda.b dialogue_place_wanted
    beq .L6
    cmp.b #$01
    beq .L7
    cmp.b #$02
    beq .L8
.L6:
    ldx.b speaker_object
    lda.w object_screen_y,x
    bpl .L8
.L7:
    lda.b #$01
    bra .L9
.L8:
    lda.b #$02
.L9:
    sta.b dialogue_window_place
    stz.b dialogue_window_open_lines
    stz.b dialogue_line
    stz.b dialogue_opening_mark
    stz.b letters_upload_wanted
    jsr.w FieldStartText
    rtl
.L10:
    lda.b #$29
    dec a
    cmp.b dialogue_window_open_lines
    beq .L14
    inc.b dialogue_window_open_lines
    cmp.b dialogue_window_open_lines
    beq .L14
    inc.b dialogue_window_open_lines
    cmp.b dialogue_window_open_lines
    beq .L14
    inc.b dialogue_window_open_lines
    cmp.b dialogue_window_open_lines
    beq .L14
    inc.b dialogue_window_open_lines
    cmp.b dialogue_window_open_lines
    beq .L14
    rtl
.L11:
    jsr.w FieldWriteText
    rtl
.L12:
    lda.b choice_state
    beq .L16
    cmp.b #$01
    bne .L22
    lda.w text_stop
    bne .L16
    lda.b choice_first_line
    sta.b choice_line
    lda.b #$02
    sta.b choice_state
    rtl
.L13:
    lda.b dialogue_window_open_lines
    beq .L15
    dec.b dialogue_window_open_lines
    beq .L15
    dec.b dialogue_window_open_lines
    beq .L15
    dec.b dialogue_window_open_lines
    beq .L15
    dec.b dialogue_window_open_lines
    rtl
.L14:
    lda.b #$06
    sta.b dialogue_step
    jsr.w FieldWriteText
    rtl
.L15:
    stz.b dialogue_step
    stz.b dialogue_window_place
    lda.b #$20
    trb.b field_state_switches
    rtl
.L16:
    bra .L23
.L17:
    lda.w text_stop
    beq .L18
    cmp.b #$09
    beq .L19
    cmp.b #$0A
    beq .L19
    cmp.b #$0B
    beq .L19
    cmp.b #$0C
    beq .L19
    cmp.b #$05
    beq .L20
    cmp.b #$06
    beq .L20
    cmp.b #$07
    beq .L20
    cmp.b #$08
    beq .L20
    cmp.b #$03
    beq .L21
.L18:
    lda.b #$0D
    sta.b dialogue_step
    rtl
.L19:
    lda.b #$08
    sta.b dialogue_step
    rtl
.L20:
    lda.b dialogue_line
    cmp.b #$03
    beq .L19
    lda.b #$06
    sta.b dialogue_step
    rtl
.L21:
    lda.w text_pause_length
    beq .L18
    lda.b #$06
    sta.b dialogue_step
    rtl
.L22:
    cmp.b #$03
    beq .L17
    rtl
.L23:
    ldx.b dialogue_wait
    beq .L17
    cpx.w #$FFFF
    beq .L24
    dex
    stx.b dialogue_wait
.L24:
    rtl

; @routine C0:20B2 FieldClearLetters
; WHAT IT DOES: Clears the tiles the letters of the text window are drawn into, in work RAM.
; HOW: The empty tile is copied out of the ROM twice, 32 bytes, and then what is there is copied behind
; itself, doubling it up to 1024 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C020B2, $C020B2)
FieldClearLetters:
    phb
    ldx.w #$0000
    ldy.w #$F000
    rep #$20
    lda.w #$001F
    mvn $7E,$D2
    lda.w #$001F
    ldx.w #$0000
    mvn $7E,$D2
    ldx.w #$F000
    lda.w #$003F
    mvn $7E,$7E
    ldx.w #$F000
    lda.w #$007F
    mvn $7E,$7E
    ldx.w #$F000
    lda.w #$00FF
    mvn $7E,$7E
    ldx.w #$F000
    lda.w #$01FF
    mvn $7E,$7E
    plb
    sep #$20
    rts

; @routine C0:20F2 FieldStartText
; WHAT IT DOES: Gets the text program going on a new text.
; HOW: Hands it the text's number, the list it is in, and where to draw the letters. The list is the one
; the place's script has named, or the field's own for the texts about treasure.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C020F2, $C020F2)
FieldStartText:
    lda.b dialogue_text_number
    sta.w text_number
    lda.b field_state_switches
    bit.b #$20
    beq .L1
    ldx.w #ver($FF00,$AC10)
    stx.w text_list_pointer
if !JP == 0
    lda.b #$DE
else
    lda.b #$F6
endif
    bra .L2
.L1:
    ldx.b dialogue_list
    stx.w text_list_pointer
    lda.b dialogue_list_bank
.L2:
    sta.w text_list_bank
    ldx.w #$F000
    stx.w text_letters_pointer
    lda.b #$7E
    sta.w text_letters_pointer_bank
    lda.b #$00
    sta.w text_manner
    jsl WorldTextStartEntry
    rts

; @routine C0:2126 FieldWriteText
; WHAT IT DOES: Writes the next bit of the text into the window and decides whether to go on or to wait.
; HOW: If the last piece ended a line, a new one is started first, after the last line the first again.
; The text program writes a piece and says why it stopped. An ended text and most stops wait for the
; button; stops 7 and 8 do so within a page; stops 5 and 6 go right on to the next line; stop 3 waits for
; a time out of the text, in units of 15 frames. A stop on the last line waits in any case, with the
; count it finds.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02126, $C02126)
FieldWriteText:
    lda.w text_stop
    bne .L2
.L1:
    stz.b letters_upload_wanted
    rts
.L2:
    cmp.b #$09
    beq .L5
    cmp.b #$0A
    beq .L5
    cmp.b #$0B
    beq .L5
    cmp.b #$0C
    beq .L5
    cmp.b #$05
    beq .L4
    cmp.b #$06
    beq .L4
    cmp.b #$07
    beq .L4
    cmp.b #$08
    beq .L4
    cmp.b #$03
    beq .L3
    bra .L8
.L3:
    lda.w text_pause_length
    beq .L1
    bra .L8
.L4:
    lda.b dialogue_line
    cmp.b #$03
    bne .L6
.L5:
    lda.b #$00
    bra .L7
.L6:
    inc a
.L7:
    sta.b dialogue_line
    stz.b dialogue_text_mark
    jsr.w FieldClearLetters
.L8:
    lda.b #$01
    sta.w text_letters_per_call
    jsl WorldTextStepEntry
    lda.w text_stop
    beq .L13
    cmp.b #$10
    beq .L9
    cmp.b #$09
    beq .L14
    cmp.b #$0A
    beq .L14
    cmp.b #$0B
    beq .L13
    cmp.b #$0C
    beq .L13
    cmp.b #$05
    beq .L12
    cmp.b #$06
    beq .L12
    cmp.b #$07
    beq .L11
    cmp.b #$08
    beq .L11
    cmp.b #$03
    beq .L10
.L9:
    lda.b #$01
    sta.b letters_upload_wanted
    rts
.L10:
    lda.w text_pause_length
    beq .L14
    sta.w WRMPYA
    lda.b #$0F
    sta.w WRMPYB
    nop
    nop
    lda.b #$07
    sta.b dialogue_step
    ldx.w RDMPYL
    stx.b dialogue_wait
    bra .L9
.L11:
    ldx.w #$FFFF
    stx.b dialogue_wait
    lda.b #$07
    sta.b dialogue_step
.L12:
    lda.b dialogue_line
    cmp.b #$03
    bne .L9
    bra .L14
.L13:
    ldx.w #$FFFF
    stx.b dialogue_wait
.L14:
    lda.b #$07
    sta.b dialogue_step
    lda.b #$81
    sta.b letters_upload_wanted
    rts
