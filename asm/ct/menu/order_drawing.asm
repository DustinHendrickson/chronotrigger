; Drawing the party's order: the panels and figures of the active and the reserve members, and which of
; them can be moved.

; @routine C2:C9E5 MenuOrderDraw
; WHAT IT DOES: Draws the party's order: when it is chosen in the menu's list, or for the screen of its
; own.
; HOW: One of two ways to lay it out, by $0D36. Then colours, the party's list, panels and figures; those
; who have to stay are drawn in darker colours.
; WAITS: two frames.
; Entry: nothing. Exit: nothing.
    %at($C2C9E5, $C2CAB7)
MenuOrderDraw:
    php
    sep #$20
    lda.b #$03
    sta.b menu_tasks+25
    tdc
    lda.w active_members_only
    and.b #$02
    tax
    jsr.w MenuFiguresClear
    php
    jsr.w (MenuOrderLayoutTable,x)
    plp
    rep #$30
    ldx.w #ver($CC64,$CAFE)
    ldy.w #$9540
    lda.w #$000F
    mvn $7E,$FF
    ldx.w #ver($CBB4,$CA4E)
    ldy.w #$94C0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9480
    ldy.w #$9500
    lda.w #$001F
    mvn $7E,$7E
    jsr.w MenuFigureColours
    ldy.w #$9500
    jsr.w MenuHalveColours
    jsr.w MenuOrderList
    jsr.w MenuTaskPause
    jsr.w MenuOrderDrawPanels
    jsr.w MenuTaskPause
    lda.w #$0002
    sta.w figure_tiles_limit
    jsr.w MenuFiguresTaskStart
    jsr.w MenuOrderMarkFixed
    jsr.w MenuBuildWindowShading
    sep #$20
    inc.w palettes_changed
    lda.b #$01
    sta.w line_table_marks
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC37,$FD16)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:CA67 MenuOrderDrawBoth
; WHAT IT DOES: Draws the windows for the active and the reserve members, with the line above that says
; what to do.
; HOW: The line is one of two, by $0D7C. In the US version it is written with the big letters and gets its
; place in the map here; in the Japanese version it is a window list. A figure slot of its own shows a
; picture beside it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CA67, $C2CB39)
MenuOrderDrawBoth:
    ldx.w #ver($BF05,$BD29)
    jsr.w MenuCommandsRun
    ldx.w #$2E00
    stx.b tile_map_place
if !JP == 0
    lda.b #$04
    ldx.w things_taken_away
else
    ldx.w #$BD5E
    lda.w things_taken_away
endif
if !JP == 0
    beq .L1
else
    beq .L2
endif
if !JP == 0
    lda.b #$05
.L1:
    sta.w text_number
    ldx.w #$5E00
else
    ldx.w #$BD65
endif
if !JP == 0
    stx.w help_line
    ldx.w #$CF3B
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
.L2:
    jsr.w MenuTextDrawPlain
else
.L2:
    jsr.w MenuCommandsRun
endif
    tdc
    ldx.w #$9600
    ldy.w #$9580
    lda.b #$17
    mvn $7E,$7E
    phd
    pea.w $19C0
    pld
    lda.b #$48
    sta.b casting_figure-192
    lda.b #$01
    sta.b casting_figure_kind-192
    ldx.w #$20CA
    stx.b casting_figure_place-192
    jsr.w MenuFigureLoad
    lda.b #$20
    sta.b casting_figure_colours-192
    pld
if !JP == 0
    rep #$30
    ldx.w #$334C
    ldy.w #$0008
    lda.w #$0100
    jsr.w MenuTextTilesPlaceIn
    ldx.w #$33CC
    ldy.w #$0008
    lda.w #$0121
    jsr.w MenuTextTilesPlaceIn
    ldx.w #$CAD9
    jsr.w MenuQueueTransfer
endif
    rts

; @routine C2:CAE0 MenuOrderDrawActive
; WHAT IT DOES: Draws the windows for the active members alone.
; HOW: A window list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CAE0, $C2CB79)
MenuOrderDrawActive:
    ldx.w #ver($BF48,$BD6C)
    jmp.w MenuCommandsRun

; @routine C2:CAE6 MenuOrderClose
; WHAT IT DOES: Takes the party's order away when the menu's list gets the cursor again.
; HOW: Only the portraits' task has to start afresh.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CAE6, $C2CB7F)
MenuOrderClose:
    php
    sep #$20
    lda.b #$01
    sta.w line_table_marks
    jsr.w MenuFiguresTaskStart
    plp
    rts

; @routine C2:CAF3 MenuOrderOpen
; WHAT IT DOES: Gives the cursor to the party's order.
; HOW: The choosing window, the figures' colours and the bar at the reserve members' list: with more than
; four its cursor gets a height by a division that goes on while the rest is set up. With the active
; members alone the cursor's column is another one.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2CAF3, $C2CB8C)
MenuOrderOpen:
    php
    sep #$20
    ldx.w #ver($BF7B,$BD9F)
    jsr.w MenuCommandsRun
    jsr.w MenuHideSprites
    lda.b #$01
    sta.w line_table_marks
    ldx.w #$01F0
    stx.w layer_3_scroll_down
    jsr.w MenuFigureColours
    jsr.w MenuOrderMarkFixed
    inc.w palettes_changed
    lda.w active_members_only
    beq .L1
    lda.b #$38
    sta.w cursor_place_column
    sta.w second_place_column
    sta.w third_place_column
    ldx.w #$BF40
    stx.w window_registers+3
.L1:
    rep #$30
    lda.w #$A400
    sta.l WRDIVL
    sep #$21
    lda.w setting_shown_or_movable_reserve
    sbc.b #$04
    sta.w scroll_bar_end
    dec a
    bmi .L2
    lda.w scroll_bar_end
    asl a
    sta.b menu_work
    asl a
    adc.b menu_work
    sta.w scroll_bar_end
    sta.l WRDIVB
    lda.b order_list_scroll
    asl a
    sta.b menu_work
    asl a
    adc.b menu_work
    sta.w scroll_bar_position
    jsr.w MenuStartScrollBar
    rep #$30
    lda.w #$12EC
    sta.w scroll_bar_column
    lda.l RDDIVL
    sta.w scroll_bar_step_fraction
.L2:
    rep #$30
    ldy.w #$9500
    jsr.w MenuHalveColours
    jsr.w MenuOrderMove
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC37,$FD16)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:CC4F MenuOrderMarkFixed
; WHAT IT DOES: Draws the active members who have to stay, and places with nobody, in darker colours.
; HOW: The panel's lines get another palette in the map of the text and in that of the windows, and the
; figure's colours are halved.
; WAITS: no.
; Entry: the places at $0F02. Exit: nothing.
    %at($C2CC4F, $C2CCE8)
MenuOrderMarkFixed:
    php
    sep #$20
    ldx.w #$2E84
    ldy.w #$100E
    lda.w active_members_only
    beq .L1
    ldx.w #$2E90
    ldy.w #$1010
    lda.b #$38
    sta.w cursor_place_column
    sta.w second_place_column
    sta.w third_place_column
.L1:
    stx.b menu_work+4
    sty.b menu_work+2
    rep #$30
    stz.b menu_work
.L2:
    ldx.b menu_work
    lda.w order_screen_places,x
    and.w #$00C0
    beq .L3
    txa
    jsr.w MenuOrderDarken
    ldx.b menu_work+4
    stx.b tile_map_place
    ldx.w #$0006
    lda.b menu_work+2
    jsr.w MenuTextRowsColour
    lda.b menu_work+4
    clc
    adc.w #$1000
    sta.b tile_map_place
    ldx.w #$0006
    lda.b menu_work+2
    jsr.w MenuTextRowsColour
.L3:
    lda.b menu_work+4
    clc
    adc.w #$0180
    sta.b menu_work+4
    inc.b menu_work
    lda.b menu_work
    cmp.w #$0003
    bcc .L2
    plp
    rts

; @routine C2:CCB3 MenuOrderDarken
; WHAT IT DOES: Halves the colours of a member's figure.
; HOW: Fifteen colours, each part of a colour halved at once.
; WAITS: no.
; Entry: A is the member's place in the party. Exit: nothing.
    %at($C2CCB3, $C2CD4C)
MenuOrderDarken:
    php
    sep #$30
    and.b #$BF
    bmi .L2
    tax
    rep #$30
    lda.w marching_order_word,x
    and.w #$FF00
    lsr a
    lsr a
    lsr a
    tay
    ldx.w #$000F
.L1:
    lda.w menu_colours+290,y
    lsr a
    and.w #$3DEF
    sta.w menu_colours+290,y
    iny
    iny
    dex
    bne .L1
.L2:
    plp
    rts

; @routine C2:CCDB MenuOrderDrawPanels
; WHAT IT DOES: Draws the panels of up to four reserve members, from the first row shown on, then those of
; the active members.
; HOW: Both use one routine and a table of places; $22 is the place in it, $24 counts.
; WAITS: no.
; Entry: the places at $0F02 and $0F05. Exit: nothing.
    %at($C2CCDB, $C2CD74)
MenuOrderDrawPanels:
    php
    rep #$30
    lda.w #$0006
    sta.b menu_work_22
    stz.b glide_second_shift
    sep #$30
    lda.b party_count
    clc
    adc.b order_list_scroll
    sta.b member_row
.L1:
    ldx.b glide_second_shift
    lda.w order_screen_places+3,x
    and.b #$C0
    bne .L2
    jsr.w MenuOrderDrawPanel
    inc.b menu_work_22
    inc.b menu_work_22
    inc.b glide_second_shift
    lda.b menu_work_22
    cmp.b #$0E
    bcc .L1
.L2:
    lda.w active_members_only
    beq .L3
    lda.b #$12
.L3:
    sta.b menu_work_22
    stz.b member_row
    stz.b glide_second_shift
.L4:
    ldx.b glide_second_shift
    lda.w order_screen_places,x
    bmi .L5
    jsr.w MenuOrderDrawPanel
.L5:
    inc.b menu_work_22
    inc.b menu_work_22
    inc.b glide_second_shift
    lda.b glide_second_shift
    cmp.b #$03
    bcc .L4
    plp
    rts

; @routine C2:CD2B MenuOrderList
; WHAT IT DOES: Makes the list of the places in the party: who can be moved, who has to stay, and where
; nobody is.
; HOW: Of the active members those have to stay whose bit is set in the game's flags. The reserve members
; follow without gaps; they can always be moved. With the active ones alone the reserve members are left
; out. Behind the test for that stands an instruction that marks them all as having to stay, but nothing
; leads there.
; WAITS: no.
; Entry: nothing. Exit: the list at $0F02, how many can be moved at $0F0B (active) and $0F0C (reserve).
    %at($C2CD2B, $C2CDC4)
MenuOrderList:
    php
    rep #$30
    lda.w #$8080
    sta.w order_screen_places
    ldx.w #$0F02
    ldy.w #$0F04
    lda.w #$0006
    mvn $7E,$7E
    stz.w setting_shown_or_movable_active
    sep #$30
    stz.b menu_work
    ldx.b #$00
    txy
.L1:
    ldx.b menu_work
    lda.w party_members,x
    bmi .L3
    inc.w setting_shown_or_movable_active
    tax
    lda.l members_who_stay
    and.l bit_masks_high_first,x
    beq .L2
    dec.w setting_shown_or_movable_active
    lda.b #$40
.L2:
    ora.b menu_work
    sta.w order_screen_places,y
    iny
.L3:
    inc.b menu_work
    lda.b menu_work
    cmp.b #$03
    bcc .L1
    lda.w active_members_only
    bne .L7
    beq .L4
    lda.b #$40
.L4:
    sta.b menu_work
    ldx.b #$03
    ldy.b #$00
.L5:
    lda.w party_members,x
    bmi .L6
    txa
    ora.b menu_work
    sta.w order_screen_places+3,y
    iny
.L6:
    inx
    cpx.b #$09
    bcc .L5
    bit.b menu_work
    bvs .L7
    sty.w setting_shown_or_movable_reserve
.L7:
    plp
    rts

; @routine C2:CD9B MenuOrderDrawPanel
; WHAT IT DOES: Draws one member's panel and gives the member's figure its place.
; HOW: Two tables have the panel's place in the map and the figure's on the screen.
; WAITS: no.
; Entry: only the high byte of A means anything and is handed on; the member at $71, the place in the
; tables at $22. Exit: only the high byte of A means anything; $71 is the next member.
    %at($C2CD9B, $C2CE34)
MenuOrderDrawPanel:
    php
    rep #$30
    jsr.w MenuCopyChosenMember
    ora.b menu_zero
    bne .L1
    ldx.b menu_work_22
    lda.l order_panel_places,x
    sta.b tile_map_place
    jsr.w MenuDrawMemberWindow
    lda.w member_copy
    jsr.w MenuFigureSlot
    ldx.b menu_work_22
    lda.l order_figure_places,x
    sta.w figure_place,y
    sep #$20
    lda.w member_copy
    sta.w figure_slot_character,y
.L1:
    inc.b member_row
    plp
    rts

; @routine C2:CDE3 MenuOrderPlaceFigures
; WHAT IT DOES: Puts the figures of all members shown at their places again, after an exchange or a scroll.
; HOW: All slots are emptied, then the active members come first and four reserve members from the first
; row on.
; WAITS: no.
; Entry: the list at $0F02. Exit: nothing.
    %at($C2CDE3, $C2CE7C)
MenuOrderPlaceFigures:
    php
    rep #$30
    lda.w active_members_only
    and.w #$00FF
    beq .L1
    lda.w #$0012
.L1:
    sta.b menu_work+2
    stz.b menu_work
    sep #$20
    jsr.w MenuOrderClearFigures
.L2:
    jsr.w MenuOrderPlaceFigure
    ora.b #$00
    bne .L3
    inc.b menu_work+2
    inc.b menu_work+2
.L3:
    lda.b menu_work
    cmp.b #$03
    bcc .L2
    lda.w active_members_only
    bne .L5
    lda.b #$06
    sta.b menu_work+2
    lda.b order_list_scroll
    clc
    adc.b #$03
    sta.b menu_work
.L4:
    jsr.w MenuOrderPlaceFigure
    inc.b menu_work+2
    inc.b menu_work+2
    lda.b menu_work+2
    cmp.b #$0E
    bcc .L4
.L5:
    plp
    rts

; @routine C2:CE2A MenuOrderClearFigures
; WHAT IT DOES: Empties the seven figure slots of the characters.
; HOW: From the last to the first; $FF is no character.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CE2A, $C2CEC3)
MenuOrderClearFigures:
    php
    phd
    pea.w $1980
    pld
.L1:
    sep #$30
    lda.b #$FF
    sta.b last_order_figure-128
    stz.b last_order_figure_pose-128
    stz.b last_order_figure_hidden-128
    rep #$21
    tdc
    sbc.w #$003F
    tcd
    cmp.w #$1800
    bcs .L1
    pld
    plp
    rts

; @routine C2:CE49 MenuOrderPlaceFigure
; WHAT IT DOES: Puts the figure of one place in the party on the screen.
; HOW: A place with nobody is passed over.
; WAITS: no.
; Entry: the place at $00, the entry in the table of places at $02. Exit: A is 0 if there was a member; the
; next place at $00.
    %at($C2CE49, $C2CEE2)
MenuOrderPlaceFigure:
    php
    tdc
    ldx.b menu_work
    lda.w order_screen_places,x
    bmi .L1
    and.b #$BF
    tay
    lda.w party_members,y
    jsr.w MenuFigureSlot
    sta.w figure_slot_character,y
    ldx.b menu_work+2
    rep #$30
    lda.l order_figure_places,x
    sta.w figure_place,y
    tdc
.L1:
    inc.b menu_work
    plp
    rts

; The jump table of MenuOrderDraw.
    %at($C2CA63, $C2CB35)
MenuOrderLayoutTable:
    dw lo16(MenuOrderDrawBoth)
    dw lo16(MenuOrderDrawActive)
