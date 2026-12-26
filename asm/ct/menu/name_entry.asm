; Entering a character's name: the letters' table and its cursor, the name as it grows, and the test of
; the finished name.

; @routine C2:E1ED MenuNameStart
; WHAT IT DOES: First step of the screen for a name. At a new game it first asks for the battle mode.
; HOW: The game's first character and a memory byte that is still 0 together mean a new game.
; WAITS: only in what it calls.
; Entry: the character at $71. Exit: nothing.
    %at($C2E1ED, $C2E298)
MenuNameStart:
    lda.w game_begun
    ora.b member_row
    sta.w game_begun
    bne MenuNameShow
    jsr.w MenuModeDraw
    lda.b #$02
    sta.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:E201 MenuNameShow
; WHAT IT DOES: Draws the screen for a name and lights it up.
; HOW: Goes on to the next step.
; WAITS: only in what it calls.
; Entry: the character at $71. Exit: nothing.
    %at($C2E201, $C2E2AC)
MenuNameShow:
    jsr.w MenuNameDraw
    inc.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:E209 MenuNameNoticeStep
; WHAT IT DOES: A step that waits for any button and then goes on to entering the name.
; HOW: Changes the line tables that are in use.
; WAITS: no.
; Entry: the pad read. Exit: nothing.
    %at($C2E209, $C2E2B4)
MenuNameNoticeStep:
    ldx.w pad_pressed
    beq .L1
    jsr.w MenuCursorSound
    lda.b #$1D
    sta.w line_table_marks
    stz.w scroll_bar_off
    lda.b #$01
    sta.b menu_step
.L1:
    rts

; @routine C2:E21E MenuNameStep
; WHAT IT DOES: The step in which the name is entered.
; HOW: The pad moves over the letters; start ends it, if the name can be used.
; WAITS: only in what it calls.
; Entry: only the high byte of A means anything and is handed on. Exit: nothing.
    %at($C2E21E, $C2E2C9)
MenuNameStep:
    jsr.w MenuReadButtons
    jsr.w MenuNameMove
    lda.w pad_pressed
    and.b #$01
    bne .L2
.L1:
    rts
.L2:
    jsr.w MenuNameFinish
    ora.b #$00
    bne .L1
    jmp.w MenuLeave

; @routine C2:E267 MenuNameMove
; WHAT IT DOES: Moves over the table of letters and enters or deletes one.
; HOW: A table has a routine for each direction. The Japanese version has two pages of letters: the page
; buttons change them, and the screen's movement is set to one end or the other. When a direction has
; scrolled from one page to the other, A is still 16 bits wide after it: the look at the buttons then
; reads the number of the direction in their place, so confirm and cancel do nothing in that frame.
; WAITS: only in what it calls.
; Entry: only the high byte of A means anything and is handed on; the pad read. Exit: nothing.
    %at($C2E267, $C2E312)
MenuNameMove:
    php
    sep #$20
if !JP
    lda.w scroll_bar_position
    sta.w list_top_jp
    jsr.w MenuPageList
    cmp.b #$00
    beq .L1
    ldx.w #$FFFF
    lda.w list_top_jp
    beq .J1
    ldx.w #$007F
.J1:
    stx.w layer_1_scroll_down
    bra .L2
endif
.L1:
    ldx.w cursor_place_column
    stx.b list_scroll_first
    lda.b #$10
    sta.l WRMPYA
    tdc
    lda.w direction_number
    bmi .L3
    asl a
    tax
    jsr.w (MenuNameDirectionTable,x)
    ldx.b list_scroll_first
    cpx.w cursor_place_column
    beq .L3
.L2:
    jsr.w MenuCursorSound
.L3:
    jsr.w MenuNameButtons
    jsr.w MenuNameMark
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E2A0 MenuNameUp
; WHAT IT DOES: Moves the cursor a row up in the table of letters.
; HOW: From the first row it goes to the last. In the Japanese version it scrolls to the upper page
; instead, if that is not the one shown.
; WAITS: for the scrolling.
; Entry: only the high byte of A means anything and is handed on; the row at $0F09. Exit: a value nobody
; uses but for its high byte.
    %at($C2E2A0, $C2E368)
MenuNameUp:
    lda.w settings_shown_or_letter_row
    dec a
    bpl MenuNameSetRow
if !JP
    lda.b #$00
    ldx.w #$FFFC
    stx.w slide_step
    ldx.w layer_1_scroll_down
    bmi MenuNameSetRow
endif
    lda.b #$07
if !JP == 0
    bra MenuNameSetRow
else
    sta.w settings_shown_or_letter_row
    jmp.w MenuNameScroll
endif

; @routine C2:E2AA MenuNameDown
; WHAT IT DOES: Moves the cursor a row down in the table of letters.
; HOW: From the last row it goes to the first. In the Japanese version it scrolls to the lower page
; instead, if that is not the one shown.
; WAITS: for the scrolling.
; Entry: only the high byte of A means anything and is handed on; the row at $0F09. Exit: a value nobody
; uses but for its high byte.
    %at($C2E2AA, $C2E383)
MenuNameDown:
    lda.w settings_shown_or_letter_row
    inc a
    cmp.b #$08
    bcc MenuNameSetRow
if !JP == 0
    lda.b #$00
else
    lda.b #$07
    ldx.w #$0004
    stx.w slide_step
    ldx.w layer_1_scroll_down
    bpl MenuNameSetRow
    stz.w settings_shown_or_letter_row
    jmp.w MenuNameScroll
endif

; @routine C2:E2B4 MenuNameSetRow
; WHAT IT DOES: Puts the cursor into a row of the table of letters.
; HOW: A multiplication gives the line on the screen; it goes straight into the cursor's table of places.
; WAITS: no.
; Entry: A is the row, the height of a cell already in the multiplier. Exit: A is the line.
    %at($C2E2B4, $C2E39E)
MenuNameSetRow:
    sta.w settings_shown_or_letter_row
    sta.l WRMPYB
    stz.w setting_shown_or_letter_line
if !JP == 0
    lda.b #$53
else
    lda.b #$57
endif
    clc
    adc.l RDMPYL
    sta.w cursor_place_line
    sta.w setting_shown_or_movable_active
    rts

; @routine C2:E2CC MenuNameLeft
; WHAT IT DOES: Moves the cursor a letter to the left in the table of letters.
; HOW: From the first one it goes to the last of the row.
; WAITS: no.
; Entry: the column at $0F08. Exit: A is the place on the screen.
    %at($C2E2CC, $C2E3B6)
MenuNameLeft:
    lda.w name_letter_column
    dec a
    bpl MenuNameSetColumn
if !JP == 0
    lda.b #$09
else
    lda.b #$0B
endif
    bra MenuNameSetColumn

; @routine C2:E2D6 MenuNameRight
; WHAT IT DOES: Moves the cursor a letter to the right in the table of letters.
; HOW: From the last one it goes to the first of the row.
; WAITS: no.
; Entry: the column at $0F08. Exit: A is the place on the screen.
    %at($C2E2D6, $C2E3C0)
MenuNameRight:
    lda.w name_letter_column
    inc a
if !JP == 0
    cmp.b #$0A
else
    cmp.b #$0C
endif
    bcc MenuNameSetColumn
    lda.b #$00

; @routine C2:E2E0 MenuNameSetColumn
; WHAT IT DOES: Puts the cursor into a column of the table of letters.
; HOW: A multiplication gives the place on the screen; it goes straight into the cursor's table of places.
; WAITS: no.
; Entry: A is the column, the width of a cell already in the multiplier. Exit: A is the place on the
; screen.
    %at($C2E2E0, $C2E3CA)
MenuNameSetColumn:
    sta.w name_letter_column
    sta.l WRMPYB
    nop
    nop
if !JP == 0
    lda.b #$24
else
    lda.b #$14
endif
    clc
    adc.l RDMPYL
    sta.w cursor_place_column
if !JP == 0
    rts
else
    rts
endif

if !JP
; @routine_jp C2:E3DE MenuNameScroll
; WHAT IT DOES: Scrolls the table of letters from one page to the other.
; HOW: Four lines a frame, while the cursor goes three and a half lines the other way and the bar one step
; along. The place is counted from -1 to 127, so leaving that range ends it.
; WAITS: 31 frames.
; Entry: the step at $0D22, the place at $0D06, the cursor's height in 256ths at $0F0A. Exit: A is the
; place reached.
    %at($C2E3DE, $C2E3DE)
MenuNameScroll:
    rep #$30
    lda.w #$FC80
    inc.w scroll_bar_position
    bit.w slide_step
    bpl .J1
    lda.w #$0380
    dec.w scroll_bar_position
    dec.w scroll_bar_position
.J1:
    clc
    adc.w setting_shown_or_letter_line
    sta.w setting_shown_or_letter_line
    sep #$20
    xba
    sta.w cursor_place_line
    rep #$20
    lda.w layer_1_scroll_down
    clc
    adc.w slide_step
    sta.w layer_1_scroll_down
    cmp.w #$007F
    bcs .J2
    jsr.w MenuTaskPause
    bra MenuNameScroll
.J2:
    rts
endif

; @routine C2:E2F4 MenuNameButtons
; WHAT IT DOES: Enters the letter under the cursor, or deletes the last one, and writes the name.
; HOW: Confirm enters; cancel puts a blank over the last letter, if there is one.
; WAITS: no.
; Entry: A is only handed on; the buttons at $0D1D. Exit: nothing.
    %at($C2E2F4, $C2E418)
MenuNameButtons:
    bit.w menu_buttons
    bmi .L1
    bvc .L3
    ldx.w name_length_or_button
    beq .L3
    lda.b #$FF
    sta.w name_last_letter,x
    dec.w name_length_or_button
    bra .L2
.L1:
    jsr.w MenuNameEnter
.L2:
    jsr.w MenuCursorSound
.L3:
    ldx.w #ver($C41F,$C268)
    jmp.w MenuCommandsRun

; @routine C2:E316 MenuNameEnter
; WHAT IT DOES: Puts the letter under the cursor behind the name.
; HOW: Row and column give the place in the table of letters, in the Japanese version with the page. With
; five letters there already, the last one is written over.
; WAITS: no.
; Entry: the column at $0F08, the row at $0F09. Exit: the name at $0F00, its length at $0F06.
    %at($C2E316, $C2E43A)
MenuNameEnter:
    php
    sep #$30
if !JP == 0
    lda.b #$0A
else
    lda.b #$0C
endif
    sta.l WRMPYA
    lda.w settings_shown_or_letter_row
    sta.l WRMPYB
if !JP == 0
    nop
    lda.w name_letter_column
else
    lda.b #$00
    bit.w layer_1_scroll_down+1
    bmi .L1
    lda.b #$60
endif
.L1:
    clc
if !JP
    adc.w name_letter_column
endif
    adc.l RDMPYL
    tax
    lda.l name_letters,x
    ldy.w name_length_or_button
    cpy.b #$05
    bcc .L2
    ldy.b #$04
.L2:
    sta.w screen_work,y
    iny
    cpy.b #$06
    bcs .L3
    sty.w name_length_or_button
.L3:
    plp
    rts

; @routine C2:E34A MenuNameMark
; WHAT IT DOES: Puts the mark at the place of the name where the next letter goes.
; HOW: Two sprites, one above and one below, eight dots further for each letter.
; WAITS: no.
; Entry: the name's length at $0F06. Exit: nothing.
    %at($C2E34A, $C2E476)
MenuNameMark:
    php
    sep #$20
    lda.w name_length_or_button
    cmp.b #$05
    bcc .L1
    lda.b #$04
.L1:
    asl a
    asl a
    asl a
    adc.b #$9C
    sta.w figure_sprites+128
    sta.w figure_sprites+132
    plp
    rts

; @routine C2:E363 MenuNameFinish
; WHAT IT DOES: Tests the name that was entered and gives it to the character.
; HOW: The character's old name is emptied first, so that it does not count as taken. A name another
; character has and one that is all blanks are refused.
; WAITS: no.
; Entry: the name at $0F00, the address of the character's name at $0F0C. Exit: A is 0 if the name was
; taken over.
    %at($C2E363, $C2E48F)
MenuNameFinish:
    php
    sep #$20
    ldx.w setting_shown_or_movable_reserve
    stz.w menu_work,x
    jsr.w MenuNameTrim
    jsr.w MenuNameTaken
    ora.b #$00
    bne .L2
    lda.w menu_work_block
    bne .L1
    lda.b #$FF
    bra .L2
.L1:
    rep #$20
    ldx.w #$9890
    ldy.w setting_shown_or_movable_reserve
    lda.w #$0005
    mvn $7E,$7E
    tdc
.L2:
    plp
    rts

; @routine C2:E390 MenuNameTrim
; WHAT IT DOES: Copies the name without the blanks at its beginning and its end.
; HOW: Blanks at the end become 0. Then blanks are passed over until the first letter has been copied;
; those inside the name stay.
; WAITS: no.
; Entry: the name at $0F00. Exit: the name at $9890, 0 behind it.
    %at($C2E390, $C2E4BC)
MenuNameTrim:
    php
    rep #$30
    stz.w menu_work_block
    ldx.w #$9890
    ldy.w #$9892
    lda.w #$0003
    mvn $7E,$7E
    ldx.w #$0F00
    ldy.w #$98A0
    lda.w #$0005
    mvn $7E,$7E
    sep #$20
    ldx.w #$0005
.L1:
    lda.w menu_work_block+16,x
    beq .L2
if !JP == 0
    cmp.b #$EF
else
    cmp.b #$FF
endif
    bne .L3
    stz.w menu_work_block+16,x
.L2:
    dex
    bpl .L1
.L3:
    ldx.b menu_zero
    txy
if !JP == 0
    lda.b #$EF
else
    lda.b #$FF
endif
    sta.b menu_work
.L4:
    lda.w menu_work_block+16,x
    beq .L6
    cmp.b menu_work
    beq .L5
    sta.w menu_work_block,y
if !JP == 0
    stz.b menu_work
else
    inc.b menu_work
endif
    iny
.L5:
    inx
    cpx.w #$0005
    bcc .L4
.L6:
    plp
    rts

; @routine C2:E3E0 MenuNameTaken
; WHAT IT DOES: Tests whether another character has the name already.
; HOW: Compares it with all eight names; for one that is the same the sound for no is heard.
; WAITS: no.
; Entry: the name at $9890. Exit: A is 0 if nobody has it, else $FF.
    %at($C2E3E0, $C2E50C)
MenuNameTaken:
    ldx.b menu_zero
    stx.b menu_work
.L1:
    ldx.b menu_zero
    ldy.b menu_work
.L2:
    lda.w menu_work_block,x
    cmp.w member_names,y
    bne .L4
    ora.b #$00
    beq .L3
    inx
    iny
    cpx.w #$0005
    bcc .L2
.L3:
    jsr.w MenuSoundOne
    lda.b #$FF
    rts
.L4:
    lda.b menu_work
    clc
    adc.b #$06
    sta.b menu_work
    cmp.b #$30
    bcc .L1
    tdc
    rts

; @routine C2:E40E MenuNameDraw
; WHAT IT DOES: Draws the screen for a name.
; HOW: The table of letters, the character's face, the name as it is, the two sprites that mark the next
; letter, and the line that says what to do, written with the letters of the texts. The first time in a
; game the line tables light it up until a button is pressed.
; WAITS: only in what it calls.
; Entry: the character at $71. Exit: nothing.
    %at($C2E40E, $C2E53A)
MenuNameDraw:
    php
    sep #$20
    stz.b menu_cursor
    ldx.w #ver($C3BC,$C205)
    jsr.w MenuCommandsRun
    jsr.w MenuNameMakeTable
    stz.b letter_attributes
    rep #$30
    ldx.w #ver($30CC,$30C8)
    ldy.w #$9890
    lda.w #$7E00
    jsr.w MenuTextWrite
    iny
    lda.w #$7E00
    jsr.w MenuTextWrite
if !JP == 0
    lda.w #$0003
    sta.w layer_1_scroll_down
endif
    sep #$20
    stz.w setting_shown_or_letter_line
if !JP == 0
    lda.b #$53
else
    lda.b #$57
endif
    sta.w setting_shown_or_movable_active
    ldx.b menu_zero
    stx.w name_letter_column
    lda.b member_row
    sta.w face_character
    cmp.b #$07
    bcc .L1
    ldx.w #ver($FC68,$FD47)
    jsr.w MenuQueueTransfer
.L1:
    lda.b #$16
    sta.b menu_work+1
    ldx.w #$2E96
    stx.b tile_map_place
    jsr.w MenuFaceShow
if !JP
    stz.w list_top_jp
    stz.w scroll_bar_position
    lda.b #$20
    sta.w scroll_bar_end
    sta.w help_target_or_list_last_top
    sta.w help_dots_or_list_rows
    stz.w list_first_cursor_jp
    stz.w help_letters_or_list_last_cursor
    ldx.w #$03C0
    stx.w scroll_bar_step_fraction
    ldx.w #$48DD
    stx.w scroll_bar_column
    jsr.w MenuStartScrollBar
endif
    ldx.w #$169C
    stx.w figure_sprites+128
    ldx.w #$A022
    stx.w figure_sprites+130
    ldx.w #$2E9C
    stx.w figure_sprites+132
    ldx.w #$2022
    stx.w figure_sprites+134
    lda.b member_row
    sta.l WRMPYA
    lda.b #$06
    sta.l WRMPYB
    rep #$21
    lda.w #$2C23
    adc.l RDMPYL
    sta.w setting_shown_or_movable_reserve
    tax
    ldy.w #$0F00
    lda.w #$0005
    mvn $7E,$7E
    stz.w name_length_or_button
    lda.w #$61FF
    sta.w text_lines_map+64
    ldx.w #$4E40
    ldy.w #$4E42
    lda.w #$003D
    mvn $7E,$7E
    lda.w #$01F0
    sta.w layer_3_scroll_down
    stz.w text_letters_drawn
    ldx.w #$5E00
    ldy.w #$5E02
    lda.w #$03FD
    mvn $7E,$7E
    ldx.w #ver($C41F,$C268)
    jsr.w MenuCommandsRun
    jsr.w MenuBuildWindowShading
    sep #$20
    ldx.w #ver($CF3B,$50CC)
if !JP
    ldy.w #$000B
    lda.b #$00
    jsr.w MenuTextTilesPlace
    ldx.w #$514C
    ldy.w #$0015
    lda.b #$20
    jsr.w MenuTextTilesPlace
    ldx.w #$CD95
endif
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
    stz.w text_number
    ldx.w #$5E00
    stx.w help_line
if !JP == 0
    jsr.w MenuTextDraw
else
    jsr.w MenuTextDrawPlain
    lda.b #$03
    sta.w text_number
endif
if !JP == 0
    ldx.w #$50CA
else
    ldx.w #$6000
endif
if !JP == 0
    ldy.w #$0018
    lda.b #$00
    jsr.w MenuTextTilesPlace
    ldx.w #$514A
    ldy.w #$0018
    lda.b #$41
else
    stx.w help_line
endif
if !JP == 0
    jsr.w MenuTextTilesPlace
else
    jsr.w MenuTextDrawPlain
endif
    lda.b #$20
    sta.b cursor_tile+1
    jsl MenuNameLineTable
    ldx.w #ver($FBCE,$FCAD)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC37,$FD16)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    ldx.w #ver($E53E,$E698)
    jsr.w MenuQueueTransfer
    stz.w name_length_or_button
    lda.b #$1D
    ldx.w game_begun
    bne .L2
    dec.w scroll_bar_off
    lda.b #$7F
.L2:
    sta.w line_table_marks
    sta.w game_begun
    plp
    jmp.w MenuNameMark

; @routine C2:E545 MenuNameMakeTable
; WHAT IT DOES: Makes the text that writes the table of letters: one page in the US version, two in the
; Japanese one.
; HOW: Goes on into the routine for a page.
; WAITS: no.
; Entry: nothing. Exit: the text at $9890.
    %at($C2E545, $C2E69F)
MenuNameMakeTable:
    sep #$20
    ldx.b menu_zero
    txy
if !JP
    jsr.w MenuNameMakePage
endif

; @routine C2:E54A MenuNameMakePage
; WHAT IT DOES: Makes the text for one page of the table of letters.
; HOW: Eight rows of letters with a blank behind each, 1 at the end of a row and 0 at the end of the page.
; WAITS: no.
; Entry: X is the first letter's place in the table, Y where in the text to go on. Exit: both behind the
; page.
    %at($C2E54A, $C2E6A7)
MenuNameMakePage:
    lda.b #$08
    sta.b menu_work+1
if !JP == 0
.L1:
    lda.b #$0A
else
.J1:
    lda.b #$0C
endif
    sta.b menu_work
.L2:
    lda.l name_letters,x
    sta.w menu_work_block,y
    inx
    iny
    lda.b #$FF
    sta.w menu_work_block,y
    iny
    dec.b menu_work
    bne .L2
    lda.b #$01
    sta.w menu_work_block,y
    iny
    dec.b menu_work+1
if !JP == 0
    bne .L1
else
    bne .J1
endif
    lda.b #$00
    sta.w menu_work_block,y
    iny
    rts

; The jump table of MenuNameMove.
    %at($C2E298, $C2E360)
MenuNameDirectionTable:
    dw lo16(MenuNameRight)
    dw lo16(MenuNameLeft)
    dw lo16(MenuNameDown)
    dw lo16(MenuNameUp)
