; What the buttons do in the battle menu: choosing a command, a tech, an item and a target.

; @routine C1:1153 BattleGfxMenuButtons
; WHAT IT DOES: Does what the pressed buttons ask for in the battle menu.
; HOW: Items won meanwhile are put into the list first. Without an active window nothing more
; happens. While a target is being picked the buttons go there; otherwise the marker over the
; active member is drawn, and the level decides. Commands: left and right change the window, up
; and down the command, the first button picks it; while a certain option is on, another button
; attacks at once. Techs: the hand skips headings, and the list scrolls when it leaves the window.
; The Japanese version has two techs or items in a line, so left and right work by themselves
; there. Items: also a page up or down. The buttons are cleared when they have been used.
; WAITS: for the sound program, when a sound is played.
; Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
    %at($C11153, $C110DB)
BattleGfxMenuButtons:
    jsl BattleGfxHandItemBack
    lda.w active_menu_member
    bpl .L1
    jmp.w BattleGfxClearButtons
.L1:
    lda.w picking_target
    beq .L2
    jmp.w .L85
.L2:
    jsr.w BattleGfxMarkActiveMember
    lda.w open_window_kind
    beq .L4
    dec a
    bne .L3
    lda.w battle_mode_setting
    sta.w battle_waits
    jmp.w .L35
.L3:
    lda.w battle_mode_setting
    sta.w battle_waits
    jmp.w .L59
.L4:
    stz.w panel_held
    stz.w battle_waits
    lda.w tech_list_being_made
    bne .L10
if !JP
    stz.w tech_list_part
endif
    lda.w keep_command_cursor
    beq .L5
    lda.w active_menu_member
    tax
    lda.b battle_presses
    and.b #$40
    beq .L5
    inc.w quick_attack
    tdc
    sta.w command_hands,x
    jmp.w .L26
.L5:
    lda.b battle_presses+1
    and.b #$02
    beq .L6
    jmp.w .L12
.L6:
    lda.b battle_presses+1
    and.b #$08
    beq .L7
    jsr.w BattleGfxHandSound
    jmp.w .L22
.L7:
    lda.b battle_presses+1
    and.b #$04
    beq .L8
    jsr.w BattleGfxHandSound
    jmp.w .L24
.L8:
    lda.b battle_presses+1
    and.b #$01
    beq .L9
    jmp.w .L17
.L9:
    lda.b battle_presses
    and.b #$80
    beq .L11
    jsr.w BattleGfxHandSound
.L10:
    jmp.w .L26
.L11:
    jmp.w BattleGfxClearButtons
.L12:
    lda.w open_window_count
    dec a
    beq .L13
    jsr.w BattleGfxHandSound
.L13:
    dec.w active_window
    lda.w active_window
    bpl .L14
    lda.b #$02
    sta.w active_window
.L14:
    tax
    lda.w command_window_members,x
    bmi .L13
    tax
    lda.w active_menu_member
    tay
    lda.w keep_command_cursor
    bne .L15
    lda.w command_hands,y
    sta.w command_hands,x
    bra .L16
.L15:
    lda.w recalled_command_cursors,y
    sta.w command_hands,y
.L16:
    jmp.w BattleGfxClearButtons
.L17:
    lda.w open_window_count
    dec a
    beq .L18
    jsr.w BattleGfxHandSound
.L18:
    inc.w active_window
    lda.w active_window
    cmp.b #$03
    bne .L19
    stz.w active_window
    tdc
.L19:
    tax
    lda.w command_window_members,x
    bmi .L18
    tax
    lda.w active_menu_member
    tay
    lda.w keep_command_cursor
    bne .L20
    lda.w command_hands,y
    sta.w command_hands,x
    bra .L21
.L20:
    lda.w recalled_command_cursors,y
    sta.w command_hands,y
.L21:
    jmp.w BattleGfxClearButtons
.L22:
    lda.w active_menu_member
    tax
    dec.w command_hands,x
    bpl .L23
    lda.b #$02
    sta.w command_hands,x
.L23:
    inc.w command_hand_redraw
    jmp.w BattleGfxClearButtons
.L24:
    lda.w active_menu_member
    tax
    inc.w command_hands,x
    lda.w command_hands,x
    cmp.b #$03
    bne .L25
    stz.w command_hands,x
.L25:
    inc.w command_hand_redraw
    jmp.w BattleGfxClearButtons
.L26:
    lda.b #$FF
    sta.w framed_target
    lda.w active_menu_member
    jsl BattleGfxFindFighter
    lda.w active_menu_member
    tax
    lda.w command_hands,x
    bne .L27
    jmp.w .L29
.L27:
    dec a
    bne .L28
    jmp.w .L30
.L28:
    jmp.w .L32
.L29:
    lda.b #$FF
    jsl BattleGfxHelp11Entry
    inc.w command_hand_redraw
    inc.w command_hand_redraw
    lda.b #$07
    sta.w target_kind
    stz.w order_kind
    jsr.w BattleGfxFindTargets
    inc.w target_changed
    inc.w picking_target
    jmp.w BattleGfxClearButtons
.L30:
    lda.w no_escape
    and.b #$01
    bne .L31
    lda.b #$FF
    sta.w partner_target_mark
    stz.w panel_held
    stz.w techs_checked
    inc.w tech_list_being_made
    jsr.w BattleGfxBuildTechList
if !JP == 0
    jsr.w BattleGfxMarkTechLines
else
    inc.w tech_list_part
    lda.w tech_list_part
    cmp.b #$03
    bne .L31
endif
    stz.w tech_list_being_made
    lda.b #$01
    sta.w order_kind
    lda.b #$01
    sta.w open_window_kind
    stz.w tech_frame_step
    inc.w tech_frame_wanted
.L31:
    jmp.w BattleGfxClearButtons
.L32:
    lda.w no_escape
    bne .L34
    stz.w panel_held
    lda.b #$02
    sta.w order_kind
    lda.w item_list_top
    sta.b gfx_work_1
    jsr.w BattleGfxDrawItemList
    jsl BattleGfxAskCommandMap
    tdc
    tax
.L33:
    lda.l item_window_frame,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne .L33
    inc.w panel_map_changed
    lda.b #$02
    sta.w open_window_kind
.L34:
    jmp.w BattleGfxClearButtons
.L35:
    lda.w active_menu_member
    tax
    lda.w tech_list_tops,x
if !JP
    asl a
endif
    clc
    adc.w tech_window_hands,x
    tax
    stx.b gfx_work_1
    lda.b battle_presses
    and.b #$80
    beq .L36
    jsr.w BattleGfxHandSound
    jmp.w .L42
.L36:
    lda.b battle_presses
    and.b #$08
    beq .L37
    jsr.w BattleGfxHandSound
    jmp.w .L45
.L37:
    lda.b battle_presses+1
if !JP == 0
    bit.b #$08
    bne .L38
else
    and.b #$08
    beq .J1
    jsr.w BattleGfxHandSound
    jmp.w .L46
.J1:
    lda.b battle_presses+1
    and.b #$04
    beq .J2
    jsr.w BattleGfxHandSound
    jmp.w .J7
.J2:
    lda.b battle_presses+1
endif
    and.b #$02
    beq .L39
.L38:
    jsr.w BattleGfxHandSound
if !JP == 0
    jmp.w .L46
else
    jmp.w .J13
endif
.L39:
    lda.b battle_presses+1
if !JP == 0
    bit.b #$04
    bne .L40
endif
    and.b #$01
    beq .L41
.L40:
    jsr.w BattleGfxHandSound
    jmp.w .L53
.L41:
    jmp.w BattleGfxClearButtons
.L42:
    lda.w techs_checked
    beq .L44
    lda.w tech_at_hand+2
    bmi .L44
    lda.w tech_at_hand+1
    sta.w target_kind
    jsr.w BattleGfxFindTargets
    lda.w no_target_mark
    bpl .L43
    stz.w target_hand
    bra .L44
.L43:
    inc.w target_changed
    inc.w picking_target
.L44:
    jmp.w BattleGfxClearButtons
.L45:
    jsr.w BattleGfxClearWindowLayer
    stz.w open_window_kind
    lda.b #$FF
    sta.w drawn_window
    lda.w active_menu_member
    tax
    lda.w recalled_tech_rows,x
    sta.w tech_window_hands,x
    lda.w recalled_tech_scrolls,x
    sta.w tech_list_tops,x
    jmp.w BattleGfxClearButtons
.L46:
    stz.b gfx_work_2
    lda.w active_menu_member
    tay
.L47:
    inc.b gfx_work_2
    sec
    lda.b gfx_work_1
if !JP
    sbc.b #$02
    bcc .J6
    sta.b gfx_work_1
    tax
    lda.w tech_line_marks,x
    beq .L47
    lda.w tech_window_hands,y
    sta.b gfx_work_2+1
    tyx
.J3:
    sec
    lda.b gfx_work_2+1
    sbc.b #$02
    sta.b gfx_work_2+1
    dec.b gfx_work_2
    bne .J3
    lda.b gfx_work_2+1
    bpl .J5
    lda.w tech_list_tops,x
    beq .J6
    lda.b gfx_work_2+1
    sta.w tech_window_hands,x
.J4:
    dec.w tech_list_tops,x
    clc
    lda.w tech_window_hands,x
    adc.b #$02
.J5:
    sta.w tech_window_hands,x
    bmi .J4
.J6:
    jmp.w BattleGfxClearButtons
.J7:
    stz.b gfx_work_2
    lda.w active_menu_member
    tay
.J8:
    inc.b gfx_work_2
    clc
    lda.b gfx_work_1
    adc.b #$02
    cmp.w tech_list_lengths,y
    bcs .J12
    sta.b gfx_work_1
    tax
    lda.w tech_line_marks,x
    beq .J8
    lda.w tech_window_hands,y
    sta.b gfx_work_2+1
    tyx
.J9:
    clc
    lda.b gfx_work_2+1
    adc.b #$02
    sta.b gfx_work_2+1
    dec.b gfx_work_2
    bne .J9
    lda.b gfx_work_2+1
    cmp.b #$06
    bcc .J11
    lda.b gfx_work_2+1
    sta.w tech_window_hands,x
.J10:
    inc.w tech_list_tops,x
    sec
    lda.w tech_window_hands,x
    sbc.b #$02
.J11:
    sta.w tech_window_hands,x
    cmp.b #$06
    bcs .J10
.J12:
    jmp.w BattleGfxClearButtons
.J13:
    stz.b gfx_work_2
    lda.w active_menu_member
    tay
.J14:
    inc.b gfx_work_2
    sec
    lda.b gfx_work_1
endif
    sbc.b #$01
    bcc .L52
    sta.b gfx_work_1
    tax
    lda.w tech_line_marks,x
if !JP == 0
    beq .L47
else
    beq .J14
endif
    lda.w tech_window_hands,y
    sta.b gfx_work_2+1
    tyx
.L48:
    sec
    lda.b gfx_work_2+1
    sbc.b #$01
    sta.b gfx_work_2+1
    dec.b gfx_work_2
    bne .L48
    lda.b gfx_work_2+1
if !JP == 0
    bpl .L51
else
    bmi .L49
    sta.w tech_window_hands,x
    bra .L52
endif
.L49:
    lda.w tech_list_tops,x
    beq .L52
    lda.b gfx_work_2+1
    sta.w tech_window_hands,x
.L50:
    dec.w tech_list_tops,x
    clc
    lda.w tech_window_hands,x
if !JP == 0
    adc.b #$01
else
    adc.b #$02
endif
.L51:
    sta.w tech_window_hands,x
    bmi .L50
if !JP
    lda.b gfx_work_2+1
    and.b #$01
    sta.w tech_window_hands,x
endif
.L52:
    jmp.w BattleGfxClearButtons
.L53:
    stz.b gfx_work_2
    lda.w active_menu_member
    tay
.L54:
    inc.b gfx_work_2
    clc
    lda.b gfx_work_1
    adc.b #$01
    cmp.w tech_list_lengths,y
    bcs .L58
    sta.b gfx_work_1
    tax
    lda.w tech_line_marks,x
    beq .L54
    lda.w tech_window_hands,y
    sta.b gfx_work_2+1
    tyx
.L55:
    clc
    lda.b gfx_work_2+1
    adc.b #$01
    sta.b gfx_work_2+1
    dec.b gfx_work_2
    bne .L55
    lda.b gfx_work_2+1
if !JP == 0
    cmp.b #$03
else
    cmp.b #$06
endif
    bcc .L57
    lda.b gfx_work_2+1
    sta.w tech_window_hands,x
.L56:
    inc.w tech_list_tops,x
    sec
    lda.w tech_window_hands,x
if !JP == 0
    sbc.b #$01
else
    sbc.b #$02
endif
.L57:
    sta.w tech_window_hands,x
if !JP == 0
    cmp.b #$03
else
    cmp.b #$06
endif
    bcs .L56
.L58:
    jmp.w BattleGfxClearButtons
.L59:
    lda.b battle_presses
    and.b #$80
    beq .L60
    jsr.w BattleGfxHandSound
    jmp.w .L69
.L60:
    lda.b battle_presses
    and.b #$08
    beq .L61
    jsr.w BattleGfxHandSound
    jmp.w .L72
.L61:
    lda.b battle_presses+1
if !JP == 0
    bit.b #$08
    bne .L62
else
    and.b #$08
    beq .J15
    jsr.w BattleGfxHandSound
    jmp.w .L73
.J15:
    lda.b battle_presses+1
    and.b #$04
    beq .J16
    jsr.w BattleGfxHandSound
    jmp.w .L76
.J16:
    lda.b battle_presses+1
endif
    and.b #$02
    beq .L63
.L62:
    jsr.w BattleGfxHandSound
if !JP == 0
    jmp.w .L73
else
    jmp.w .J17
endif
.L63:
    lda.b battle_presses+1
if !JP == 0
    bit.b #$04
    bne .L64
endif
    and.b #$01
    beq .L65
.L64:
    jsr.w BattleGfxHandSound
if !JP == 0
    jmp.w .L76
else
    jmp.w .J21
endif
.L65:
    lda.b battle_presses
    and.b #$20
    beq .L66
    jsr.w BattleGfxHandSound
    jmp.w .L79
.L66:
    lda.b battle_presses
    and.b #$10
    beq .L67
    jsr.w BattleGfxHandSound
    jmp.w .L82
.L67:
    lda.w item_window_redraw
    beq .L68
    jmp.w .L84
.L68:
    jmp.w BattleGfxClearButtons
.L69:
    clc
    lda.w item_list_top
    adc.w item_hand_row
    sta.b gfx_work_1
    sta.b byte_factor_1
    lda.b #$05
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    lda.w held_items+2,x
    bmi .L71
    lda.w held_items+3,x
    beq .L71
    lda.w held_items,x
    sta.w item_picked
    lda.w held_items+1,x
    sta.w target_kind
    stx.w item_picked_place
    jsr.w BattleGfxFindTargets
    lda.w no_target_mark
    bpl .L70
    stz.w target_hand
    bra .L71
.L70:
    inc.w target_changed
    inc.w picking_target
.L71:
    jmp.w BattleGfxClearButtons
.L72:
    jsr.w BattleGfxClearWindowLayer
    stz.w open_window_kind
    lda.b #$FF
    sta.w drawn_window
    sta.w drawn_item_row
    jmp.w BattleGfxClearButtons
.L73:
    lda.w item_hand_row
if !JP == 0
    bne .L74
else
    cmp.b #$02
    bcs .L74
endif
    jsr.w BattleGfxItemListUp
.L74:
    sec
    lda.w item_hand_row
if !JP == 0
    sbc.b #$01
else
    sbc.b #$02
endif
    bcc .L75
    sta.w item_hand_row
.L75:
    jmp.w BattleGfxClearButtons
.L76:
    lda.w item_hand_row
if !JP == 0
    cmp.b #$02
    bne .L77
else
    cmp.b #$04
    bcc .L77
endif
    jsr.w BattleGfxItemListDown
.L77:
    clc
    lda.w item_hand_row
if !JP == 0
    adc.b #$01
    cmp.b #$03
else
    adc.b #$02
    cmp.b #$06
endif
    bcs .L78
    sta.w item_hand_row
.L78:
    jmp.w BattleGfxClearButtons
if !JP
.J17:
    lda.w item_hand_row
    bne .J19
    lda.w item_list_top
    beq .J18
    inc.w item_hand_row
.J18:
    jsr.w BattleGfxItemListUp
    bra .J20
.J19:
    dec.w item_hand_row
.J20:
    jmp.w BattleGfxClearButtons
.J21:
    lda.w item_hand_row
    cmp.b #$05
    bne .J22
    lda.w item_list_top
    cmp.b #$FA
    beq .J23
    dec.w item_hand_row
    jsr.w BattleGfxItemListDown
    bra .J23
.J22:
    inc.w item_hand_row
.J23:
    jmp.w BattleGfxClearButtons
endif
.L79:
    clc
    lda.w item_list_top
if !JP == 0
    adc.b #$03
else
    adc.b #$06
endif
    cmp.b #$FA
    bcs .L80
    cmp.b #$00
    bne .L81
.L80:
    lda.b #$FA
.L81:
    sta.w item_list_top
    sta.b gfx_work_1
    jsr.w BattleGfxItemListRedrawDown
    jmp.w BattleGfxClearButtons
.L82:
    sec
    lda.w item_list_top
if !JP == 0
    sbc.b #$03
else
    sbc.b #$06
endif
    bcs .L83
    tdc
.L83:
    sta.w item_list_top
    sta.b gfx_work_1
    jsr.w BattleGfxItemListRedrawUp
    jmp.w BattleGfxClearButtons
.L84:
    lda.w item_list_top
    sta.b gfx_work_1
    jsr.w BattleGfxDrawItemList
    lda.b #$FF
    sta.w drawn_item_hand
    sta.w drawn_item_row
    stz.w item_window_redraw
    jmp.w BattleGfxClearButtons
.L85:
    jsr.w BattleGfxFindTargets
    lda.w no_target_mark
    bpl .L86
    stz.w target_hand
    bra .L87
.L86:
    lda.b battle_presses
    and.b #$08
    beq BattleGfxTargetButtons
    jsr.w BattleGfxHandSound
.L87:
    stz.w target_hand
    stz.w target_pick_unused
    dec.w picking_target
    lda.w menu_to_return_to
    beq BattleGfxHideTargetHands
    dec a
    sta.w open_window_kind
    stz.w panel_held
    stz.w menu_to_return_to
    lda.w open_window_kind
    dec a
    beq .L89
    tdc
    tax
.L88:
    lda.l item_window_frame,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne .L88
    lda.b #$FF
    sta.w drawn_item_row
    inc.w panel_map_changed
    bra BattleGfxHideTargetHands
.L89:
    stz.w tech_frame_step
    inc.w tech_frame_wanted
    bra BattleGfxHideTargetHands

; @routine C1:15B6 BattleGfxItemFrameLeft
; WHAT IT DOES: Begins to put the item window's frame up. No code is known to come here.
; HOW: A piece left over from an earlier way of leaving the target. It copies the first cell only:
; where it should go on copying it branches into the target's buttons, which now stand there. The
; way that asks for the transfer and hides the hands cannot be reached.
; WAITS: as the target's buttons do.
; Entry: nothing. Exit: nothing.
    %at($C115B6, $C1163B)
BattleGfxItemFrameLeft:
    tdc
    tax
    lda.l item_window_frame,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne BattleGfxTargetButtons
    inc.w panel_map_changed

; @routine C1:15C8 BattleGfxHideTargetHands
; WHAT IT DOES: Takes the four hands that point at targets off the screen.
; HOW: Their high position bits are set and they are moved below the picture. If the menu is at
; the commands, the hand there is asked for again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C115C8, $C1164D)
BattleGfxHideTargetHands:
    lda.w open_window_kind
    bne .L1
    inc.w command_hand_redraw
.L1:
    lda.w sprite_high_table
    ora.b #$55
    sta.w sprite_high_table
    lda.b #$F0
    sta.w sprite_table+1
    sta.w sprite_table+5
    sta.w sprite_table+9
    sta.w sprite_table+13
    bra BattleGfxTargetButtonsDone

; @routine C1:15E8 BattleGfxTargetButtons
; WHAT IT DOES: Does what the pressed buttons ask for while a target is being picked.
; HOW: Either of two buttons takes the target. If the target is a fixed group nothing else counts;
; otherwise right and down go on to the next one, left and up to the one before.
; WAITS: for the sound program, when a sound is played.
; Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
    %at($C115E8, $C1166D)
BattleGfxTargetButtons:
    lda.b battle_presses
    and.b #$C0
    beq .L1
    jsr.w BattleGfxHandSound
    jmp.w BattleGfxGiveOrder
.L1:
    lda.w whole_group_mark
    bmi BattleGfxTargetButtonsDone
    lda.b battle_presses+1
    and.b #$05
    beq .L2
    inc.w target_changed
    jsr.w BattleGfxHandSound
    jmp.w BattleGfxNextTarget
.L2:
    lda.b battle_presses+1
    and.b #$0A
    beq BattleGfxTargetButtonsDone
    inc.w target_changed
    jsr.w BattleGfxHandSound
    jmp.w BattleGfxPreviousTarget

; @routine C1:1617 BattleGfxTargetButtonsDone
; WHAT IT DOES: Ends the look at the buttons while a target is being picked.
; HOW: Jumps to the routine that clears them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C11617, $C1169C)
BattleGfxTargetButtonsDone:
    jmp.w BattleGfxClearButtons

; @routine C1:161A BattleGfxGiveOrder
; WHAT IT DOES: The target is taken: writes the member's order down for the battle's logic, and
; closes his window.
; HOW: Kind $80 is an attack, $20 a tech, $40 an item. With a tech those who help lose their turn
; too; its place in the list is kept if the option for remembering is on. An item is counted down
; at once. The command is remembered for the next time unless the quick button was used, and all
; members' hands go back to the attack if that option is off. The order is a record of its own for
; each member: flags, kind, command, target, who helps, and the tech or item. Then the first open
; window becomes the active one.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the high byte of A, 0; and the carry as the last
; compare leaves it.
    %at($C1161A, $C1169F)
BattleGfxGiveOrder:
    lda.w menu_to_return_to
    beq .L1
    dec a
    sta.w open_window_kind
    stz.w menu_to_return_to
.L1:
    dec.w picking_target
    lda.w open_window_kind
    bne .L2
    lda.b #$80
    sta.b gfx_work_1
    lda.b #$FF
    sta.b gfx_work_2
    bra .L6
.L2:
    dec a
    bne .L5
    lda.w keep_list_cursors
    beq .L3
    lda.w active_menu_member
    tax
    lda.w tech_list_tops,x
    sta.w recalled_tech_scrolls,x
    lda.w tech_window_hands,x
    sta.w recalled_tech_rows,x
    lda.w tech_at_hand
    sta.w recalled_techs,x
.L3:
    lda.w partner_target_mark
    cmp.b #$FF
    beq .L4
    and.b #$0F
    sta.b gfx_work_1
    jsr.w BattleGfxTakeHelper
    lda.w partner_target_mark
    and.b #$F0
    cmp.b #$F0
    beq .L4
    jsr.w BattleGfxOver16
    sta.b gfx_work_1
    jsr.w BattleGfxTakeHelper
.L4:
    lda.w partner_target_mark
    sta.b gfx_work_2
    lda.w tech_at_hand
    sta.b gfx_work_3
    lda.b #$20
    sta.b gfx_work_1
    bra .L6
.L5:
    ldx.w item_picked_place
    dec.w held_items+3,x
    lda.b #$FF
    sta.w drawn_item_row
    lda.b #$40
    sta.b gfx_work_1
    lda.w item_picked
    sta.b gfx_work_3
    lda.b #$FF
    sta.b gfx_work_2
    lda.w keep_list_cursors
    bne .L6
    stz.w item_hand_row
    stz.w item_list_top
.L6:
    lda.w quick_attack
    bne .L7
    lda.w active_menu_member
    tax
    lda.w command_hands,x
    sta.w recalled_command_cursors,x
    lda.w keep_command_cursor
    bne .L7
    stz.w command_hands
    stz.w command_hands+1
    stz.w command_hands+2
    stz.w recalled_command_cursors
    stz.w recalled_command_cursors+1
    stz.w recalled_command_cursors+2
.L7:
    stz.w quick_attack
    stz.w target_pick_unused
    stz.w target_hand
    stz.w panel_held
    lda.w command_queue_length
    tax
    lda.w active_menu_member
    tay
    sta.w command_queue,x
    tax
    lda.l member_order_starts,x
    tax
    lda.w member_menu_entries,x
    and.b #$7F
    ora.b #$40
    sta.w member_menu_entries,x
    lda.b gfx_work_1
    ora.w order_partner_bits,y
    sta.w member_menu_entries+1,x
    lda.w order_kind
    sta.w member_menu_entries+2,x
    lda.w targets_shown
    sta.w member_menu_entries+3,x
    lda.b gfx_work_2
    sta.w member_menu_entries+5,x
    lda.b gfx_work_3
    sta.w member_menu_entries+6,x
    inc.w command_queue_length
    stz.w open_window_kind
    lda.b #$FE
    sta.w drawn_window
    dec.w open_window_count
    lda.w active_menu_member
    tax
    lda.b #$FF
    sta.w command_window_members,x
    tdc
    tax
.L8:
    lda.w command_window_members,x
    sta.w active_window
    sta.w active_menu_member
    bpl .L9
    inx
    cpx.w #$0003
    bne .L8
    lda.b #$FF
    sta.w active_window
    sta.w active_menu_member
.L9:
    stz.w tech_list_being_made
    stz.w battle_waits
    jmp.w BattleGfxClearButtons

; @routine C1:174E BattleGfxTakeHelper
; WHAT IT DOES: Takes a member who helps with a combined tech out of the menu: he has no order of
; his own this time.
; HOW: His window is closed, with the count of open ones going down if it was open, and his flag
; for a turn is taken away.
; WAITS: no.
; Entry: the high byte of A; the member has a place of its own. Exit: nothing.
    %at($C1174E, $C117D3)
BattleGfxTakeHelper:
    lda.b gfx_work_1
    tax
    lda.w command_window_members,x
    bmi .L1
    dec.w open_window_count
.L1:
    lda.b #$FF
    sta.w command_window_members,x
    lda.l member_order_starts,x
    tax
    lda.w member_menu_entries,x
    and.b #$7F
    sta.w member_menu_entries,x
    rts

; @routine C1:176C BattleGfxNextTarget
; WHAT IT DOES: Points at the next target that can be chosen.
; HOW: Goes on through the list of eleven, from the last to the first, past empty places. It
; would never end with an empty list.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A, and the carry of the last compare.
    %at($C1176C, $C117F1)
BattleGfxNextTarget:
    inc.w target_hand
    lda.w target_hand
    cmp.b #$0B
    bne .L1
    tdc
    sta.w target_hand
.L1:
    tax
    lda.w area_fighters_found,x
    bmi BattleGfxNextTarget
    sta.w targets_shown
    jmp.w BattleGfxClearButtons

; @routine C1:1786 BattleGfxPreviousTarget
; WHAT IT DOES: Points at the target before this one that can be chosen.
; HOW: Goes back through the list of eleven, from the first to the last, past empty places. It
; would never end with an empty list.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C11786, $C1180B)
BattleGfxPreviousTarget:
    dec.w target_hand
    lda.w target_hand
    bpl .L1
    lda.b #$0A
    sta.w target_hand
.L1:
    tax
    lda.w area_fighters_found,x
    bmi BattleGfxPreviousTarget
    sta.w targets_shown

; @routine C1:179C BattleGfxClearButtons
; WHAT IT DOES: Forgets the pressed buttons, so that each press counts once.
; HOW: Clears both bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1179C, $C11821)
BattleGfxClearButtons:
    stz.b battle_presses
    stz.b battle_presses+1
    rts
