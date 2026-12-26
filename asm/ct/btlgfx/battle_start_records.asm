; Battle start, variables: clears what the battle's pictures work with and fills in the party, the enemies,
; their names and the lists of what each member can do.

; @routine CC:E2E4 BattleGfxStartRecords
; WHAT IT DOES: Prepares everything the battle's pictures and menus work with: it clears the queues, cursors
; and timers, makes the window tile maps, writes out the names of the characters, the party and the enemies,
; loads the windows' and weapons' colours, lists the techs each member can use, brings back the remembered
; cursors, and gives every member and enemy its place on the field and its animation tables.
; HOW: The parts follow one another as the helpers above. The field's record of the battle names the party
; and holds a record of 5 bytes for each member and 12 bytes for each enemy: square, pixels inside the
; square, direction, kind, size and sprite marks. An enemy's kind picks a 10 byte entry with its animation,
; size and marks. The tech lists of the three members lie 20 apart: single techs, a heading, double techs, a
; heading, the triple tech. The Japanese version shows techs in two columns, so it fills odd rows and
; headings up to an even number, and it keeps 8 letters of an enemy's name instead of 11. More than three
; different kinds of enemy would run past the list of names and into the counters.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCE2E4, $CCE2E4)
BattleGfxStartRecords:
    lda.b #$40
    sta.b battle_records_prepared
    lda.b #$01
    ldx.w #$0003
.L1:
    sta.w enemy_frame_waits,x
    dex
    bpl .L1
    inc a
    ldx.w #$0003
.L2:
    sta.w enemy_frame_waits_last_four,x
    dex
    bpl .L2
    tdc
    sta.l WMADDH
    ldx.w #$00FF
.L3:
    sta.w battle_field_places,x
    dex
    bpl .L3
    dec a
    sta.w partner_target_mark
    sta.w command_queue
    sta.w command_queue+1
    sta.w command_queue+2
    sta.w command_queue+3
    sta.w battle_mark_95d2
    sta.w drawn_item_row
    sta.w sort_step
    sta.w command_window_members
    sta.w command_window_members+1
    sta.w command_window_members+2
    sta.w command_window_members+3
    sta.w active_window
    sta.w drawn_window
    sta.w panel_member_turn
    ldx.w #$0004
.L4:
    sta.w active_menu_member,x
    dex
    bpl .L4
    ldx.w #$0101
.L5:
    sta.w tech_lists,x
    dex
    bpl .L5
    ldx.w #$0007
.L6:
    sta.w enemy_walk_kinds,x
    sta.w enemy_walk_targets,x
    sta.w enemy_palettes,x
    sta.w listed_enemy_kinds,x
    sta.w sprite_leader,x
    dex
    bpl .L6
    ldx.w #$000A
.L7:
    sta.w shown_directions,x
    sta.w wanted_state_looks,x
    sta.w shown_state_looks,x
    dex
    bpl .L7
    ldx.w #$0006
.L8:
    sta.w window_cursor_marks,x
    dex
    bpl .L8
    lda.b #$08
    sta.w start_frame_countdown
    lda.b #$02
    sta.w cursor_sprite_marks
    lda.b #$03
    sta.w busy_battler
    lda.w game_settings
    and.b #$40
    eor.b #$40
    sta.w battle_mode_setting
    lda.w game_settings+2
    tax
    lda.l gauge_style_by_setting,x
    sta.w gauge_style
    lda.w message_settings
    and.b #$40
    sta.w keep_command_cursor
    lda.w message_settings
    and.b #$80
    sta.w keep_list_cursors
    lda.w game_settings
    and.b #$80
    sta.w help_window_setting
    ldx.w #$000E
    lda.b #$FF
.L9:
    sta.w enemy_walk_marks,x
    dex
    bpl .L9
    stz.w fighter_name_numbers+4
    ldx.w #$0002
    lda.b #$F0
.L10:
    stz.w fighter_body_dx,x
    sta.w fighter_body_dy,x
    dex
    bpl .L10
    ldx.w #$0002
.L11:
    lda.b #$08
    sta.w fighter_half_widths,x
    sta.w fighter_box_heights,x
    dex
    bpl .L11
    ldx.w #$0002
.L12:
    lda.b #$02
    sta.w fighter_usual_speed,x
    lda.b #$01
    sta.w fighter_usual_delay,x
    dex
    bpl .L12
    ldx.w #$000F
    lda.b #$20
.L13:
    sta.w enemy_walk_countdowns,x
    dex
    bpl .L13
    ldx.w #$000A
    lda.w sprite_priority_bits
.L14:
    sta.w battler_priorities,x
    sta.w battler_usual_priorities,x
    dex
    bpl .L14
    ldx.w #$0007
.L15:
    sta.w sprite_priorities,x
    sta.w sprite_usual_priorities,x
    dex
    bpl .L15
    tdc
    tay
.L16:
    tdc
    tax
.L17:
    lda.l sprite_x_bit_by_place,x
    sta.w sprite_high_x_bits,y
    sta.w sprite_high_x_bits+1,y
    sta.w sprite_high_x_bits+2,y
    sta.w sprite_high_x_bits+3,y
    lda.l sprite_keep_bits_by_place,x
    sta.w sprite_high_keep_bits,y
    sta.w sprite_high_keep_bits+1,y
    sta.w sprite_high_keep_bits+2,y
    sta.w sprite_high_keep_bits+3,y
    iny
    iny
    iny
    iny
    inx
    cpx.w #$0004
    bne .L17
    cpy.w #$0200
    bne .L16
    ldx.w #$000A
    lda.b #$C0
.L18:
    sta.w member_square_marks,x
    dex
    bpl .L18
    tdc
    tax
.L19:
    rep #$20
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w sprite_high_offsets,x
    inx
    cpx.w #$0200
    bne .L19
    tdc
    tax
    tay
.L20:
    lda.l field_edge_squares,x
    sta.w ground_map,y
    iny
    inx
    cpx.w #$0020
    bne .L20
    lda.b #$0B
    sta.b gfx_work_1
.L21:
    tdc
    tax
.L22:
    lda.l field_middle_squares,x
    sta.w ground_map,y
    iny
    inx
    cpx.w #$0010
    bne .L22
    dec.b gfx_work_1
    bne .L21
    tdc
    tax
.L23:
    lda.l field_edge_squares,x
    sta.w ground_map,y
    iny
    inx
    cpx.w #$0030
    bne .L23
    ldx.w #$00FF
.L24:
    lda.w battle_square_walls+256,x
    and.b #$80
    lsr a
    sta.b gfx_work_1
    lda.w battle_square_walls,x
    and.b #$80
    ora.b gfx_work_1
    ora.w ground_map,x
    sta.w ground_map,x
    dex
    bpl .L24
    tdc
    tax
if !JP
.J1:
    stz.w list_window_map,x
endif
    lda.b #$29
if !JP == 0
.L25:
    stz.w list_window_map,x
endif
    sta.w list_window_map+1,x
    inx
    inx
    cpx.w #$0500
if !JP == 0
    bne .L25
else
    bne .J1
endif
    tdc
    tax
if !JP
.J2:
    stz.w shown_list_map,x
endif
    lda.b #$29
if !JP == 0
.L26:
    stz.w shown_list_map,x
endif
    sta.w shown_list_map+1,x
    inx
    inx
    cpx.w #$0180
if !JP == 0
    bne .L26
else
    bne .J2
endif
    tdc
    tax
if !JP
.J3:
    tdc
    sta.w command_window_map,x
    inx
endif
    lda.b #$29
if !JP == 0
.L27:
    stz.w command_window_map,x
    sta.w command_window_map+1,x
    inx
else
    sta.w command_window_map,x
endif
    inx
    cpx.w #$04C0
if !JP == 0
    bne .L27
else
    bne .J3
endif
    tdc
    tax
.L28:
    lda.l lower_window_map_source,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne .L28
    tdc
    tax
.L29:
    lda.b #$FF
    sta.w path_maps_or_message_map,x
    lda.b #$29
    sta.w path_maps_or_message_map+1,x
    inx
    inx
    cpx.w #$0100
    bne .L29
    tdc
    ldx.w #$0040
.L30:
    sta.w path_maps_or_message_map,x
    inc a
    inx
    inx
    cpx.w #$0060
    bne .L30
    lda.b #$30
.L31:
    sta.w path_maps_or_message_map,x
    inc a
    inx
    inx
    cpx.w #$0080
    bne .L31
    lda.b #$10
.L32:
    sta.w path_maps_or_message_map,x
    inc a
    inx
    inx
    cpx.w #$00A0
    bne .L32
    lda.b #$40
.L33:
    sta.w path_maps_or_message_map,x
    inc a
    inx
    inx
    cpx.w #$00C0
    bne .L33
    tdc
    tax
.L34:
    lda.l panel_window_map_source,x
    sta.w panel_window_map,x
    inx
    cpx.w #$00C0
    bne .L34
.L35:
    lda.b #$FF
    sta.w panel_window_map,x
    lda.b #$29
    sta.w panel_window_map+1,x
    inx
    inx
    cpx.w #$0200
    bne .L35
    tdc
    tax
    tay
.L36:
    lda.w character_names,y
    sta.w all_name_letters,x
    lda.w character_names+1,y
    sta.w all_name_letters+1,x
    lda.w character_names+2,y
    sta.w all_name_letters+2,x
    lda.w character_names+3,y
    sta.w all_name_letters+3,x
    lda.w character_names+4,y
    sta.w all_name_letters+4,x
    tya
    clc
    adc.b #$06
    tay
    txa
    clc
    adc.b #$05
    tax
    cpx.w #$0023
    bne .L36
    tdc
    tay
    sty.b gfx_work_1
.L37:
    lda.b gfx_work_1
    tax
    lda.l name_letter_offsets,x
    tay
    lda.w all_name_letters,y
    sta.w text_letters
    lda.w all_name_letters+1,y
    sta.w text_letters+1
    lda.w all_name_letters+2,y
    sta.w text_letters+2
    lda.w all_name_letters+3,y
    sta.w text_letters+3
    lda.w all_name_letters+4,y
    sta.w text_letters+4
    stz.w text_letters+5
    jsr.w BattleGfxSplitText
    lda.b gfx_work_1
    tax
    lda.l name_row_offsets,x
    tay
    tdc
    tax
.L38:
    lda.w text_letters,x
    sta.w all_name_rows,y
    iny
    inx
    cpx.w #$0005
    bne .L38
    tdc
    tax
.L39:
    lda.w text_marks,x
    sta.w all_name_rows,y
    iny
    inx
    cpx.w #$0005
    bne .L39
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$07
    bne .L37
    tdc
    tax
    stx.b gfx_work_1
    stx.b gfx_work_2
.L40:
    ldx.b gfx_work_1
    lda.w party_members,x
    bmi .L43
    and.b #$07
    cmp.b #$04
    bne .L41
    stx.w frog_equipment_offset
    bra .L42
.L41:
    cmp.b #$06
    bne .L42
    stx.w magus_place
    inc.w magus_present
.L42:
    tax
    lda.l character_name_offsets,x
    tax
    ldy.b gfx_work_2
    lda.w character_names,x
    sta.w party_name_letters,y
    lda.w character_names+1,x
    sta.w party_name_letters+1,y
    lda.w character_names+2,x
    sta.w party_name_letters+2,y
    lda.w character_names+3,x
    sta.w party_name_letters+3,y
    lda.w character_names+4,x
    sta.w party_name_letters+4,y
    ldx.b gfx_work_1
    inc.w fighter_present,x
.L43:
    inc.b gfx_work_1
    clc
    lda.b gfx_work_2
    adc.b #$05
    sta.b gfx_work_2
    cmp.b #$0F
    bne .L40
    lda.w frog_equipment_offset
    asl a
    asl a
    clc
    adc.w frog_equipment_offset
    sta.w frog_equipment_offset
    tdc
    tay
    sty.b gfx_work_1
.L44:
    lda.b gfx_work_1
    tax
    lda.l name_letter_offsets,x
    tay
    lda.w party_name_letters,y
    sta.w text_letters
    lda.w party_name_letters+1,y
    sta.w text_letters+1
    lda.w party_name_letters+2,y
    sta.w text_letters+2
    lda.w party_name_letters+3,y
    sta.w text_letters+3
    lda.w party_name_letters+4,y
    sta.w text_letters+4
    stz.w text_letters+5
    jsr.w BattleGfxSplitText
    lda.b gfx_work_1
    tax
    lda.l name_row_offsets,x
    tay
    tdc
    tax
.L45:
    lda.w text_letters,x
    sta.w party_name_rows,y
    iny
    inx
    cpx.w #$0005
    bne .L45
    tdc
    tax
.L46:
    lda.w text_marks,x
    sta.w party_name_rows,y
    iny
    inx
    cpx.w #$0005
    bne .L46
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    bne .L44
    tdc
    tax
.L47:
    lda.l window_palette_a,x
    sta.w screen_palettes+16,x
    inx
    cpx.w #$0008
    bne .L47
    tdc
    tax
.L48:
    lda.l window_palette_b,x
    sta.w screen_palettes+24,x
    inx
    cpx.w #$0008
    bne .L48
    tdc
    tax
.L49:
    lda.l panel_colours,x
    sta.w sprite_palettes+58,x
    inx
    lda.l panel_colours,x
    sta.w sprite_palettes+58,x
    inx
    cpx.w #$0006
    bne .L49
    ldx.w #$01FF
.L50:
    lda.w screen_palettes,x
    sta.w shown_palettes,x
    dex
    bpl .L50
    lda.b #$0A
    sta.w fighter_palettes
    sta.w battler_palettes
    inc a
    inc a
    sta.w fighter_palettes+1
    sta.w battler_palettes+1
    inc a
    inc a
    sta.w fighter_palettes+2
    sta.w battler_palettes+2
    tdc
    tax
    stx.b gfx_work_2
    stx.b gfx_work_3
.L51:
    ldy.b gfx_work_2
    lda.w party_equipment,y
    tax
    lda.l weapon_colour_sets,x
    rep #$20
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    asl a
    tax
    tdc
    sep #$20
    lda.b gfx_work_3
    asl a
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$06
    sta.b gfx_work_1
.L52:
    lda.l weapon_colours,x
    sta.w shown_sprite_palettes+186,y
    inx
    iny
    dec.b gfx_work_1
    bne .L52
    clc
    lda.b gfx_work_2
    adc.b #$05
    sta.b gfx_work_2
    inc.b gfx_work_3
    lda.b gfx_work_3
    cmp.b #$03
    bne .L51
    ldy.w #$0002
.L53:
    tya
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b gfx_work_1
    lda.l tech_record_starts+1,x
    sta.b gfx_work_1+1
    ldx.b gfx_work_1
    lda.w double_tech_records,x
    bmi .L54
    lda.b #$01
    sta.w has_double_techs,y
.L54:
    lda.w triple_tech_records,x
    bmi .L55
    lda.b #$01
    sta.w has_triple_tech,y
.L55:
    dey
    bpl .L53
    tdc
    tax
    stx.b gfx_work_1
    stx.b gfx_work_2
.L56:
    stz.b gfx_work_2
    stz.b gfx_work_10
    lda.b gfx_work_2+1
    tax
    lda.l tech_list_starts,x
    tay
    lda.b gfx_work_2+1
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b gfx_work_3
    lda.l tech_record_starts+1,x
    sta.b gfx_work_3+1
    ldx.b gfx_work_3
.L57:
    lda.w battle_tech_records,x
    cmp.b #$FF
    beq .L58
    sta.w tech_lists,y
    lda.b gfx_work_2
    sta.w tech_list_places,y
    iny
    inc.b gfx_work_10
.L58:
    rep #$21
    txa
    adc.w #$0007
    tax
    tdc
    sep #$20
    inc.b gfx_work_2
    lda.b gfx_work_2
    cmp.b #$08
    bne .L57
if !JP
    lda.b gfx_work_10
    cmp.b #$08
    beq .L59
    lsr a
    bcc .L59
    lda.b #$FB
    sta.w tech_lists,y
    iny
endif
.L59:
    lda.b gfx_work_2+1
    tax
    lda.w has_double_techs,x
    beq .L60
    lda.b #$FC
    sta.w tech_lists,y
    iny
if !JP
    lda.b #$FE
    sta.w tech_lists,y
    iny
endif
.L60:
    sty.b gfx_work_3
    lda.b gfx_work_2+1
    asl a
    tax
    lda.b gfx_work_3
    sta.b gfx_work_4,x
    lda.b gfx_work_3+1
    sta.b gfx_work_4+1,x
    inc.b gfx_work_2+1
    lda.b gfx_work_2+1
    cmp.b #$03
    bne .L56
    tdc
    tax
    stx.b gfx_work_1
    stx.b gfx_work_2
.L61:
    lda.b #$0A
    sta.b gfx_work_2
    stz.b gfx_work_10
    lda.b gfx_work_2+1
    asl a
    tax
    lda.b gfx_work_4,x
    sta.b gfx_work_3
    lda.b gfx_work_4+1,x
    sta.b gfx_work_3+1
    ldy.b gfx_work_3
    lda.b gfx_work_2+1
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b gfx_work_3
    lda.l tech_record_starts+1,x
    sta.b gfx_work_3+1
    ldx.b gfx_work_3
.L62:
    lda.w double_tech_records,x
    cmp.b #$FF
    beq .L63
    sta.w tech_lists,y
    lda.b gfx_work_2
    sta.w tech_list_places,y
    iny
    inc.b gfx_work_10
.L63:
    rep #$21
    txa
    adc.w #$0007
    tax
    tdc
    sep #$20
    inc.b gfx_work_2
    lda.b gfx_work_2
    cmp.b #$10
    bne .L62
if !JP
    lda.b gfx_work_10
    cmp.b #$06
    beq .L64
    lsr a
    bcc .L64
    lda.b #$FB
    sta.w tech_lists,y
    iny
endif
.L64:
    lda.b gfx_work_2+1
    tax
    lda.w has_triple_tech,x
    beq .L65
    lda.b #$FD
    sta.w tech_lists,y
    iny
if !JP
    lda.b #$FE
    sta.w tech_lists,y
    iny
endif
.L65:
    sty.b gfx_work_3
    lda.b gfx_work_2+1
    asl a
    tax
    lda.b gfx_work_3
    sta.b gfx_work_4,x
    lda.b gfx_work_3+1
    sta.b gfx_work_4+1,x
    inc.b gfx_work_2+1
    lda.b gfx_work_2+1
    cmp.b #$03
    beq .L66
    jmp.w .L61
.L66:
    tdc
    tax
    stx.b gfx_work_1
    stx.b gfx_work_2
.L67:
    lda.b gfx_work_2+1
    tax
    lda.w has_triple_tech,x
    beq .L68
    lda.b #$12
    sta.b gfx_work_2
    lda.b gfx_work_2+1
    asl a
    tax
    lda.b gfx_work_4,x
    sta.b gfx_work_3
    lda.b gfx_work_4+1,x
    sta.b gfx_work_3+1
    ldy.b gfx_work_3
    lda.b gfx_work_2+1
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b gfx_work_3
    lda.l tech_record_starts+1,x
    sta.b gfx_work_3+1
    ldx.b gfx_work_3
    lda.w triple_tech_records,x
    sta.w tech_lists,y
if !JP == 0
    bmi .L68
else
    bmi .J4
endif
    lda.b #$12
    sta.w tech_list_places,y
if !JP
.J4:
    lda.b #$FB
    sta.w tech_lists+1,y
endif
.L68:
    inc.b gfx_work_2+1
    lda.b gfx_work_2+1
    cmp.b #$03
    bne .L67
    ldx.w #$0002
    stx.b gfx_work_1
.L69:
    lda.b gfx_work_1
    tax
    lda.l tech_list_starts,x
    tay
    ldx.b gfx_work_1
    stz.w tech_list_lengths,x
.L70:
    lda.w tech_lists,y
    cmp.b #$FF
    beq .L71
    iny
    inc.w tech_list_lengths,x
    lda.w tech_list_lengths,x
    cmp.b #$14
    bne .L70
.L71:
    dec.b gfx_work_1
    bpl .L69
    ldx.w #$0002
    stx.b gfx_work_1
.L72:
    ldx.b gfx_work_1
    lda.w party_members,x
    bmi .L74
    asl a
    asl a
    tay
    lda.w keep_command_cursor
    beq .L73
    lda.w kept_menu_cursors,y
    sta.w recalled_command_cursors,x
.L73:
    lda.w keep_list_cursors
    beq .L74
    lda.w kept_menu_cursors+3,y
    sta.w recalled_techs,x
    lda.w kept_menu_cursors+2,y
    sta.w recalled_tech_rows,x
    lda.w kept_menu_cursors+1,y
    sta.w recalled_tech_scrolls,x
if !JP
    asl a
endif
    clc
    adc.w recalled_tech_rows,x
    ldx.b gfx_work_1
    adc.l tech_list_starts,x
    tax
    lda.w kept_menu_cursors+3,y
    cmp.w tech_lists,x
    beq .L74
    ldx.b gfx_work_1
    stz.w recalled_tech_rows,x
    stz.w recalled_tech_scrolls,x
.L74:
    dec.b gfx_work_1
    bpl .L72
    lda.w keep_list_cursors
    beq .L75
    lda.w kept_item_list_top
    sta.w item_list_top
    lda.w kept_item_hand_row
    sta.w item_hand_row
.L75:
    tdc
    tax
.L76:
    lda.w battle_party_places,x
    sta.w party_place_records,x
    inx
    cpx.w #$000F
    bne .L76
    tdc
    tay
    tax
.L77:
    lda.w party_place_records,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w party_place_records+2,x
    sta.w fighter_x,y
    lda.w party_place_records+1,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w party_place_records+3,x
    sta.w fighter_y,y
    lda.b #$0F
    sta.w battle_field_places+127,y
    lda.w party_place_records+4,x
    sta.w start_directions,y
    tdc
    sta.w fighter_facing,y
    txa
    clc
    adc.b #$05
    tax
    iny
    cpy.w #$0003
    bne .L77
    stz.b gfx_work_1
    stz.b gfx_work_1+1
.L78:
    ldy.b gfx_work_1
    lda.w party_members,y
    asl a
    pha
    clc
    adc.w party_members,y
    tax
    tya
    asl a
    clc
    adc.b gfx_work_1
    tay
    lda.l figure_tiles_table,x
    sta.w picture_pointers,y
    lda.l figure_tiles_table+1,x
    sta.w picture_pointers+1,y
    lda.l figure_tiles_table+2,x
    sta.w picture_pointers+2,y
    lda.l figure_layouts_table,x
    sta.w picture_list_pointers,y
    lda.l figure_layouts_table+1,x
    sta.w picture_list_pointers+1,y
    lda.l figure_layouts_table+2,x
    sta.w picture_list_pointers+2,y
    pla
    tax
    lda.l figure_movements_table,x
    sta.w battler_movement_pointers,y
    sta.b gfx_work_2
    lda.l figure_movements_table+1,x
    sta.w battler_movement_pointers+1,y
    sta.b gfx_work_2+1
    lda.b #$E4
    sta.w battler_movement_pointers+2,y
    lda.l figure_durations_table,x
    sta.w battler_duration_pointers,y
    sta.b gfx_work_3
    lda.l figure_durations_table+1,x
    sta.w battler_duration_pointers+1,y
    sta.b gfx_work_3+1
    lda.b #$E4
    sta.w battler_duration_pointers+2,y
    txa
    lsr a
    inc a
    asl a
    tax
    lda.l figure_movements_table,x
    sta.b gfx_work_4
    lda.l figure_movements_table+1,x
    sta.b gfx_work_4+1
    lda.l figure_durations_table,x
    sta.b gfx_work_5
    lda.l figure_durations_table+1,x
    sta.b gfx_work_5+1
    rep #$20
    sec
    lda.b gfx_work_4
    sbc.b gfx_work_2
    lsr a
    lsr a
    sta.b gfx_work_2
    sec
    lda.b gfx_work_5
    sbc.b gfx_work_3
    sta.b gfx_work_3
    tdc
    sep #$20
    ldx.b gfx_work_1
    lda.b gfx_work_2
    sta.w pose_list_lengths,x
    lda.b gfx_work_2+1
    sta.w pose_list_lengths_high,x
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    beq .L79
    jmp.w .L78
.L79:
    tdc
    tax
    tay
    stz.b gfx_work_1
.L80:
    stz.b gfx_work_1+1
.L81:
    lda.w battle_enemy_records,x
    sta.w enemy_place_records,y
    inx
    iny
    inc.b gfx_work_1+1
    lda.b gfx_work_1+1
    cmp.b #$05
    bne .L81
    clc
    txa
    adc.b #$07
    tax
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$08
    bne .L80
    stz.b gfx_work_1
    stz.b gfx_work_1+1
.L82:
    ldx.b gfx_work_1
    lda.l enemy_record_offsets,x
    tax
    lda.w battle_enemy_records+6,x
    bpl .L83
    jmp.w .L89
.L83:
    clc
    lda.b gfx_work_1
    adc.b #$03
    tay
    lda.w battle_enemy_records+7,x
    and.b #$07
    sta.w battler_sizes,y
    phx
    tax
    lda.l first_place_marks_by_size,x
    sta.w battle_field_places+127,y
    plx
    lda.w battle_enemy_records,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w battle_enemy_records+2,x
    sta.w fighter_x,y
    lda.w battle_enemy_records+1,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w battle_enemy_records+3,x
    sta.w fighter_y,y
    lda.w battle_enemy_records+4,x
    sta.w start_directions,y
    tdc
    sta.w fighter_facing,y
    sta.w enemy_facing_before_by_fighter,y
    lda.w battle_enemy_records+8,x
    asl a
    sta.w fighter_palettes,y
    sta.w battler_palettes,y
    lda.w battle_enemy_records+7,x
    and.b #$80
    sta.w fighter_hidden,y
    lda.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tay
    lda.w battle_enemy_records+11,x
    sta.w picture_pointers+11,y
    rep #$20
    lda.w battle_enemy_records+9,x
    sta.w picture_pointers+9,y
    lda.w battle_enemy_records+5,x
    sta.b gfx_work_10
    asl a
    sta.b gfx_work_2
    asl a
    asl a
    clc
    adc.b gfx_work_2
    tax
    lda.l enemy_kind_records+3,x
    and.w #$00FF
    sta.b gfx_work_11
    lda.l enemy_kind_records+1,x
    and.w #$00FF
    sta.b gfx_work_2
    asl a
    clc
    adc.b gfx_work_2
    tax
    lda.l figure_layouts_table,x
    sta.w picture_list_pointers+9,y
    tdc
    sep #$20
    lda.l figure_layouts_table+2,x
    sta.w picture_list_pointers+11,y
    rep #$20
    lda.b gfx_work_11
    asl a
    tax
    lda.l figure_movements_table,x
    sta.w battler_movement_pointers+9,y
    sta.b gfx_work_3
    lda.l figure_durations_table,x
    sta.w battler_duration_pointers+9,y
    sta.b gfx_work_4
    tdc
    sep #$20
    lda.b #$E4
    sta.w battler_movement_pointers+11,y
    lda.b #$E4
    sta.w battler_duration_pointers+11,y
    rep #$20
    lda.b gfx_work_11
    inc a
    asl a
    tax
    lda.l figure_movements_table,x
    sta.b gfx_work_5
    lda.l figure_durations_table,x
    sta.b gfx_work_6
    sec
    lda.b gfx_work_5
    sbc.b gfx_work_3
    lsr a
    lsr a
    sta.b gfx_work_3
    sec
    lda.b gfx_work_6
    sbc.b gfx_work_4
    sta.b gfx_work_4
    tdc
    sep #$20
    clc
    lda.b gfx_work_1
    adc.b #$03
    tax
    lda.b gfx_work_3
    sta.w pose_list_lengths,x
    lda.b gfx_work_3+1
    sta.w pose_list_lengths_high,x
    rep #$20
    lda.b gfx_work_10
    asl a
    sta.b gfx_work_2
    asl a
    asl a
    clc
    adc.b gfx_work_2
    tax
    tdc
    sep #$20
    ldy.b gfx_work_1
    lda.l enemy_kind_records+4,x
    sta.w enemy_kind_marks,y
    and.b #$80
    beq .L84
    sta.w enemy_square_marks,y
    sta.w enemy_floats,y
.L84:
    lda.w enemy_kind_marks,y
    and.b #$08
    beq .L85
    inc.w leading_enemy_present
    lda.b gfx_work_1
    sta.w leading_enemy
.L85:
    lda.w enemy_kind_marks,y
    and.b #$20
    beq .L86
    phx
    lda.b gfx_work_1
    tax
    inc.w enemy_faces_away,x
    plx
.L86:
    lda.w enemy_kind_marks,y
    and.b #$04
    sta.w enemy_kind_mark_04,y
    tdc
    sta.w enemy_float_step,y
    lda.l enemy_kind_records+5,x
    sta.w enemy_body_dx,y
    lda.l enemy_kind_records+6,x
    sta.w enemy_body_dy,y
    lda.l enemy_kind_records+7,x
    sta.w enemy_half_widths,y
    lda.l enemy_kind_records+8,x
    sta.w enemy_box_heights,y
    lda.l enemy_kind_records+9,x
    and.b #$07
    sta.w enemy_usual_speed,y
    lda.l enemy_kind_records+9,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w enemy_usual_delay,y
    sta.w enemy_step_countdowns,y
    lsr a
    asl a
    asl a
    sta.b gfx_work_2
    lda.w enemy_usual_speed,y
    lsr a
    clc
    adc.b gfx_work_2
    tax
    lda.l walk_pause_by_speed,x
    sta.w enemy_walk_pauses,y
    clc
    adc.b gfx_work_1
    sta.w enemy_walk_countdowns,y
    lda.b gfx_work_1
    asl a
    tax
    lda.b gfx_work_10
    sta.w enemy_kinds,x
    lda.b gfx_work_10+1
    sta.w enemy_kinds+1,x
    bne .L88
    lda.w enemy_kinds,x
    cmp.b #$D8
    beq .L87
    cmp.b #$94
    beq .L87
    cmp.b #$AD
    bne .L88
.L87:
    ldx.b gfx_work_1
    inc.w fighter_y+3,x
.L88:
    ldx.b gfx_work_1
    inc.w enemies_present,x
.L89:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$08
    beq .L90
    jmp.w .L82
.L90:
    lda.w leading_enemy_present
    beq .L93
    lda.w leading_enemy
    tax
    lda.w fighter_x+3,x
    sta.b gfx_work_1
    lda.w fighter_y+3,x
    sta.b gfx_work_1+1
    tdc
    tax
.L91:
    lda.w enemies_present,x
    beq .L92
    sec
    lda.w fighter_x+3,x
    sbc.b gfx_work_1
    sta.w enemy_leader_distance_x,x
    sec
    lda.w fighter_y+3,x
    sbc.b gfx_work_1+1
    sta.w enemy_leader_distance_y,x
.L92:
    inx
    cpx.w #$0008
    bne .L91
.L93:
    tdc
    tax
    tay
    sty.b gfx_work_1
    sty.b gfx_work_2
    rep #$20
.L94:
    lda.l special_enemy_table,x
    bmi .L98
    cmp.w enemy_kinds,y
    bne .L97
    lda.l special_enemy_table+2,x
    cmp.w #$0003
    bne .L95
    lda.w #$0001
    sta.b gfx_work_1
    bra .L97
.L95:
    cmp.w #$0004
    bne .L96
    sta.b gfx_work_2
    bra .L97
.L96:
    sta.w special_enemy_kind
.L97:
    inx
    inx
    inx
    inx
    bra .L94
.L98:
    tdc
    tax
    iny
    iny
    cpy.w #$0010
    bne .L94
    tdc
    sep #$20
    lda.w no_escape
    ora.b gfx_work_1
    sta.w no_escape
    lda.b gfx_work_2
    sta.w joined_enemy_mark
    tdc
    tay
    sty.b gfx_work_1
    sty.b gfx_work_2
    sty.b gfx_work_3
    sty.b gfx_work_4
    sty.b gfx_work_5
.L99:
    ldx.b gfx_work_5
    lda.w enemies_present,x
    beq .L102
    lda.w enemy_hidden,x
    bmi .L102
    rep #$20
    tdc
    tax
.L100:
    lda.w enemy_kinds,y
    cmp.w listed_enemy_kinds,x
    beq .L101
    inx
    inx
    cpx.w #$0006
    bne .L100
    ldx.b gfx_work_4
    sta.w listed_enemy_kinds,x
    inc.b gfx_work_4
    inc.b gfx_work_4
.L101:
    inc.b gfx_work_1,x
    tdc
    sep #$20
.L102:
    inc.b gfx_work_5
    iny
    iny
    cpy.w #$0010
    bne .L99
    lda.b gfx_work_1
    sta.w enemy_kind_counts
    lda.b gfx_work_2
    sta.w enemy_kind_counts+1
    lda.b gfx_work_3
    sta.w enemy_kind_counts+2
    tdc
    tax
    stx.b gfx_work_1
.L103:
    ldx.b gfx_work_1
    lda.w listed_enemy_kinds+1,x
    bmi .L106
    rep #$20
    lda.w listed_enemy_kinds,x
    asl a
    asl a
if !JP == 0
    sta.b gfx_work_2
endif
    asl a
if !JP == 0
    clc
    adc.b gfx_work_2
    sec
    sbc.w listed_enemy_kinds,x
endif
    tax
if !JP == 0
    lda.l enemy_names,x
    sta.w text_letters
    lda.l enemy_names+2,x
    sta.w text_letters+2
endif
    lda.l enemy_names+4,x
if !JP == 0
    sta.w text_letters+4
else
    sta.w text_letters
endif
    lda.l enemy_names+6,x
if !JP == 0
    sta.w text_letters+6
else
    sta.w text_letters+2
endif
    lda.l enemy_names+8,x
if !JP == 0
    sta.w text_letters+8
else
    sta.w text_letters+4
endif
    lda.l enemy_names+10,x
if !JP == 0
    sta.w text_letters+10
else
    sta.w text_letters+6
endif
    tdc
if !JP == 0
    sta.w text_letters+11
else
    sta.w text_letters+8
endif
    sep #$20
    jsr.w BattleGfxSplitText
    lda.b gfx_work_1
    asl a
    asl a
if !JP == 0
    sta.b gfx_work_2
endif
    asl a
if !JP == 0
    clc
    adc.b gfx_work_2
endif
    tay
    tdc
    tax
.L104:
    lda.w text_letters,x
    sta.w enemy_name_rows,y
    iny
    inx
    cpx.w #ver($000C,$0008)
    bne .L104
    tdc
    tax
.L105:
    lda.w text_marks,x
    sta.w enemy_name_rows,y
    iny
    inx
    cpx.w #ver($000C,$0008)
    bne .L105
.L106:
    inc.b gfx_work_1
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$06
    bne .L103
    rtl

; @routine CC:F063 BattleGfxSplitText
; WHAT IT DOES: Splits a short text into the row of its letters and the row of the marks above them.
; HOW: Calls the battle graphics' service number 0, which turns up to 16 letters into two rows of tiles.
; WAITS: no.
; Entry: the text in the text place, ended by 0. Exit: the high byte of A as the service leaves it.
    %at($CCF063, $CCF078)
BattleGfxSplitText:
    tdc
    bra .L1
.L1:
    jsl BattleGfxTextServiceEntry
    rts
