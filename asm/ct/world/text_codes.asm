; Reading a text: letters, common words written as one byte, and codes. A code can stop the step or
; put a number in, which is turned into digits first and then drawn like a word.

; @routine C2:58B2 TextReadNext
; WHAT IT DOES: Reads the next byte of the text and does what it says.
; HOW: The upper byte values are letters, drawn at once; the rest are common words and codes.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: nothing.
    %at($C258B2, $C258BB)
TextReadNext:
    lda.b [text_pointer]
    rep #$20
    inc.b text_pointer
    sep #$20
if !JP == 0
    cmp.b #$A0
else
    cmp.b #$40
endif
    bcc TextWordOrCode

; @routine C2:58BE TextDrawLetter
; WHAT IT DOES: Draws one letter and reads on, until the step has drawn as many as it was asked for.
; HOW: The count goes down with every letter; at 0 the step ends and says that there is more to come.
; WAITS: no.
; Entry: a: the letter. Exit: nothing.
    %at($C258BE, $C258C7)
TextDrawLetter:
    rep #$20
    sta.b text_letter
    sep #$20
    jsr.w WorldTextDrawLetter
    dec.b text_letters_per_call
    bne TextReadNext
    lda.b #$10
    sta.b text_stop
    rts

; @routine C2:58D0 TextWordOrCode
; WHAT IT DOES: A byte that is no letter: a common word is begun, or a code is done.
; HOW: From 33 on it is a word: a list gives its address, the word's first byte is its length, and the
; reader goes on in the word. Below that the code picks its handler.
; WAITS: no.
; Entry: a: the byte. Exit: nothing.
    %at($C258D0, $C258D9)
TextWordOrCode:
    cmp.b #$21
    bcc .L1
    sta.b text_word_code
    sec
    sbc.b #$21
    asl a
    tax
    rep #$20
    lda.l text_common_words,x
    sta.b text_word_pointer
    lda.w #$0000
    sep #$20
if !JP == 0
    lda.b #$DE
else
    lda.b #$F6
endif
    sta.b text_word_bank
    lda.b [text_word_pointer]
    sta.b text_word_left
    rep #$20
    inc.b text_word_pointer
    sep #$20
    lda.b #$01
    sta.b text_reads_from
    jmp.w WorldTextWordLetter
.L1:
    tay
    asl a
    tax
    jmp.w (TextCode,x)

; @routine C2:5945 TextCodePause
; WHAT IT DOES: A code with a number behind it stops the step.
; HOW: The number, a length of time, is left for the caller to read.
; WAITS: no; the caller does the waiting.
; Entry: y: the code. Exit: nothing.
    %at($C25945, $C2594E)
TextCodePause:
    lda.b [text_pointer]
    sta.b text_pause_length
    rep #$20
    inc.b text_pointer
    sep #$20

; @routine C2:594F TextCodeStop
; WHAT IT DOES: A code that stops the step: the end, a new line, a new page or a wait for a button.
; HOW: The code itself is the reason the caller finds, and the next step goes on by it.
; WAITS: no.
; Entry: y: the code. Exit: nothing.
    %at($C2594F, $C25958)
TextCodeStop:
    tya
    sta.b text_stop
    rts

; @routine C2:5953 TextCodeNumber8
; WHAT IT DOES: Puts an 8-bit number into the text.
; HOW: The number is the next byte of the list of inserts. It becomes decimal digits without leading
; noughts, or, where a switch asks for it, two hexadecimal digits.
; WAITS: no.
; Entry: the text's block. Exit: nothing.
    %at($C25953, $C2595C)
TextCodeNumber8:
    lda.b [text_inserts]
    sta.b text_insert_value
    rep #$20
    inc.b text_inserts
    sep #$20
    lda.b text_numbers_in_hex
    bne .L1
    jsr.w WorldTextDigitsOfByte
    ldx.b text_digits_made
    stx.b text_digits
    lda.b text_letter_low
    sta.b text_digits+2
    jsr.w WorldTextTrimThree
    jmp.w TextDigitsStart
.L1:
    rep #$20
    stz.b text_insert_value_high
    lda.b text_insert_value
    sta.b text_digits_made
    jsr.w WorldTextHexPair
    lda.w #$0002
    sep #$20
    jmp.w WorldTextSayHexNumber

; @routine C2:5985 TextCodeNumber16
; WHAT IT DOES: Puts a 16-bit number into the text.
; HOW: The number is the next word of the list of inserts. It becomes decimal digits without leading
; noughts, or, where a switch asks for it, four hexadecimal digits, the high byte's first.
; WAITS: no.
; Entry: the text's block. Exit: nothing.
    %at($C25985, $C2598E)
TextCodeNumber16:
    rep #$20
    lda.b [text_inserts]
    sta.b text_insert_value
    inc.b text_inserts
    inc.b text_inserts
    lda.w #$0000
    sep #$20
    lda.b text_numbers_in_hex
    bne .L1
    jsr.w WorldTextDigitsOfWord
    ldx.b text_digits_made
    stx.b text_digits
    ldx.b text_letter_low
    stx.b text_digits+2
    lda.b text_dots_over+1
    sta.b text_digits+4
    jsr.w WorldTextTrimFive
    jmp.w TextDigitsStart
.L1:
    rep #$20
    stz.b text_insert_value_high
    lda.b text_insert_value
    xba
    sta.b text_digits_made
    jsr.w WorldTextHexPair
    lda.b text_insert_value
    sta.b text_digits_made
    jsr.w WorldTextHexPair
    lda.w #$0004
    sep #$20
    jmp.w WorldTextSayHexNumber

; @routine C2:59C8 TextCodeNumber24
; WHAT IT DOES: Puts a 24-bit number into the text, always in decimal.
; HOW: The number is the next three bytes of the list of inserts. Its eight digits are copied and the
; leading noughts dropped.
; WAITS: no.
; Entry: the text's block. Exit: nothing.
    %at($C259C8, $C259D1)
TextCodeNumber24:
    rep #$20
    lda.b [text_inserts]
    sta.b text_insert_value
    sep #$20
    ldy.w #$0002
    lda.b [text_inserts],y
    sta.b text_insert_value_high
    rep #$20
    lda.b text_inserts
    clc
    adc.w #$0003
    sta.b text_inserts
    lda.w #$0000
    sep #$20
    jsr.w WorldTextDigitsOfLong
    ldx.b text_digits_made
    stx.b text_digits
    ldx.b text_letter_low
    stx.b text_digits+2
    ldx.b text_dots_over+1
    stx.b text_digits+4
    ldx.b text_digit_found+1
    stx.b text_digits+6
    jsr.w WorldTextTrimEight

; @routine C2:59FC TextDigitsStart
; WHAT IT DOES: The reader goes on in the digits of a number.
; HOW: Sets how many there are, where they lie and what kind they are, and draws the first.
; WAITS: no.
; Entry: a: how many digits. Exit: nothing.
    %at($C259FC, $C25A05)
TextDigitsStart:
    sta.b text_word_left
    ldx.w #$0240
    stx.b text_word_pointer
    lda.b #$00
    sta.b text_word_bank
    lda.b #$02
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextDigit

; The jump table of TextWordOrCode.
    %at($C25903, $C2590C)
TextCode:
    dw lo16(TextCodeStop)
    dw lo16(WorldTextSayWideLetter)
    dw lo16(WorldTextSayWideLetter)
    dw lo16(TextCodePause)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeStop)
    dw lo16(TextCodeNumber8)
    dw lo16(TextCodeNumber16)
    dw lo16(TextCodeNumber24)
    dw lo16(WorldTextNothing)
    dw lo16(WorldTextSayNumberedMember)
    dw lo16(WorldTextExtraCode)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayCharacter)
    dw lo16(WorldTextSayFirstNickname)
    dw lo16(WorldTextSayPartyMember)
    dw lo16(WorldTextSayPartyMember)
    dw lo16(WorldTextSayPartyMember)
    dw lo16(WorldTextSaySecondNickname)
    dw lo16(WorldTextSayItem)
    dw lo16(WorldTextSayCraft)
