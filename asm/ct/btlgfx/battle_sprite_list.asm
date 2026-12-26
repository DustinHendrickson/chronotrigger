; The sprite list of a battle: all figures from front to back, each with what belongs to it.
; 
; A sprite drawn earlier covers a later one, so the figures are sorted by how low they stand, the lowest
; first. Around each figure come, in this order, the effects in front of it (or its state's mark, or its
; damage number), the figure, the effects behind it, its shadow and its trail.
; 
; In the lists here a figure's number begins at 12: 12 to 14 are the party, 15 to 22 the enemies. The sorted
; list holds such numbers, with bit 6 set in a figure's ordinary place; without it the entry is one that is
; to stand in front of everything.

; @routine CF:E83A BattleGfxBuildSpriteList
; WHAT IT DOES: Makes the whole sprite list of a frame anew.
; HOW: Lists and sorts the figures, then goes through the list: what lies in front of the figure, its tiles,
; its sprites, what lies behind it, its shadow, and its trail while an action is shown. A figure that is to
; stand in front of everything is drawn at the first of its two entries and gets only its shadow at the
; second. A figure with no sprites gets its shadow alone. The first four sprites are left for the pointer.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFE83A, $CFE83A)
BattleGfxBuildSpriteList:
    ldx.w #$1D00
    phx
    pld
    ldy.w #$000C
    ldx.w #$0000
.L1:
    lda.w enemy_facing_before,y
    beq .L2
    lda.w fighter_y_from_12,y
    sta.b sorted_heights,x
    tya
    ora.b #$40
    sta.b sorted_figures,x
    inx
    lda.w battler_in_front_from_12,y
    sta.w list_in_front_from_12,y
    beq .L2
    lda.b #$01
    sta.w list_in_front_from_12,y
    lda.b #$FE
    sta.b sorted_heights,x
    tya
    sta.b sorted_figures,x
    inx
.L2:
    iny
    cpy.w #$0017
    bne .L1
    dex
    stx.b list_figure_y
    ldy.w #$0000
    lda.b list_figure_y
    beq .L6
.L3:
    tyx
.L4:
    lda.w sorted_heights,y
    cmp.b sorted_heights+1,x
    bcs .L5
    pha
    lda.b sorted_heights+1,x
    sta.w sorted_heights,y
    pla
    sta.b sorted_heights+1,x
    lda.w sorted_figures,y
    pha
    lda.b sorted_figures+1,x
    sta.w sorted_figures,y
    pla
    sta.b sorted_figures+1,x
.L5:
    inx
    cpx.b list_figure_y
    bne .L4
    iny
    cpy.b list_figure_y
    bne .L3
.L6:
    lda.b #$FF
    sta.w sorted_figures+1,y
    ldy.w #$0000
    sty.b list_figure
    sty.b list_figure_bytes
    sty.b sorted_place
    ldy.w #$0010
    sty.b list_next_sprite
.L7:
    ldx.b sorted_place
    lda.b sorted_figures,x
    bpl .L8
    jmp.w .L14
.L8:
    and.b #$1F
    sta.b list_figure
    tax
    lda.b list_in_front_from_12,x
    bpl .L9
    jmp.w .L11
.L9:
    ldx.b list_figure
    lda.b figure_tile_bytes_from_12,x
    bne .L10
    jmp.w .L11
.L10:
    sta.b list_figure_bytes
    jsr.w BattleGfxDrawBefore
    rep #$31
    lda.b list_next_sprite
    adc.w #$0700
    tay
    lda.b list_figure
    asl a
    tax
    lda.l figure_tile_places,x
    tax
    lda.b list_figure_bytes
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b list_groups
    jsr.w BattleGfxCopyTileWords
    jsr.w BattleGfxDrawFigure
    jsr.w BattleGfxDrawBehind
    ldx.b list_figure
    lda.b list_in_front_from_12,x
    beq .L11
    lda.b #$80
    sta.b list_in_front_from_12,x
    bra .L12
.L11:
    jsr.w BattleGfxDrawShadow
.L12:
    lda.w action_playing
    beq .L13
    ldx.b sorted_place
    lda.b sorted_figures,x
    bit.b #$40
    beq .L13
    and.b #$1F
    tax
    lda.w after_image_from_12,x
    beq .L13
    jsr.w BattleGfxDrawTrail
.L13:
    inc.b sorted_place
    jmp.w .L7
.L14:
    ldx.w #$0000
    phx
    pld
    rts

; @routine CF:E92C BattleGfxDrawTrail
; WHAT IT DOES: Draws the four copies that a fast figure leaves behind it, at the four places it was last.
; HOW: Only every so many frames, by a countdown of the figure's own, so that the copies flicker.
; WAITS: no.
; Entry: a, high byte used; x, the figure (from 12). Exit: a, high byte 0 after drawing, else as it came.
    %at($CFE92C, $CFE92C)
BattleGfxDrawTrail:
    stx.b trail_figure
    dec.w after_image_countdown_from_12,x
    bne .L1
    lda.w after_image_delay_from_12,x
    sta.w after_image_countdown_from_12,x
    lda.w after_image_1_x_from_12,x
    sta.b list_sprite_x
    lda.w after_image_1_y_from_12,x
    sta.b list_sprite_x+1
    lda.w after_image_1_x_high_from_12,x
    sta.b list_sprites_left
    lda.w after_image_1_y_high_from_12,x
    sta.b list_sprites_left+1
    jsr.w BattleGfxDrawTrailCopy
    ldx.b trail_figure
    lda.w after_image_2_x_from_12,x
    sta.b list_sprite_x
    lda.w after_image_2_y_from_12,x
    sta.b list_sprite_x+1
    lda.w after_image_2_x_high_from_12,x
    sta.b list_sprites_left
    lda.w after_image_2_y_high_from_12,x
    sta.b list_sprites_left+1
    jsr.w BattleGfxDrawTrailCopy
    ldx.b trail_figure
    lda.w after_image_3_x_from_12,x
    sta.b list_sprite_x
    lda.w after_image_3_y_from_12,x
    sta.b list_sprite_x+1
    lda.w after_image_3_x_high_from_12,x
    sta.b list_sprites_left
    lda.w after_image_3_y_high_from_12,x
    sta.b list_sprites_left+1
    jsr.w BattleGfxDrawTrailCopy
    ldx.b trail_figure
    lda.w after_image_4_x_from_12,x
    sta.b list_sprite_x
    lda.w after_image_4_y_from_12,x
    sta.b list_sprite_x+1
    lda.w after_image_4_x_high_from_12,x
    sta.b list_sprites_left
    lda.w after_image_4_y_high_from_12,x
    sta.b list_sprites_left+1
    jsr.w BattleGfxDrawTrailCopy
.L1:
    rts

; @routine CF:E99C BattleGfxDrawTrailCopy
; WHAT IT DOES: Draws the figure in work once more, at a place from its trail.
; HOW: Copies the numbers of its tiles again, then places the sprites the same way as for the figure itself.
; The place is made from a byte and a sign: a place with its high byte's top bit set lies 256 to the left or
; above. A hidden figure gets no sprites, though its tiles are copied.
; WAITS: no.
; Entry: the place in scratch: across, down, and the high byte of each. Exit: a, high byte 0.
    %at($CFE99C, $CFE99C)
BattleGfxDrawTrailCopy:
    rep #$31
    lda.b list_next_sprite
    adc.w #$0700
    tay
    lda.b list_figure
    asl a
    tax
    lda.l figure_tile_places,x
    tax
    lda.b list_figure_bytes
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b list_groups
    jsr.w BattleGfxCopyTileWords
    lda.w #$0000
    sep #$20
    lda.b list_figure
    tax
    sec
    sbc.b #$0C
    asl a
    asl a
    asl a
    asl a
    tay
    sty.b list_offsets_place
    lda.w fighter_hidden_from_12,x
    beq .L1
    rts
.L1:
    lda.b list_sprite_x
    sta.b list_figure_x
    stz.b list_figure_x+1
    lda.b #$00
    sta.b list_offset_x
    lda.b list_sprites_left
    bmi .L2
    lda.b #$00
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.b list_offset_x+1
    lda.b list_sprite_x+1
    sta.b list_figure_y
    stz.b list_figure_y+1
    lda.b #$00
    sta.b list_offset_y
    lda.b list_sprites_left+1
    bmi .L4
    lda.b #$00
    bra .L5
.L4:
    lda.b #$FF
.L5:
    sta.b list_offset_y+1
    rep #$21
    lda.b list_figure_x
    adc.b list_offset_x
    sta.b list_figure_x
    clc
    lda.b list_figure_y
    adc.b list_offset_y
    sta.b list_figure_y
    lda.w #$0000
    sep #$20
    lda.w attack_reach,x
    ora.w battler_priorities_from_12,x
    sta.b list_attributes+1
    stz.b list_attributes
    lda.w figure_size_from_12,x
    asl a
    tax
    lda.l figure_sprite_counts,x
    tax
    stx.b list_sprites_left
.L6:
    ldy.b list_offsets_place
    ldx.b list_next_sprite
    rep #$21
    lda.w figure_sprite_offsets,y
    adc.b list_figure_x
    sta.b list_sprite_x
    clc
    lda.w figure_sprite_offsets+2,y
    adc.b list_figure_y
    sta.b list_sprite_y
    lda.w sprite_table+2,x
    and.w #$C1FF
    ora.b list_attributes
    sta.w sprite_table+2,x
    lda.w #$0000
    sep #$20
    lda.b list_sprite_x
    sta.w sprite_table,x
    lda.b list_sprite_y
    sta.w sprite_table+1,x
    lda.b list_in_front_from_12
    beq .L7
    lda.b list_sprite_y
    cmp.b #$F0
    bcc .L8
    bra .L9
.L7:
    lda.b list_sprite_x+1
    beq .L9
.L8:
    lda.w sprite_high_offsets,x
    tax
    ldy.b list_next_sprite
    lda.w sprite_high_table,x
    ora.w sprite_high_x_bits,y
    sta.w sprite_high_table,x
.L9:
    ldx.b list_next_sprite
    inx
    inx
    inx
    inx
    stx.b list_next_sprite
    ldy.b list_offsets_place
    iny
    iny
    iny
    iny
    sty.b list_offsets_place
    dec.b list_sprites_left
    bne .L6
    rts

; @routine CF:EA8A BattleGfxDrawShadow
; WHAT IT DOES: Draws the shadow under a figure that has one.
; HOW: One sprite, a little left of the figure and above its foot, tile 2. The list goes on by four sprites
; all the same. A hidden figure has no shadow.
; WAITS: no.
; Entry: a, high byte used; x, the figure (from 12). Exit: a, high byte 0 after drawing, else as it came.
    %at($CFEA8A, $CFEA8A)
BattleGfxDrawShadow:
    lda.w battler_has_shadow_from_12,x
    beq .L1
    lda.w fighter_hidden_from_12,x
    bne .L1
    ldy.b list_next_sprite
    sec
    lda.w battle_field_places,x
    sbc.b #$08
    sta.w sprite_table,y
    sec
    lda.w fighter_y_from_12,x
    sbc.b #$04
    sta.w sprite_table+1,y
    lda.b #$02
    sta.w sprite_table+2,y
    lda.w sprite_priority_bits
    ora.w cursor_sprite_marks
    sta.w sprite_table+3,y
    rep #$21
    tya
    adc.w #$0010
    tay
    sty.b list_next_sprite
    lda.w #$0000
    sep #$20
.L1:
    rts

; @routine CF:EAC5 BattleGfxDrawFigure
; WHAT IT DOES: Places the sprites of the figure in work.
; HOW: Its place plus the offset that jumps and shakes give it, and for each sprite the offset from its
; picture. The kind of picture says how many sprites it has. A sprite off the screen gets its ninth bit set.
; WAITS: no.
; Entry: the figure's number and the next free sprite in scratch. Exit: a, high byte 0.
    %at($CFEAC5, $CFEAC5)
BattleGfxDrawFigure:
    lda.w #$0000
    sep #$20
    lda.b list_figure
    tax
    sec
    sbc.b #$0C
    asl a
    asl a
    asl a
    asl a
    tay
    sty.b list_offsets_place
    lda.w fighter_hidden_from_12,x
    beq .L1
    rts
.L1:
    lda.b battle_field_places,x
    sta.b list_figure_x
    stz.b list_figure_x+1
    lda.w fighter_shift_x_from_12,x
    sta.b list_offset_x
    bmi .L2
    lda.b #$00
    bra .L3
.L2:
    lda.b #$FF
.L3:
    sta.b list_offset_x+1
    lda.b fighter_y_from_12,x
    sta.b list_figure_y
    stz.b list_figure_y+1
    lda.w fighter_shift_y_from_12,x
    sta.b list_offset_y
    bmi .L4
    lda.b #$00
    bra .L5
.L4:
    lda.b #$FF
.L5:
    sta.b list_offset_y+1
    rep #$21
    lda.b list_figure_x
    adc.b list_offset_x
    sta.b list_figure_x
    clc
    lda.b list_figure_y
    adc.b list_offset_y
    sta.b list_figure_y
    lda.w #$0000
    sep #$20
    lda.w attack_reach,x
    ora.w battler_priorities_from_12,x
    sta.b list_attributes+1
    stz.b list_attributes
    lda.w figure_size_from_12,x
    asl a
    tax
    lda.l figure_sprite_counts,x
    tax
    stx.b list_sprites_left
.L6:
    ldy.b list_offsets_place
    ldx.b list_next_sprite
    rep #$21
    lda.w figure_sprite_offsets,y
    adc.b list_figure_x
    sta.b list_sprite_x
    clc
    lda.w figure_sprite_offsets+2,y
    adc.b list_figure_y
    sta.b list_sprite_y
    lda.w sprite_table+2,x
    and.w #$C1FF
    ora.b list_attributes
    sta.w sprite_table+2,x
    lda.w #$0000
    sep #$20
    lda.b list_sprite_x
    sta.w sprite_table,x
    lda.b list_sprite_y
    sta.w sprite_table+1,x
    lda.b list_in_front_from_12
    beq .L7
    lda.b list_sprite_y
    cmp.b #$F0
    bcc .L8
    bra .L9
.L7:
    lda.b list_sprite_x+1
    beq .L9
.L8:
    lda.w sprite_high_offsets,x
    tax
    ldy.b list_next_sprite
    lda.w sprite_high_table,x
    ora.w sprite_high_x_bits,y
    sta.w sprite_high_table,x
.L9:
    ldx.b list_next_sprite
    inx
    inx
    inx
    inx
    stx.b list_next_sprite
    ldy.b list_offsets_place
    iny
    iny
    iny
    iny
    sty.b list_offsets_place
    dec.b list_sprites_left
    bne .L6
    rts

; @routine CF:EB94 BattleGfxCopyTileWords
; WHAT IT DOES: Copies the tile numbers and attributes of up to 32 sprites, four at a time, and leaves their
; places alone.
; HOW: The original writes the eight groups out one after another. It stops after the eighth whatever the
; count.
; WAITS: no.
; Entry: x, the sprites to copy from; y, those to copy to; the number of groups of four in scratch. Exit:
; nothing.
    %at($CFEB94, $CFEB94)
BattleGfxCopyTileWords:
    lda.w by_address+2,x
    sta.w by_address+2,y
    lda.w by_address+6,x
    sta.w by_address+6,y
    lda.w by_address+10,x
    sta.w by_address+10,y
    lda.w by_address+14,x
    sta.w by_address+14,y
    dec.b list_groups
    bne .L1
    rts
.L1:
    lda.w by_address+18,x
    sta.w by_address+18,y
    lda.w by_address+22,x
    sta.w by_address+22,y
    lda.w by_address+26,x
    sta.w by_address+26,y
    lda.w by_address+30,x
    sta.w by_address+30,y
    dec.b list_groups
    bne .L2
    rts
.L2:
    lda.w by_address+34,x
    sta.w by_address+34,y
    lda.w by_address+38,x
    sta.w by_address+38,y
    lda.w by_address+42,x
    sta.w by_address+42,y
    lda.w by_address+46,x
    sta.w by_address+46,y
    dec.b list_groups
    bne .L3
    rts
.L3:
    lda.w by_address+50,x
    sta.w by_address+50,y
    lda.w by_address+54,x
    sta.w by_address+54,y
    lda.w by_address+58,x
    sta.w by_address+58,y
    lda.w by_address+62,x
    sta.w by_address+62,y
    dec.b list_groups
    bne .L4
    rts
.L4:
    lda.w by_address+66,x
    sta.w by_address+66,y
    lda.w by_address+70,x
    sta.w by_address+70,y
    lda.w by_address+74,x
    sta.w by_address+74,y
    lda.w by_address+78,x
    sta.w by_address+78,y
    dec.b list_groups
    bne .L5
    rts
.L5:
    lda.w by_address+82,x
    sta.w by_address+82,y
    lda.w by_address+86,x
    sta.w by_address+86,y
    lda.w by_address+90,x
    sta.w by_address+90,y
    lda.w by_address+94,x
    sta.w by_address+94,y
    dec.b list_groups
    bne .L6
    rts
.L6:
    lda.w by_address+98,x
    sta.w by_address+98,y
    lda.w by_address+102,x
    sta.w by_address+102,y
    lda.w by_address+106,x
    sta.w by_address+106,y
    lda.w by_address+110,x
    sta.w by_address+110,y
    dec.b list_groups
    bne .L7
    rts
.L7:
    lda.w by_address+114,x
    sta.w by_address+114,y
    lda.w by_address+118,x
    sta.w by_address+118,y
    lda.w by_address+122,x
    sta.w by_address+122,y
    lda.w by_address+126,x
    sta.w by_address+126,y
    rts

; @routine CF:EDB8 BattleGfxDrawBefore
; WHAT IT DOES: Draws what lies in front of a figure: its damage number while those are shown, else the
; effects of the action before it, else the mark of its state.
; HOW: Picks one of the three.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFEDB8, $CFEDB8)
BattleGfxDrawBefore:
    lda.w numbers_shown
    beq .L1
    jmp.w BattleGfxDrawDamageNumber
.L1:
    lda.w action_playing
    bne .L2
    lda.w battle_over_mark
    bne .L2
    jmp.w BattleGfxDrawStateMark
.L2:
    sec
    lda.b list_figure
    sbc.b #$0C
    tax
.L3:
    phx
    lda.w sprite_order_marks,x
    beq .L5
    bpl .L5
    phx
    and.b #$7F
    tax
    lda.w sprite_shown,x
    beq .L4
    plx
    jsr.w BattleGfxDrawEffect
    bra .L5
.L4:
    plx
.L5:
    plx
    txa
    clc
    adc.b #$0B
    tax
    cpx.w #$0058
    bcc .L3
    rts

; @routine CF:EDF7 BattleGfxDrawBehind
; WHAT IT DOES: Draws the effects of the action that lie behind a figure.
; HOW: Only while an action is shown and no damage numbers are.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 after drawing, else as it came.
    %at($CFEDF7, $CFEDF7)
BattleGfxDrawBehind:
    lda.w action_playing
    beq .L1
    lda.w numbers_shown
    beq .L2
.L1:
    rts
.L2:
    sec
    lda.b list_figure
    sbc.b #$0C
    tax
.L3:
    phx
    lda.w sprite_order_marks,x
    beq .L5
    bmi .L5
    phx
    and.b #$BF
    tax
    lda.w sprite_shown,x
    beq .L4
    plx
    jsr.w BattleGfxDrawEffect
    bra .L5
.L4:
    plx
.L5:
    plx
    txa
    clc
    adc.b #$0B
    tax
    cpx.w #$0058
    bcc .L3
    rts

; @routine CF:EE2C BattleGfxDrawStateMark
; WHAT IT DOES: Draws the small moving mark at a figure whose state has one.
; HOW: One sprite with four pictures, each shown for the number of frames the state gives; a table has the
; offset, tile and attributes of each.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFEE2C, $CFEE2C)
BattleGfxDrawStateMark:
    ldy.w #$0000
    phy
    pld
    sec
    lda.w list_figure
    sbc.b #$0C
    tax
    lda.w state_mark_on,x
    beq .L2
    lda.w fighter_x,x
    sta.b mover_place
    lda.w fighter_y,x
    sta.b mover_place+1
    dec.w state_mark_countdown,x
    bne .L1
    lda.w state_mark_delay,x
    sta.w state_mark_countdown,x
    inc.w state_mark_picture,x
    lda.w state_mark_picture,x
    cmp.b #$04
    bne .L1
    tdc
    sta.w state_mark_picture,x
.L1:
    lda.w state_mark_picture,x
    asl a
    asl a
    clc
    adc.w state_mark_kind,x
    tax
    ldy.w list_next_sprite
    clc
    lda.l state_mark_sprites,x
    adc.b mover_place
    sta.w sprite_table,y
    clc
    lda.l state_mark_sprites+1,x
    adc.b mover_place+1
    sta.w sprite_table+1,y
    lda.l state_mark_sprites+2,x
    sta.w sprite_table+2,y
    lda.l state_mark_sprites+3,x
    ora.w sprite_priority_bits
    sta.w sprite_table+3,y
    iny
    iny
    iny
    iny
    sty.w list_next_sprite
.L2:
    ldy.w #$1D00
    phy
    pld
    rts

; @routine CF:EE9F BattleGfxDrawDamageNumber
; WHAT IT DOES: Draws the damage number over a figure that has one.
; HOW: Four finished sprites and a byte with their ninth bits, kept for each figure.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($CFEE9F, $CFEE9F)
BattleGfxDrawDamageNumber:
    sec
    lda.b list_figure
    sbc.b #$0C
    tax
    lda.w number_sprite_marks,x
    beq .L2
    ldy.b list_next_sprite
    lda.w sprite_high_offsets,y
    tay
    lda.w number_ninth_bits,x
    sta.w sprite_high_table,y
    txa
    asl a
    asl a
    asl a
    asl a
    tax
    lda.b #$04
    sta.w mover_word_offset
    ldy.b list_next_sprite
.L1:
    lda.w number_sprites,x
    sta.w sprite_table,y
    lda.w number_sprites+1,x
    sta.w sprite_table+1,y
    lda.w number_sprites+2,x
    sta.w sprite_table+2,y
    lda.w number_sprites+3,x
    sta.w sprite_table+3,y
    iny
    iny
    iny
    iny
    inx
    inx
    inx
    inx
    dec.w mover_word_offset
    bne .L1
    sty.b list_next_sprite
.L2:
    rts

; @routine CF:EEEB BattleGfxDrawEffect
; WHAT IT DOES: Draws one effect sprite of the action: a weapon, a flash, a flying thing.
; HOW: The effect's place plus an offset; its present picture gives the number of pieces and where their
; offsets, tiles and attributes lie. The effect's own priority replaces that of the pieces. A piece off the
; screen gets its ninth bit set.
; WAITS: no.
; Entry: a, high byte used (0 in use); x, the link between effect and figure. Exit: a, high byte 0.
    %at($CFEEEB, $CFEEEB)
BattleGfxDrawEffect:
    ldy.w #$0000
    phy
    pld
    lda.w sprite_order_marks,x
    and.b #$07
    tax
    asl a
    tay
    lda.w sprite_priorities,x
    sta.b menu_member_or_priority
    rep #$21
    lda.w sprite_x,y
    adc.w sprite_shift_x,y
    sta.b mover_place
    clc
    lda.w sprite_y,y
    adc.w sprite_shift_y,y
    sta.b mover_goal
    tdc
    sep #$20
    lda.w sprite_picture_time,x
    bne .L1
    jmp.w .L6
.L1:
    lda.w sprite_pictures,x
    and.b #$3F
    tay
    lda.w layout_sprite_counts,y
    asl a
    asl a
    tax
    stx.b mover_word_offset
    rep #$30
    tya
    asl a
    tax
    lda.l layout_offsets,x
    tax
    stx.b mover_now
    ldy.w list_next_sprite
    lda.b mover_word_offset
    pha
    lsr a
    lsr a
    sta.b mover_word_offset
    tdc
    sep #$20
.L2:
    lda.w effect_layouts,x
    rep #$21
    adc.b mover_place
    sta.b mover_long_offset
    sep #$20
    sta.w sprite_table,y
    tdc
    lda.w effect_layouts+1,x
    rep #$21
    adc.b mover_goal
    sta.b mover_near_goal
    sep #$20
    sta.w sprite_table+1,y
    tdc
    lda.w effect_layouts+2,x
    sta.w sprite_table+2,y
    lda.w effect_layouts+3,x
    and.b #$CF
    ora.b menu_member_or_priority
    sta.w sprite_table+3,y
    lda.b mover_near_limit
    beq .L3
    lda.b mover_near_goal
    cmp.b #$F0
    bcc .L4
    bra .L5
.L3:
    lda.b mover_long_offset+1
    beq .L5
.L4:
    lda.w sprite_high_offsets,y
    tax
    lda.w sprite_high_table,x
    ora.w sprite_high_x_bits,y
    sta.w sprite_high_table,x
.L5:
    ldx.b mover_now
    inx
    inx
    inx
    inx
    stx.b mover_now
    iny
    iny
    iny
    iny
    dec.b mover_word_offset
    bne .L2
    rep #$31
    pla
    adc.w list_next_sprite
    sta.w list_next_sprite
    tdc
    sep #$20
.L6:
    ldx.w #$1D00
    phx
    pld
    rts
