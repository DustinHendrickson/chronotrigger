; The end of a defeated enemy: its picture dissolves, a few points of each tile at a time.

; @routine CD:0043 BattleGfxDissolveBattler
; WHAT IT DOES: Makes a defeated battler vanish. An ordinary one dissolves with a sound; one that is marked
; for it first dissolves and then a screen effect follows; others vanish in a screen effect alone.
; HOW: It first lets the frames pass until the running screen effect has given back its tiles. In a battle
; with a special enemy a marked battler gets the dissolve and effect $40, unless bit 4 of a battle setting
; says to dissolve only. Otherwise bit 0 of the battler's own mark picks effect $38 instead of the plain
; dissolve.
; WAITS: for the running effect's tiles, then for the dissolve or the effect.
; Entry: a the battler; its high byte goes into the table indexes. Exit: A's high byte.
    %at($CD0043, $CD0043)
BattleGfxDissolveBattler:
    sta.w dissolving_battler
.L1:
    jsr.w BattleGfxWaitFrameWithMenus
    jsl BattleGfxScreenWork
    lda.w layers_to_restore
    bne .L1
    lda.w special_enemy_kind
    beq .L2
    cmp.b #$02
    beq .L2
    lda.w battle_scene_marks
    and.b #$10
    bne .L3
    lda.w dissolving_battler
    tax
    lda.w special_enemy_parts,x
    beq .L2
    lda.w fighter_x,x
    tax
    jsl BattleGfxDissolve
    lda.b #$40
    jsl BattleGfxPlayScreenEffect
    lda.w screen_layers
    and.b #$FE
    sta.l story_layers_left
    rtl
.L2:
    lda.w dissolving_battler
    tax
    lda.w battler_vanish_marks_base,x
    and.b #$01
    beq .L3
    lda.b #$38
    jmp.w BattleGfxPlayScreenEffect
.L3:
    lda.w dissolving_battler
    tax
    lda.w fighter_x,x
    tax
    lda.b #$95
    jsr.w BattleGfxPlaySound

; @routine CD:00A0 BattleGfxDissolve
; WHAT IT DOES: Dissolves a battler's picture in 32 steps and sends it to video RAM after each.
; HOW: In an ordinary battle a colour change is started for the field's colour routine as well. It waits 10
; frames. Each step clears two of the 64 points of every tile twice, then sends the picture; its size, its
; place in work RAM and in video RAM come from tables by size class and battler.
; WAITS: 10 frames, then as long as each transfer takes.
; Entry: the battler is noted; a, of which only the high byte counts. Exit: A's high byte.
    %at($CD00A0, $CD00A0)
BattleGfxDissolve:
    lda.b #$07
    sta.w dissolve_pattern
    lda.w special_enemy_kind
    bne .L2
    ldx.w #$0009
.L1:
    lda.l dissolve_colour_change,x
    sta.w ordered_fade,x
    dex
    bne .L1
    lda.w colour_order
    ora.b #$80
    sta.w colour_order
.L2:
    lda.b #$0A
    jsr.w BattleGfxWaitFrames
    stz.w dissolve_step
    stz.w dissolve_point
.L3:
    jsr.w BattleGfxDissolveStep
    jsr.w BattleGfxDissolveStep
    lda.w dissolving_battler
    tax
    lda.w battler_sizes,x
    rep #$20
    asl a
    tax
    lda.l dissolve_picture_sizes,x
    sta.b shake_setting
    lda.w dissolving_battler
    and.w #$00FF
    asl a
    tax
    lda.l dissolve_picture_vram,x
    tay
    lda.l dissolve_picture_places,x
    tax
    tdc
    sep #$20
    lda.b #$7E
    jsr.w BattleGfxSendInParts
    jsl BattleGfxScreenWork
    inc.w dissolve_step
    lda.w dissolve_step
    cmp.b #$20
    bne .L3
    rtl

; @routine CD:010A BattleGfxDissolveStep
; WHAT IT DOES: Clears one more point in every tile of the battler's picture.
; HOW: The point's number goes on by a number from a table of eight, so the points vanish scattered. Its low
; three bits are the column, which gives the mask, the next three the row. A picture can lie in two pieces;
; the piece table goes by size class, and the first big enemy has an entry of its own.
; WAITS: no.
; Entry: a, of which only the high byte counts. Exit: A's high byte 0.
    %at($CD010A, $CD010A)
BattleGfxDissolveStep:
    lda.w dissolving_battler
    tax
    stx.b tile_unpack_pointer_bank
    lda.w battler_sizes,x
    cmp.b #$02
    bne .L1
    cpx.w #$0006
    bne .L1
    lda.b #$05
.L1:
    tax
    stx.b shake_setting
    lda.w dissolve_pattern
    and.b #$07
    tax
    lda.w dissolve_point
    clc
    adc.l dissolve_steps,x
    sta.w dissolve_point
    rep #$20
    pha
    and.w #$0007
    asl a
    tax
    lda.l dissolve_masks,x
    sta.b first_tile_set
    pla
    and.w #$0038
    lsr a
    lsr a
    sta.b tile_palette_bit
    tdc
    sep #$20
    ldx.w #$0000
    jsr.w BattleGfxClearPointInTiles
    ldx.w #$0004

; @routine CD:0154 BattleGfxClearPointInTiles
; WHAT IT DOES: Clears one point in all tiles of one piece of a battler's picture.
; HOW: The piece's offset and number of tiles come from a table by size class. In each tile of 32 bytes the
; two words of the point's row are masked.
; WAITS: no.
; Entry: x the piece's offset in its table entry: 0 or 4. Exit: 0.
    %at($CD0154, $CD0154)
BattleGfxClearPointInTiles:
    stx.b screen_scratch_offset
    lda.b shake_setting
    asl a
    asl a
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.b screen_scratch_offset
    tax
    lda.l dissolve_picture_pieces,x
    sta.b screen_scratch_offset
    lda.l dissolve_picture_pieces+2,x
    sta.b tile_unpack_pointer
    lda.b tile_unpack_pointer_bank
    asl a
    tax
    lda.l dissolve_picture_places,x
    clc
    adc.b screen_scratch_offset
    clc
    adc.b tile_palette_bit
    tax
.L1:
    lda.w gfx_scratch_00,x
    and.b first_tile_set
    sta.w gfx_scratch_00,x
    lda.w window_last_line,x
    and.b first_tile_set
    sta.w window_last_line,x
    txa
    clc
    adc.w #$0020
    tax
    dec.b tile_unpack_pointer
    bne .L1
    tdc
    sep #$20
    rts
