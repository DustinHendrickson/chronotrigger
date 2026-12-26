; The settings themselves: what each line of the settings screen changes, and how the choices are
; shown.

; @routine C2:C017 MenuSettingStereo
; WHAT IT DOES: The settings screen's line for stereo or mono sound.
; HOW: Confirm switches, and the sound program is told at once.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C017, $C2C0F5)
MenuSettingStereo:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_1
    inc a
    and.b #$01
    sta.w setting_1
    sta.w settings_shown_or_letter_row
    lda.b #$F3
    sta.w sound_command
    lda.w setting_1
    sta.w sound_value_1
    jsl SoundDoorRequest
.L1:
    rts

; @routine C2:C038 MenuSettingMenuCursor
; WHAT IT DOES: The settings screen's line that says whether the menu keeps its cursor's places.
; HOW: Confirm switches.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C038, $C2C116)
MenuSettingMenuCursor:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_cursors_kept
    inc a
    and.b #$01
    sta.w setting_cursors_kept
    sta.w setting_shown_or_movable_active
.L1:
    rts

; @routine C2:C04A MenuSettingBattleCursor
; WHAT IT DOES: The settings screen's line that says whether battles keep the cursor's place.
; HOW: Confirm switches.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C04A, $C2C128)
MenuSettingBattleCursor:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_8
    inc a
    and.b #$01
    sta.w setting_8
    sta.w save_wave_place
.L1:
    rts

; @routine C2:C05C MenuSettingSkillCursor
; WHAT IT DOES: The settings screen's line that says whether battles keep the cursor's place on techs and
; items.
; HOW: Confirm switches.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C05C, $C2C13A)
MenuSettingSkillCursor:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_9
    inc a
    and.b #$01
    sta.w setting_9
    sta.w save_wave_turns
.L1:
    rts

; @routine C2:C06E MenuSettingBattleMode
; WHAT IT DOES: The settings screen's line for the battle mode: waiting or active.
; HOW: Confirm switches.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C06E, $C2C14C)
MenuSettingBattleMode:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_4
    inc a
    and.b #$01
    sta.w setting_4
    sta.w setting_shown_or_movable_reserve
.L1:
    rts

; @routine C2:C080 MenuSettingGauge
; WHAT IT DOES: The settings screen's line for the battle gauge: confirm goes on to its choices.
; HOW: The cursor goes to the choice that is set, and the screen to the step of its own that the gauge has.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C080, $C2C15E)
MenuSettingGauge:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_5
    clc
    adc.b #$0C
    sta.b menu_cursor
    inc.w gauge_chosen_or_order_place
    lda.b #$03
    sta.b menu_step
.L1:
    rts

; @routine C2:C095 MenuSettingExplanations
; WHAT IT DOES: The settings screen's line that says whether battles explain techs and items.
; HOW: Confirm switches.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C095, $C2C173)
MenuSettingExplanations:
    lda.w menu_buttons
    bpl .L1
    lda.w setting_10
    inc a
    and.b #$01
    sta.w setting_10
    sta.w setting_shown_or_line_table
.L1:
    rts

; @routine C2:C0A7 MenuSettingSpeeds
; WHAT IT DOES: The settings screen's line for the battle's speeds: confirm goes on to the two of them.
; HOW: The cursor goes to the first one; $0F0E keeps cancel from leaving the screen.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C0A7, $C2C185)
MenuSettingSpeeds:
    lda.w menu_buttons
    bpl .L1
    lda.b #$0A
    sta.b menu_cursor
    sta.w tech_cursor
    lda.b #$01
    sta.w speed_chosen_or_song_before
.L1:
    rts

; @routine C2:C0B9 MenuSettingGaugeSpeed
; WHAT IT DOES: The choice of how fast the battle gauge fills.
; HOW: Left and right change it; confirm and cancel go back to the settings.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C0B9, $C2C197)
MenuSettingGaugeSpeed:
    ldx.w #$0D8B
    jsr.w MenuSettingOneOfEight
    lda.w menu_buttons
    and.b #$C0
    beq .L1
    lda.b #$05
    sta.b menu_cursor
    sta.w tech_cursor
    stz.w speed_chosen_or_song_before
.L1:
    rts

; @routine C2:C0D1 MenuSettingMessageSpeed
; WHAT IT DOES: The choice of how long the messages in battle stay.
; HOW: Left and right change it; confirm and cancel go back to the settings.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C0D1, $C2C1AF)
MenuSettingMessageSpeed:
    ldx.w #$0D90
    jsr.w MenuSettingOneOfEight
    lda.w menu_buttons
    and.b #$C0
    beq .L1
    lda.b #$05
    sta.b menu_cursor
    sta.w tech_cursor
    stz.w speed_chosen_or_song_before
.L1:
    rts

; @routine C2:C0E9 MenuSettingButtons
; WHAT IT DOES: The settings screen's line for the control pad: the standard buttons or the player's own.
; HOW: Confirm switches. When the own ones get chosen, or with right while they are, the cursor goes on to
; the buttons and a copy of the layout is made to work on. Right with the standard ones moves to the line
; beside.
; WAITS: no.
; Entry: the buttons at $0D1D and $5A. Exit: nothing.
    %at($C2C0E9, $C2C1C7)
MenuSettingButtons:
    lda.w menu_buttons
    bmi .L1
    lda.b list_scroll_first
    cmp.b #$08
    bne .L3
    lda.b pressed_directions
    and.b #$01
    beq .L3
    lda.w setting_2
    bne .L2
    lda.b #$03
    sta.b menu_cursor
    sta.w tech_cursor
    bra .L3
.L1:
    lda.w setting_2
    inc a
    and.b #$01
    sta.w setting_2
    sta.w setting_shown_or_letter_line
    beq .L3
.L2:
    lda.b #$0F
    sta.b menu_cursor
    inc.b menu_step
    tdc
    ldx.w #$0408
    ldy.w #$0F00
    lda.b #$08
    mvn $7E,$7E
.L3:
    jsr.w MenuButtonsShow
    rts

; @routine C2:C12C MenuSettingWindowColour
; WHAT IT DOES: The settings screen's line for the window colour.
; HOW: Confirm and cancel both begin and end the choosing, and the cursor's place on the line changes with
; it. While it goes on, left and right change the colour and the windows get it at once.
; WAITS: no.
; Entry: the buttons at $0D1D. Exit: nothing.
    %at($C2C12C, $C2C20A)
MenuSettingWindowColour:
    lda.w colour_chosen_or_song_changed
    beq .L1
    ldx.w #$0D8C
    jsr.w MenuSettingOneOfEight
    ldx.w #$0010
    stx.w frame_first_tile
    jsr.w MenuSettingsLoadWindow
.L1:
    lda.w menu_buttons
    and.b #$C0
    beq .L3
    ldx.w #$3B38
    lda.w colour_chosen_or_song_changed
    eor.b #$01
    sta.w colour_chosen_or_song_changed
    beq .L2
    ldx.w #$3788
.L2:
    stx.w button_setting_place
    jsr.w MenuCursorSound
.L3:
    lda.w colour_chosen_or_song_changed
    sta.w cursor_stays
    rts

; @routine C2:C164 MenuSettingOneOfEight
; WHAT IT DOES: Changes a setting with eight choices by left and right.
; HOW: Goes round at both ends. The marks are drawn again.
; WAITS: no.
; Entry: X is the setting's address; the direction at $5A. Exit: nothing.
    %at($C2C164, $C2C242)
MenuSettingOneOfEight:
    tdc
    lda.w menu_work,x
    tay
    lda.b pressed_directions
    and.b #$03
    beq .L2
    and.b #$01
    bne .L1
    dey
    dey
.L1:
    iny
    tya
    and.b #$07
    sta.w menu_work,x
    jsr.w MenuSettingsMarkNumbers
    jsr.w MenuCursorSound
.L2:
    rts

; @routine C2:C3E4 MenuSettingsMark
; WHAT IT DOES: Draws the mark at each setting that says whether it is on.
; HOW: A mark is four tiles. A table has their places, another one which settings are the other way round:
; only the first, where 0 is stereo.
; WAITS: no.
; Entry: the settings as shown at $0F09. Exit: nothing.
    %at($C2C3E4, $C2C4B6)
MenuSettingsMark:
    php
    rep #$30
    lda.w #$0009
    sta.b menu_work
.L1:
    lda.b menu_work
    asl a
    tax
    lda.l setting_mark_places,x
    tay
    ldx.b menu_work
    lda.l setting_mark_turned,x
    eor.w settings_shown_or_letter_row,x
    and.w #$0001
    asl a
    asl a
    adc.w #ver($1530,$1510)
    sta.w menu_work,y
    inc a
    sta.w menu_work+2,y
    inc a
    sta.w row_below_or_product_middle,y
    inc a
    sta.w tile_row_below_second,y
    dec.b menu_work
    bpl .L1
    plp
    rts

; @routine C2:C43A MenuSettingsCopy
; WHAT IT DOES: Copies the ten settings to where the marks are drawn from.
; HOW: Three of them have more than two choices. Their places are cleared: there it stands whether the
; gauge, a speed or the window colour is being chosen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C43A, $C2C50C)
MenuSettingsCopy:
    php
    rep #$30
    ldx.w #$0D86
    ldy.w #$0F09
    lda.w #$0009
    mvn $7E,$7E
    sep #$20
    stz.w gauge_chosen_or_order_place
    stz.w speed_chosen_or_song_before
    stz.w colour_chosen_or_song_changed
    plp
    rts

; @routine C2:C456 MenuSettingsMarkNumbers
; WHAT IT DOES: Marks the chosen one of eight at the gauge's speed, the messages' speed and the window
; colour.
; HOW: The same three times; the last one goes on into the routine for one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C456, $C2C528)
MenuSettingsMarkNumbers:
    ldx.w #$2EA6
    stx.b tile_map_place
    ldx.w setting_6
    stx.b menu_work
    jsr.w MenuSettingsMarkOneOfEight
    ldx.w #$2F66
    stx.b tile_map_place
    ldx.w setting_11
    stx.b menu_work
    jsr.w MenuSettingsMarkOneOfEight
    ldx.w #$2FE6
    stx.b tile_map_place
    ldx.w window_design_chosen
    stx.b menu_work

; @routine C2:C47A MenuSettingsMarkOneOfEight
; WHAT IT DOES: Marks one of eight choices in a line.
; HOW: The eight letters get the plain colours of a choice, then the chosen one that of plain text.
; WAITS: no.
; Entry: the choice at $00, the place in the map at $61. Exit: nothing.
    %at($C2C47A, $C2C54C)
MenuSettingsMarkOneOfEight:
    php
    rep #$30
    lda.w #$0C08
    jsr.w MenuTextLineAttributes
    lda.b menu_work
    and.w #$0007
    asl a
    adc.b tile_map_place
    sta.b tile_map_place
    lda.w #$0001
    jsr.w MenuTextLineAttributes
    plp
    rts

; @routine C2:C495 MenuSettingsMarkGauge
; WHAT IT DOES: Marks how the battle gauge is set.
; HOW: The choices are three letters wide.
; WAITS: no.
; Entry: the setting at $0D8A. Exit: nothing.
    %at($C2C495, $C2C567)
MenuSettingsMarkGauge:
    php
    rep #$30
    ldx.w #ver($3064,$3066)
    stx.b tile_map_place
    lda.w #ver($0C09,$0C08)
    jsr.w MenuTextLineAttributes
    lda.w setting_5
    and.w #$0003
    asl a
    sta.b menu_work
    asl a
    adc.b menu_work
    adc.w #ver($3064,$3066)
    sta.b tile_map_place
    lda.w #$0003
    jsr.w MenuTextLineAttributes
    plp
    rts

; @routine C2:C4BC MenuSettingsExplain
; WHAT IT DOES: Shows what the line under the cursor is about: its picture, its name and how it is set.
; HOW: The picture is four tiles from a table. Two more tables have the setting that belongs to the line
; and the text of its first choice; a task writes the texts.
; WAITS: no.
; Entry: the line at $0417. Exit: nothing.
    %at($C2C4BC, $C2C58E)
MenuSettingsExplain:
    php
    rep #$30
    lda.w tech_cursor
    and.w #$00FF
    asl a
    tax
    lda.l setting_picture_tiles,x
    sta.w layer_1_map+1606
    inc a
    sta.w layer_1_map+1608
    inc a
    sta.w layer_1_map+1670
    inc a
    sta.w layer_1_map+1672
    sep #$20
    tdc
    lda.w tech_cursor
    sta.w setting_name_text
    tax
    lda.l setting_of_line,x
    tay
    lda.w setting_1,y
    clc
    adc.l setting_first_texts,x
    sta.w setting_choice_text
    jsr.w MenuSettingTextShow
    plp
    rts

; @routine C2:C511 MenuSettingsLoadWindow
; WHAT IT DOES: Loads the pattern and the colours of the windows for the chosen window colour.
; HOW: Each pattern has 640 bytes; one byte more is copied. The tiles get their shadow, go to video memory
; in the next frame, and the colours follow.
; WAITS: no.
; Entry: the choice at $0D8C, the tiles' first colours at $0D47. Exit: nothing.
    %at($C2C511, $C2C5E3)
MenuSettingsLoadWindow:
    php
    rep #$30
    lda.w #$3DC0
    sta.w menu_work_block
    lda.w setting_6
    and.w #$0700
    lsr a
    pha
    asl a
    asl a
    adc.b 1,s
    adc.w #$9E10
    tax
    pla
    ldy.w #$8800
    lda.w #$0280
    mvn $7E,$FF
    ldx.w #$8800
    ldy.w #$0014
    jsr.w MenuFillFourthPlane
    ldx.w #ver($C548,$C61A)
    jsr.w MenuQueueTransfer
    jsr.w MenuWindowDesignColours
    plp
    rts
