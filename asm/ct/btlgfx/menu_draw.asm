; Drawing what the battle menu shows: the panel with the command windows, or the tech window with
; the costs of the tech the hand is at.

; @routine C1:0C2D BattleGfxDrawMenu
; WHAT IT DOES: Draws what the battle menu shows at its present level.
; HOW: At the level of commands the whole panel is drawn when the active window has changed;
; otherwise only its numbers, and the hand if asked for. At the level of techs the visible part of
; the list is copied out of its buffer, "MP" and two strokes are put at the right, then each
; member's magic points and, beside them, what the tech at the hand would cost him. The tech's
; seven bytes are kept for when it is picked. The hand is drawn unless a target is being picked,
; and the tech's explanation if the help line is on. The items' level draws nothing here. In the
; end the transfer to video memory is asked for.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A and the carry as the last thing done leaves
; them.
    %at($C10C2D, $C10B84)
BattleGfxDrawMenu:
    lda.w active_menu_member
    jsl BattleGfxFindFighter
    lda.w open_window_kind
    bne .L1
    jmp.w .L3
.L1:
    cmp.b #$01
    bne .L2
    jsr.w BattleGfxCheckTechs
if !JP == 0
    jmp.w .L7
else
    jmp.w .J1
endif
.L2:
    jmp.w BattleGfxTechDone
.L3:
    lda.w open_window_kind
    bne .L2
    lda.w active_window
    cmp.w drawn_window
    beq .L4
    sta.w drawn_window
    jsr.w BattleGfxClearWindowLayer
    jsr.w BattleGfxDrawPanel
    bra .L5
.L4:
    jsr.w BattleGfxRefreshPanel
    lda.w command_hand_redraw
    beq .L5
    lda.w active_window
    bmi .L5
    jsr.w BattleGfxPlaceCommandHand
.L5:
    lda.w active_menu_member
    bpl .L6
    jsr.w BattleGfxClearWindowLayer
.L6:
    jsl BattleGfxAskPanelMap
    inc.w panel_map_changed
    jmp.w BattleGfxTechDone
if !JP
.J1:
    lda.w active_menu_member
    tax
    lda.w tech_list_tops,x
    rep #$20
else
.L7:
    jsr.w BattleGfxBuildTechList
endif
if !JP
.L7:
    jsr.w BattleGfxTimes128
    tax
endif
    tdc
    tay
if !JP == 0
    tax
else
    sep #$20
endif
.L8:
    lda.w list_window_map,x
    sta.w shown_list_map,y
    inx
    inx
    iny
    iny
    cpy.w #$0180
    bne .L8
    tdc
    tax
    tay
    stx.b gfx_work_1
.L9:
    stz.b gfx_work_1+1
.L10:
    lda.l tech_window_side,x
    sta.w shown_list_map+42,y
    inx
    iny
    iny
    inc.b gfx_work_1+1
    lda.b gfx_work_1+1
    cmp.b #$09
    bne .L10
    rep #$21
    tya
    adc.w #$002E
    tay
    tdc
    sep #$20
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$06
    bne .L9
    lda.w fighter_present
    beq .L11
    rep #$20
    lda.w fighter_mp
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+2
    sta.w shown_list_map+112
    lda.w printed_digits+3
    sta.w shown_list_map+114
    lda.b #$FF
    sta.w shown_list_map+122
    sta.w shown_list_map+124
    bra .L12
.L11:
    lda.b #$FF
    sta.w shown_list_map+118
.L12:
    lda.w fighter_present+1
    beq .L13
    rep #$20
    lda.w second_member_mp
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+2
    sta.w shown_list_map+240
    lda.w printed_digits+3
    sta.w shown_list_map+242
    lda.b #$FF
    sta.w shown_list_map+250
    sta.w shown_list_map+252
    bra .L14
.L13:
    lda.b #$FF
    sta.w shown_list_map+246
.L14:
    lda.w fighter_present+2
    beq .L15
    rep #$20
    lda.w third_member_mp
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+2
    sta.w shown_list_map+368
    lda.w printed_digits+3
    sta.w shown_list_map+370
    lda.b #$FF
    sta.w shown_list_map+378
    sta.w shown_list_map+380
    bra .L16
.L15:
    lda.b #$FF
    sta.w shown_list_map+374
.L16:
    lda.w active_menu_member
    tax
    lda.l tech_list_starts,x
    sta.b byte_product
    clc
    lda.w tech_list_tops,x
if !JP
    asl a
endif
    adc.w tech_window_hands,x
    clc
    adc.b byte_product
    tax
    lda.w tech_list_places,x
    cmp.b #$FF
    bne .L17
    sta.w shown_list_map+250
    sta.w shown_list_map+252
    sta.w tech_at_hand
    sta.w tech_at_hand+1
    sta.w tech_at_hand+2
    sta.w tech_at_hand+3
    sta.w partner_target_mark
    sta.w tech_at_hand+5
    sta.w tech_at_hand+6
    jmp.w .L23
.L17:
    sta.b gfx_work_1
    lda.w active_menu_member
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b byte_product
    lda.l tech_record_starts+1,x
    sta.b byte_product+1
    lda.b gfx_work_1
    tax
    lda.l tech_record_offsets,x
    sta.b gfx_work_1
    clc
    lda.b byte_product
    adc.b gfx_work_1
    sta.b byte_product
    lda.b byte_product+1
    adc.b #$00
    sta.b byte_product+1
    ldx.b byte_product
    lda.w battle_tech_records,x
    sta.w tech_at_hand
    lda.w battle_tech_records+1,x
    sta.w tech_at_hand+1
    lda.w battle_tech_records+2,x
    sta.w tech_at_hand+2
    lda.w battle_tech_records+3,x
    sta.w tech_at_hand+3
    lda.w battle_tech_records+4,x
    sta.w partner_target_mark
    lda.w battle_tech_records+5,x
    sta.w tech_at_hand+5
    lda.w battle_tech_records+6,x
    sta.w tech_at_hand+6
    lda.w tech_at_hand+3
    bmi .L19
    rep #$20
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    lda.w printed_digits+2
    cmp.b #$73
    bne .L18
    lda.b #$FF
    sta.w shown_list_map+124
    lda.w printed_digits+3
    sta.w shown_list_map+122
    bra .L19
.L18:
    sta.w shown_list_map+122
    lda.w printed_digits+3
    sta.w shown_list_map+124
.L19:
    lda.w tech_at_hand+5
    bmi .L21
    rep #$20
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    lda.w printed_digits+2
    cmp.b #$73
    bne .L20
    lda.b #$FF
    sta.w shown_list_map+252
    lda.w printed_digits+3
    sta.w shown_list_map+250
    bra .L21
.L20:
    sta.w shown_list_map+250
    lda.w printed_digits+3
    sta.w shown_list_map+252
.L21:
    lda.w tech_at_hand+6
    bmi .L23
    rep #$20
    sta.w number_to_print
    jsr.w BattleGfxTwoDigits
    lda.w printed_digits+2
    cmp.b #$73
    bne .L22
    lda.b #$FF
    sta.w shown_list_map+380
    lda.w printed_digits+3
    sta.w shown_list_map+378
    bra .L23
.L22:
    sta.w shown_list_map+378
    lda.w printed_digits+3
    sta.w shown_list_map+380
.L23:
    lda.w active_menu_member
    tax
    lda.w tech_window_hands,x
    sta.b gfx_work_1
    jsr.w BattleGfxClearTechHand
    lda.w picking_target
    bne .L24
    lda.b gfx_work_1
    asl a
    tax
    rep #$20
    lda.l tech_hand_cells,x
    tay
    tdc
    sep #$20
    lda.b #$60
    sta.w shown_list_map,y
    lda.b #$61
    sta.w shown_list_map+2,y
    lda.b #$62
    sta.w shown_list_map+64,y
    lda.b #$63
    sta.w shown_list_map+66,y
.L24:
    lda.w help_window_setting
    bpl .L25
    lda.w tech_at_hand
    jsl BattleGfxTechHelpEntry
.L25:
    jsl BattleGfxAskSpareMap
    lda.w tech_frame_wanted
    beq .L27
    tdc
    tax
.L26:
    lda.l tech_window_frame,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne .L26
    inc.w panel_map_changed
    stz.w tech_frame_wanted
.L27:
    jmp.w BattleGfxTechDone
