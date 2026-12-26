; The text codes that put something in the place of a letter: names, numbers and words of the dictionary.

; @routine C2:5A11 WorldTextSayHexNumber
; WHAT IT DOES: Starts writing a number in base 16, whose glyphs stand ready.
; HOW: Points the reader at the glyphs at $0240 and goes on with the first of them.
; WAITS: no.
; Entry: A, how many digits. Exit: nothing.
    %at($C25A11, $C25A1A)
WorldTextSayHexNumber:
    sta.b text_word_left
    ldx.w #$0240
    stx.b text_word_pointer
    lda.b #$00
    sta.b text_word_bank
    lda.b #$03
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextHexDigit

; @routine C2:5A26 WorldTextSayNumberedMember
; WHAT IT DOES: Text code 17: writes the name of the character whose number is the next parameter.
; HOW: The names the player gave lie in work RAM; a table has the place of each.
; WAITS: no.
; Entry: the high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
    %at($C25A26, $C25A2F)
WorldTextSayNumberedMember:
    lda.b [text_inserts]
    rep #$20
    inc.b text_inserts
    asl a
    tax
    lda.l text_character_names,x
    sta.w text_word_pointer
    sep #$20
    lda.b #$7E
    sta.w text_word_bank
    lda.b #$01
    sta.b text_reads_from
    jsr.w WorldTextGivenNameLength
    sta.w text_word_left
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5A4C WorldTextExtraCode
; WHAT IT DOES: Text code 18: the byte after it is either another code, or a word of the
; second part of the dictionary.
; HOW: Bytes under 8 go through a table, which has only two entries: technique and enemy
; names. From 8 on the byte less 8 counts on from word 31. A word begins with its length.
; WAITS: no.
; Entry: the high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
    %at($C25A4C, $C25A55)
WorldTextExtraCode:
    lda.b [text_pointer]
    rep #$20
    inc.b text_pointer
    sep #$20
    cmp.b #$08
    bcc .L1
    sta.b text_word_code
    sec
    sbc.b #$08
    rep #$20
    clc
    adc.w #$001F
    asl a
    tax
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
    asl a
    tax
    jmp.w (WorldTextItemKind,x)

; @routine C2:5A8E WorldTextSayTechnique
; WHAT IT DOES: Writes the name of the technique whose number is the next parameter.
; HOW: The names have a fixed length, 11 letters in the US version and 8 in the Japanese one;
; an end mark shortens it. In the US version a name may begin with a sign that is no letter;
; it is left out and the rest counted again.
; WAITS: no.
; Entry: the high byte of A, 0 in the game; the Japanese version multiplies it along. Exit: nothing.
    %at($C25A8E, $C25A97)
WorldTextSayTechnique:
    lda.b [text_inserts]
    rep #$20
    inc.b text_inserts
if !JP == 0
    sep #$20
    sta.l WRMPYA
    lda.b #$0B
    sta.l WRMPYB
    nop
    clc
    rep #$20
    lda.l RDMPYL
else
    asl a
    asl a
    asl a
endif
if !JP == 0
    adc.w #$15C4
else
    adc.w #$13E0
endif
    sta.w text_word_pointer
    sep #$20
    lda.b #$CC
    sta.w text_word_bank
if !JP == 0
    jsr.w WorldTextLongNameLength
else
    jsr.w WorldTextNameLength
endif
    sta.w text_word_left
if !JP == 0
    lda.b [text_word_pointer]
    cmp.b #$2F
    bne .L1
    rep #$20
    inc.w text_word_pointer
    sep #$20
    jsr.w WorldTextNameLength
    sta.w text_word_left
endif
.L1:
    bra WorldTextSayWord

; @routine C2:5AD0 WorldTextSayEnemy
; WHAT IT DOES: Writes the name of the enemy whose number is the next parameter.
; HOW: The full fixed length is written, blanks at its end too.
; WAITS: no.
; Entry: the high byte of A, 0 in the game; the Japanese version multiplies it along. Exit: nothing.
    %at($C25AD0, $C25AB5)
WorldTextSayEnemy:
    lda.b [text_inserts]
    rep #$20
    inc.b text_inserts
if !JP == 0
    sep #$20
    sta.l WRMPYA
    lda.b #$0B
    sta.l WRMPYB
    nop
    clc
    rep #$20
    lda.l RDMPYL
else
    asl a
    asl a
    asl a
endif
if !JP == 0
    adc.w #$6500
else
    adc.w #$6700
endif
    sta.w text_word_pointer
    sep #$20
    lda.b #$CC
    sta.w text_word_bank
if !JP == 0
    lda.b #$0B
else
    lda.b #$08
endif
    sta.w text_word_left

; @routine C2:5AFC WorldTextSayWord
; WHAT IT DOES: Goes on with the first letter of a name that has been looked up.
; HOW: Sets the reader to names and words and calls it.
; WAITS: no.
; Entry: the name's place and length are noted. Exit: nothing.
    %at($C25AFC, $C25AD0)
WorldTextSayWord:
    lda.b #$01
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5B06 WorldTextSayWideLetter
; WHAT IT DOES: Text codes 1 and 2: a letter whose number does not fit in one byte.
; HOW: The code is the high byte of the glyph's number, the byte after it the low one.
; WAITS: no.
; Entry: Y, the code. Exit: nothing.
    %at($C25B06, $C25ADA)
WorldTextSayWideLetter:
    tya
    xba
    lda.b [text_pointer]
    rep #$20
    inc.w text_pointer
    sep #$20
    jmp.w TextDrawLetter

; @routine C2:5B14 WorldTextNothing
; WHAT IT DOES: Text code 16: nothing. The step ends here without having written all its letters.
; HOW: A plain return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25B14, $C25AE8)
WorldTextNothing:
    rts

; @routine C2:5B15 WorldTextSayCharacter
; WHAT IT DOES: Text codes 19 to 25: writes the name of one of the seven characters.
; HOW: The code less 19 is the character; a table has the place of the name the player gave.
; WAITS: no.
; Entry: Y, the code. The high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
    %at($C25B15, $C25AE9)
WorldTextSayCharacter:
    tya
    sec
    sbc.b #$13
    asl a
    tax
    rep #$20
    lda.l text_character_names,x
    sta.w text_word_pointer
    sep #$20
    lda.b #$7E
    sta.w text_word_bank
    lda.b #$01
    sta.b text_reads_from
    jsr.w WorldTextGivenNameLength
    sta.w text_word_left
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5B3B WorldTextSayFirstNickname
; WHAT IT DOES: Text code 26: the first character's name, as a friend says it: the Japanese
; version writes two letters of it at most, the US version all of it.
; HOW: The name the player gave, with its length cut.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25B3B, $C25B0F)
WorldTextSayFirstNickname:
    ldx.w #$2C23
    lda.b #$7E
    stx.w text_word_pointer
    sta.w text_word_bank
    jsr.w WorldTextGivenNameLength
if !JP
    cmp.b #$03
    bcc .L1
    lda.b #$02
endif
.L1:
    sta.w text_word_left
    lda.b #$01
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5B56 WorldTextSaySecondNickname
; WHAT IT DOES: Text code 30: the other name of the second character. The US version writes a
; name of five letters that stands in the program, the Japanese one the first three letters of
; the name the player gave.
; HOW: Notes the place and the length and goes on with the first letter.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25B56, $C25B30)
WorldTextSaySecondNickname:
    ldx.w #ver($6146,$2C29)
if !JP == 0
    lda.b #$C2
else
    lda.b #$7E
endif
    stx.w text_word_pointer
    sta.w text_word_bank
if !JP == 0
    lda.b #$05
else
    jsr.w WorldTextGivenNameLength
    cmp.b #$04
    bcc .L1
    lda.b #$03
endif
.L1:
    sta.w text_word_left
    lda.b #$01
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5B70 WorldTextSayPartyMember
; WHAT IT DOES: Text codes 27 to 29: writes the name of whoever stands first, second or third in the party.
; HOW: The party's list gives the character, and a table the place of the name.
; WAITS: no.
; Entry: Y, the code. The high byte of A takes part in both indexes; it is 0 in the game. Exit: nothing.
    %at($C25B70, $C25B51)
WorldTextSayPartyMember:
    tya
    sec
    sbc.b #$1B
    tax
    lda.l party_members,x
    asl a
    tax
    rep #$20
    lda.l text_character_names,x
    sta.w text_word_pointer
    sep #$20
    lda.b #$7E
    sta.w text_word_bank
    lda.b #$01
    sta.b text_reads_from
    jsr.w WorldTextGivenNameLength
    sta.w text_word_left
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5B9B WorldTextSayItem
; WHAT IT DOES: Text code 31: writes the name of the item an event has chosen.
; HOW: The item's number is a byte of the events' memory. A name is 11 bytes in the US version
; and 9 in the Japanese one; its first byte, the picture before it, is left out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25B9B, $C25B7C)
WorldTextSayItem:
    rep #$20
    lda.l text_item
    and.w #$00FF
if !JP == 0
    sep #$20
    sta.l WRMPYA
    lda.b #$0B
    sta.l WRMPYB
    nop
else
    sta.b text_insert_value
    asl a
    asl a
    asl a
    adc.b text_insert_value
endif
    clc
if !JP == 0
    rep #$20
    lda.l RDMPYL
endif
    adc.w #$0B5E
    inc a
    sta.w text_word_pointer
    sep #$20
    lda.b #$CC
    sta.w text_word_bank
    jsr.w WorldTextNameLength
    sta.w text_word_left
    lda.b #$01
    sta.b text_reads_from
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; @routine C2:5BD6 WorldTextSayCraft
; WHAT IT DOES: Text code 32: writes the name the player gave to the flying machine.
; HOW: It stands behind the seven characters' names.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25BD6, $C25BAB)
WorldTextSayCraft:
    rep #$20
    lda.w #$2C4D
    sta.w text_word_pointer
    sep #$20
    lda.b #$7E
    sta.w text_word_bank
    lda.b #$01
    sta.b text_reads_from
    jsr.w WorldTextGivenNameLength
    sta.w text_word_left
    lda.b #$00
    xba
    jmp.w WorldTextWordLetter

; The jump table of WorldTextExtraCode.
    %at($C25A8A, $C25A93)
WorldTextItemKind:
    dw lo16(WorldTextSayTechnique)
    dw lo16(WorldTextSayEnemy)
