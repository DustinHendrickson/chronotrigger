; The settings screen: drawing and leaving it, and what the pad does on it from step to step.

; @routine C2:BF3D MenuSettingsStart
; WHAT IT DOES: First step of the settings screen: it gets the cursor.
; HOW: A sound, on to the next step, and the screen is made ready.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BF3D, $C2C01B)
MenuSettingsStart:
    jsr.w MenuCursorSound
    inc.b menu_step
    jmp.w MenuSettingsOpen

; @routine C2:BF45 MenuSettingsStep
; WHAT IT DOES: Second step of the settings screen: the cursor goes over the settings and changes them.
; HOW: The line under the cursor does its own work. Cancel leaves only when no speed and no window colour
; is being chosen; then the settings are packed into the bytes that are saved.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BF45, $C2C023)
MenuSettingsStep:
    lda.b #$5D
    sta.w line_table_marks
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bvs .L3
.L1:
    jsr.w MenuSettingsLine
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L2
    jsr.w MenuCursorSound
.L2:
    rts
.L3:
    lda.w speed_chosen_or_song_before
    ora.w colour_chosen_or_song_changed
    bne .L1
    jsr.w MenuPackSettings
    jmp.w MenuBackToMain

; @routine C2:BF6D MenuSettingsButtonsStep
; WHAT IT DOES: Third step of the settings screen: the player's own buttons are given to the commands.
; HOW: Left keeps the layout and goes back to the settings, cancel goes back without keeping it; all else
; is for the buttons.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BF6D, $C2C04B)
MenuSettingsButtonsStep:
    jsr.w MenuReadButtons
    lda.b pressed_directions
    and.b #$02
    beq .L1
    tdc
    ldx.w #$0F00
    ldy.w #$0408
    lda.b #$08
    mvn $7E,$7E
    bra .L2
.L1:
    bit.w menu_buttons
    bvs .L2
    jmp.w MenuButtonsStep
.L2:
    jsr.w MenuCursorSound
    lda.w tech_cursor
    sta.b menu_cursor
    dec.b menu_step
    jsr.w MenuButtonsShow
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer

; @routine C2:BF9F MenuSettingsGaugeStep
; WHAT IT DOES: Fourth step of the settings screen: choosing how the battle gauge looks.
; HOW: The setting follows the cursor. Confirm and cancel both go back to the settings.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BF9F, $C2C07D)
MenuSettingsGaugeStep:
    jsr.w MenuReadButtons
    lda.w menu_buttons
    and.b #$C0
    bne .L2
    lda.b menu_cursor
    cmp.b cursor_before
    beq .L1
    sec
    sbc.b #$0C
    sta.w setting_5
    jsr.w MenuSettingsExplain
    jsr.w MenuSettingsMarkGauge
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    stz.w gauge_chosen_or_order_place
    lda.w tech_cursor
    sta.b menu_cursor
    lda.b #$01
    sta.b menu_step
    jmp.w MenuCursorSound

; @routine C2:BFD4 MenuSettingsLine
; WHAT IT DOES: Lets the line of the settings screen that the cursor is on do its work, and shows all
; settings.
; HOW: A table has a routine for each line. The bottom line says what the setting is and how it stands.
; WAITS: no.
; Entry: the cursor at $54. Exit: nothing.
    %at($C2BFD4, $C2C0B2)
MenuSettingsLine:
    php
    sep #$20
    tdc
    lda.b menu_cursor
    sta.w tech_cursor
    asl a
    tax
    php
    jsr.w (MenuSettingLineTable,x)
    plp
    lda.w tech_cursor
    sta.b list_scroll_first
    jsr.w MenuSettingsExplain
    jsr.w MenuSettingsMark
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    lda.w menu_buttons
    bpl .L1
    jsr.w MenuCursorSound
.L1:
    plp
    rts

; @routine C2:C2FF MenuSettingsDraw
; WHAT IT DOES: Draws the settings screen when it is chosen in the menu's list.
; HOW: The bottom line is emptied, the settings are copied to where the screen works with them, then the
; windows, the marks of all settings, the chosen speeds, colour and gauge, the buttons and the colours.
; WAITS: one frame.
; Entry: nothing. Exit: nothing.
    %at($C2C2FF, $C2C3DD)
MenuSettingsDraw:
    php
    inc.b menu_tasks+25
    ldx.w #ver($C19C,$BFDB)
    jsr.w MenuCommandsRun
    rep #$30
    lda.w #$21FF
    sta.w text_lines_map+68
    ldx.w #$4E44
    ldy.w #$4E46
    lda.w #$0019
    mvn $7E,$7E
    lda.w #$21FB
    sta.w text_lines_map+92
    ldx.w #$4E5C
    ldy.w #$4E5E
    lda.w #$0001
    mvn $7E,$7E
    ldx.w #ver($FC4C,$FD2B)
    jsr.w MenuQueueTransfer
    jsr.w MenuSettingsCopy
    jsr.w MenuTaskPause
    ldx.w #ver($C1B9,$BFF8)
    jsr.w MenuCommandsRun
    jsr.w MenuSettingsMark
    jsr.w MenuSettingsMarkNumbers
    jsr.w MenuSettingsMarkGauge
    jsr.w MenuButtonsWrite
    ldx.w #$9C70
    ldy.w #$94E0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$94E8
    lda.w #$0007
    mvn $7E,$FF
if !JP == 0
    ldx.w #$CBB4
    ldy.w #$94B0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$CBE4
else
    ldx.w #$CA7E
endif
    ldy.w #$9520
    lda.w #$002F
    mvn $7E,$FF
    sep #$20
    jsr.w MenuBuildWindowShading
    lda.b #$1C
    sta.w line_table_marks
    jsr.w MenuHideSprites
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:C397 MenuSettingsClose
; WHAT IT DOES: Takes the settings screen's own things away when the menu's list gets the cursor again.
; HOW: Only the picture that stands for the setting has to go: four tiles.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C397, $C2C469)
MenuSettingsClose:
    php
    sep #$20
    lda.b #$1C
    sta.w line_table_marks
    rep #$30
    stz.w layer_1_map+1606
    stz.w layer_1_map+1608
    stz.w layer_1_map+1670
    stz.w layer_1_map+1672
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:C3B5 MenuSettingsOpen
; WHAT IT DOES: Gives the cursor to the settings screen.
; HOW: The cursor goes to the line it was on last. The number of the text shown is forgotten, so that it is
; written again. Ends with the cursor's sprite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C3B5, $C2C487)
MenuSettingsOpen:
    php
    sep #$20
    lda.w tech_cursor
    sta.b menu_cursor
    sta.b menu_cursor+1
    ldx.w #ver($C1F6,$C035)
    jsr.w MenuCommandsRun
    ldx.w #$0189
    stx.w layer_3_scroll_down
    ldx.w #$FFFF
    stx.w help_text_shown
    inc.w palettes_changed
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    jmp.w MenuCursorShow

; The jump table of MenuSettingsLine.
    %at($C2BFFF, $C2C0DD)
MenuSettingLineTable:
    dw lo16(MenuSettingStereo)
    dw lo16(MenuSettingBattleMode)
    dw lo16(MenuSettingMenuCursor)
    dw lo16(MenuSettingBattleCursor)
    dw lo16(MenuSettingSkillCursor)
    dw lo16(MenuSettingSpeeds)
    dw lo16(MenuSettingWindowColour)
    dw lo16(MenuSettingGauge)
    dw lo16(MenuSettingButtons)
    dw lo16(MenuSettingExplanations)
    dw lo16(MenuSettingGaugeSpeed)
    dw lo16(MenuSettingMessageSpeed)
