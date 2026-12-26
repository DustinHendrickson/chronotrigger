; The tech screen itself: drawing and leaving it, the cursor on the list of techs, and the list's
; smooth scrolling.

; @routine C2:B6AE MenuTechMarkKind
; WHAT IT DOES: Marks which kind of tech the list shows: single, dual or triple.
; HOW: The line with the three gets the plain colours, then the chosen one its own.
; WAITS: no.
; Entry: the kind at $0418. Exit: nothing.
    %at($C2B6AE, $C2B6BB)
MenuTechMarkKind:
    php
    rep #$30
    lda.w #$2EE4
    sta.b tile_map_place
    lda.w #$150A
    jsr.w MenuTextLineAttributes
    lda.w tech_kind
    and.w #$00FF
    asl a
    sta.b menu_work
    asl a
    asl a
    adc.b tile_map_place
    sta.b tile_map_place
    lda.w #$1102
    jsr.w MenuTextLineAttributes
    plp
    rts

; @routine C2:B6D3 MenuTechListStep
; WHAT IT DOES: The tech screen while the cursor is on the list: pages, scrolls, and shows what the tech
; under the cursor costs, who takes part and what it does.
; HOW: The page buttons move the list by eight and draw it again. At the edge the list scrolls by a row.
; WAITS: for a frame after a page, and for the frames of the scrolling.
; Entry: A's high byte is only handed on; the pad read. Exit: nothing.
    %at($C2B6D3, $C2B6E0)
MenuTechListStep:
    php
    sep #$20
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    lda.w tech_list_scroll
if !JP == 0
    sta.w list_top
else
    sta.w list_top_jp
endif
    jsr.w MenuPageList
    cmp.b #$00
    beq .L1
    lda.w scroll_bar_position
    jsr.w MenuTimesFour
    sta.w scroll_bar_position
if !JP == 0
    lda.w list_top
else
    lda.w list_top_jp
endif
    sta.w tech_list_scroll
    sta.b menu_work
    stz.b menu_work+1
    jsr.w MenuTechListWrite
    jsr.w MenuTaskPause
    bra .L2
.L1:
    jsr.w MenuListEdge
    bpl .L2
    jsr.w MenuTechListScroll
.L2:
    lda.b menu_cursor
    sta.w tech_first_cursor
    cmp.b cursor_before
    beq .L3
    jsr.w MenuCursorSound
.L3:
    jsr.w MenuTechShowPartners
    jsr.w MenuTechExplain
    jsr.w MenuTechShowMark
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:B72F MenuTechListScroll
; WHAT IT DOES: Scrolls the list of techs by one row, smoothly.
; HOW: Nothing at the list's ends. The line table that moves the rows is put aside, the row that comes in
; is written below the list, and each frame moves the list and its bar; when the button is held the
; movement is left out. Then the map's rows are moved to where they belong and the table comes back.
; WAITS: for the frames of the movement.
; Entry: the direction at $5A, the cursor at $54. Exit: the first row at $0F4A.
    %at($C2B72F, $C2B73C)
MenuTechListScroll:
    lda.b menu_cursor
    bne .L1
    lda.w tech_list_scroll
    beq .L2
    bra .L3
.L1:
    lda.w tech_list_scroll
    cmp.b list_can_scroll
    bcc .L3
.L2:
    rts
.L3:
    ldx.w #$9303
    stx.w line_table_target
    ldx.w #$0022
    stx.w line_table_bytes
    lda.b #$09
    sta.w slide_rows
    jsr.w MenuListSlideStart
    lda.b pressed_directions
    bit.b #$04
    bne .L4
    dec.w tech_list_scroll
    bra .L5
.L4:
    inc.w tech_list_scroll
.L5:
    tdc
    lda.b menu_cursor
    clc
    adc.w tech_list_scroll
    tay
    lda.w screen_work,y
    sta.w tech_chosen
    ldx.w #$3424
    stx.b tile_map_place
    jsr.w MenuTechWriteRow
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuCursorSound
    lda.w repeat_afresh
    rep #$30
    bmi .L8
    stz.w slide_distance
.L6:
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    bmi .L7
    inc.w scroll_bar_position
    inc.w scroll_bar_position
.L7:
    dec.w scroll_bar_position
    dec.w slide_frames
    beq .L8
    jsr.w MenuListSlideStep
    bra .L6
.L8:
    jsr.w MenuTechListMoveRows
    stz.w slide_step
    sep #$20
    stz.w transfer_queue_bytes
    lda.w tech_list_scroll
    jsr.w MenuTimesFour
    sta.w scroll_bar_position
    ldx.w #$9710
    stx.w line_table_source
    lda.b #$80
    tsb.w line_table_marks
    rts

; @routine C2:B7CC MenuTechListMoveRows
; WHAT IT DOES: Moves the rows of the tech list in the map by one, after a scroll.
; HOW: The word read starts one byte before the step, so that its top bit is the step's sign. Down: sixteen
; lines go up by two, block by block. Up: fourteen lines go down from the last one, and the new row is
; copied to the top from below the list.
; WAITS: no.
; Entry: the step at $0D22. Exit: nothing.
    %at($C2B7CC, $C2B7D9)
MenuTechListMoveRows:
    lda.w fade_frames
    bmi .L1
    lda.w #$3064
    sta.b block_place
    lda.w #$2FE4
    sta.b second_block_place
    lda.w #$0010
    sta.b block_height
    lda.w #$0015
    sta.b block_width
    jsr.w MenuTileRowsCopy
    rts
.L1:
    lda.w #$3338
    sta.b menu_work
    lda.w #$33B8
    sta.b menu_work+2
    lda.w #$000E
    sta.b menu_work+4
.L2:
    ldx.b menu_work
    ldy.b menu_work+2
    lda.w #$0015
    mvp $7E,$7E
    lda.b menu_work
    sec
    sbc.w #$0040
    sta.b menu_work
    lda.b menu_work+2
    sec
    sbc.w #$0040
    sta.b menu_work+2
    dec.b menu_work+4
    bne .L2
    ldx.w #$33C0
    ldy.w #$2FC0
    lda.w #$007F
    mvn $7E,$7E
    rts

; @routine C2:B8DA MenuTechDraw
; WHAT IT DOES: Draws the tech screen when it is chosen in the menu's list.
; HOW: The windows from their list, the colours of the figures, the members' panels, the mark of the kind
; of tech and the screen's own colours. A remembered member who is not in the party any more becomes the
; first.
; WAITS: one frame.
; Entry: nothing. Exit: nothing.
    %at($C2B8DA, $C2B8E7)
MenuTechDraw:
    php
    sep #$20
    ldx.w #ver($BFA0,$BDC4)
    jsr.w MenuCommandsRun
    lda.w tech_member_cursor
    cmp.b party_count
    bcc .L1
    lda.b #$00
.L1:
    sta.w tech_member_cursor
    jsr.w MenuFigureColours
    jsr.w MenuTaskPause
    jsr.w MenuFiguresTaskStart
    jsr.w MenuTechDrawMembers
    jsr.w MenuTechMarkKind
    rep #$30
    ldx.w #ver($CBB4,$CA4E)
    ldy.w #$94C0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #ver($CBB4,$CA4E)
    ldy.w #$94C8
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$94E0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C70
    ldy.w #$94E8
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #ver($CE04,$CC5E)
    ldy.w #$9520
    lda.w #$000F
    mvn $7E,$FF
    ldx.w #ver($CDF4,$CC4E)
    ldy.w #$9500
    lda.w #$000F
    mvn $7E,$FF
    sep #$20
    lda.b #$01
    sta.w line_table_marks
    jsr.w MenuBuildWindowShading
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:B960 MenuTechClose
; WHAT IT DOES: Takes the tech screen away when the menu's list gets the cursor again.
; HOW: The portraits' task starts afresh and a window list draws what stays.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B960, $C2B96D)
MenuTechClose:
    php
    sep #$20
    lda.b #$01
    sta.w line_table_marks
    jsr.w MenuFiguresTaskStart
    ldx.w #ver($C037,$BE5B)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:B979 MenuTechOpen
; WHAT IT DOES: Gives the cursor to the tech screen: first a member is chosen.
; HOW: Draws the choosing window, forgets what was shown last so that all is drawn, notes the accessories
; that are worn, and empties the bottom line. Ends with the cursor's sprite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B979, $C2B986)
MenuTechOpen:
    php
    sep #$20
    ldx.w #ver($BFDA,$BDFE)
    jsr.w MenuCommandsRun
    lda.w tech_member_cursor
    clc
    adc.b #$0B
    sta.b menu_cursor
    inc.w palettes_changed
    lda.b #$FF
    sta.b place_and_member_before
    sta.w help_text_part
    lda.b #$6D
    sta.w line_table_marks
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    jsr.w MenuMarkWornAccessories
    tdc
    ldx.w #$2857
    ldy.w #$7F20
    lda.b #$04
    mvn $7E,$7E
    rep #$30
    lda.w #$21FF
    sta.w column_shifts_down+2
    ldx.w #$5D44
    ldy.w #$5D46
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #$5D44
    ldy.w #$5DC4
    lda.w #$0017
    mvn $7E,$7E
    jsr.w MenuStartScrollBar
    plp
    jmp.w MenuCursorShow
