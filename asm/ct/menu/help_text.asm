; The explaining lines at the bottom of the menus: texts of the game's variable width letters, drawn bit by
; bit by a task.

; @routine C2:F2F3 MenuHelpShow
; WHAT IT DOES: Shows a help text at the bottom of the screen, if it is not there already.
; HOW: Remembers the text's number; bit 7 of the byte beside it asks for the text to be written anew. The
; texts are one of the lists in bank $CC.
; WAITS: no.
; Entry: the text's number. Exit: the high byte is the text program's, or as it came when nothing was done.
    %at($C2F2F3, $C2F43D)
MenuHelpShow:
    php
    sep #$20
    rep #$10
    bit.w help_text_part
    bmi .L1
    cmp.w help_text_shown
    beq .L2
.L1:
    sta.w help_text_shown
    stz.w help_text_part
    sta.w text_number
    ldx.w #ver($4E84,$4E86)
    stx.w help_line
    ldx.w #$6840
    stx.w help_line_target
    ldx.w #ver($2EB1,$2E3F)
    stx.w text_list_pointer
    lda.b #$CC
    sta.w text_list_bank
    lda.b #$01
    sta.w help_speed
    ldx.w #$0080
    stx.w help_line_bytes
    jsr.w MenuHelpStart
.L2:
    plp
    rts

; @routine C2:F905 MenuTextDrawPlain
; WHAT IT DOES: Draws a text into work RAM all at once.
; HOW: The American version asks the text program for its second way of drawing; the Japanese has only one.
; WAITS: no.
; Entry: which text, and the place for the letters. Exit: nothing.
    %at($C2F905, $C2FA4F)
MenuTextDrawPlain:
    php
    sep #$20
if !JP == 0
    lda.b #$81
    bra MenuTextDrawAll
else
    lda.b #$80
endif

if !JP == 0
; @routine C2:F90C MenuTextDraw
; WHAT IT DOES: Draws a text into work RAM all at once, the common way.
; HOW: Goes on into the drawing.
; WAITS: no.
; Entry: which text, and the place for the letters. Exit: nothing.
    %at($C2F90C, $C2F90C)
MenuTextDraw:
    php
    sep #$20
    lda.b #$80
endif

; @routine C2:F911 MenuTextDrawAll
; WHAT IT DOES: Draws a text into work RAM without a break.
; HOW: Starts the text program and has it draw more letters than there can be. The American version goes on
; after the end of a line, 1024 bytes further on; the Japanese has one line.
; WAITS: no.
; Entry: the way of drawing; which text, and the place for the letters. Exit: nothing.
    %at($C2F911, $C2FA54)
MenuTextDrawAll:
    sta.w text_manner
    ldx.w help_line
    stx.w text_letters_pointer
    lda.b #$7E
    sta.w text_letters_pointer_bank
    jsl WorldTextStartEntry
if !JP == 0
.L1:
    lda.b #$20
else
    lda.b #$12
endif
    sta.w text_letters_per_call
    jsl WorldTextStepEntry
if !JP == 0
    lda.w text_stop
    cmp.b #$05
    bne .L2
    inc.w text_letters_pointer+1
    inc.w text_letters_pointer+1
    inc.w text_letters_pointer+1
    inc.w text_letters_pointer+1
    bra .L1
endif
.L2:
    plp
    rts

; @routine C2:F943 MenuSettingTextShow
; WHAT IT DOES: On the settings screen: shows the name of the setting under the cursor and, behind it, what
; its present choice means.
; HOW: When the setting is another one both are written, else only the choice, and that only when the task
; that writes is done. The old line is wiped first, all of it or its second part.
; WAITS: no.
; Entry: the two texts' numbers. Exit: the task that writes is started if there is something to write.
    %at($C2F943, $C2FA71)
MenuSettingTextShow:
    php
    sep #$20
    stz.w text_manner
    lda.b #$7E
    sta.w text_letters_pointer_bank
    lda.b #$FF
    sta.w text_list_bank
    lda.b #$01
    sta.w help_speed
    ldx.w #ver($D3FE,$D0CD)
    stx.w text_list_pointer
    ldx.w #$6900
    stx.w help_line_target
    lda.w setting_name_text
    cmp.w help_text_shown
    beq .L1
    sta.w help_text_shown
    sta.w text_number
    rep #$30
    stz.w text_lines_map
    ldx.w #$4E00
    ldy.w #$4E02
    lda.w #$007D
    mvn $7E,$7E
    lda.w #ver($F9B2,$FAE6)
    bra .L3
.L1:
    lda.w menu_tasks+16
    bne .L4
    lda.w setting_choice_text
    cmp.w help_text_part
    beq .L4
    rep #$30
if !JP == 0
    ldx.w help_line_place
else
    lda.b menu_work_28
    asl a
    adc.b menu_work_26
    and.w #$003F
    tax
endif
if !JP == 0
.L2:
    stz.w text_lines_map+10,x
else
.L2:
    stz.w text_lines_map,x
endif
if !JP == 0
    stz.w text_lines_map+74,x
else
    stz.w text_lines_map+64,x
endif
    inx
    inx
    cpx.w #$0040
    bcc .L2
    lda.w #lo16(MenuSettingChoiceTask)
.L3:
    ldx.w #$0010
    jsr.w MenuTaskStart
.L4:
    plp
    rts

; @routine C2:F9B2 MenuSettingTextTask
; WHAT IT DOES: Task: writes the name of a setting, then what its choice means behind it.
; HOW: Sets up where the letters are drawn, where in video memory they go, and their place in the line,
; writes the first text a letter a frame, and notes where it ended. Then goes on into the second.
; WAITS: one frame for each letter.
; Entry: which text. Exit: does not return.
    %at($C2F9B2, $C2FAE6)
MenuSettingTextTask:
    rep #$30
    lda.w #$0080
    sta.w help_line_bytes
    ldx.w #$4E0A
    stx.w help_line
    stz.w help_tiles_shown
    stz.w help_line_place
    lda.w #$5E00
    sta.w text_letters_pointer
    lda.w #ver($0008,$3101)
if !JP == 0
    sta.w help_dots_or_list_rows
    lda.w #$7800
    sta.w help_target_or_list_last_top
    lda.w #$5E00
    sta.w help_letters_or_list_last_cursor
    lda.w #$3101
endif
    sta.w help_tile
    jsl WorldTextStartEntry
    jsr.w MenuHelpWrite
    sep #$20
if !JP == 0
    lda.w help_dots_or_list_rows
    and.b #$F8
    lsr a
    lsr a
    inc a
    inc a
    sta.w help_line_place
endif
    ldx.w help_line
    stx.b menu_work_26
    lda.w help_tile
    dec a
    and.b #$0F
    sta.b menu_work_28

; @routine C2:FA06 MenuSettingChoiceTask
; WHAT IT DOES: Task: writes what a setting's present choice means, behind the setting's name.
; HOW: Begins in the line where the name ended, with tiles and video memory of its own.
; WAITS: one frame for each letter.
; Entry: which text; where the name ended. Exit: the task ends; it does not return.
    %at($C2FA06, $C2FB1C)
MenuSettingChoiceTask:
    sep #$20
    lda.w setting_choice_text
    sta.w text_number
    sta.w help_text_part
    rep #$30
    stz.w help_tiles_shown
if !JP
    stz.w help_line_place
endif
    lda.b menu_work_28
    and.w #$00FF
    asl a
    adc.b menu_work_26
    sta.w help_line
    lda.w #ver($3941,$3121)
    sta.w help_tile
if !JP == 0
    lda.w #$0008
    sta.w help_dots_or_list_rows
    lda.w #$7A00
    sta.w help_target_or_list_last_top
    lda.w #$6200
    sta.w help_letters_or_list_last_cursor
    lda.w #$6200
else
    lda.w #$6000
endif
    sta.w text_letters_pointer
    jsl WorldTextStartEntry
    jsr.w MenuHelpWrite
    jmp.w MenuTaskEnd

; @routine C2:FA49 MenuHelpStart
; WHAT IT DOES: Wipes the line of the help text and starts the task that writes the new one.
; HOW: Wipes from the beginning of the row of tiles on, sets up where the letters are drawn and which tiles
; they get, and prepares the text program.
; WAITS: no.
; Entry: which text, its line in work RAM and that line's length. Exit: the text program's registers.
    %at($C2FA49, $C2FB50)
MenuHelpStart:
    php
    sep #$20
    stz.w text_manner
    lda.b #$7E
    sta.w text_letters_pointer_bank
    stz.w help_tiles_shown
    rep #$30
    stz.w help_line_place
    lda.w help_line
    and.w #$FFC0
    tax
    tay
    stz.w menu_work,x
    iny
    iny
    lda.w help_line_bytes
    dec a
    dec a
    dec a
    mvn $7E,$7E
    lda.w #$5E00
    sta.w text_letters_pointer
    lda.w #$3101
    sta.w help_tile
if !JP == 0
    lda.w #$0008
else
    lda.w #lo16(MenuHelpTask)
endif
if !JP == 0
    sta.w help_dots_or_list_rows
    lda.w #$7800
    sta.w help_target_or_list_last_top
    lda.w #$5E00
    sta.w help_letters_or_list_last_cursor
    lda.w #lo16(MenuHelpTask)
endif
    ldx.w #$0010
    jsr.w MenuTaskStart
    jsl WorldTextStartEntry
    plp
    rts

; @routine C2:FA9F MenuHelpTask
; WHAT IT DOES: Task: writes a help text and ends.
; HOW: Writes a letter a frame, then leaves the list of tasks.
; WAITS: one frame for each letter.
; Entry: the text program is ready. Exit: does not return.
    %at($C2FA9F, $C2FB94)
MenuHelpTask:
    jsr.w MenuHelpWrite
    jmp.w MenuTaskEnd

; @routine C2:FAA5 MenuHelpNextFrame
; WHAT IT DOES: Lets a frame go by and writes on.
; HOW: Goes on into the writing.
; WAITS: one frame, and one for each letter that follows.
; Entry: the text program is at work. Exit: the text is written.
    %at($C2FAA5, $C2FB9A)
MenuHelpNextFrame:
    jsr.w MenuTaskPause

; @routine C2:FAA8 MenuHelpWrite
; WHAT IT DOES: Writes a text a few letters a frame until it ends.
; HOW: Has the text program draw, sends what is new and looks at what it says: 0 is the end. At the end of a
; line the next one is begun, two rows further down, with the next 64 tiles and, in the American version, the
; next part of video memory. This routine and the one before it take turns.
; WAITS: one frame after each step but the last.
; Entry: the text program is ready. Exit: the text is written.
    %at($C2FAA8, $C2FB9D)
MenuHelpWrite:
    rep #$10
    sep #$20
    lda.w help_speed
    sta.w text_letters_per_call
    jsl WorldTextStepEntry
    jsr.w MenuHelpSend
    lda.w text_stop
    beq .L1
    cmp.b #$05
    bne MenuHelpNextFrame
    lda.w help_line_place
    and.b #$E0
    clc
if !JP == 0
    adc.b #$80
else
    adc.b #$40
endif
    sta.w help_line_place
    lda.w help_tile
    and.b #$C0
    clc
    adc.b #$41
    sta.w help_tile
    stz.w help_tiles_shown
if !JP == 0
    inc.w list_first_cursor_jp
    inc.w list_first_cursor_jp
    lda.b #$08
    sta.w help_dots_or_list_rows
endif
    bra MenuHelpNextFrame
.L1:
    rts

; @routine C2:FAE9 MenuHelpSend
; WHAT IT DOES: Sends letters that were just drawn, and the line of tiles that shows them, to video memory.
; HOW: When the text program has begun another tile, the drawn letters go, 1024 bytes in the American
; version, upper and lower halves of the new ones in the Japanese, and the tiles are entered in the line, in
; pairs one above the other. The American version counts in dots, eight to a tile, rounded; its letters are
; of different width. The Japanese has three tiles for two letters. The line is sent every time.
; WAITS: no.
; Entry: what the text program has drawn. Exit: the line's state has gone on.
    %at($C2FAE9, $C2FBD3)
MenuHelpSend:
    php
    sep #$20
if !JP == 0
    lda.w text_letters_in_line
    cmp.w help_tiles_shown
    bne .L1
    jmp.w .L3
.L1:
    sta.w help_tiles_shown
    rep #$20
    lda.w help_target_or_list_last_top
    sta.w menu_work_block
    lda.w help_letters_or_list_last_cursor
    sta.w menu_work_block+2
    lda.w #$007E
    sta.w menu_work_block+4
    lda.w #$0400
    sta.w menu_work_block+5
    ldx.w #$9890
    jsr.w MenuQueueTransferFromRam
    sep #$20
    lda.w letter_dots_drawn
    lsr a
    adc.b #$00
    lsr a
    adc.b #$00
    lsr a
    adc.b #$00
    sta.w menu_work
    stz.w menu_work+1
    rep #$30
    lda.w help_dots_or_list_rows
    and.w #$00F8
    lsr a
    lsr a
    pha
    adc.w help_line_place
    adc.w help_line
    tax
    pla
    lsr a
    sta.w menu_work+2
    lda.w menu_work
    sec
    sbc.w menu_work+2
    tay
    lda.w menu_work+2
    dec a
    clc
    adc.w help_tile
    adc.w #$0010
else
    lda.w help_tiles_shown
    cmp.w text_letters_in_line
    bne .J1
    jmp.w .L3
.J1:
    lda.w help_tile
    lsr.w help_tiles_shown
    bcc .J2
    dec a
.J2:
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    pha
    adc.w #$7800
    sta.w menu_work_block
    pla
    asl a
    and.w #$03FF
    adc.w #$5E00
    sta.w menu_work_block+2
    lda.w help_speed
    lsr a
    adc.w help_speed
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.w menu_work_block+5
    sep #$20
    lda.b #$7E
    sta.w menu_work_block+4
    ldx.w #$9890
    jsr.w MenuQueueTransferFromRam
    lda.b #$80
    tsb.w menu_work_block
    inc.w menu_work_block+3
    ldx.w #$9890
    jsr.w MenuQueueTransferFromRam
    lda.w text_letters_in_line
    sta.w help_tiles_shown
    lsr a
    adc.w text_letters_in_line
    sec
    sbc.w help_line_place
    rep #$30
    and.w #$001F
    tay
    lda.w help_line_place
    asl a
    clc
    adc.w help_line
    tax
    lda.w help_tile
endif
.L2:
    and.w #$FFEF
    sta.w menu_work,x
    ora.w #$0010
    sta.w row_below_or_product_middle,x
    inc a
if !JP
    inc.w help_line_place
endif
    inx
    inx
    dey
    bne .L2
if !JP == 0
    sep #$20
    lda.w letter_dots_drawn
    sta.w help_dots_or_list_rows
else
    and.w #$FFEF
    sta.w help_tile
endif
.L3:
    rep #$30
    lda.w help_line_target
    sta.w menu_work_block
    lda.w help_line
    and.w #$FFC0
    sta.w menu_work_block+2
    lda.w #$007E
    sta.w menu_work_block+4
    lda.w help_line_bytes
    sta.w menu_work_block+5
    ldx.w #$9890
    jsr.w MenuQueueTransferFromRam
    plp
    rts

; @routine C2:FB97 MenuTextTilesPlace
; WHAT IT DOES: Enters the tiles of a drawn text in the tile map.
; HOW: Pairs of tiles, the lower 16 behind the upper, numbered on; palette 4, priority, second page of tiles.
; WAITS: no.
; Entry: the first tile, the place in the tile map, the length in tiles. Exit: the place behind.
    %at($C2FB97, $C2FC90)
MenuTextTilesPlace:
    php
    rep #$30
    and.w #$00EF
    ora.w #$3100
.L1:
    sta.w menu_work,x
    ora.w #$0010
    sta.w row_below_or_product_middle,x
    inc a
    and.w #$FFEF
    inx
    inx
    dey
    bne .L1
if !JP == 0
    plp
    rts
else
    plp
    rts
endif

if !JP == 0
; @routine C2:FBB4 MenuTextTilesPlaceIn
; WHAT IT DOES: Enters the tiles of a drawn text in the tile map, from any page of tiles.
; HOW: As the routine before it, but the caller gives the high bits; only priority and page are taken.
; WAITS: no.
; Entry: the first tile's word, the place in the tile map, the length in tiles. Exit: the place behind.
    %at($C2FBB4, $C2FBB4)
MenuTextTilesPlaceIn:
    php
    rep #$30
    and.w #$33EF
.L1:
    sta.w menu_work,x
    ora.w #$0010
    sta.w row_below_or_product_middle,x
    inc a
    and.w #$FFEF
    inx
    inx
    dey
    bne .L1
    plp
    rts
endif
