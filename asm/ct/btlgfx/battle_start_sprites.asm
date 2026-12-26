; Battle start, sprites: the sprite table's fixed part, the effects' first tiles and the place in video RAM
; and in work RAM where each battler's picture is kept.

; @routine CC:ED87 BattleGfxStartSprites
; WHAT IT DOES: Prepares the sprites of the battle: the four large sprites that show each of the eleven
; battlers, the first effect tiles, the cursor's sprites, a few colours, and where in video RAM and work RAM
; each battler's picture belongs. It then lets the frame routine send the fonts and window tiles, and waits
; until they are there.
; HOW: The picture places come from tables by battler and by size; size 2, a battler as tall as two, has its
; own numbers, one set for the first enemy and one for the others. If any member wears accessory $A4 or $B8 a
; mark is set that the battle menu reads. At the end the step number of the video RAM copies goes from 0 to
; 1.
; WAITS: until the frame routine has done the three steps of video RAM copies (step number 4).
; Entry: the records of the battle are filled in. Exit: nothing.
    %at($CCED87, $CCED9C)
BattleGfxStartSprites:
    tdc
    tax
    tay
.L1:
    tdc
    sta.w battler_sprites,y
    iny
    sta.w battler_sprites,y
    iny
    lda.l battler_sprite_tiles,x
    sta.w battler_sprites,y
    iny
    inx
    lda.l battler_sprite_tiles,x
    sta.w battler_sprites,y
    iny
    inx
    cpy.w #$00B0
    bne .L1
    tdc
    tax
.L2:
    lda.w fighter_present,x
    beq .L3
    lda.b #$AA
    sta.w battler_sprite_sizes,x
    lda.w battler_sizes,x
    sta.b gfx_work_1
    beq .L3
    inx
    lda.b #$AA
    sta.w battler_sprite_sizes,x
    dec.b gfx_work_1
    beq .L3
    inx
    lda.b #$AA
    sta.w battler_sprite_sizes,x
    dec.b gfx_work_1
    beq .L3
    inx
    lda.b #$AA
    sta.w battler_sprite_sizes,x
    inx
    lda.b #$AA
    sta.w battler_sprite_sizes,x
    inx
    lda.b #$AA
    sta.w battler_sprite_sizes,x
.L3:
    inx
    cpx.w #$000B
    bne .L2
    tdc
    tax
    tay
.L4:
    lda.w enemies_present,x
    bne .L5
    jmp.w .L7
.L5:
    lda.w enemy_palettes,x
    clc
    adc.b #$20
    sta.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    lda.w battler_sizes+3,x
    sta.b gfx_work_2
    bne .L6
    jmp.w .L7
.L6:
    tya
    clc
    adc.b #$10
    tay
    lda.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    inx
    dec.b gfx_work_2
    beq .L7
    tya
    clc
    adc.b #$10
    tay
    lda.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    inx
    dec.b gfx_work_2
    beq .L7
    tya
    clc
    adc.b #$10
    tay
    lda.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    tya
    clc
    adc.b #$10
    tay
    lda.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    tya
    clc
    adc.b #$10
    tay
    lda.b gfx_work_1
    sta.w battler_sprites+51,y
    sta.w battler_sprites+55,y
    sta.w battler_sprites+59,y
    sta.w battler_sprites+63,y
    inx
    inx
    inx
.L7:
    tya
    clc
    adc.b #$10
    tay
    inx
    cpx.w #$0008
    beq .L8
    jmp.w .L4
.L8:
    tdc
    tay
    tax
    lda.b #$10
    sta.b gfx_work_1
.L9:
    lda.b #$10
    sta.b gfx_work_1+1
.L10:
    lda.l effect_tiles_two_planes,x
    sta.w effect_first_tiles,y
    inx
    iny
    dec.b gfx_work_1+1
    bne .L10
    lda.b #$10
    sta.b gfx_work_1+1
    tdc
.L11:
    sta.w effect_first_tiles,y
    iny
    dec.b gfx_work_1+1
    bne .L11
    dec.b gfx_work_1
    bne .L9
    tdc
    tax
    lda.b #$40
    sta.b gfx_work_1
.L12:
    lda.b #$20
    sta.b gfx_work_1+1
.L13:
    lda.l effect_tiles_whole,x
    sta.w effect_first_tiles,y
    inx
    iny
    dec.b gfx_work_1+1
    bne .L13
    dec.b gfx_work_1
    bne .L12
    stz.w sprite_table+2
    stz.w sprite_table+6
    stz.w sprite_table+10
    stz.w sprite_table+14
    lda.b #$32
    sta.w sprite_table+3
    sta.w sprite_table+7
    sta.w sprite_table+11
    sta.w sprite_table+15
    lda.b #$FF
    sta.w sprite_high_table
    stz.w sprite_table
    stz.w sprite_table+4
    stz.w sprite_table+8
    stz.w sprite_table+12
    stz.w sprite_table+1
    stz.w sprite_table+5
    stz.w sprite_table+9
    stz.w sprite_table+13
    tdc
    tax
.L14:
    lda.l window_colour_source,x
    sta.w window_colour_copy,x
    inx
    cpx.w #$0010
    bne .L14
    tdc
    tax
.L15:
    lda.l window_colours_a,x
    sta.w shown_sprite_palettes+90,x
    inx
    cpx.w #$0006
    bne .L15
    tdc
    tax
.L16:
    lda.l window_colours_b,x
    sta.w shown_sprite_palettes+122,x
    inx
    cpx.w #$0006
    bne .L16
    tdc
    tax
    stx.b gfx_work_1
.L17:
    ldx.b gfx_work_1
    lda.w fighter_present,x
    bne .L18
    jmp.w .L23
.L18:
    lda.b gfx_work_1
    asl a
    tay
    lda.w battler_sizes,x
    cmp.b #$02
    beq .L19
    jmp.w .L22
.L19:
    tyx
    cpy.w #$0006
    bne .L20
    lda.b #$00
    sta.w picture_upper_vram,y
    lda.b #$04
    sta.w picture_upper_vram+1,y
    lda.b #$00
    sta.w picture_lower_vram,y
    lda.b #$07
    sta.w picture_lower_vram+1,y
    lda.b #$00
    sta.w picture_upper_sizes,y
    lda.b #$05
    sta.w picture_upper_sizes+1,y
    lda.b #$00
    sta.w picture_lower_sizes,y
    lda.b #$01
    sta.w picture_lower_sizes+1,y
    lda.b #$AD
    sta.w picture_upper_buffers,y
    lda.b #$6B
    sta.w picture_upper_buffers+1,y
    lda.b #$AD
    sta.w picture_lower_buffers,y
    lda.b #$71
    sta.w picture_lower_buffers+1,y
    bra .L21
.L20:
    lda.b #$80
    sta.w picture_upper_vram,y
    lda.b #$06
    sta.w picture_upper_vram+1,y
    lda.b #$80
    sta.w picture_lower_vram,y
    lda.b #$07
    sta.w picture_lower_vram+1,y
    lda.b #$00
    sta.w picture_upper_sizes,y
    lda.b #$01
    sta.w picture_upper_sizes+1,y
    lda.b #$00
    sta.w picture_lower_sizes,y
    lda.b #$05
    sta.w picture_lower_sizes+1,y
    lda.b #$AD
    sta.w picture_upper_buffers,y
    lda.b #$70
    sta.w picture_upper_buffers+1,y
    lda.b #$AD
    sta.w picture_lower_buffers,y
    lda.b #$72
    sta.w picture_lower_buffers+1,y
.L21:
    bra .L23
.L22:
    asl a
    tax
    lda.l picture_upper_size_table,x
    sta.w picture_upper_sizes,y
    lda.l picture_upper_size_table+1,x
    sta.w picture_upper_sizes+1,y
    lda.l picture_lower_size_table,x
    sta.w picture_lower_sizes,y
    lda.l picture_lower_size_table+1,x
    sta.w picture_lower_sizes+1,y
    tyx
    lda.l picture_upper_vram_table,x
    sta.w picture_upper_vram,y
    lda.l picture_upper_vram_table+1,x
    sta.w picture_upper_vram+1,y
    lda.l picture_lower_vram_table,x
    sta.w picture_lower_vram,y
    lda.l picture_lower_vram_table+1,x
    sta.w picture_lower_vram+1,y
    lda.l picture_upper_buffer_table,x
    sta.w picture_upper_buffers,y
    lda.l picture_upper_buffer_table+1,x
    sta.w picture_upper_buffers+1,y
    lda.l picture_lower_buffer_table,x
    sta.w picture_lower_buffers,y
    lda.l picture_lower_buffer_table+1,x
    sta.w picture_lower_buffers+1,y
.L23:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$0B
    beq .L24
    jmp.w .L17
.L24:
    lda.w first_member_accessory
    cmp.b #$A4
    beq .L25
    cmp.b #$B8
    beq .L25
    lda.w second_member_accessory
    cmp.b #$A4
    beq .L25
    cmp.b #$B8
    beq .L25
    lda.w third_member_accessory
    cmp.b #$A4
    beq .L25
    cmp.b #$B8
    bne .L26
.L25:
    inc.w enemy_life_shown
.L26:
    inc.w start_copy_step
.L27:
    lda.w start_copy_step
    cmp.b #$04
    bne .L27
    rtl
