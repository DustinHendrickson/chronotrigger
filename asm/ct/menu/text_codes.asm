; The menus' texts: the letters, and the codes among them that place, colour and fill in names and numbers.

; @routine C2:EF48 MenuCommandText
; WHAT IT DOES: Window command 6: writes one of the menus' fixed texts.
; HOW: The number in the record picks the text from a table in the bank of the menus' data.
; WAITS: no.
; Entry: the record: text number, column and row, most letters (bit 7: one row only). Exit: nothing.
    %at($C2EF48, $C2F07A)
MenuCommandText:
    php
    rep #$30
    jsr.w MenuTilePlace
    lda.b window_command
    asl a
    tax
    lda.l menu_texts,x
    tay
    ldx.b block_place
    sep #$20
    lda.b #$FF
    xba
    lda.b window_command+4
    jsr.w MenuTextWrite
    plp
    rts

; @routine C2:EF65 MenuTextWrite
; WHAT IT DOES: Writes a text into the tile map.
; HOW: Notes how many letters may be written and where the line begins, then writes letters and follows
; codes. At the end mirroring and palette of the attributes go back to 0; priority and the tile number's high
; bits stay.
; WAITS: no.
; Entry: how has the most letters in bits 0 to 6 (0: as many as there are), bit 7 to leave the row above
; alone, and the text's bank in the high byte; at is the place in the tile map, text its offset in the bank.
; Exit: the places just behind both.
    %at($C2EF65, $C2F097)
MenuTextWrite:
    phb
    php
    sep #$20
    sta.b text_mode
    and.b #$7F
    sta.b text_length_left
    stx.b second_block_place
    xba
    pha
    plb
    jsr.w MenuTextRun
    lda.b #$DC
    trb.b letter_attributes
    plp
    plb
    rts

; @routine C2:EF7E MenuTextRun
; WHAT IT DOES: Writes letters and follows codes until the text ends or enough letters are written.
; HOW: 0 ends the text, bytes up to $0F are codes, the rest are tiles.
; WAITS: no.
; Entry: the place in the tile map, the text's offset, its bank; the letters left. Exit: the places just
; behind.
    %at($C2EF7E, $C2F0B0)
MenuTextRun:
    sep #$20
    lda.w menu_work,y
    beq .L2
    iny
    cmp.b #$10
    bcs .L1
    jsr.w MenuTextCode
    bra MenuTextRun
.L1:
    jsr.w MenuTextLetter
    dec.b text_length_left
    bne MenuTextRun
.L2:
    rts

; @routine C2:EF97 MenuTextLetter
; WHAT IT DOES: Writes one letter's tile with the present attributes.
; HOW: In the American version a blank also blanks the row above. In the Japanese version the row above gets
; the letter's voicing mark or a blank, and the letter is written without its mark. Neither is done in the
; mode for one row only.
; WAITS: no.
; Entry: the letter, the place in the tile map. Exit: the next place.
    %at($C2EF97, $C2F0C9)
MenuTextLetter:
    php
    sep #$20
    bit.b text_mode
    bmi .L1
if !JP == 0
    cmp.b #$FF
    bne .L1
    xba
    lda.b #$FF
else
    jsr.w MenuTextSplitKana
endif
    sta.l text_row_above,x
    lda.b letter_attributes
    sta.l text_row_above+1,x
    xba
.L1:
    sta.l menu_work,x
    lda.b letter_attributes
    sta.l menu_work+1,x
    inx
    inx
    plp
    rts

; @routine C2:EFBE MenuTextCode
; WHAT IT DOES: Follows a code in a text.
; HOW: Takes the code's routine from a table, notes it in work RAM and jumps through it.
; WAITS: no.
; Entry: the code, the place in the tile map, the text's next byte, its bank. Exit: both places as the code
; leaves them.
    %at($C2EFBE, $C2F0EC)
MenuTextCode:
    phx
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l text_code_routines,x
    sta.b block_width
    plx
    per $0002
    jmp.w (block_width)

; @routine C2:EFD3 MenuTextNothing
; WHAT IT DOES: Codes 0, 13, 14 and 15: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2EFD3, $C2F101)
MenuTextNothing:
    rts

; @routine C2:EFF4 MenuTextNewLine
; WHAT IT DOES: Code 1: goes to the beginning of the next line.
; HOW: Two rows down from where the line began, or one row in the mode for one row only.
; WAITS: no.
; Entry: where the line began. Exit: the new line's place, which is also noted.
    %at($C2EFF4, $C2F122)
MenuTextNewLine:
    lda.w #$0080
    bit.b text_length_left
    bpl .L1
    lda.w #$0040
.L1:
    clc
    adc.b second_block_place
    sta.b second_block_place
    tax
    rts

; @routine C2:F005 MenuTextGoTo
; WHAT IT DOES: Code 2: goes on at another place in the tile map.
; HOW: The word behind the code is an offset from the map's own place; lines begin there from now on.
; WAITS: no.
; Entry: the text's next byte, its bank. Exit: the new place; the text behind the word.
    %at($C2F005, $C2F133)
MenuTextGoTo:
    lda.w menu_work,y
    clc
    adc.b tile_map_place
    sta.b second_block_place
    tax

; @routine C2:F00E MenuTextPastTwo
; WHAT IT DOES: Goes past two bytes of the text.
; HOW: Adds 2.
; WAITS: no.
; Entry: the place in the text. Exit: the new one.
    %at($C2F00E, $C2F13C)
MenuTextPastTwo:
    iny
    iny
    rts

; @routine C2:F011 MenuTextNumber
; WHAT IT DOES: Code 3: writes a number from memory.
; HOW: Behind the code are the number's offset, the way to write it and its bank.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F011, $C2F13F)
MenuTextNumber:
    phy
    lda.w menu_work,y
    pha
    lda.w menu_work+2,y
    ply
    jsr.w MenuNumberWrite
    ply

; @routine C2:F01E MenuTextPastFour
; WHAT IT DOES: Goes past four bytes of the text.
; HOW: Past two, and two more.
; WAITS: no.
; Entry: the place in the text. Exit: the new one.
    %at($C2F01E, $C2F14C)
MenuTextPastFour:
    iny
    iny
    bra MenuTextPastTwo

; @routine C2:F022 MenuTextInsert
; WHAT IT DOES: Code 4: writes another text in the middle of this one.
; HOW: Behind the code are its offset and bank. The letters count against the same limit.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F022, $C2F150)
MenuTextInsert:
    phy
    phb
    lda.w menu_work+1,y
    pha
    lda.w menu_work,y
    tay
    plb
    plb
    jsr.w MenuTextRun
    plb
    ply
    iny
    bra MenuTextPastTwo

; @routine C2:F036 MenuTextName
; WHAT IT DOES: Code 5: writes a name from work RAM in a field five letters wide.
; HOW: Sets the limit to five letters, writes the name and fills up with blanks. The American version leaves
; the row above alone, the Japanese writes the letters' marks there. Limit and mode come back afterwards.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte (the name's offset), its bank. Exit: the place five
; letters on, the text behind the offset.
    %at($C2F036, $C2F164)
MenuTextName:
    pei.b (text_length_left)
    phy
    phb
    php
    txa
    clc
    adc.w #$000A
    pha
    lda.w #ver($8005,$0005)
    sta.b text_length_left
    lda.w menu_work,y
    tay
    pea.w $7E7E
    plb
    plb
    jsr.w MenuTextRun
    lda.b text_length_left
    beq .L2
.L1:
    lda.b #$FF
    jsr.w MenuTextLetter
    dec.b text_length_left
    bne .L1
.L2:
    plx
    plp
    plb
    ply
    pla
    sta.b text_length_left
    bra MenuTextPastTwo

; @routine C2:F068 MenuTextAttributes
; WHAT IT DOES: Code 10: sets the attributes of the letters that follow.
; HOW: The byte behind the code is the high byte of their tile words.
; WAITS: no.
; Entry: the text's next byte, its bank. Exit: the byte after it.
    %at($C2F068, $C2F196)
MenuTextAttributes:
    sep #$20
    lda.w menu_work,y
    sta.b letter_attributes
    iny
    rts

; @routine C2:F071 MenuTextTile
; WHAT IT DOES: Code 7: writes a tile that work RAM holds ready, with attributes of its own.
; HOW: The word behind the code says where it is. It counts as a letter, but the limit is not tested here.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F071, $C2F19F)
MenuTextTile:
    phy
    phb
    lda.w menu_work,y
    tay
    pea.w $7E7E
    plb
    plb
    lda.w menu_work,y
    sta.w menu_work,x
    plb
    ply
    sep #$20
    inx
    inx
    dec.b text_length_left
    jmp.w MenuTextPastTwo

; @routine C2:F08D MenuTextBlanks
; WHAT IT DOES: Code 8: writes a number of blanks.
; HOW: The byte behind the code says how many; they do not count against the limit.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F08D, $C2F1BB)
MenuTextBlanks:
    lda.w menu_work,y
    iny
    phy
    and.w #$00FF
    tay
    sep #$20
.L1:
    lda.b #$FF
    jsr.w MenuTextLetter
    dey
    bne .L1
    ply
    rts

; @routine C2:F0A2 MenuTextPalette
; WHAT IT DOES: Code 6: takes the palette of the letters that follow from a byte in work RAM.
; HOW: The word behind the code says where the byte is; only its three palette bits are used.
; WAITS: no.
; Entry: the text's next byte, its bank. Exit: the place behind the word.
    %at($C2F0A2, $C2F1D0)
MenuTextPalette:
    sep #$20
    phx
    ldx.w menu_work,y
    iny
    iny
    lda.b #$1C
    trb.b letter_attributes
    lda.l menu_work,x
    and.b #$1C
    tsb.b letter_attributes
    plx
    rts

; @routine C2:F0B8 MenuTextMode
; WHAT IT DOES: Code 9: sets whether the row above the letters is written too.
; HOW: The byte behind the code is the mode; bit 7 leaves that row alone.
; WAITS: no.
; Entry: the text's next byte, its bank. Exit: the byte after it.
    %at($C2F0B8, $C2F1E6)
MenuTextMode:
    sep #$20
    lda.w menu_work,y
    sta.b text_mode
    iny
    rts

; @routine C2:F0C1 MenuTextHex
; WHAT IT DOES: Code 11: writes a number from memory in hexadecimal digits.
; HOW: Behind the code are the number's offset, how many digits less one, and its bank.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F0C1, $C2F1EF)
MenuTextHex:
    phy
    lda.w menu_work,y
    pha
    lda.w menu_work+2,y
    ply
    jsr.w MenuHexWrite
    ply
    jmp.w MenuTextPastFour

; @routine C2:F0D1 MenuTextNumberBelow
; WHAT IT DOES: Code 12: writes a byte of work RAM as two digits, or two marks when it is too high to be
; shown.
; HOW: The first byte behind the code picks the lowest value that gives the marks from a table, the word
; after it says where the number is.
; WAITS: no.
; Entry: the place in the tile map, the text's next byte, its bank. Exit: both places behind.
    %at($C2F0D1, $C2F1FF)
MenuTextNumberBelow:
    phb
    phy
    phx
    lda.w menu_work,y
    and.w #$00FF
    tax
    lda.w menu_work+1,y
    tay
    sep #$20
    pea.w $7E7E
    plb
    plb
    lda.w menu_work,y
    cmp.l number_limits,x
    plx
    bcs .L1
    lda.b #$7E
    xba
    lda.b #$11
    jsr.w MenuNumberWrite
    bra .L2
.L1:
    lda.b #$2F
    sta.w menu_work,x
    sta.w menu_work+2,x
    lda.b letter_attributes
    sta.w menu_work+1,x
    sta.w menu_work+3,x
    inx
    inx
    inx
    inx
.L2:
    ply
    plb
    iny
    iny
    iny
    rts

if !JP
; @routine_jp C2:F242 MenuTextSplitKana
; WHAT IT DOES: Splits a kana with a voicing mark into the plain kana and the mark.
; HOW: Letters $40 to $68 are voiced: the plain one is $80 higher and the mark is $71. $69 to $72 are the
; half voiced ones: the plain one is $E9 lower, modulo 256, and the mark is $72. All others have a blank
; above them.
; WAITS: no.
; Entry: the letter. Exit: the high byte is the letter to write, the low byte what goes above it.
    %at($C2F242, $C2F242)
MenuTextSplitKana:
    cmp.b #$73
    bcs .J1
    cmp.b #$69
    bcs .J3
    cmp.b #$40
    bcs .J2
.J1:
    xba
    lda.b #$FF
    rts
.J2:
    sbc.b #$C0
    xba
    lda.b #$71
    rts
.J3:
    sbc.b #$E9
    xba
    lda.b #$72
    rts
endif

; The jump table of MenuTextCode.
    %at($C2EFD4, $C2F102)
tbl_C2EFD4:
    dw lo16(MenuTextNothing)
    dw lo16(MenuTextNewLine)
    dw lo16(MenuTextGoTo)
    dw lo16(MenuTextNumber)
    dw lo16(MenuTextInsert)
    dw lo16(MenuTextName)
    dw lo16(MenuTextPalette)
    dw lo16(MenuTextTile)
    dw lo16(MenuTextBlanks)
    dw lo16(MenuTextMode)
    dw lo16(MenuTextAttributes)
    dw lo16(MenuTextHex)
    dw lo16(MenuTextNumberBelow)
    dw lo16(MenuTextNothing)
    dw lo16(MenuTextNothing)
    dw lo16(MenuTextNothing)
