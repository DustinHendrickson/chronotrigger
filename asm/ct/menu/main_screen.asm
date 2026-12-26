; The first screen of the menu: its choices at the top, and the panel of each choice before it is opened.

; @routine C2:99CE MenuMainBegin
; WHAT IT DOES: Step 0 of the first screen: draws it and has it come up out of the dark.
; HOW: With nobody in the party the menu is left at once. Unless the player has set that the cursors are
; remembered, they all go to their first place; else the character lists' rows are taken without their
; scroll.
; WAITS: no.
; Entry: nothing. Exit: nothing; the next step is noted.
    %at($C299CE, $C299BF)
MenuMainBegin:
    stz.b list_scroll_first
    stz.b order_list_scroll
    lda.b members_count
    bne .L1
    jmp.w MenuLeave
.L1:
    lda.w setting_cursors_kept
    bne .L2
    stz.w main_choice
    stz.w member_cursor
    stz.w member_scroll
    stz.w tech_member_scroll
.L2:
    lda.w member_cursor
    clc
    adc.w member_scroll
    cmp.b #$03
    bcc .L3
    lda.b #$00
.L3:
    sta.w member_cursor
    stz.w member_scroll
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    cmp.b #$03
    bcc .L4
    lda.b #$00
.L4:
    sta.w tech_member_cursor
    stz.w tech_member_scroll
    jsr.w MenuDrawBackground
    jsr.w MenuShowPanel
    inc.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:9A1B MenuMainChoose
; WHAT IT DOES: Step 1 of the first screen: the player goes along the choices, opens one, or leaves the menu.
; HOW: Confirming goes to the screen numbered one above the choice. Cancelling leaves. When the cursor has
; moved the panel of the new choice is drawn and, unless they are remembered, the cursors of all screens go
; to their first place. While the cursor stays on the first choice the numbers of its panel are kept up to
; date.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29A1B, $C29A0C)
MenuMainChoose:
    lda.w main_choice
    sta.b menu_cursor
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L4
    bvs .L5
    lda.b menu_cursor
    cmp.w main_choice
    bne .L1
    dec a
    bpl .L3
    ldx.w #$3390
    ldy.w #$0402
    jsr.w MenuTimeWrite
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    bra .L3
.L1:
    sta.w main_choice
    lda.w setting_cursors_kept
    bne .L2
    stz.w bag_cursor
    stz.w bag_scroll
    stz.w member_cursor
    stz.w member_scroll
    stz.w tech_cursor
    stz.w tech_kind
    stz.w tech_member_cursor
    stz.w tech_member_scroll
.L2:
    stz.b list_scroll_first
    stz.b order_list_scroll
    lda.b #$74
    jsr.w MenuTasksStop
    stz.b order_shown
    jsr.w MenuShowPanel
    jsr.w MenuCursorSound
.L3:
    rts
.L4:
    ldx.w #ver($BD51,$BB75)
    jsr.w MenuCommandsRun
    lda.w main_choice
    inc a
    sta.b menu_screen
    stz.b menu_step
    tdc
    ldx.w #$9DF0
    ldy.w #$9580
    lda.b #$1F
    mvn $7E,$FF
    sta.w step_before
    rts
.L5:
    jmp.w MenuLeave

; @routine C2:9A98 MenuBackToMain
; WHAT IT DOES: Goes back from one of the screens to the first one.
; HOW: Notes screen 0 with step 1, stops the tasks of the screen that is left, and has it put its things
; away.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29A98, $C29A89)
MenuBackToMain:
    sep #$20
    rep #$10
    stz.b menu_screen
    lda.b #$01
    sta.b menu_step
    lda.b #$74
    jsr.w MenuTasksStop
    jsr.w MenuReturnToPanel
    jmp.w MenuCursorSound

; @routine C2:9AAD MenuDrawBackground
; WHAT IT DOES: Draws the box for a character's window in work RAM and the pattern behind everything.
; HOW: The box is six rows high: the row below the upper edge is copied over the next ones, three rows in
; all, and then comes the lower edge. The pattern is four tiles repeated over all of the second layer, which
; is sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29AAD, $C29A9E)
MenuDrawBackground:
    php
    rep #$30
    lda.w #$3FA4
    sta.w box_top_left
    lda.w #$3FA5
    sta.w box_top
    ldx.w #$5782
    ldy.w #$5784
    lda.w #$0019
    mvn $7E,$7E
    lda.w #$3FA6
    sta.w box_top_right
    lda.w #$3FA7
    sta.w box_left
    lda.w #$3FAC
    sta.w box_middle
    ldx.w #$57C2
    ldy.w #$57C4
    lda.w #$0019
    mvn $7E,$7E
    lda.w #$3FA8
    sta.w box_right
    lda.w #$3FA9
    sta.w box_bottom_left
    lda.w #$3FAA
    sta.w box_bottom
    ldx.w #$58C2
    ldy.w #$58C4
    lda.w #$0019
    mvn $7E,$7E
    lda.w #$3FAB
    sta.w box_bottom_right
    ldx.w #$57C0
    ldy.w #$5800
    lda.w #$00BF
    mvn $7E,$7E
    lda.w #$1FA0
    sta.w layer_2_map
    inc a
    sta.w layer_2_map+2
    inc a
    sta.w layer_2_map+64
    inc a
    sta.w layer_2_map+66
    ldx.w #$3E00
    ldy.w #$3E04
    lda.w #$003B
    mvn $7E,$7E
    ldx.w #$3E40
    ldy.w #$3E44
    lda.w #$003B
    mvn $7E,$7E
    ldx.w #$3E00
    ldy.w #$3E80
    lda.w #$077F
    mvn $7E,$7E
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:9B54 MenuShowPanel
; WHAT IT DOES: Draws the panel of the choice under the cursor.
; HOW: Each of the six choices has a routine for it: equipment, items, techniques, settings, order, saving.
; Then the row of choices itself is drawn.
; WAITS: some of the panels do, for a frame or more.
; Entry: nothing. Exit: nothing.
    %at($C29B54, $C29B45)
MenuShowPanel:
    php
    sep #$20
    tdc
    lda.w main_choice
    asl a
    tax
    jsr.w (MenuShowPanelTable,x)
    jsr.w MenuDrawChoices
    plp
    rts

; @routine C2:9B71 MenuReturnToPanel
; WHAT IT DOES: Makes a panel out of a screen that is left.
; HOW: Again each choice has a routine of its own for it. Then the row of choices is drawn and the second
; layer sent.
; WAITS: some of the screens do, for a frame or more.
; Entry: nothing. Exit: the sending's answer, and the carry the screen's routine left. Nobody looks at them.
    %at($C29B71, $C29B62)
MenuReturnToPanel:
    tdc
    lda.w main_choice
    asl a
    tax
    jsr.w (MenuReturnToPanelTable,x)
    jsr.w MenuDrawChoices
    ldx.w #ver($FBFF,$FCDE)
    jmp.w MenuQueueTransfer

; @routine C2:9B8F MenuDrawChoices
; WHAT IT DOES: Draws the row of choices at the top with their pictures.
; HOW: The window comes from a list, the shading of the row by line transfer. The pictures' colours are the
; dull ones for all and the bright ones of the choice under the cursor.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29B8F, $C29B80)
MenuDrawChoices:
    php
    sep #$20
    ldx.w #ver($BD2E,$BB52)
    jsr.w MenuCommandsRun
    lda.b #$83
    tsb.w line_table_marks
    lda.w main_choice
    sta.b menu_cursor
    inc.w palettes_changed
    rep #$30
    lda.w #$9750
    sta.w line_table_source
    lda.w #$9080
    sta.w line_table_target
    lda.w #$001E
    sta.w line_table_bytes
    ldx.w #ver($CC14,$CAAE)
    ldy.w #$9580
    lda.w #$000F
    mvn $7E,$FF
    lda.w main_choice
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    adc.w #ver($CC24,$CABE)
    tax
    lda.w #$000F
    mvn $7E,$FF
    jsr.w MenuPlaceChoices
    plp
    rts

; @routine C2:9BDE MenuPlaceChoices
; WHAT IT DOES: Puts the pictures of the six choices on the screen, and the mark around the chosen one.
; HOW: The six sprites come from the ROM; the chosen one gets the bright colours. Two more sprites, a picture
; and the same upside down, stand below and above it. Six bytes of line windows go along.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29BDE, $C29BCF)
MenuPlaceChoices:
    php
    sep #$20
    tdc
    ldx.w #ver($BD5C,$BB80)
    ldy.w #$0700
    lda.b #$17
    mvn $7E,$FF
    tdc
    lda.w main_choice
    asl a
    asl a
    tax
    lda.l choice_picture_tiles,x
    adc.b #$20
    sta.w sprite_table+2,x
    rep #$30
    lda.w sprite_table,x
    adc.w #$1001
    sta.w sprite_table+24
    sec
    sbc.w #$2000
    sta.w sprite_table+28
    lda.w #$3E22
    sta.w sprite_table+26
    lda.w #$BE22
    sta.w sprite_table+30
    ldx.w #$9E0A
    ldy.w #$967A
    lda.w #$0005
    mvn $7E,$FF
    plp
    rts

; The jump table of MenuShowPanel.
    %at($C29B65, $C29B56)
MenuShowPanelTable:
    dw lo16(MenuEquipShowPanel)
    dw lo16(MenuItemsShowPanel)
    dw lo16(MenuTechDraw)
    dw lo16(MenuSettingsDraw)
    dw lo16(MenuOrderDraw)
    dw lo16(MenuSaveDraw)

; The jump table of MenuReturnToPanel.
    %at($C29B83, $C29B74)
MenuReturnToPanelTable:
    dw lo16(MenuEquipReturnToPanel)
    dw lo16(MenuItemsReturnToPanel)
    dw lo16(MenuTechClose)
    dw lo16(MenuSettingsClose)
    dw lo16(MenuOrderClose)
    dw lo16(MenuSaveClose)
