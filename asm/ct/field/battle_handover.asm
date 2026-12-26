; From the map into a battle: who takes part, where everybody stands on the screen, and what else the
; battle program is told. Battles are fought where the enemies are met, on the map's own picture.

; @routine C0:024C FieldPrepareBattle
; WHAT IT DOES: Gets the field ready for the battle a script has asked for, or finds that there is nobody
; to fight.
; HOW: Looks for the enemies on the screen. With none the battle is skipped and the followers are
; gathered again. Otherwise an open window is closed, the battle is told the positions and the map, the
; field's work RAM is put aside, and the leader's tile and facing are kept.
; WAITS: only where there is no enemy: for the vertical blank of one frame.
; Entry: nothing. Exit: true when there is no battle.
    %at($C0024C, $C0024C)
FieldPrepareBattle:
    sep #$10
    jsr.w FieldFindEnemies
    rep #$10
    lda.b enemies_near
    bmi .L2
    lda.b dialogue_step
    beq .L1
    lda.b #$00
    sta.b dialogue_step
    lda.b #$00
    sta.b dialogue_window_place
    stz.b dialogue_window_open_lines
.L1:
    jsr.w FieldTellBattle
    jsr.w FieldKeepMemory
    ldy.b leader_object
    lda.w object_map_column,y
    sta.b arrival_column
    lda.w object_map_row,y
    sta.b arrival_row
    lda.w object_facing,y
    sta.b entry_facing
    clc
    rts
.L2:
    jsr.w FieldGatherParty
    sec
    rts

; @routine C0:038F FieldTellBattle
; WHAT IT DOES: Writes down everything the battle program has to know about the map and those on it.
; HOW: Four parts: the ground, the party, the enemies, the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0038F, $C0038F)
FieldTellBattle:
    jsr.w FieldTellBattleGround
    jsr.w FieldTellBattleParty
    jsr.w FieldTellBattleEnemies
    brl FieldTellBattlePicture

; @routine C0:039B FieldTellBattleGround
; WHAT IT DOES: Gives the battle the ground of the part of the map on the screen, and keeps the palettes.
; HOW: From the view's corner, in map tiles, 16 rows of 16 are copied out of each of two planes of the
; map's properties. The palette copy, 512 bytes, is copied behind itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0039B, $C0039B)
FieldTellBattleGround:
    lda.w view_left
    lsr a
    and.w layer1_column_mask
    sta.b field_scratch_count
    lda.w view_top
    lsr a
    and.w layer1_row_mask
    sta.b field_scratch_row
    xba
    lda.b field_scratch_count
    rep #$20
    clc
    adc.w #$7000
    tax
    ldy.w #$2A23
    lda.w #$000F
    sta.b field_scratch_word
.L1:
    lda.w #$000F
    phb
    mvn $7E,$7E
    plb
    lda.b field_scratch_word
    beq .L2
    dec.b field_scratch_word
    txa
    sec
    sbc.w #$0010
    clc
    adc.w #$0100
    tax
    bra .L1
.L2:
    sep #$20
    lda.b field_scratch_row
    xba
    lda.b field_scratch_count
    rep #$20
    clc
    adc.w #$7040
    tax
    ldy.w #$2B23
    lda.w #$000F
    sta.b field_scratch_word
.L3:
    lda.w #$000F
    phb
    mvn $7E,$7E
    plb
    lda.b field_scratch_word
    beq .L4
    dec.b field_scratch_word
    txa
    sec
    sbc.w #$0010
    clc
    adc.w #$0100
    tax
    bra .L3
.L4:
    ldx.w #$2000
    ldy.w #$2200
    lda.w #$01FF
    phb
    mvn $7E,$7E
    plb
    sep #$20
    rts

; @routine C0:041A FieldTellBattleParty
; WHAT IT DOES: Gives the battle the places of the party's one to three members on the screen.
; HOW: Five bytes each: tile column and row from the view's corner, the pixels inside the tile, and the
; frame. The sprite attributes of each are set to those of a battle, with one bit out of the battle's
; flags.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0041A, $C0041A)
FieldTellBattleParty:
    lda.w view_left
    lsr a
    sta.b field_scratch_count
    lda.w view_top
    lsr a
    sta.b field_scratch_row
    tdc
    xba
    lda.b leader_object
    bmi .L1
    tax
    lda.w object_map_column,x
    sec
    sbc.b field_scratch_count
    sta.l battle_party_places
    lda.w object_screen_x,x
    and.b #$0F
    sta.l battle_party_places+2
    lda.w object_map_row,x
    sec
    sbc.b field_scratch_row
    sta.l battle_party_places+1
    lda.w object_screen_y,x
    and.b #$0F
    sta.l battle_party_places+3
    lda.w object_pose,x
    sta.l battle_party_places+4
    lda.l battle_setup_flags
    and.b #$10
    ora.b #$20
    sta.w object_upper_depth,x
    sta.w object_lower_depth,x
.L1:
    tdc
    xba
    lda.b second_member_object
    bmi .L2
    tax
    lda.w object_map_column,x
    sec
    sbc.b field_scratch_count
    sta.l battle_party_places+5
    lda.w object_screen_x,x
    and.b #$0F
    sta.l battle_party_places+7
    lda.w object_map_row,x
    sec
    sbc.b field_scratch_row
    sta.l battle_party_places+6
    lda.w object_screen_y,x
    and.b #$0F
    sta.l battle_party_places+8
    lda.w object_pose,x
    sta.l battle_party_places+9
    lda.l battle_setup_flags
    and.b #$10
    ora.b #$20
    sta.w object_upper_depth,x
    sta.w object_lower_depth,x
.L2:
    tdc
    xba
    lda.b third_member_object
    bmi .L3
    tax
    lda.w object_map_column,x
    sec
    sbc.b field_scratch_count
    sta.l battle_party_places+10
    lda.w object_screen_x,x
    and.b #$0F
    sta.l battle_party_places+12
    lda.w object_map_row,x
    sec
    sbc.b field_scratch_row
    sta.l battle_party_places+11
    lda.w object_screen_y,x
    and.b #$0F
    sta.l battle_party_places+13
    lda.w object_pose,x
    sta.l battle_party_places+14
    lda.l battle_setup_flags
    and.b #$10
    ora.b #$20
    sta.w object_upper_depth,x
    sta.w object_lower_depth,x
.L3:
    rts

; @routine C0:04ED FieldTellBattleEnemies
; WHAT IT DOES: Gives the battle the enemies found on the screen, six at most.
; HOW: First the eight enemy slots of the battle and the list of their objects are made empty, then each
; object found is entered.
; WAITS: no.
; Entry: the list of objects found, in work RAM. Exit: nothing.
    %at($C004ED, $C004ED)
FieldTellBattleEnemies:
    sep #$10
    lda.w view_left
    lsr a
    sta.b way_from_column
    lda.w view_top
    lsr a
    sta.b way_from_row
    rep #$20
    lda.w #$FFFF
    sta.l battle_enemy_records+5
    sta.l battle_enemy_records+17
    sta.l battle_enemy_records+29
    sta.l battle_enemy_records+41
    sta.l battle_enemy_records+53
    sta.l battle_enemy_records+65
    sta.l battle_enemy_records+77
    sta.l battle_enemy_records+89
    sta.b battle_slot_objects
    sta.b battle_slot_objects+2
    sta.b battle_slot_objects+4
    sta.b battle_slot_objects+6
    sep #$20
    lda.b enemies_near
    bmi .L1
    jsr.w FieldTellBattleEnemy
    lda.b enemies_near+1
    bmi .L1
    jsr.w FieldTellBattleEnemy
    lda.b enemies_near+2
    bmi .L1
    jsr.w FieldTellBattleEnemy
    lda.b enemies_near+3
    bmi .L1
    jsr.w FieldTellBattleEnemy
    lda.b enemies_near+4
    bmi .L1
    jsr.w FieldTellBattleEnemy
    lda.b enemies_near+5
    bmi .L1
    jsr.w FieldTellBattleEnemy
.L1:
    rep #$10
    rts

; @routine C0:0557 FieldTellBattleEnemy
; WHAT IT DOES: Enters one enemy into the battle's list: place, kind, picture and palette.
; HOW: The object's place in sprite memory says which of the battle's slots is its own, 12 bytes each; an
; object past the last of those places is left out. The object is noted under its slot, so that it can be
; found after the battle. For an object with the top bit of its battle flags set, a palette is found
; first.
; WAITS: no.
; Entry: a: the object. Exit: nothing.
    %at($C00557, $C00557)
FieldTellBattleEnemy:
    tay
    lda.w object_first_tile,y
    cmp.b #$C0
    bcc .L1
    rts
.L1:
    lsr a
    lsr a
    lsr a
    pha
    lsr a
    sec
    sbc.b #$04
    sta.b field_scratch_word
    pla
    and.b #$01
    clc
    adc.b field_scratch_word
    sta.w WRMPYA
    tax
    sty.b battle_slot_objects,x
    lda.b #$0C
    sta.w WRMPYB
    nop
    lda.w object_map_column,y
    sec
    sbc.b way_from_column
    ldx.w RDMPYL
    sta.l battle_enemy_records,x
    lda.w object_screen_x,y
    and.b #$0F
    sta.l battle_enemy_records+2,x
    lda.w object_map_row,y
    sec
    sbc.b way_from_row
    sta.l battle_enemy_records+1,x
    lda.w object_screen_y,y
    and.b #$0F
    sta.l battle_enemy_records+3,x
    lda.w object_kind,y
    sta.l battle_enemy_records+5,x
    lda.b #$00
    sta.l battle_enemy_records+6,x
    lda.w object_type,y
    cmp.b #$06
    bne .L2
    lda.w object_size,y
    and.b #$03
    sta.b field_scratch_word
    ora.b #$40
    bra .L3
.L2:
    lda.w object_size,y
    and.b #$03
    sta.b field_scratch_word
.L3:
    sta.b direction_or_pose_wanted
    lda.w object_drawing_state,y
    and.b #$80
    ora.b direction_or_pose_wanted
    sta.l battle_enemy_records+7,x
    lda.b field_scratch_word
    and.b #$07
    cmp.b #$03
    bcc .L4
    lda.b #$00
    bra .L5
.L4:
    lda.w object_pose,y
.L5:
    sta.l battle_enemy_records+4,x
    lda.w object_drawing_state,y
    bpl .L6
    sty.b current_object
    phx
    phy
    jsr.w ObjectFindEnemyPalette
    ply
    plx
.L6:
    lda.w object_palette,y
    lsr a
    sta.l battle_enemy_records+8,x
    lda.w object_tiles_bank,y
    sta.l battle_enemy_records+11,x
    lda.w object_tiles_address+1,y
    sta.l battle_enemy_records+10,x
    lda.w object_tiles_address,y
    sta.l battle_enemy_records+9,x
    rts

; @routine C0:0617 FieldFindEnemies
; WHAT IT DOES: Finds the enemies near enough to fight: those standing on the screen.
; HOW: Goes through the place's objects from the last down to the second; the first is the place itself.
; An object counts if it is shown or marked for battle, is of one of the two enemy types, and stands in
; columns 1 to 14 and rows 1 to 13 of the view. The list ends with $80; 12 fit, and then the end mark
; falls on the byte behind.
; WAITS: no.
; Entry: nothing. Exit: the list, in work RAM.
    %at($C00617, $C00617)
FieldFindEnemies:
    lda.w view_left
    lsr a
    sta.b field_scratch_count
    lda.w view_top
    lsr a
    sta.b field_scratch_row
    ldy.b #$00
    lda.l script_object_count
    asl a
    tax
.L1:
    lda.w object_drawing_state,x
    bmi .L4
    lda.w object_on_screen,x
    bne .L4
.L2:
    dex
    dex
    bne .L1
.L3:
    lda.b #$80
    sta.w enemies_near,y
    rts
.L4:
    lda.w object_type,x
    cmp.b #$05
    beq .L5
    cmp.b #$06
    bne .L2
.L5:
    lda.w object_map_column,x
    sec
    sbc.b field_scratch_count
    beq .L2
    cmp.b #$0F
    bcs .L2
    lda.w object_map_row,x
    sec
    sbc.b field_scratch_row
    beq .L2
    cmp.b #$0E
    bcs .L2
    txa
    sta.w enemies_near,y
    iny
    cpy.b #$0C
    beq .L3
    bra .L2

; @routine C0:066D FieldTellBattlePicture
; WHAT IT DOES: Gives the battle the picture's settings, so that the map looks the same behind it.
; HOW: Writes the bytes the battle puts into the registers: where the three layers' tile maps lie, which
; layers are shown and how they are blended, the fixed colour, the background mode, and the six scroll
; positions, those twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0066D, $C0066D)
FieldTellBattlePicture:
    lda.w bg1_map_page
    ora.w bg1_map_size
    sta.l battle_map_addresses
    lda.w bg2_map_page
    ora.w bg2_map_size
    sta.l battle_map_addresses+1
    lda.w bg3_map_page
    ora.w bg3_map_size
    sta.l battle_map_addresses+2
    lda.b #$00
    sta.l battle_map_addresses+3
    lda.w map_main_layers
    sta.l battle_main_layers
    lda.w map_sub_layers
    sta.l battle_sub_layers
    lda.b #$00
    sta.l battle_main_cut
    sta.l battle_sub_cut
    lda.b #$02
    sta.l battle_mixing_window
    lda.w place_colour_mixing
    sta.l battle_mixing_layers
    lda.b field_fixed_colour
    sta.l battle_fixed_colour
    lda.b #$00
    sta.l battle_mosaic_start
    lda.b #$09
    sta.l battle_background_mode
    lda.b #$00
    sta.l battle_picture_spare
    rep #$20
    lda.w bg1_scroll_across
    sta.l battle_scroll_start
    sta.l battle_scroll_home
    lda.w bg1_scroll_down
    sta.l battle_scroll_start+2
    sta.l battle_scroll_home+2
    lda.w bg2_scroll_across
    sta.l battle_scroll_start+4
    sta.l battle_scroll_home+4
    lda.w bg2_scroll_down
    sta.l battle_scroll_start+6
    sta.l battle_scroll_home+6
    lda.w bg3_scroll_across
    sta.l battle_scroll_start+8
    sta.l battle_scroll_home+8
    lda.w bg3_scroll_down
    sta.l battle_scroll_start+10
    sta.l battle_scroll_home+10
    sep #$20
    rts

; @routine C0:0AFF FieldBattleLineTables
; WHAT IT DOES: Builds the field's line tables for the battle program, which goes on with the field's
; picture.
; HOW: Both of the two buffers are built, with a flag up that tells the tables' routines of the battle.
; Then the channels are set to them.
; WAITS: no.
; Entry: nothing. Exit: the HDMA channels to turn on.
    %at($C00AFF, $C00AFF)
FieldBattleLineTables:
    phd
    phb
    rep #$20
    lda.w #$0100
    tcd
    sep #$30
    lda.b #$00
    pha
    plb
    lda.b #$80
    tsb.b line_table_state
    jsl FieldBuildLineTables
    jsl FieldBuildLineTables
    lda.b #$80
    trb.b line_table_state
    rep #$10
    jsl FieldSetLineChannels
    lda.b line_effect_channels
    plb
    pld
    rtl
