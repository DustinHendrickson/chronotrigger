; Drawing the equipment screen: its panel, the characters' windows, and the values of the one shown.

; @routine C2:A051 MenuEquipShowPanel
; WHAT IT DOES: Draws the equipment's panel: up to three characters and the values of the one under the
; cursor.
; HOW: How far the list can scroll is worked out, and row and scroll are cut to what there is. The windows,
; the characters, the shading and the values follow in turn, and at last a palette with everything at half
; brightness for the characters who are not chosen.
; WAITS: two frames.
; Entry: nothing. Exit: nothing.
    %at($C2A051, $C2A042)
MenuEquipShowPanel:
    php
    sep #$30
    inc.b menu_tasks+25
    stz.w member_last_scroll
    lda.b members_shown_count
    sec
    sbc.b #$03
    bmi .L1
    sta.w member_last_scroll
.L1:
    lda.w member_last_scroll
    cmp.w member_scroll
    bcs .L2
    sta.w member_scroll
.L2:
    lda.w member_cursor
    cmp.b party_count
    bcc .L3
    lda.b party_count
    dec a
.L3:
    sta.b menu_cursor
    sta.w member_cursor
    rep #$30
    ldx.w #ver($BD74,$BB98)
    jsr.w MenuCommandsRun
    lda.w #$61FF
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    sta.w column_shifts_rest
    ldx.w #$5DC2
    ldy.w #$5DC4
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    jsr.w MenuTaskPause
    sep #$20
    ldx.w #$3390
    ldy.w #$0402
    jsr.w MenuTimeWrite
    jsr.w MenuDrawMembers
    jsr.w MenuTaskPause
    jsr.w MenuBuildWindowShading
    jsr.w MenuShowMemberValues
    lda.b #$64
    sta.w line_table_marks
    inc.w palettes_changed
    rep #$30
    ldx.w #ver($CBAC,$CA46)
    ldy.w #$94C8
    lda.w #$0007
    mvn $7E,$FF
    jsr.w MenuMarkMember
    ldy.w #$9500
    jsr.w MenuHalveColours
    plp
    rts

; @routine C2:A0E7 MenuHalveColours
; WHAT IT DOES: Makes a copy of the first 24 colours at half brightness.
; HOW: Each colour is shifted right by one and the bits that would run into the next part are cut off.
; WAITS: no.
; Entry: where the copy goes in work RAM. Exit: nothing.
    %at($C2A0E7, $C2A0D8)
MenuHalveColours:
    php
    rep #$30
    ldx.b menu_zero
.L1:
    lda.w menu_colours,x
    lsr a
    and.w #$3DEF
    sta.w menu_work,y
    inx
    inx
    iny
    iny
    cpx.w #$0030
    bcc .L1
    plp
    rts

; @routine C2:A101 MenuEquipReturnToPanel
; WHAT IT DOES: Makes the equipment's panel out of its screen when that is left.
; HOW: The colours come from the ROM again and a bag that was hidden comes back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A101, $C2A0F2)
MenuEquipReturnToPanel:
    php
    sep #$20
    tdc
    ldx.w #ver($CBC4,$CA5E)
    ldy.w #$9560
    lda.b #$0F
    mvn $7E,$FF
    jsr.w MenuShowBagAgain
    lda.b #$64
    sta.w line_table_marks
    plp
    rts

; @routine C2:A11A MenuEquipOpen
; WHAT IT DOES: Opens the equipment screen out of its panel.
; HOW: The bag is hidden if the story wants it. The second half of the first layer's map is cleared, the
; windows drawn, the hand and the scroll bar put on the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A11A, $C2A10B)
MenuEquipOpen:
    php
    rep #$30
    jsr.w MenuHideBag
    stz.w layer_1_map_right
    ldx.w #$3600
    ldy.w #$3602
    lda.w #$07FD
    mvn $7E,$7E
    ldx.w #$9C70
    ldy.w #$9560
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$9568
    lda.w #$0007
    mvn $7E,$FF
    sep #$20
    ldx.w #ver($BDCD,$BBF1)
    jsr.w MenuCommandsRun
    lda.w member_cursor
    sta.b menu_cursor
    clc
    adc.w member_scroll
    sta.b member_row
    jsr.w MenuCursorShow
    jsr.w MenuMemberScrollBar
    lda.b #$65
    sta.w line_table_marks
    inc.w palettes_changed
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:A170 MenuMemberScrollBar
; WHAT IT DOES: Starts the scroll bar beside the characters if there are more than three.
; HOW: The bar has twelve steps for each place the list can scroll, for the twelve steps of a glide. $74
; lines divided by all the steps give how far each one moves it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A170, $C2A161)
MenuMemberScrollBar:
    phb
    php
    pea.w $0000
    plb
    plb
    lda.b #$0C
    sta.w WRMPYA
    lda.w member_last_scroll
    beq .L1
    sta.w WRMPYB
    ldx.w #$7400
    stx.w WRDIVL
    lda.w RDMPYL
    sta.w scroll_bar_end
    sta.w WRDIVB
    jsr.w MenuStartScrollBar
    ldx.w RDDIVL
    stx.w scroll_bar_step_fraction
    lda.w member_scroll
    sta.w WRMPYB
    ldx.w #$1268
    stx.w scroll_bar_column
    nop
    lda.w RDMPYL
    sta.w scroll_bar_position
.L1:
    plp
    plb
    rts

; @routine C2:A1B2 MenuDrawMembers
; WHAT IT DOES: Draws the windows of the three characters on the screen.
; HOW: From the first one the list shows. A row with nobody gets an empty window.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A1B2, $C2A1A3)
MenuDrawMembers:
    php
    sep #$20
    lda.w member_scroll
    sta.b member_row
    stz.b member_row+1
    rep #$30
    lda.w #$2E00
    sta.b tile_map_place
.L1:
    jsr.w MenuCopyChosenMember
    ora.b menu_zero
    beq .L2
    jsr.w MenuDrawEmptyWindow
    bra .L3
.L2:
    jsr.w MenuDrawMemberWindow
.L3:
    inc.b member_row
    lda.b member_row
    cmp.b members_shown_count
    bcs .L4
    lda.b tile_map_place
    clc
    adc.w #$0180
    sta.b tile_map_place
    cmp.w #$3280
    bcc .L1
.L4:
    plp
    rts

; @routine C2:A1E9 MenuDrawEmptyWindow
; WHAT IT DOES: Draws a character's window with nobody in it.
; HOW: By its list of window commands.
; WAITS: no.
; Entry: where in the tile map at $61. Exit: nothing.
    %at($C2A1E9, $C2A1DA)
MenuDrawEmptyWindow:
    ldx.w #ver($BE15,$BC39)
    jmp.w MenuCommandsRun

; @routine C2:A1EF MenuNameAndColour
; WHAT IT DOES: Chooses the character's name for a text, and the colour of his hit points.
; HOW: The name's number goes to $0D4D with $20 added. $0D5D becomes 4, another colour, if he has no more hit
; points than the number kept for him from $0D38 on, else 0.
; WAITS: no.
; Entry: his record copied. Exit: nothing.
    %at($C2A1EF, $C2A1E0)
MenuNameAndColour:
    php
    rep #$30
    stz.w hit_points_palette
    lda.w member_copy
    and.w #$0007
    sta.w text_values
    asl a
    tax
    lda.w low_hit_points,x
    cmp.w member_copy+3
    bcc .L1
    lda.w #$0004
    sta.w hit_points_palette
.L1:
    lda.w #$0020
    tsb.w text_values
    plp
    rts

; @routine C2:A216 MenuDrawMemberWindow
; WHAT IT DOES: Draws a character's window with what it says about him.
; HOW: By its list of window commands, after the name and the colour of his hit points are chosen.
; WAITS: no.
; Entry: his record copied; where in the tile map at $61. Exit: nothing.
    %at($C2A216, $C2A207)
MenuDrawMemberWindow:
    jsr.w MenuNameAndColour
    ldx.w #ver($BE0E,$BC32)
    jmp.w MenuCommandsRun

; @routine C2:A21F MenuShowMember
; WHAT IT DOES: Shows another character on the equipment screen, his values and his window.
; HOW: The window goes to the first place on the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A21F, $C2A210)
MenuShowMember:
    php
    rep #$30
    jsr.w MenuShowMemberValues
    lda.w #$2E00
    sta.b tile_map_place
    jsr.w MenuDrawMemberWindow
    plp
    rts

; @routine C2:A22F MenuShowMemberValues
; WHAT IT DOES: Shows the values of the character under the cursor, with his face.
; HOW: The record is copied and its values worked out again; then the texts, the numbers, the face and the
; small picture beside it are drawn and the first layer is sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2A22F, $C2A220)
MenuShowMemberValues:
    php
    sep #$20
    ldx.w #$3390
    ldy.w #$0402
    jsr.w MenuTimeWrite
    lda.w member_cursor
    clc
    adc.w member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    jsr.w MenuUpdateMemberValues
    ldx.w #ver($BE1C,$BC40)
    jsr.w MenuCommandsRun
    ldx.w #ver($30A2,$30A8)
    jsr.w MenuDrawWorn
    lda.b #$0E
    sta.b menu_work+1
    lda.w member_copy
    sta.w face_character
    ldx.w #$2EDE
    stx.b tile_map_place
    jsr.w MenuFaceShow
    jsr.w MenuDrawElement
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:A273 MenuDrawElement
; WHAT IT DOES: Draws the small picture beside a character's face, which seems to stand for his kind of
; magic.
; HOW: A byte for each character says which; two tables give the first tile and the colours. The picture is
; twelve tiles in the American version, two rows of six, and four in the Japanese, two by two.
; WAITS: no.
; Entry: his record copied. Exit: nothing.
    %at($C2A273, $C2A264)
MenuDrawElement:
    php
    sep #$30
    inc.w palettes_changed
    ldx.w member_copy
    lda.l member_elements,x
    tax
    rep #$30
    lda.l element_tiles,x
    sta.w layer_1_map+236
    inc a
    sta.w layer_1_map+238
    inc a
if !JP == 0
    sta.w layer_1_map+240
else
    sta.w layer_1_map+300
endif
    inc a
if !JP == 0
    sta.w layer_1_map+242
else
    sta.w layer_1_map+302
endif
if !JP == 0
    inc a
    sta.w layer_1_map+244
    inc a
    sta.w layer_1_map+246
    inc a
    sta.w layer_1_map+300
    inc a
    sta.w layer_1_map+302
    inc a
    sta.w layer_1_map+304
    inc a
    sta.w layer_1_map+306
    inc a
    sta.w layer_1_map+308
    inc a
    sta.w layer_1_map+310
endif
    lda.l element_colours,x
    tax
    ldy.w #ver($9540,$94D0)
    lda.w #ver($001F,$000F)
    mvn $7E,$FF
    plp
    rts
