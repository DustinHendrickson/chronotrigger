; The animation scripts' command that lets the numbers of damage and healing jump up over the fighters.

; @routine C1:5ADB BattleGfxScriptNumbers
; WHAT IT DOES: The six commands of the script that show the numbers of damage and healing over all
; fighters. The script stays at the command until they have jumped and gone.
; HOW: It takes three steps. In the first frame the sprites are cleared and the colours set, in the second
; the numbers are made, after that it waits for the frame's work, which moves them. An
; action can hit up to six times; each command takes its own set of amounts and kinds.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15ADB, $C15B60)
BattleGfxScriptNumbers:
    lda.w numbers_shown
    bne .L5
    inc.w numbers_shown
    ldx.w #$00AF
    lda.b #$F0
.L1:
    sta.w number_sprites,x
    dex
    bpl .L1
    ldx.w #$000A
.L2:
    stz.w number_ninth_bits,x
    dex
    bpl .L2
    stz.w colour_loop_on
    stz.w colour_loop_on+1
    stz.w colour_loop_on+2
    stz.w colour_loop_on+3
    tdc
    tay
.L3:
    lda.w window_colour_copy,y
    sta.w shown_sprite_palettes,y
    iny
    cpy.w #$0008
    bne .L3
    tdc
    tay
.L4:
    lda.w window_colour_copy+8,y
    sta.w shown_sprite_palettes+128,y
    iny
    cpy.w #$0008
    bne .L4
    tdc
    jmp.w BattleGfxScriptAdvance
.L5:
    lda.w numbers_shown
    cmp.b #$01
    beq .L6
    jmp.w .L23
.L6:
    stz.w number_bounce_step
    inc.w numbers_shown
    lda.w anim_script_command
    and.b #$07
    sta.w number_hit
    tax
    lda.l number_set_offsets,x
    tax
    stx.b gfx_work_1
    tdc
    tay
    sty.b gfx_work_2
    sty.b gfx_work_8
.L7:
    lda.b #$31
    sta.b gfx_work_10
    lda.w fighter_has_body_middle,y
    bne .L8
    lda.w fighter_x,y
    sta.b gfx_work_9
    lda.w fighter_y,y
    sta.b gfx_work_9+1
    bra .L9
.L8:
    clc
    lda.w fighter_x,y
    adc.w fighter_body_dx,y
    sta.b gfx_work_9
    clc
    lda.w fighter_y,y
    adc.w fighter_body_dy,y
    sta.b gfx_work_9+1
.L9:
    ldx.b gfx_work_1
    lda.w shown_number_kinds,x
    bne .L10
    jmp.w .L20
.L10:
    cmp.b #$05
    bne .L11
    lda.b #$90
    sta.w number_digit_tiles
    sta.w printed_digits
    sta.w printed_digits+1
    lda.b #$9A
    sta.w printed_digits+2
    lda.b #$9B
    sta.w printed_digits+3
    lda.b #$02
    sta.b gfx_work_11
    bra .L14
.L11:
    cmp.b #$03
    beq .L13
    cmp.b #$01
    beq .L12
    lda.b #$01
    sta.w shadow_off,y
    lda.w shown_number_kinds,x
    cmp.b #$02
    bne .L13
.L12:
    lda.b #$39
    sta.b gfx_work_10
.L13:
    rep #$20
    lda.w number_records,x
    sta.w number_to_print
    jsl BattleGfxNumberTiles
    sep #$20
    stz.b gfx_work_11
    lda.w printed_digits
    cmp.b #$90
    bne .L14
    inc.b gfx_work_11
    lda.w printed_digits+1
    cmp.b #$90
    bne .L14
    inc.b gfx_work_11
    lda.w printed_digits+2
    cmp.b #$90
    bne .L14
    inc.b gfx_work_11
.L14:
    lda.b gfx_work_11
    asl a
    asl a
    tax
    lda.l digit_columns,x
    sta.b gfx_work_11
    lda.l digit_columns+1,x
    sta.b script_command_mode
    lda.l digit_columns+2,x
    sta.b gfx_work_7
    lda.l digit_columns+3,x
    sta.b gfx_work_7+1
    lda.b #$55
    sta.b gfx_work_3
    ldx.b gfx_work_2
    lda.w printed_digits
    cmp.b #$90
    beq .L15
    lda.w printed_digits
    sta.w number_sprites+2,x
    clc
    lda.b gfx_work_9
    adc.b gfx_work_11
    sta.w number_sprites,x
    lda.b gfx_work_9+1
    sta.w number_sprites+1,x
    lda.b gfx_work_10
    sta.w number_sprites+3,x
    lda.b gfx_work_3
    and.b #$FC
    sta.b gfx_work_3
.L15:
    inx
    inx
    inx
    inx
    lda.w printed_digits+1
    cmp.b #$90
    bne .L16
    lda.w printed_digits
    cmp.b #$90
    beq .L17
.L16:
    lda.w printed_digits+1
    sta.w number_sprites+2,x
    clc
    lda.b gfx_work_9
    adc.b script_command_mode
    sta.w number_sprites,x
    lda.b gfx_work_9+1
    sta.w number_sprites+1,x
    lda.b gfx_work_10
    sta.w number_sprites+3,x
    lda.b gfx_work_3
    and.b #$F3
    sta.b gfx_work_3
.L17:
    inx
    inx
    inx
    inx
    lda.w printed_digits+2
    cmp.b #$90
    bne .L18
    lda.w printed_digits+1
    cmp.b #$90
    bne .L18
    lda.w printed_digits
    cmp.b #$90
    beq .L19
.L18:
    lda.w printed_digits+2
    sta.w number_sprites+2,x
    clc
    lda.b gfx_work_9
    adc.b gfx_work_7
    sta.w number_sprites,x
    lda.b gfx_work_9+1
    sta.w number_sprites+1,x
    lda.b gfx_work_10
    sta.w number_sprites+3,x
    lda.b gfx_work_3
    and.b #$CF
    sta.b gfx_work_3
.L19:
    inx
    inx
    inx
    inx
    lda.w printed_digits+3
    sta.w number_sprites+2,x
    clc
    lda.b gfx_work_9
    adc.b gfx_work_7+1
    sta.w number_sprites,x
    lda.b gfx_work_9+1
    sta.w number_sprites+1,x
    lda.b gfx_work_10
    sta.w number_sprites+3,x
    lda.b gfx_work_3
    and.b #$3F
    sta.b gfx_work_3
    inx
    inx
    inx
    inx
    stx.b gfx_work_2
    lda.b gfx_work_3
    sta.w number_ninth_bits,y
    lda.b #$01
    sta.w number_sprite_marks,y
    bra .L21
.L20:
    clc
    lda.b gfx_work_2
    adc.b #$10
    sta.b gfx_work_2
.L21:
    ldx.b gfx_work_1
    inx
    inx
    inx
    inx
    stx.b gfx_work_1
    iny
    cpy.w #$000B
    beq .L22
    jmp.w .L7
.L22:
    lda.b #$01
    sta.w numbers_bounce
    tdc
    jmp.w BattleGfxScriptAdvance
.L23:
    lda.w numbers_bounce
    beq .L24
    tdc
    jmp.w BattleGfxScriptAdvance
.L24:
    stz.w numbers_shown
    lda.b #$01
    jmp.w BattleGfxScriptAdvance
