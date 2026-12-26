; Small services on the fighters' and items' records: an item handed back, a number's digits, a fallen
; enemy.

; @routine CF:FAE2 BattleGfxHandItemBack
; WHAT IT DOES: Puts an item that was held for a party member back in the item list, with one more of it if
; the list has it already.
; HOW: Takes the last member that has one waiting, one a call. The list has 256 entries of five bytes; the
; fourth is the count and stops at 99. An item not in the list goes, with its whole record, to the first
; empty entry; with none empty it would land after the list's end. If the item window is open for somebody it
; is marked to be drawn again.
; WAITS: no.
; Entry: a, high byte used (0 in use); c, handed back when nothing waits. Exit: a, high byte 0, or as it came
; when nothing waits; c, from the last compare.
    %at($CFFAE2, $CFFAE2)
BattleGfxHandItemBack:
    ldy.w #$0002
.L1:
    lda.w member_holds_item,y
    bne .L2
    dey
    bpl .L1
    rtl
.L2:
    sty.b gfx_work_1
    tya
    asl a
    asl a
    asl a
    tax
    stx.b gfx_work_4
    lda.w member_held_item,x
    sta.b gfx_work_3
    tdc
    tay
.L3:
    lda.w held_items,y
    cmp.b gfx_work_3
    beq .L7
    iny
    iny
    iny
    iny
    iny
    cpy.w #$0500
    bne .L3
    tdc
    tay
.L4:
    lda.w held_items,y
    beq .L5
    iny
    iny
    iny
    iny
    iny
    cpy.w #$0500
    bne .L4
.L5:
    lda.b #$05
    sta.b gfx_work_2
.L6:
    lda.w member_held_item,x
    sta.w held_items,y
    inx
    iny
    dec.b gfx_work_2
    bne .L6
    bra .L8
.L7:
    clc
    lda.w held_items+3,y
    adc.b #$01
    cmp.b #$64
    bcs .L8
    sta.w held_items+3,y
.L8:
    ldx.b gfx_work_1
    stz.w member_holds_item,x
    ldx.b gfx_work_4
    stz.w member_held_item,x
    stz.w member_held_item+1,x
    stz.w member_held_item+2,x
    stz.w member_held_item+3,x
    stz.w member_held_item+4,x
    lda.w active_menu_member
    bmi .L9
    lda.w open_window_kind
    cmp.b #$02
    bne .L9
    inc.w item_window_redraw
.L9:
    rtl

; @routine CF:FD9E BattleGfxFindFighter
; WHAT IT DOES: Finds a fighter's battle record, with the hit points and all that counts in the fight.
; HOW: A table of pointers by the fighter's number.
; WAITS: no.
; Entry: a, the fighter, all 16 bits. Exit: the pointer in its scratch place; a, high byte 0; c, the number's
; top bit.
    %at($CFFD9E, $CFFD9E)
BattleGfxFindFighter:
    rep #$20
    asl a
    tax
    lda.l battler_record_places,x
    tax
    tdc
    sep #$20
    stx.b battle_record_offset
    rtl

; @routine CF:FDAD BattleGfxNumberTiles
; WHAT IT DOES: Turns a number into its four digits, as sprite tiles.
; HOW: Takes away thousands, hundreds and tens, counting, and looks the digits up in a table of tiles. The
; number's place is used up. A number over 9,999 would read past the table's ten digits.
; WAITS: no.
; Entry: the number in its place. Exit: a, high byte 0; the four tiles, thousands first.
    %at($CFFDAD, $CFFDAD)
BattleGfxNumberTiles:
    phx
    tdc
    tax
.L1:
    sec
    lda.w number_to_print
    sbc.w #$03E8
    sta.w number_to_print
    inx
    bcs .L1
    clc
    lda.w number_to_print
    adc.w #$03E8
    sta.w number_to_print
    dex
    phx
    tdc
    tax
.L2:
    sec
    lda.w number_to_print
    sbc.w #$0064
    sta.w number_to_print
    inx
    bcs .L2
    clc
    lda.w number_to_print
    adc.w #$0064
    sta.w number_to_print
    dex
    phx
    tdc
    tax
.L3:
    sec
    lda.w number_to_print
    sbc.w #$000A
    sta.w number_to_print
    inx
    bcs .L3
    clc
    lda.w number_to_print
    adc.w #$000A
    dex
    phx
    sep #$20
    tax
    lda.l panel_digit_tiles,x
    sta.w printed_digits+3
    plx
    lda.l panel_digit_tiles,x
    sta.w printed_digits+2
    plx
    lda.l panel_digit_tiles,x
    sta.w printed_digits+1
    plx
    lda.l panel_digit_tiles,x
    sta.w printed_digits
    plx
    rtl

; @routine CF:FE20 BattleGfxRemoveFallen
; WHAT IT DOES: Takes enemies that have been defeated out of the picture.
; HOW: Each enemy marked as fallen is marked as gone and stops walking. If its sprites still have their
; priority and it is not one that stays lying there, its palette is copied to a spare one, of the picture and
; of the colours kept back, it is given that spare palette, and the routine that lets it dissolve is run.
; Hidden enemies are only taken out.
; WAITS: only in the routine for dissolving.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0 after an enemy dissolved, else as it came; c,
; always set.
    %at($CFFE20, $CFFE20)
BattleGfxRemoveFallen:
    ldx.w #$000A
.L1:
    lda.w enemy_defeated,x
    beq .L4
    lda.w fighter_hidden,x
    bne .L3
    inc.w fighter_is_out,x
    stz.w enemy_defeated,x
    stz.w enemy_walk_pauses+5,x
    lda.w battler_priorities,x
    beq .L3
    txa
    sec
    sbc.b #$03
    asl a
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tay
    lda.w battle_enemy_records+7,y
    and.b #$40
    bne .L4
    lda.w battler_palettes,x
    asl a
    asl a
    asl a
    asl a
    tay
    lda.b #$08
    sta.w battler_palettes,x
    phx
    stx.b gfx_work_2
    tdc
    tax
    lda.b #$18
    sta.b gfx_work_1
.L2:
    lda.w shown_sprite_palettes+2,y
    sta.w shown_sprite_palettes+130,x
    sta.w sprite_palettes+130,x
    iny
    inx
    dec.b gfx_work_1
    bne .L2
    lda.b gfx_work_2
    jsl BattleGfxDissolveEntry
    plx
.L3:
    stz.w fighter_present,x
.L4:
    dex
    cpx.w #$0002
    bne .L1
    rtl
