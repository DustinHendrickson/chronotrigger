; The menus' cursor: its sprite, reading the pad into buttons and directions, and moving from place to
; place by a table.

; @routine C2:E91B MenuSpriteTask
; WHAT IT DOES: Task: clears the menu's sprites and draws the cursor, each frame.
; HOW: Lets the other tasks run in between.
; WAITS: one frame each time.
; Entry: nothing. Exit: it does not come back.
    %at($C2E91B, $C2EA4D)
MenuSpriteTask:
    jsr.w MenuSpritesClear
    jsr.w MenuTaskPause
    bra MenuSpriteTask

; @routine C2:E923 MenuCursorShow
; WHAT IT DOES: Draws the cursor at once on an otherwise empty screen of sprites.
; HOW: The cursor is the plain one. Goes on into the drawing.
; WAITS: no.
; Entry: the cursor's place at $54. Exit: nothing.
    %at($C2E923, $C2EA55)
MenuCursorShow:
    php
    sep #$20
    jsr.w MenuHideSprites
    stz.b cursor_mirrored
    bra MenuCursorDraw

; @routine C2:E92D MenuSpritesClear
; WHAT IT DOES: Puts the menu's sprites off the screen and draws the cursor.
; HOW: 80 sprites go below the screen, their high bits to a place beyond the edge. Goes on into the
; drawing.
; WAITS: no.
; Entry: the cursor's place at $54. Exit: nothing.
    %at($C2E92D, $C2EA5F)
MenuSpritesClear:
    php
    rep #$30
    lda.w #$E000
    sta.w sprite_table+64
    ldx.w #$0740
    ldy.w #$0742
    lda.w #$013D
    mvn $7E,$7E
    lda.w #$AAAA
    sta.w sprite_high_table+4
    ldx.w #$0904
    ldy.w #$0906
    lda.w #$0011
    mvn $7E,$7E

; @routine C2:E954 MenuCursorDraw
; WHAT IT DOES: Draws the cursor's sprite at its place.
; HOW: The place comes from the table the cursor moves by. $0D9B other than 0 leaves it out for this once.
; A cursor of the second kind is turned round.
; WAITS: no.
; Entry: the cursor's place at $54, its tile and attributes at $58. Exit: nothing.
    %at($C2E954, $C2EA86)
MenuCursorDraw:
    sep #$20
    lda.b #$FF
    trb.w cursor_hidden
    bne .L1
    lda.b menu_cursor
    jsr.w MenuCursorEntry
    rep #$20
    lda.w cursor_place_column,x
    sta.w sprite_table+112
    lda.b cursor_tile
    sta.w sprite_table+114
    sep #$20
    lda.b cursor_mirrored
    beq .L1
    lda.b #$40
    tsb.w sprite_table+115
.L1:
    plp
    rts

; @routine C2:E97C MenuPadTask
; WHAT IT DOES: Reads the pad each frame and does nothing else. Nothing is known to start it.
; HOW: A loop that lets the other tasks run in between.
; WAITS: one frame each time.
; Entry: nothing. Exit: it does not come back.
    %at($C2E97C, $C2EAAE)
MenuPadTask:
    jsr.w MenuReadButtons
    jsr.w MenuTaskPause
    bra MenuPadTask

; @routine C2:E984 MenuReadButtons
; WHAT IT DOES: Reads the pad for a menu screen: moves the cursor and says which buttons were pressed.
; HOW: The player's own layout says which buttons confirm, cancel and change the page. In the first frame
; of a new step no button counts. $0D83 works like cancel.
; WAITS: no.
; Entry: only the high byte of A means anything; Y is only handed on. Exit: the buttons at $0D1D: bit 7
; confirm, 6 cancel, 1 page up, 0 page down. The low byte of A is $40 when $0D83 made it a cancel, else 0;
; X and Y are what the work left in them.
    %at($C2E984, $C2EAB6)
MenuReadButtons:
    jsr.w MenuCursorMove
    php
    sep #$30
    stz.w menu_buttons
    lda.b menu_step
    cmp.w step_before
    sta.w step_before
    bne .L4
    lda.b #$80
    sta.b menu_work
    ldx.b #$00
.L1:
    lda.l confirm_and_cancel_actions,x
    tay
    lda.w button_settings,y
    and.b pad_pressed
    beq .L2
    lda.b menu_work
    tsb.w menu_buttons
.L2:
    lsr.b menu_work
    inx
    cpx.b #$02
    bcc .L1
    lda.b pad_repeating
    and.w button_settings+6
    beq .L3
    lda.b #$02
    tsb.w menu_buttons
.L3:
    lda.b pad_repeating
    and.w button_settings+7
    beq .L4
    lda.b #$01
    tsb.w menu_buttons
.L4:
    lda.w leave_button_held
    beq .L5
    lda.b #$40
    tsb.w menu_buttons
.L5:
    plp
    rts

; @routine C2:E9E2 MenuCursorMove
; WHAT IT DOES: Moves the cursor when a direction is pressed.
; HOW: The first direction in the order right, left, down, up counts; a table has a routine for each. $0D1F
; keeps the cursor where it is for this once.
; WAITS: no.
; Entry: only the high byte of A means anything; Y is only handed on. Exit: the direction as bits at $5A
; and as a number at $0D1E, the cursor's place before at $81. Only the high byte of A means anything; X and
; Y are what the work left in them.
    %at($C2E9E2, $C2EB14)
MenuCursorMove:
    php
    sep #$30
    lda.b menu_cursor
    sta.b cursor_before
    lda.b #$80
    sta.w direction_number
    ldx.b #$00
    lda.b pad_repeating+1
    sta.b pressed_directions
.L1:
    lsr a
    bcs .L2
    inx
    cpx.b #$04
    bcc .L1
    bra .L3
.L2:
    stx.w direction_number
    lda.w cursor_stays
    bne .L3
    lda.b menu_cursor
    jsr.w MenuCursorEntry
    txy
    lda.b menu_cursor
    sta.b menu_cursor+1
    lda.w direction_number
    asl a
    tax
    rep #$10
    jsr.w (MenuCursorDirectionTable,x)
.L3:
    stz.w cursor_stays
    plp
    rts

; @routine C2:EA27 MenuCursorEntry
; WHAT IT DOES: Finds the entry of a cursor's place in the table the cursor moves by.
; HOW: An entry has six bytes: across, down, and the places it goes to by up, down, left and right.
; WAITS: no.
; Entry: A is the place. Exit: X is six times the place, for callers with 8-bit index registers its low byte;
; of A, twice the place, only the high byte is used.
    %at($C2EA27, $C2EB59)
MenuCursorEntry:
    php
    rep #$30
    and.w #$00FF
    asl a
    pha
    asl a
    adc.b 1,s
    tax
    pla
    plp
    rts

; @routine C2:EA36 MenuCursorUp
; WHAT IT DOES: Sends the cursor to the place above.
; HOW: The third byte of the entry.
; WAITS: no.
; Entry: Y is the entry in the table. Exit: the cursor at $54.
    %at($C2EA36, $C2EB68)
MenuCursorUp:
    lda.w cursor_place_up,y
    bra MenuCursorSet

; @routine C2:EA3B MenuCursorDown
; WHAT IT DOES: Sends the cursor to the place below.
; HOW: The fourth byte of the entry.
; WAITS: no.
; Entry: Y is the entry in the table. Exit: the cursor at $54.
    %at($C2EA3B, $C2EB6D)
MenuCursorDown:
    lda.w cursor_place_down,y
    bra MenuCursorSet

; @routine C2:EA40 MenuCursorLeft
; WHAT IT DOES: Sends the cursor to the place on the left.
; HOW: The fifth byte of the entry.
; WAITS: no.
; Entry: Y is the entry in the table. Exit: the cursor at $54.
    %at($C2EA40, $C2EB72)
MenuCursorLeft:
    lda.w cursor_place_left,y
    bra MenuCursorSet

; @routine C2:EA45 MenuCursorRight
; WHAT IT DOES: Sends the cursor to the place on the right.
; HOW: The last byte of the entry.
; WAITS: no.
; Entry: Y is the entry in the table. Exit: the cursor at $54.
    %at($C2EA45, $C2EB77)
MenuCursorRight:
    lda.w cursor_place_right,y

; @routine C2:EA48 MenuCursorSet
; WHAT IT DOES: Puts the cursor at a place, and notes when it was pushed against an edge.
; HOW: The table marks edges by the top bit; it goes to the direction's byte and is taken off the place.
; WAITS: no.
; Entry: A is the place, the negative flag whether its top bit is set. Exit: the cursor at $54, the edge in
; bit 7 of $5A.
    %at($C2EA48, $C2EB7A)
MenuCursorSet:
    sta.b menu_cursor
    bpl .L1
    lda.b #$80
    tsb.b pressed_directions
    trb.b menu_cursor
.L1:
    rts

; @routine C2:EA53 MenuListEdge
; WHAT IT DOES: Says whether a list has to scroll because the cursor was pushed against its edge.
; HOW: A list that fits its window does not scroll: there the cursor goes round, and stays on the rows that
; exist. With a button held the scrolling goes without its movement.
; WAITS: no.
; Entry: only the high byte of A means anything; the highest first row at $57, 0 for a list that fits.
; Exit: the negative flag set to scroll; only the high byte of A means anything.
    %at($C2EA53, $C2EB85)
MenuListEdge:
    lda.b list_can_scroll
    beq .L2
    lda.w pad_held
    bit.b #$01
    beq .L1
    dec.w repeat_afresh
.L1:
    lda.b pressed_directions
    bpl .L6
    rts
.L2:
    lda.b pressed_directions
if !JP == 0
    bpl .L5
else
    bpl .J2
endif
    and.b #$04
if !JP == 0
    bne .L3
else
    bne .J1
endif
if !JP == 0
    lda.w list_last_cursor
else
    lda.w help_letters_or_list_last_cursor
endif
    bra .L4
if !JP == 0
.L3:
    lda.w list_first_cursor
else
.J1:
    lda.w list_first_cursor_jp
endif
.L4:
    sta.b menu_cursor
if !JP == 0
.L5:
    lda.w list_last_cursor
else
.J2:
    lda.w help_letters_or_list_last_cursor
endif
    cmp.b menu_cursor
if !JP == 0
    bcc .L3
else
    bcc .J1
endif
.L6:
    tdc
    rts

; @routine C2:EA81 MenuListSize
; WHAT IT DOES: Sets a list up by its length: how far it can scroll, where the cursor's last place is and
; how far the bar moves for a row.
; HOW: A shorter list than the window has as many rows as it is long. The division goes on while the rest
; is worked out; the caller has set what is divided.
; WAITS: no.
; Entry: Y is the length, the rows of the window at $00, the cursor's first place set. Exit: the highest
; first row at $57.
    %at($C2EA81, $C2EBB3)
MenuListSize:
    php
    sep #$30
    lda.b menu_work
if !JP == 0
    sta.w list_rows_shown
else
    sta.w help_dots_or_list_rows
endif
    tya
    sec
    sbc.b menu_work
    sta.l WRDIVB
    sta.b menu_work+1
    bcs .L1
    stz.b menu_work+1
    sty.b menu_work
.L1:
    lda.b menu_work
    beq .L2
    dec a
.L2:
    clc
if !JP == 0
    adc.w list_first_cursor
    sta.w list_last_cursor
else
    adc.w list_first_cursor_jp
    sta.w help_letters_or_list_last_cursor
endif
    lda.b menu_work+1
    sta.b list_can_scroll
    sta.w scroll_bar_end
if !JP == 0
    sta.w list_last_top
else
    sta.w help_target_or_list_last_top
endif
    rep #$20
    lda.l RDDIVL
    sta.w scroll_bar_step_fraction
    plp
    rts

; @routine C2:EABA MenuSound
; WHAT IT DOES: Plays one of the menu's sounds.
; HOW: Keeps the registers' width.
; WAITS: only in what it calls.
; Entry: A is the sound. Exit: nothing.
    %at($C2EABA, $C2EBEC)
MenuSound:
    php
    sep #$30
    jsr.w MenuSoundPlay
    plp
    rts

; @routine C2:EAC2 MenuCursorSound
; WHAT IT DOES: Plays the sound of the cursor.
; HOW: It is the sound with the number 0.
; WAITS: only in what it calls.
; Entry: only the high byte of A means anything. Exit: A as playing it left it.
    %at($C2EAC2, $C2EBF4)
MenuCursorSound:
    php
    sep #$30
    lda.b #$00
    jsr.w MenuSoundPlay
    plp
    rts

; The jump table of MenuCursorMove.
    %at($C2EA1F, $C2EB51)
MenuCursorDirectionTable:
    dw lo16(MenuCursorRight)
    dw lo16(MenuCursorLeft)
    dw lo16(MenuCursorDown)
    dw lo16(MenuCursorUp)
