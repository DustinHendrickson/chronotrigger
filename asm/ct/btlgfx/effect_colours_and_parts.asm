; An action's moving colours and its sprite parts: each frame they go on to the next entry of their lists.

; @routine CC:F1E7 BattleGfxStepColourLoops
; WHAT IT DOES: Runs the up to four colour loops of an action: each changes one sprite palette, or part of
; one, to the next set of colours when its time is over.
; HOW: A loop has a countdown, a first and a last step. Each step is two bytes in the effect's list: a colour
; set and a byte with the palette part (bits 0 and 1, 8 bytes each) and the size (bit 7: 14 bytes, else 6).
; The set's number times its size is its offset in one of two colour tables.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCF1E7, $CCF1FC)
BattleGfxStepColourLoops:
    tdc
    tax
    stx.b gfx_work_1
.L1:
    ldx.b gfx_work_1
    lda.w colour_loop_on,x
    beq .L6
    dec.w colour_loop_countdowns,x
    bne .L6
    lda.w colour_loop_periods,x
    sta.w colour_loop_countdowns,x
    inc.w colour_loop_steps,x
    clc
    lda.w colour_loop_first,x
    adc.w colour_loop_steps,x
    cmp.w colour_loop_last,x
    bcc .L2
    beq .L2
    stz.w colour_loop_steps,x
    lda.w colour_loop_first,x
.L2:
    asl a
    rep #$21
    adc.w action_colour_list
    tax
    tdc
    sta.b gfx_work_2
    sep #$20
    lda.l enemy_animation_bank,x
    sta.b gfx_work_2
    lda.l enemy_animation_bank+1,x
    sta.b gfx_work_3
    and.b #$03
    asl a
    asl a
    asl a
    tay
    lda.b gfx_work_3
    bmi .L4
    lda.b #$06
    sta.b byte_factor_1
    lda.b gfx_work_2
    sta.b byte_factor_2
    jsr.w BattleGfxMultiplyBytes
    ldx.b byte_product
.L3:
    lda.l small_colour_sets,x
    sta.w shown_sprite_palettes+2,y
    inx
    iny
    dec.b byte_factor_1
    bne .L3
    bra .L6
.L4:
    lda.b #$0E
    sta.b byte_factor_1
    lda.b gfx_work_2
    sta.b byte_factor_2
    jsr.w BattleGfxMultiplyBytes
    ldx.b byte_product
.L5:
    lda.l large_colour_sets,x
    sta.w shown_sprite_palettes+2,y
    inx
    iny
    dec.b byte_factor_1
    bne .L5
.L6:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$04
    beq .L7
    jmp.w .L1
.L7:
    rtl

; @routine CC:F278 BattleGfxStepParts
; WHAT IT DOES: Counts down the eight sprite parts of an action and moves those whose time is over on to
; their next picture.
; HOW: First all running countdowns go down by one, then every running part at 0 takes its next entry.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCF278, $CCF28D)
BattleGfxStepParts:
    tdc
    tax
.L1:
    lda.w sprite_animation,x
    beq .L2
    lda.w sprite_picture_time,x
    beq .L2
    dec.w sprite_picture_time,x
.L2:
    inx
    cpx.w #$0008
    bne .L1
    tdc
    tax
    stx.b gfx_work_1
.L3:
    ldx.b gfx_work_1
    lda.w sprite_animation,x
    beq .L4
    lda.w sprite_picture_time,x
    bne .L4
    jsr.w BattleGfxNextPartPicture
.L4:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$08
    bne .L3
    rtl

; @routine CC:F2A9 BattleGfxNextPartPicture
; WHAT IT DOES: Takes the next entry of one sprite part's list: its picture, its place beside the part's own
; place and how long it stays.
; HOW: The entry has 4 bytes: picture (bits 0 to 4) and end mark (bits 5 to 7), x, y, and time (bit 7:
; mirrored). Its place is the part's list base, plus the list's number times its length in entries, plus the
; step. At an end mark a part that loops (state 2) starts again next time, any other stops. The list's number
; is compared with another one, but both ways give the same number: the original writes back what it read.
; WAITS: no.
; Entry: the part's number in the loop's counter. Exit: nothing.
    %at($CCF2A9, $CCF2BE)
BattleGfxNextPartPicture:
    ldx.b gfx_work_1
    lda.w sprite_facing,x
    cmp.w sprite_facing_before,x
    beq .L1
    sta.w sprite_facing,x
    bra .L2
.L1:
    lda.w sprite_facing,x
.L2:
    sta.b byte_factor_1
    lda.w sprite_frame_list_marks,x
    asl a
    asl a
    sta.b byte_factor_2
    jsr.w BattleGfxMultiplyBytes
    ldx.b byte_product
    stx.b gfx_work_2
    lda.b gfx_work_1
    asl a
    tay
    sty.b gfx_work_3
    ldx.b gfx_work_1
    clc
    lda.w sprite_animation_step,x
    adc.b #$01
    bne .L4
    lda.w sprite_single_step,x
    beq .L3
    stz.w sprite_animation,x
.L3:
    tdc
.L4:
    sta.w sprite_animation_step,x
    rep #$20
    asl a
    asl a
    clc
    adc.b gfx_work_2
    clc
    adc.w sprite_frame_lists,y
    tax
    tdc
    sep #$20
    stz.b gfx_work_11
    stz.b script_command_mode
    ldy.b gfx_work_1
    lda.l party_animation_bank+3,x
    bpl .L5
    inc.b script_command_mode
    and.b #$7F
.L5:
    sta.w sprite_picture_time,y
    ldy.b gfx_work_3
    lda.l party_animation_bank+1,x
    sta.w sprite_shift_x,y
    bpl .L6
    lda.b #$FF
    bra .L7
.L6:
    tdc
.L7:
    sta.w sprite_shift_x+1,y
    lda.l party_animation_bank+2,x
    sta.w sprite_shift_y,y
    bpl .L8
    lda.b #$FF
    bra .L9
.L8:
    tdc
.L9:
    sta.w sprite_shift_y+1,y
    ldy.b gfx_work_1
    lda.l party_animation_bank,x
    and.b #$E0
    beq .L11
    lda.w sprite_animation,y
    cmp.b #$02
    beq .L10
    tdc
    sta.w sprite_animation,y
    lda.b #$80
    sta.b gfx_work_11
    bra .L11
.L10:
    lda.b #$FF
    sta.w sprite_animation_step,y
.L11:
    lda.l party_animation_bank,x
    and.b #$1F
    ora.b gfx_work_11
    sta.w sprite_pictures,y
    lda.b script_command_mode
    beq .L12
    lda.w sprite_pictures,y
    ora.b #$20
    sta.w sprite_pictures,y
.L12:
    rts

; @routine CC:F365 BattleGfxMultiplyBytes
; WHAT IT DOES: Multiplies two bytes for the battle graphics.
; HOW: The hardware multiplier; each factor is also kept where the frame routine can put it back if it
; interrupts.
; WAITS: no.
; Entry: the factors in their two places. Exit: the product in the word behind them, A's high byte 0.
    %at($CCF365, $CCF37A)
BattleGfxMultiplyBytes:
    lda.b byte_factor_1
    sta.b irq_kept_factor_a
    sta.l WRMPYA
    lda.b byte_factor_2
    sta.b irq_kept_factor_b
    sta.l WRMPYB
    rep #$20
    nop
    nop
    lda.l RDMPYL
    sta.b byte_product
    tdc
    sep #$20
    rts
