; Where a battle begins and where it ends: clearing its work RAM, and handing places and palettes back to the
; field.

; @routine CF:FB65 BattleGfxOpen
; WHAT IT DOES: The start of a battle: loads the battle's screen, clears the display's work RAM and goes on
; into the battle itself.
; HOW: Two stretches are cleared, words from the top down: the display's big tables, and the second half of
; the first page. If the field asks for it, each member gets a byte that the field has set for the character.
; The registers pushed here are pulled at the battle's end, when the last routine goes back for this one.
; WAITS: only in the routines it calls.
; Entry: nothing. Exit: nothing.
    %at($CFFB65, $CFFB65)
BattleGfxOpen:
    php
    rep #$30
    phb
    phd
    pha
    phx
    phy
    lda.w #$0000
    sep #$20
    rep #$10
    ldx.w #$0000
    phx
    pld
    lda.b #$7E
    pha
    plb
    stz.b battle_frame_awaited
    stz.b battle_frame_awaited_2
    stz.b window_map_waits
    stz.w start_copy_step
    lda.w battle_setup_flags
    and.b #$02
    lsr a
    sta.b window_layout_wanted
    jsl BattleGfxScreenStartEntry
    rep #$20
    ldx.w #ver($7FEB,$7FBB)
.L1:
    stz.w effect_tile_buffer,x
    dex
    dex
    bpl .L1
    ldx.w #$006A
.L2:
    stz.b gfx_work_1,x
    dex
    dex
    bpl .L2
    tdc
    sep #$20
    lda.b #$0F
    sta.b battle_wanted_brightness
    lda.w battle_setup_flags
    and.b #$10
    ora.b #$20
    sta.w sprite_priority_bits
    lda.l party_extra_flags
    and.b #$01
    sta.w member_extra_on
    beq .L4
    ldy.w #$0002
.L3:
    lda.w party_members,y
    and.b #$07
    tax
    lda.l party_extra_marks,x
    sta.w fighter_sits_out,y
    dey
    bpl .L3
    lda.l party_extra_flags
    and.b #$02
    eor.b #$02
    sta.w no_escape
.L4:
    jml BattleEnter

; @routine CF:FBE5 BattleGfxClose
; WHAT IT DOES: The end of a battle: gives the party its own colours back, tells the field where everybody
; stands and which way they look, keeps the menus' pointers, and lifts everybody who has fallen to 1 hit
; point.
; HOW: It lets frames go by until all four sets of figure tiles have been sent, so that the pictures are
; whole. The party's records on the field's side are five bytes long and the enemies' twelve. Seven character
; records are looked at for hit points. At the end it pulls what the battle's start had pushed and goes back
; for it.
; WAITS: for the vertical blank, a frame at a time.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFFBE5, $CFFBE5)
BattleGfxClose:
    ldx.w #$0002
    stx.b gfx_work_1
.L1:
    ldx.b gfx_work_1
    stz.w member_glow,x
    lda.w battler_palettes,x
    asl a
    asl a
    asl a
    asl a
    tay
    ldx.w #$0018
.L2:
    lda.w sprite_palettes+2,y
    sta.w shown_sprite_palettes+2,y
    iny
    dex
    bne .L2
    dec.b gfx_work_1
    bpl .L1
    tdc
    tax
    tay
.L3:
    lda.w fighter_x,x
    jsr.w BattleGfxWholeTiles
    sta.w battle_party_places,y
    lda.w fighter_x,x
    and.b #$0F
    sta.w battle_party_places+2,y
    lda.w fighter_y,x
    jsr.w BattleGfxWholeTiles
    sta.w battle_party_places+1,y
    lda.w fighter_y,x
    and.b #$0F
    sta.w battle_party_places+3,y
    lda.w shown_directions,x
    sta.w battle_party_places+4,y
    tya
    clc
    adc.b #$05
    tay
    inx
    cpx.w #$0003
    bne .L3
    tdc
    tax
    tay
.L4:
    lda.w fighter_x+3,x
    jsr.w BattleGfxWholeTiles
    sta.w battle_enemy_records,y
    lda.w fighter_x+3,x
    and.b #$0F
    sta.w battle_enemy_records+2,y
    lda.w fighter_y+3,x
    jsr.w BattleGfxWholeTiles
    sta.w battle_enemy_records+1,y
    lda.w fighter_y+3,x
    and.b #$0F
    sta.w battle_enemy_records+3,y
    lda.w shown_directions+3,x
    sta.w battle_enemy_records+4,y
    tya
    clc
    adc.b #$0C
    tay
    inx
    cpx.w #$0008
    bne .L4
    ldx.w #$0002
.L5:
    lda.w party_members,x
    bmi .L7
    asl a
    asl a
    tay
    lda.w keep_command_cursor
    beq .L6
    lda.w recalled_command_cursors,x
    sta.w kept_menu_cursors,y
.L6:
    lda.w keep_list_cursors
    beq .L7
    lda.w recalled_tech_scrolls,x
    sta.w kept_menu_cursors+1,y
    lda.w recalled_tech_rows,x
    sta.w kept_menu_cursors+2,y
    lda.w recalled_techs,x
    sta.w kept_menu_cursors+3,y
.L7:
    dex
    bpl .L5
    lda.w keep_list_cursors
    beq .L8
    lda.w item_list_top
    sta.w kept_item_list_top
    lda.w item_hand_row
    sta.w kept_item_hand_row
.L8:
    stz.b figure_tiles_allowed
    jsr.w BattleGfxCloseWaitFrame
    inc.b figure_tiles_allowed
    jsr.w BattleGfxCloseWaitFrame
    lda.b figure_tile_turn
    cmp.b #$03
    bne .L8
    stz.b figure_tiles_allowed
    lda.b #$FF
    sta.w sprite_high_table
    jsr.w BattleGfxCloseWaitFrame
    rep #$20
    ldy.w #$000C
.L9:
    tyx
    lda.l character_record_places,x
    tax
    lda.w character_hit_points,x
    bne .L10
    inc.w character_hit_points,x
.L10:
    dey
    dey
    bpl .L9
    tdc
    sep #$20
    jsl BattleGfxScreenEndEntry
    ply
    plx
    rep #$30
    pla
    pld
    plb
    plp
    rtl

; @routine CF:FCF6 BattleGfxWholeTiles
; WHAT IT DOES: Turns a place in points into whole tiles of sixteen.
; HOW: The high four bits.
; WAITS: no.
; Entry: a, the place. Exit: the tiles.
    %at($CFFCF6, $CFFCF6)
BattleGfxWholeTiles:
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine CF:FCFB BattleGfxCloseWaitFrame
; WHAT IT DOES: Waits until the battle's next frame has been made.
; HOW: Sets a flag that the frame's work clears.
; WAITS: for the vertical blank's work to clear the flag.
; Entry: nothing. Exit: nothing.
    %at($CFFCFB, $CFFCFB)
BattleGfxCloseWaitFrame:
    inc.b battle_frame_awaited
.L1:
    lda.b battle_frame_awaited
    bne .L1
    rts
