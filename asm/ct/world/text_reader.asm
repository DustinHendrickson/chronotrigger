; Reading on in a name, a word or a number that a text code has put into a text.

; @routine C2:5BF5 WorldTextWordLetter
; WHAT IT DOES: Writes the next letter of a name or a word, and goes on as far as this step may.
; HOW: The letter is read and drawn, then two counts go down: the letters left of the word and
; those left of the step. A table of four has the way on.
; WAITS: no.
; Entry: the high byte of A is that of a one byte glyph's number; it is 0 in the game. Exit: nothing.
    %at($C25BF5, $C25BCA)
WorldTextWordLetter:
    lda.b [text_word_pointer]
    rep #$20
    inc.b text_word_pointer
    sep #$20
    cmp.b #$01
    beq .L1
    cmp.b #$02
    bne .L2
.L1:
    xba
    lda.b [text_word_pointer]
    rep #$20
    inc.b text_word_pointer
.L2:
    rep #$20
    sta.b text_letter
    sep #$20
    jsr.w WorldTextDrawLetter
    lda.b #$00
    dec.b text_word_left
    beq .L3
    ora.b #$01
.L3:
    dec.b text_letters_per_call
    beq .L4
    ora.b #$02
.L4:
    asl a
    tax
    jmp.w (WorldTextAfterWordLetter,x)

; @routine C2:5C30 WorldTextWordAndStepOver
; WHAT IT DOES: The word and the step end with the same letter.
; HOW: The next step reads the text itself again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C30, $C25C05)
WorldTextWordAndStepOver:
    stz.b text_reads_from

; @routine C2:5C32 WorldTextWordStepOver
; WHAT IT DOES: The step is over in the middle of a word.
; HOW: Notes it in the text's state.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C32, $C25C07)
WorldTextWordStepOver:
    lda.b #$10
    sta.b text_stop
    rts

; @routine C2:5C37 WorldTextWordOver
; WHAT IT DOES: The word is over and the step is not: goes on with the text itself.
; HOW: A jump into the reader of the text.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25C37, $C25C0C)
WorldTextWordOver:
    stz.b text_reads_from
    jmp.w TextReadNext

; @routine C2:5C3C WorldTextWordGoesOn
; WHAT IT DOES: Neither is over: the word's next letter.
; HOW: Back to the start.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25C3C, $C25C11)
WorldTextWordGoesOn:
    bra WorldTextWordLetter

; @routine C2:5C3E WorldTextDigit
; WHAT IT DOES: Writes the next digit of a number, and goes on as far as this step may.
; HOW: The digits are the values 0 to 9; the glyph of 0 is added to them. The rest is as with a word.
; WAITS: no.
; Entry: the high byte of A goes into the glyph's number; it is 0 in the game. Exit: nothing.
    %at($C25C3E, $C25C13)
WorldTextDigit:
    lda.b [text_word_pointer]
    clc
if !JP == 0
    adc.b #$D4
else
    adc.b #$73
endif
    rep #$20
    sta.b text_letter
    inc.b text_word_pointer
    sep #$20
    jsr.w WorldTextDrawLetter
    lda.b #$00
    dec.b text_word_left
    beq .L1
    ora.b #$01
.L1:
    dec.b text_letters_per_call
    beq .L2
    ora.b #$02
.L2:
    asl a
    tax
    jmp.w (WorldTextAfterNumberDigit,x)

; @routine C2:5C69 WorldTextNumberAndStepOver
; WHAT IT DOES: The number and the step end with the same digit.
; HOW: The next step reads the text itself again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C69, $C25C3E)
WorldTextNumberAndStepOver:
    stz.b text_reads_from

; @routine C2:5C6B WorldTextNumberStepOver
; WHAT IT DOES: The step is over in the middle of a number.
; HOW: Notes it in the text's state.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C6B, $C25C40)
WorldTextNumberStepOver:
    lda.b #$10
    sta.b text_stop
    rts

; @routine C2:5C70 WorldTextNumberOver
; WHAT IT DOES: The number is over and the step is not: goes on with the text itself.
; HOW: A jump into the reader of the text.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25C70, $C25C45)
WorldTextNumberOver:
    stz.b text_reads_from
    jmp.w TextReadNext

; @routine C2:5C75 WorldTextNumberGoesOn
; WHAT IT DOES: Neither is over: the number's next digit.
; HOW: Back to the start.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25C75, $C25C4A)
WorldTextNumberGoesOn:
    bra WorldTextDigit

; @routine C2:5C77 WorldTextHexDigit
; WHAT IT DOES: Writes the next digit of a number in base 16, and goes on as far as this step may.
; HOW: The digits stand ready as glyphs. Otherwise it is the same as with a word.
; WAITS: no.
; Entry: the high byte of A is that of a one byte glyph's number; it is 0 in the game. Exit: nothing.
    %at($C25C77, $C25C4C)
WorldTextHexDigit:
    lda.b [text_word_pointer]
    rep #$20
    inc.b text_word_pointer
    sep #$20
    cmp.b #$01
    beq .L1
    cmp.b #$02
    bne .L2
.L1:
    xba
    lda.b [text_word_pointer]
    rep #$20
    inc.b text_word_pointer
.L2:
    rep #$20
    sta.b text_letter
    sep #$20
    jsr.w WorldTextDrawLetter
    lda.b #$00
    dec.b text_word_left
    beq .L3
    ora.b #$01
.L3:
    dec.b text_letters_per_call
    beq .L4
    ora.b #$02
.L4:
    asl a
    tax
    jmp.w (WorldTextAfterHexDigit,x)

; @routine C2:5CB2 WorldTextHexAndStepOver
; WHAT IT DOES: The number in base 16 and the step end with the same digit.
; HOW: The next step reads the text itself again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25CB2, $C25C87)
WorldTextHexAndStepOver:
    stz.b text_reads_from

; @routine C2:5CB4 WorldTextHexStepOver
; WHAT IT DOES: The step is over in the middle of a number in base 16.
; HOW: Notes it in the text's state.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25CB4, $C25C89)
WorldTextHexStepOver:
    lda.b #$10
    sta.b text_stop
    rts

; @routine C2:5CB9 WorldTextHexOver
; WHAT IT DOES: The number in base 16 is over and the step is not: goes on with the text itself.
; HOW: A jump into the reader of the text.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25CB9, $C25C8E)
WorldTextHexOver:
    stz.b text_reads_from
    jmp.w TextReadNext

; @routine C2:5CBE WorldTextHexGoesOn
; WHAT IT DOES: Neither is over: the next digit of the number in base 16.
; HOW: Back to the start.
; WAITS: no.
; Entry: the high byte of A, 0 in the game. Exit: nothing.
    %at($C25CBE, $C25C93)
WorldTextHexGoesOn:
    bra WorldTextHexDigit

; @routine C2:5D23 WorldTextNameLength
; WHAT IT DOES: Counts the letters of an item's or a technique's name.
; HOW: Up to the end mark, 10 at most in the US version and 8 in the Japanese one.
; WAITS: no.
; Entry: the name's place is noted. Exit: A, the letters.
    %at($C25D23, $C25CF8)
WorldTextNameLength:
    ldy.w #$0000
.L1:
    lda.b [text_word_pointer],y
if !JP == 0
    cmp.b #$EF
    beq .L2
    iny
    cpy.w #$000A
    bcc .L1
.L2:
    tya
    rts
else
    cmp.b #$FF
    beq .J1
    iny
    cpy.w #$0008
    bcc .L1
.J1:
    tya
    rts
endif

if !JP == 0
; @routine C2:5D34 WorldTextLongNameLength
; WHAT IT DOES: Counts the letters of a technique's name that may have a sign before it.
; HOW: The same with 11 letters at most. The Japanese version has no such routine.
; WAITS: no.
; Entry: the name's place is noted. Exit: A, the letters.
    %at($C25D34, $C25D34)
WorldTextLongNameLength:
    ldy.w #$0000
.L1:
    lda.b [text_word_pointer],y
    cmp.b #$EF
    beq .L2
    iny
    cpy.w #$000B
    bcc .L1
.L2:
    tya
    rts
endif

; @routine C2:5D45 WorldTextGivenNameLength
; WHAT IT DOES: Counts the letters of a name the player gave.
; HOW: A 0 ends it; 5 at most.
; WAITS: no.
; Entry: the name's place is noted. Exit: A, the letters.
    %at($C25D45, $C25D09)
WorldTextGivenNameLength:
    ldy.w #$0000
.L1:
    lda.b [text_word_pointer],y
    cmp.b #$00
    beq .L2
    iny
    cpy.w #$0005
    bcc .L1
.L2:
    tya
    rts

; The jump table of WorldTextWordLetter.
    %at($C25C28, $C25BFD)
WorldTextAfterWordLetter:
    dw lo16(WorldTextWordAndStepOver)
    dw lo16(WorldTextWordStepOver)
    dw lo16(WorldTextWordOver)
    dw lo16(WorldTextWordGoesOn)

; The jump table of WorldTextDigit.
    %at($C25C61, $C25C36)
WorldTextAfterNumberDigit:
    dw lo16(WorldTextNumberAndStepOver)
    dw lo16(WorldTextNumberStepOver)
    dw lo16(WorldTextNumberOver)
    dw lo16(WorldTextNumberGoesOn)

; The jump table of WorldTextHexDigit.
    %at($C25CAA, $C25C7F)
WorldTextAfterHexDigit:
    dw lo16(WorldTextHexAndStepOver)
    dw lo16(WorldTextHexStepOver)
    dw lo16(WorldTextHexOver)
    dw lo16(WorldTextHexGoesOn)
