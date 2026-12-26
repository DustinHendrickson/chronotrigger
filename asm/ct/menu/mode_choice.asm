; The choice of the battle mode at the beginning of a new game, active or waiting: its screen, the cursor
; and the text about each mode. It comes before the screen for the first name.

; @routine C2:E236 MenuModeStep
; WHAT IT DOES: The step of a new game in which the battle mode is chosen: active or waiting.
; HOW: The cursor's text is shown while it moves. Confirm keeps the choice in the settings and fades out;
; the name's screen comes next.
; WAITS: for the fading.
; Entry: Y is only handed on. Exit: nothing.
    %at($C2E236, $C2E2E1)
MenuModeStep:
    jsr.w MenuReadButtons
    jsr.w MenuModeExplain
    bit.w menu_buttons
    bmi .L2
    lda.w cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.b menu_cursor
    lsr a
    lda.b #$40
    bcs .L3
    tsb.w game_settings
    bra .L4
.L3:
    trb.w game_settings
.L4:
    lda.b #$03
    sta.b menu_step
    lda.b #$74
    jsr.w MenuTasksStop
    jmp.w MenuFadeOut

; @routine C2:E576 MenuModeDraw
; WHAT IT DOES: Draws the screen of a new game in which the battle mode is chosen.
; HOW: The tiles come from the ROM, the last twelve with only half of their bytes there; then a window list
; and the colours.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E576, $C2E6D3)
MenuModeDraw:
    php
    rep #$30
    ldx.w #ver($F008,$E83C)
    ldy.w #$3600
    lda.w #$047F
    mvn $7E,$FF
    lda.w #$000C
    sta.b menu_work
.L1:
    lda.w #$000F
    mvn $7E,$FF
    tya
    clc
    adc.w #$0010
    tay
    dec.b menu_work
    bne .L1
    sep #$20
    ldx.w #ver($C429,$C272)
    jsr.w MenuCommandsRun
    jsr.w MenuBuildWindowShading
    tdc
    ldx.w #ver($CE9A,$CCF4)
    ldy.w #$9500
    lda.b #$1F
    mvn $7E,$FF
    ldx.w #$0001
    stx.w layer_3_scroll_down
    inc.w palettes_changed
    lda.b #$05
    sta.w line_table_marks
    ldx.w #ver($FBCE,$FCAD)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC61,$FD40)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E5D3 MenuModeExplain
; WHAT IT DOES: Shows the text about the battle mode the cursor is on.
; HOW: A task writes it; nothing is done while the same text stands there.
; WAITS: no.
; Entry: X and Y are only handed on; the cursor at $54. Exit: A is the text's number, or what starting the
; task left in the registers.
    %at($C2E5D3, $C2E730)
MenuModeExplain:
    php
    sep #$20
    lda.b menu_cursor
    inc a
    cmp.w help_text_shown
    beq .L1
    sta.w help_text_shown
    sta.w text_number
    ldx.w #$5248
    stx.w help_line
    ldx.w #$6A20
    stx.w help_line_target
    ldx.w #ver($CF3B,$CD95)
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
    lda.b #$02
    sta.w help_speed
    ldx.w #$0200
    stx.w help_line_bytes
    jsr.w MenuHelpStart
.L1:
    plp
    rts
