; The player's own button layout on the settings screen: giving buttons to commands, and showing the
; layout.

; @routine C2:C183 MenuButtonsStep
; WHAT IT DOES: While the player's own buttons are set: changes the button of the command under the cursor.
; HOW: Start takes the standard layout back. Up and down keep what was changed so far. Left and right go
; through the seven buttons in the order of a table, round at both ends, and the command that had the
; button gets the old one.
; WAITS: no.
; Entry: the pad read, the cursor at $54. Exit: nothing.
    %at($C2C183, $C2C261)
MenuButtonsStep:
    php
    sep #$20
    lda.b pad_pressed
    bit.b #$01
    beq .L1
    jsr.w MenuCursorSound
    tdc
    ldx.w #ver($FCA9,$FD88)
    ldy.w #$0408
    lda.b #$08
    mvn $7E,$C2
    tdc
    ldx.w #ver($FCA9,$FD88)
    ldy.w #$0F00
    lda.b #$08
    mvn $7E,$C2
    jsr.w MenuButtonsShow
    bra .L2
.L1:
    lda.b pressed_directions
    and.b #$0C
    beq .L2
    jsr.w MenuCursorSound
    tdc
    ldx.w #$0F00
    ldy.w #$0408
    lda.b #$08
    mvn $7E,$7E
    jsr.w MenuButtonsShow
.L2:
    sep #$30
    lda.b menu_cursor
    sec
    sbc.b #$0F
    tay
    ldx.b menu_zero
.L3:
    lda.l layout_buttons,x
    cmp.b #$FF
    beq .L7
    and.w screen_work,y
    bne .L4
    inx
    bra .L3
.L4:
    lda.w direction_number
    cmp.b #$02
    bcs .L7
    dec a
    beq .L5
    inx
    cpx.b #$07
    bcc .L6
    ldx.b #$01
.L5:
    dex
    bpl .L6
    ldx.b #$06
.L6:
    lda.l layout_buttons,x
    sta.b menu_work
    jsr.w MenuButtonsGive
    jsr.w MenuCursorSound
.L7:
    plp
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:C20F MenuButtonsGive
; WHAT IT DOES: Gives a button to the command under the cursor and swaps it with the command that had it.
; HOW: Starts from the layout as it was kept last. What the swap does to the second command is worked out
; the same way, then the two shoulder buttons are put right and the change is shown.
; WAITS: no.
; Entry: the button at $00, the cursor at $54. Exit: the layout at $0F00.
    %at($C2C20F, $C2C2ED)
MenuButtonsGive:
    rep #$30
    ldx.w #$0408
    ldy.w #$0F00
    lda.w #$0008
    mvn $7E,$7E
    sep #$30
    stz.b menu_work+4
    lda.b menu_cursor
    sec
    sbc.b #$0F
    tax
    jsr.w MenuButtonsSet
    ldx.b menu_work+4
    lda.w screen_work,x
    sta.b menu_work
    jsr.w MenuButtonsSet
    jsr.w MenuButtonsShoulders
    jmp.w MenuButtonsWriteChange

; @routine C2:C23A MenuButtonsSet
; WHAT IT DOES: Sets a command's button and takes it from the commands that may not share it.
; HOW: For each command a list has the others it must differ from. One of them that has the button gets the
; one this command had in the layout that is in force.
; WAITS: no.
; Entry: X is the command, the button at $00. Exit: the command that had the button at $04, if there was
; one.
    %at($C2C23A, $C2C318)
MenuButtonsSet:
    php
    sep #$30
    lda.l button_line_commands,x
    tay
    lda.b menu_work
    sta.w screen_work,y
    lda.w button_settings,y
    sta.b menu_work+1
    rep #$30
    txa
    asl a
    tax
    lda.l button_rivals_lists,x
    tax
    lda.l menu_program_bank,x
    and.w #$00FF
    dec a
    sta.b menu_work+2
    inx
    ldy.w #$969A
    mvn $7E,$C2
    jsr.w MenuButtonsSwap
    plp
    rts

; @routine C2:C26C MenuButtonsSwap
; WHAT IT DOES: Gives the old button to those commands in a list that have the new one.
; HOW: From the end of the list to its start.
; WAITS: no.
; Entry: the commands at $969A, the last one's place at $02, the new button at $00, the old one at $01.
; Exit: the command that was changed last at $04.
    %at($C2C26C, $C2C34A)
MenuButtonsSwap:
    sep #$30
    ldx.b menu_work+2
.L1:
    lda.w slide_table,x
    tay
    lda.b menu_work
    cmp.w screen_work,y
    bne .L2
    lda.b menu_work+1
    sta.w screen_work,y
    sty.b menu_work+4
.L2:
    dex
    bpl .L1
    rts

; @routine C2:C286 MenuButtonsShoulders
; WHAT IT DOES: Settles which commands have the two shoulder buttons after a change.
; HOW: The last two commands of the layout each have one of them. They are swapped back where they came to
; stand the other way round, and set anew unless one of the first two commands has taken the button.
; WAITS: no.
; Entry: the layout at $0F00. Exit: the same.
    %at($C2C286, $C2C364)
MenuButtonsShoulders:
    sep #$20
    lda.w screen_work
    ora.w exchange_second_place
    sta.b menu_work
    lda.w last_action_button
    cmp.b #$10
    bne .L1
    lda.w name_length_or_button
    sta.w last_action_button
.L1:
    lda.b #$10
    bit.b menu_work
    bne .L2
    sta.w name_length_or_button
.L2:
    lda.w name_length_or_button
    cmp.b #$20
    bne .L3
    lda.w last_action_button
    sta.w name_length_or_button
.L3:
    lda.b #$20
    bit.b menu_work
    bne .L4
    sta.w last_action_button
.L4:
    rts

; @routine C2:C54F MenuButtonsShow
; WHAT IT DOES: Puts the button layout in force and shows it.
; HOW: One after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C54F, $C2C621)
MenuButtonsShow:
    jsr.w MenuButtonsPutInForce
    jmp.w MenuButtonsWrite

; @routine C2:C555 MenuButtonsPutInForce
; WHAT IT DOES: Makes the menu and the game use the standard buttons, or the player's own if that is set.
; HOW: The standard layout is always copied first, the own one over it.
; WAITS: no.
; Entry: the setting at $0D87. Exit: the layout at $2993.
    %at($C2C555, $C2C627)
MenuButtonsPutInForce:
    php
    rep #$30
    ldx.w #ver($FCA9,$FD88)
    ldy.w #$2993
    lda.w #$0008
    mvn $7E,$C2
    lda.w setting_2
    and.w #$00FF
    beq .L1
    ldx.w #$0408
    ldy.w #$2993
    lda.w #$0008
    mvn $7E,$7E
.L1:
    plp
    rts

; @routine C2:C57A MenuButtonsWrite
; WHAT IT DOES: Writes the button of each of the first six commands on the settings screen.
; HOW: A letter from a table for each, at places from another table, and two blanks behind it.
; WAITS: no.
; Entry: the layout at $2993. Exit: nothing.
    %at($C2C57A, $C2C64C)
MenuButtonsWrite:
    php
    rep #$30
    stz.b menu_work
.L1:
    lda.b menu_work
    asl a
    tax
    lda.l button_letter_places,x
    tay
    ldx.b menu_work
    lda.w button_settings,x
    jsr.w MenuButtonLetter
    sta.w layer_1_map,y
    lda.w #$00FF
    sta.w layer_1_map+2,y
    sta.w layer_1_map+4,y
    inc.b menu_work
    lda.b menu_work
    cmp.w #$0006
    bcc .L1
    plp
    rts

; @routine C2:C5B3 MenuButtonLetter
; WHAT IT DOES: Finds the letter of a button.
; HOW: Counts from the top bit down to the first one that is set; a mark behind the last bit ends the
; search.
; WAITS: no.
; Entry: A is the button's bit. Exit: A is the letter's tile.
    %at($C2C5B3, $C2C685)
MenuButtonLetter:
    php
    sep #$20
    ldx.w #$FFFE
    sec
.L1:
    inx
    inx
    rol a
    bcc .L1
    rep #$20
    lda.l button_letter_tiles,x
    plp
    rts

; @routine C2:C5C7 MenuButtonsWriteChange
; WHAT IT DOES: Shows what a change of buttons would do: behind each command whose button differs stands
; the new one.
; HOW: Compares the changed layout with the one kept last. The command under the cursor always counts as
; changed. The others get blanks.
; WAITS: no.
; Entry: the layouts at $0408 and $0F00, the cursor at $54. Exit: nothing.
    %at($C2C5C7, $C2C699)
MenuButtonsWriteChange:
    php
    rep #$30
    ldx.w #$0408
    ldy.w #$9890
    lda.w #$0007
    mvn $7E,$7E
    lda.w #$0005
    sta.b menu_work
    sep #$21
    tdc
    lda.b menu_cursor
    sbc.b #$0F
    tax
    lda.b #$FF
    sta.w menu_work_block,x
.L1:
    sep #$20
    ldy.w #$FFFF
    ldx.b menu_work
    lda.w screen_work,x
    cmp.w menu_work_block,x
    sta.b menu_work+2
    beq .L2
    ldy.w #$0031
.L2:
    sty.b menu_work+4
    rep #$20
    lda.b menu_work
    asl a
    tax
    lda.l button_letter_places,x
    tay
    lda.b menu_work+4
    sta.w layer_1_map+2,y
    sta.w layer_1_map+4,y
    bmi .L3
    lda.b menu_work+2
    jsr.w MenuButtonLetter
    sta.w layer_1_map+4,y
.L3:
    dec.b menu_work
    bpl .L1
    plp
    rts
