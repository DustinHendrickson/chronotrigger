; The pointing hands of the battle menu: the marker over the active member, the hands at helpers and
; targets, and the hand and arrows of the item window. They are the first four sprites.

; @routine C1:1115 BattleGfxMarkActiveMember
; WHAT IT DOES: Draws the marker over the member whose window is active.
; HOW: Four sprites from a table, moved to where he stands; the colours in use now go into their
; look.
; WAITS: no.
; Entry: nothing. Exit: 0, and the carry, always true.
    %at($C11115, $C1109D)
BattleGfxMarkActiveMember:
    tdc
    tax
    lda.w active_menu_member
    tay
.L1:
    clc
    lda.l member_marker_sprites,x
    adc.w fighter_x,y
    sta.w sprite_table,x
    clc
    lda.l member_marker_sprites+1,x
    adc.w fighter_y,y
    sta.w sprite_table+1,x
    lda.l member_marker_sprites+2,x
    sta.w sprite_table+2,x
    lda.l member_marker_sprites+3,x
    and.b #$F1
    ora.w cursor_sprite_marks
    sta.w sprite_table+3,x
    inx
    inx
    inx
    inx
    cpx.w #$0010
    bne .L1
    lda.b #$AA
    sta.w sprite_high_table
    rts

; @routine C1:17DD BattleGfxMenuHands
; WHAT IT DOES: Places the battle menu's hands for this frame.
; HOW: Without an active window they are moved off the screen. While a target is being picked they
; point at the targets, and an enemy's name goes to the help line. In the tech window they point at
; those who would take part in a combined tech; in the item window the hand and the arrows are
; characters in the window's text, which is sent to video memory again if they changed. The
; buttons are cleared in the end.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
    %at($C117DD, $C11862)
BattleGfxMenuHands:
    lda.w active_menu_member
    bpl .L1
    jmp.w .L41
.L1:
    lda.w picking_target
    beq .L2
    jmp.w .L20
.L2:
    lda.w open_window_kind
    beq .L4
    dec a
    bne .L3
    jmp.w .L5
.L3:
    jmp.w .L10
.L4:
    jmp.w .L42
.L5:
    lda.w tech_at_hand
    cmp.b #$39
    bcs .L7
.L6:
    jmp.w .L9
.L7:
    lda.w partner_target_mark
    cmp.b #$FF
    beq .L6
    lda.w sprite_high_table
    ora.b #$55
    sta.w sprite_high_table
    lda.b #$F0
    sta.w sprite_table+1
    sta.w sprite_table+5
    sta.w sprite_table+9
    sta.w sprite_table+13
    lda.b #$32
    sta.w sprite_table+3
    sta.w sprite_table+7
    sta.w sprite_table+11
    stz.w sprite_table+2
    stz.w sprite_table+6
    stz.w sprite_table+10
    lda.w active_menu_member
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+1
    lda.w partner_target_mark
    and.b #$0F
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table+4
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+5
    lda.w sprite_high_table
    and.b #$FE
    and.b #$FB
    sta.w sprite_high_table
    lda.w partner_target_mark
    and.b #$F0
    cmp.b #$F0
    beq .L8
    jsr.w BattleGfxOver16
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table+8
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+9
    lda.w sprite_high_table
    and.b #$EF
    sta.w sprite_high_table
.L8:
    jmp.w .L42
.L9:
    jsr.w BattleGfxMarkActiveMember
    jmp.w .L42
.L10:
    stz.b gfx_work_1
    lda.w item_list_top
    cmp.w drawn_item_row
    bne .L11
    jmp.w .L15
.L11:
    lda.w item_list_top
    bne .L12
    lda.b #$FF
    sta.w command_window_map+572
    lda.b #$7F
    sta.w command_window_map+828
    lda.b #$A9
    sta.w command_window_map+573
    sta.w command_window_map+829
    bra .L14
.L12:
    lda.w item_list_top
    cmp.b #$FA
    beq .L13
    lda.b #$7F
    sta.w command_window_map+572
    sta.w command_window_map+828
    lda.b #$29
    sta.w command_window_map+573
    lda.b #$A9
    sta.w command_window_map+829
    bra .L14
.L13:
    lda.b #$7F
    sta.w command_window_map+572
    lda.b #$FF
    sta.w command_window_map+828
    lda.b #$29
    sta.w command_window_map+573
    sta.w command_window_map+829
.L14:
    inc.b gfx_work_1
.L15:
    lda.w item_hand_row
    cmp.w drawn_item_hand
    bne .L16
    lda.w item_list_top
    cmp.w drawn_item_row
    beq .L18
    sta.w drawn_item_row
.L16:
    lda.w drawn_item_hand
    bpl .L17
    tdc
.L17:
    asl a
    tax
    rep #$20
    lda.l item_hand_cells,x
    tax
    tdc
    sep #$20
    lda.b #$FF
    sta.w command_window_map+448,x
    sta.w command_window_map+450,x
    sta.w command_window_map+512,x
    sta.w command_window_map+514,x
    lda.w item_hand_row
    sta.w drawn_item_hand
    asl a
    tax
    rep #$20
    lda.l item_hand_cells,x
    tax
    tdc
    sep #$20
    lda.b #$60
    sta.w command_window_map+448,x
    lda.b #$61
    sta.w command_window_map+450,x
    lda.b #$62
    sta.w command_window_map+512,x
    lda.b #$63
    sta.w command_window_map+514,x
    lda.b #$29
    sta.w command_window_map+449,x
    sta.w command_window_map+451,x
    sta.w command_window_map+513,x
    sta.w command_window_map+515,x
    inc.b gfx_work_1
.L18:
    lda.b gfx_work_1
    beq .L19
    jsl BattleGfxAskCommandMap
.L19:
    jmp.w .L42
.L20:
    lda.w no_target_mark
    bpl .L21
    jmp.w .L40
.L21:
    lda.w open_window_kind
    dec a
    bne .L22
    jsr.w BattleGfxClearTechHand
.L22:
    lda.w sprite_high_table
    ora.b #$55
    sta.w sprite_high_table
    lda.b #$32
    sta.w sprite_table+3
    sta.w sprite_table+7
    sta.w sprite_table+11
    sta.w sprite_table+15
    stz.w sprite_table+2
    stz.w sprite_table+6
    stz.w sprite_table+10
    stz.w sprite_table+14
    lda.w targets_shown+1
    bmi .L23
    jmp.w .L34
.L23:
    lda.w targets_shown
    bpl .L24
    jmp.w .L40
.L24:
    sta.w named_target
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+1
    lda.w open_window_kind
    bne .L31
    lda.w named_target
    cmp.b #$03
    bcc .L31
    asl a
    tax
    lda.w fighter_name_numbers,x
    sta.w message_fighter
    lda.l battler_record_places,x
    sta.b gfx_work_1
    lda.l battler_record_places+1,x
    sta.b gfx_work_1+1
    lda.w enemy_life_shown
    beq .L25
    lda.w named_target
    tay
    lda.w hit_points_can_be_seen,y
    bne .L28
.L25:
    lda.w message_fighter
    tax
    lda.l enemy_named_by_figure,x
    beq .L26
    lda.b #$FF
    bra .L27
.L26:
    lda.w named_target
.L27:
    jsl BattleGfxHelp12Entry
    bra .L31
.L28:
    ldx.b gfx_work_1
    lda.w fighter_hp,x
    sta.w message_hit_points
    lda.w fighter_hp+1,x
    sta.w message_hit_points+1
    lda.w fighter_max_hp,x
    sta.w message_hit_points+2
    lda.w fighter_max_hp+1,x
    sta.w message_hit_points+3
    lda.w message_fighter
    tax
    lda.l enemy_named_by_figure,x
    beq .L29
    lda.b #$FF
    bra .L30
.L29:
    lda.w named_target
.L30:
    jsl BattleGfxHelp11Entry
.L31:
    lda.w sprite_high_table
    and.b #$FE
    sta.w sprite_high_table
    lda.w target_changed
    beq .L33
    stz.w target_changed
    lda.w one_target_only
    beq .L33
    lda.b window_layout_wanted
    bne .L32
    lda.w sprite_table+1
    cmp.b #$2D
    bcs .L33
    inc.b window_layout_wanted
    bra .L33
.L32:
    lda.w sprite_table+1
    cmp.b #$9C
    bcc .L33
    stz.b window_layout_wanted
.L33:
    jmp.w .L40
.L34:
    lda.w targets_shown
    bmi .L35
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+1
    lda.w sprite_high_table
    and.l sprite_near_masks
    sta.w sprite_high_table
.L35:
    ldy.w #$0001
    sty.b gfx_work_2
    lda.w target_hands_turn
    tay
    sty.b gfx_work_1
.L36:
    ldy.b gfx_work_1
    lda.w targets_shown,y
    bmi .L37
    tax
    lda.b gfx_work_2
    asl a
    asl a
    tay
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sec
    sbc.b #$10
    sta.w sprite_table,y
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    sta.w sprite_table+1,y
    ldx.b gfx_work_2
    lda.w sprite_high_table
    and.l sprite_near_masks,x
    sta.w sprite_high_table
.L37:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    beq .L38
    cmp.b #$06
    beq .L38
    inc.b gfx_work_2
    lda.b gfx_work_2
    cmp.b #$04
    bne .L36
.L38:
    lda.b gfx_work_1
    cmp.b #$06
    bne .L39
    tdc
.L39:
    sta.w target_hands_turn
.L40:
    jmp.w .L42
.L41:
    lda.w sprite_high_table
    ora.b #$55
    sta.w sprite_high_table
    lda.b #$F0
    sta.w sprite_table+1
    sta.w sprite_table+5
    sta.w sprite_table+9
    sta.w sprite_table+13
.L42:
    stz.b battle_presses
    stz.b battle_presses+1
    rts
