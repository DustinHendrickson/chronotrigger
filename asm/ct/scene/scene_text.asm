; Lines of text made of sprites: letters of different widths, small and tall.

; @routine 7E:64BF SceneFutureDrawText
; WHAT IT DOES: A frame task: draws the words that say the future refused to change.
; HOW: Hands the text to the routine for text.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E64BF, $7E644F)
SceneFutureDrawText:
    ldx.w #ver($6644,$65D4)
    jmp.w SceneTextDraw

; @routine 7E:64C5 SceneTextEnd
; WHAT IT DOES: The end of a text drawn with sprites: keeps the next free place in the sprite list.
; HOW: One store.
; WAITS: no.
; Entry: y the place. Exit: nothing.
    %ram_at($7E64C5, $7E6455)
SceneTextEnd:
    sty.b sprite_list_next
    plb
    plp
    rts

; @routine 7E:64CA SceneTextDraw
; WHAT IT DOES: Draws a text with sprites, letter by letter.
; HOW: 0 sets the place of the text by the two bytes after it, a stroke begins the next line at the same
; column, a space is 8 dots, and an at sign ends the text. The place is kept in the routine's own
; instructions, so a text that names none goes where the last one began. A table gives each letter's width,
; another its tile. A wide letter is one large sprite; a narrow one is two small ones.
; WAITS: no.
; Entry: text where it lies. Exit: x the place after the text, y the next free place in the sprite list.
    %ram_at($7E64CA, $7E645A)
SceneTextDraw:
    php
    tdc
    xba
    sep #$20
    ldy.b sprite_list_next
    pea.w $007E
    plb
    lda.b #$00
    sta.b sprite_offset_x
    lda.b #$00
    sta.b sprite_offset_y
.L1:
    lda.w scene_over_or_bank_start,x
    inx
    cmp.b #$40
    beq SceneTextEnd
    cmp.b #$00
    bne .L2
    lda.w scene_over_or_bank_start,x
    inx
    sta.w text_column
    sta.b sprite_offset_x
    lda.w scene_over_or_bank_start,x
    inx
    sta.w text_line
    sta.b sprite_offset_y
    bra .L1
.L2:
    cmp.b #$2F
    bne .L3
    lda.w text_column
    sta.b sprite_offset_x
    lda.b sprite_offset_y
    clc
    adc.b #$10
    sta.b sprite_offset_y
    bra .L1
.L3:
    cmp.b #$20
    bne .L4
    lda.b sprite_offset_x
    clc
    adc.b #$08
    sta.b sprite_offset_x
    bra .L1
.L4:
    phx
    tax
    lda.w letter_tiles,x
    sta.w sprite_table+2,y
    lda.b #$3E
    sta.w sprite_table+3,y
    lda.b sprite_offset_x
    sta.w sprite_table,y
    lda.b sprite_offset_y
    sta.w sprite_table+1,y
    lda.w letter_widths,x
    cmp.b #$09
    bmi .L7
    sec
    adc.b sprite_offset_x
    sta.b sprite_offset_x
    lda.b (sprite_bits_next)
    lsr a
    sec
.L5:
    ror a
    sta.b (sprite_bits_next)
    plx
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L6
    rep #$20
    inc.b sprite_bits_next
    sep #$20
.L6:
    jmp.w .L1
.L7:
    lda.b (sprite_bits_next)
    lsr a
    lsr a
    sta.b (sprite_bits_next)
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L8
    rep #$20
    inc.b sprite_bits_next
    sep #$20
.L8:
    lda.b sprite_offset_x
    sta.w sprite_table,y
    lda.b sprite_offset_y
    clc
    adc.b #$08
    sta.w sprite_table+1,y
    lda.w sprite_before_tile,y
    clc
    adc.b #$10
    sta.w sprite_table+2,y
    lda.w sprite_before_attributes,y
    sta.w sprite_table+3,y
    lda.w letter_widths,x
    sec
    adc.b sprite_offset_x
    sta.b sprite_offset_x
    lda.b (sprite_bits_next)
    lsr a
    clc
    bra .L5
