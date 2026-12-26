; The tech screen's left side: the party members with their magic points, scrolling through them, and
; the panels that show who takes part in a tech.

; @routine C2:B568 MenuTechScrollMembers
; WHAT IT DOES: Scrolls the tech screen's party members by one when the cursor leaves the three that are
; shown.
; HOW: Up: the first shown goes back by one, unless it is the first of all. Down: on by one, as long as
; three more are left. Then sets what the moving needs: the row the new member's panel comes in, where the
; old ones are copied from, the step in pixels and the tiles of the bottom line.
; WAITS: for the frames of the scrolling.
; Entry: the direction pressed at $5A. Exit: nothing.
    %at($C2B568, $C2B575)
MenuTechScrollMembers:
    lda.b pressed_directions
    and.b #$04
    bne .L2
    lda.w tech_member_scroll
    dec a
    bmi .L1
    sta.w tech_member_scroll
    php
    rep #$30
    lda.w #$0003
    sta.b menu_work_22
    lda.w #ver($2605,$2606)
    sta.b menu_work_26
    lda.w #ver($364A,$364C)
    sta.b tile_map_place
    lda.w #$FFFC
    sta.w slide_step
    lda.w #$211F
    sta.b glide_second_shift
    jsr.w MenuTechMembersMove
    plp
.L1:
    rts
.L2:
    lda.w tech_member_scroll
    clc
    adc.b #$03
    cmp.b members_shown_count
    bcs .L3
    inc.w tech_member_scroll
    php
    rep #$30
    lda.w #$0004
    sta.b menu_work_22
    lda.w #ver($2005,$2006)
    sta.b menu_work_26
    lda.w #ver($3ACA,$3ACC)
    sta.b tile_map_place
    lda.w #$0004
    sta.w slide_step
    lda.w #$20EF
    sta.b glide_second_shift
    jsr.w MenuTechMembersMove
    plp
.L3:
    rts

; @routine C2:B5C8 MenuTechMembersMove
; WHAT IT DOES: The movement when the tech screen's members scroll: the new one's panel slides in, four
; pixels a frame for twelve frames.
; HOW: The new member's panel is drawn outside the visible part and the map's panels are copied together.
; Each frame moves the portraits and the text, the list's bar goes on by one, and the bottom line's tiles
; change so that the edge moves with it. At the end the panels are copied to their places and the figures
; of the three shown are started again.
; WAITS: one frame between the steps.
; Entry: A's high byte is only handed on; the step at $0D22, the tiles at $24, the panels at $26 and $61.
; Exit: nothing.
    %at($C2B5C8, $C2B5D5)
MenuTechMembersMove:
    sep #$20
    lda.b #$6B
    sta.w line_table_marks
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    rep #$30
    lda.w member_copy
    jsr.w MenuTechPlaceFigure
    stz.w menu_work_block
    jsr.w MenuTechDrawMember
    lda.w #$2E00
    sta.b tile_map_place
    lda.w #ver($0205,$0206)
    sta.b window_command
    lda.b menu_work_26
    sta.b window_command+2
    lda.w #ver($120A,$1209)
    sta.b window_command+4
    jsr.w MenuCommandCopy
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    stz.w slide_distance
    lda.w #$000C
    sta.w slide_frames
.L1:
    lda.w figures_offset_y
    sec
    sbc.w slide_step
    sta.w figures_offset_y
    lda.w slide_distance
    clc
    adc.w slide_step
    sta.w slide_distance
    lda.b glide_second_shift
    clc
    adc.w slide_step
    sta.b glide_second_shift
    bcs .L2
    inc.w scroll_bar_position
    inc.w scroll_bar_position
.L2:
    dec.w scroll_bar_position
    ldx.b menu_zero
.L3:
    lda.b glide_second_shift
    sta.w column_shifts_down+2,x
    sta.w column_shifts_rest+2,x
    inx
    inx
    cpx.w #$0018
    bcc .L3
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    dec.w slide_frames
    beq .L4
    jsr.w MenuTaskPause
    bra .L1
.L4:
    lda.b menu_work_26
    eor.w #$0600
    sta.b window_command
    jsr.w MenuCommandCopy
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
    ldx.w #ver($FC3E,$FD1D)
    jsr.w MenuQueueTransfer
    stz.w figures_offset_y
    jsr.w MenuCharactersHide
    sep #$20
    lda.b #$02
    sta.b menu_work_22
    clc
    adc.w tech_member_scroll
    sta.b member_row
.L5:
    jsr.w MenuCopyChosenMember
    lda.w member_copy
    jsr.w MenuTechPlaceFigure
    dec.b member_row
    dec.b menu_work_22
    bpl .L5
    lda.b #$6D
    sta.w line_table_marks
    dec.w repeat_afresh
    rts

; @routine C2:BA2F MenuTechDrawMember
; WHAT IT DOES: Draws the panel of the member being looked at: name, vitals and magic points.
; HOW: The hit points get the colour of low ones where that is due; the magic points change theirs too when
; there are fewer than the tech costs. The panel itself is a window list.
; WAITS: no.
; Entry: the member's record in the work copy, the cost at $9890, the place at $61. Exit: nothing.
    %at($C2BA2F, $C2BA3C)
MenuTechDrawMember:
    php
    sep #$20
    jsr.w MenuNameAndColour
    stz.w hit_points_palette+1
    lda.w member_copy+7
    cmp.w menu_work_block
    bcs .L1
    lda.b #$04
    sta.w hit_points_palette+1
.L1:
    stz.b letter_attributes
    ldx.w #ver($C01F,$BE43)
    jsr.w MenuCommandsRun
    plp
    rts

; @routine C2:BA4F MenuTechDrawMembers
; WHAT IT DOES: Draws the up to three panels of party members on the tech screen and sets up the bar beside
; them.
; HOW: Starts at the first one shown. Panels without a member get dashes; how many of these are drawn is
; the number of members shown, not of those missing: one member leaves the last panel as it was, and two
; write one panel below the third. The bar's sizes come from the hardware's divider and multiplier.
; WAITS: no.
; Entry: the first member shown at $041A, the number of members at $85. Exit: nothing.
    %at($C2BA4F, $C2BA5C)
MenuTechDrawMembers:
    php
    sep #$20
    jsr.w MenuCharactersHide
    lda.b #$FF
    sta.w casting_figure_hidden
    lda.b #$03
    cmp.b members_shown_count
    bcc .L1
    lda.b members_shown_count
    bcs .L1
.L1:
    sta.b glide_second_shift
    stz.b glide_second_shift+1
    lda.w tech_member_scroll
    sta.b member_row
    rep #$30
    stz.b menu_work_22
    stz.b text_tile
    lda.w #ver($2ECA,$2ECC)
    sta.b tile_map_place
.L2:
    jsr.w MenuCopyChosenMember
    ora.b menu_zero
    bne .L3
    lda.w member_copy
    jsr.w MenuTechPlaceFigure
    stz.w menu_work_block
    jsr.w MenuTechDrawMember
    lda.b tile_map_place
    clc
    adc.w #$0180
    sta.b tile_map_place
    inc.b member_row
    inc.b menu_work_22
    lda.b menu_work_22
    cmp.b glide_second_shift
    bcc .L2
.L3:
    lda.w #$0003
    sec
    sbc.b glide_second_shift
    beq .L5
.L4:
    ldx.w #ver($C030,$BE54)
    jsr.w MenuCommandsRun
    lda.b tile_map_place
    clc
    adc.w #$0180
    sta.b tile_map_place
    dec.b glide_second_shift
    bne .L4
.L5:
    lda.w #$09AA
    sta.l WRDIVL
    sep #$20
    lda.b #$03
    sta.b menu_work
    lda.b #$0B
if !JP == 0
    sta.w list_first_cursor
else
    sta.w list_first_cursor_jp
endif
    ldy.b members_shown_count
    jsr.w MenuListSize
    lda.b #$0C
    sta.l WRMPYA
    lda.w tech_member_scroll
    sta.l WRMPYB
    ldx.w #$1278
    stx.w scroll_bar_column
    nop
    lda.l RDMPYL
    sta.w scroll_bar_position
    lda.w scroll_bar_end
    sta.l WRMPYB
    xba
    xba
    nop
    lda.l RDMPYL
    sta.w scroll_bar_end
    plp
    rts

; @routine C2:BAFC MenuTechPlaceFigure
; WHAT IT DOES: Puts a member's little figure beside a panel of the tech screen.
; HOW: The figure's slot is the one of the character; the row's height comes from a table.
; WAITS: no.
; Entry: A is the character; the row at $22. Exit: only the high byte of A means anything: that of the
; slot.
    %at($C2BAFC, $C2BB09)
MenuTechPlaceFigure:
    php
    sep #$20
    jsr.w MenuFigureSlot
    sta.w figure_slot_character,y
    lda.b #$00
    sta.w figure_hidden,y
if !JP == 0
    lda.b #$1C
else
    lda.b #$24
endif
    sta.w figure_place+1,y
    ldx.b menu_work_22
    lda.l tech_figure_lines,x
    sta.w figure_place,y
    plp
    rts

; @routine C2:BB1F MenuTechShowPartners
; WHAT IT DOES: On the tech screen's list: shows what the tech under the cursor costs its user, and the
; others who take part in it.
; HOW: Finds who takes part, draws the cost, in the colours of what runs low if the magic points do not
; reach, and goes on with the panels from the second on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BB1F, $C2BB2C)
MenuTechShowPartners:
    php
    jsr.w MenuTechFindPartners
    jsr.w MenuTechCost
    txa
    sta.w tech_partner_techs
    stz.b letter_attributes
    lda.w member_copy+7
    cmp.w menu_work_block
    bcs .L1
    lda.b #$04
    sta.b letter_attributes
.L1:
    rep #$30
    ldx.w #$2F9A
    ldy.w #$9890
    lda.w #$7E19
    jsr.w MenuNumberWrite
    lda.w #$0001
    sta.b member_row
    ldx.w #ver($304A,$304C)
    bra MenuTechPartnerPanels

; @routine C2:BB50 MenuTechListBar
; WHAT IT DOES: When a member is chosen on the tech screen: sets up the bar beside the list of techs and
; shows who takes part in the one under the cursor.
; HOW: Eight techs are shown at a time; the bar works in quarters of a row. Then all three panels.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BB50, $C2BB5D)
MenuTechListBar:
    php
    lda.b #$00
    sta.l WRDIVL
    lda.b #$15
    sta.l WRDIVH
    lda.w tech_list_scroll
    jsr.w MenuTimesFour
    sta.w scroll_bar_position
if !JP == 0
    stz.w list_first_cursor
else
    stz.w list_first_cursor_jp
endif
    lda.b #$08
    sta.b menu_work
    ldy.w techs_listed
    jsr.w MenuListSize
    lda.w scroll_bar_end
    jsr.w MenuTimesFour
    sta.w scroll_bar_end
    rep #$30
    lda.w #$32E8
    sta.w scroll_bar_column
    jsr.w MenuTechFindPartners
    stz.b member_row
    ldx.w #ver($2ECA,$2ECC)

; @routine C2:BB8C MenuTechPartnerPanels
; WHAT IT DOES: Draws the panels of those who take part in a tech.
; HOW: The three character numbers start at $16; dashes where there is none. For each one the tech's number
; is kept at $0F6F and the cost drawn with the member's vitals.
; WAITS: no.
; Entry: X is where the first panel goes; the first one's number at $71. Exit: nothing.
    %at($C2BB8C, $C2BB99)
MenuTechPartnerPanels:
    stx.b tile_map_place
    lda.b menu_work_pointer+1
    sta.w tech_partners
    stz.b text_tile
.L1:
    sep #$20
    ldx.b member_row
    stx.b menu_work_22
    lda.b menu_work_pointer,x
    bpl .L2
    ldx.w #ver($C030,$BE54)
    jsr.w MenuCommandsRun
    bra .L3
.L2:
    jsr.w MenuCopyMember
    lda.w member_copy
    jsr.w MenuTechPlaceFigure
    jsr.w MenuTechCost
    txa
    ldx.b member_row
    sta.w tech_partner_techs,x
    jsr.w MenuTechDrawMember
.L3:
    rep #$21
    lda.b tile_map_place
    adc.w #$0180
    sta.b tile_map_place
    inc.b member_row
    lda.b member_row
    cmp.w #$0003
    bcc .L1
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:BBD6 MenuTechFindPartners
; WHAT IT DOES: Finds which characters take part in the tech under the cursor.
; HOW: The tech's group has a byte with a bit for each character. The bit of the member who is looked at is
; taken out, that one is first, and the others follow in the order of their numbers.
; WAITS: no.
; Entry: the cursor's row at $0F48, the first row shown at $0F4A. Exit: the numbers at $16 to $18, $FF
; where there is none; the tech at $0F4C.
    %at($C2BBD6, $C2BBE3)
MenuTechFindPartners:
    php
    ldx.w #$FFFF
    stx.b menu_work_pointer+1
    sep #$30
    jsr.w MenuCharactersHide
    lda.w tech_first_cursor
    clc
    adc.w tech_list_scroll
    tax
    lda.w screen_work,x
    sta.w tech_chosen
    lda.w tech_list_groups,x
    tax
    lda.l tech_group_members,x
    sta.b menu_work
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    tax
    lda.w member_list,x
    sta.b menu_work_pointer
    tax
    lda.l bit_masks_high_first,x
    trb.b menu_work
    stz.b menu_work+1
    ldx.b #$00
.L1:
    asl.b menu_work
    bcc .L2
    lda.b menu_work+1
    sta.b menu_work_pointer+1,x
    inx
.L2:
    inc.b menu_work+1
    lda.b menu_work
    bne .L1
    plp
    rts
