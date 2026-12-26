; Healing in the menu: giving hit points and magic points back, and the numbers that jump up over
; the figures.

; @routine C2:8E2D MenuHeal
; WHAT IT DOES: Gives hit points, magic points or both back to the chosen character or to the whole party.
; HOW: The six amounts, three characters for each kind, are first made $FFFF, no number. How much each gets
; is worked out, then the character at $0DBE is healed, or with bit 3 of $0DBD each one in turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28E2D, $C28E2A)
MenuHeal:
    php
    rep #$30
    lda.w #$FFFF
    sta.w shown_hit_points
    ldx.w #lo16(WorldRunScript)
    ldy.w #$0F65
    lda.w #$0009
    mvn $7E,$7E
    sep #$20
    jsr.w MenuHealAmounts
    lda.w target_row
    sta.b member_row
    lda.b #$01
    sta.b menu_work
    lda.w effect_kind
    bit.b #$08
    beq .L1
    lda.b party_count
    sta.b menu_work
    stz.b member_row
.L1:
    jsr.w MenuCopyChosenMember
    lda.b member_row
    asl a
    tax
    ldy.b member_record_place
    lda.w effect_kind
    bit.b #$80
    beq .L2
    jsr.w MenuHealHitPoints
.L2:
    lda.w effect_kind
    bit.b #$40
    beq .L3
    jsr.w MenuHealMagicPoints
.L3:
    inc.b member_row
    dec.b menu_work
    bne .L1
    plp
    rts

; @routine C2:8E82 MenuHealHitPoints
; WHAT IT DOES: Gives one character hit points back.
; HOW: The amount worked out for his row, or his most if everything is to be filled, but not over 999; it is
; kept for the number shown. He never gets above his most.
; WAITS: no.
; Entry: row, twice the character's row; his record. Exit: his hit points.
    %at($C28E82, $C28E7F)
MenuHealHitPoints:
    php
    rep #$30
    lda.b menu_work_22,x
    bit.w effect_strength
    bvc .L1
    lda.w record_most_hit_points,y
.L1:
    cmp.w #$03E7
    bcc .L2
    lda.w #$03E7
.L2:
    sta.w shown_hit_points,x
    clc
    adc.w menu_work+3,y
    cmp.w record_most_hit_points,y
    bcc .L3
    lda.w record_most_hit_points,y
.L3:
    sta.w menu_work+3,y
    plp
    rts

; @routine C2:8EAB MenuHealMagicPoints
; WHAT IT DOES: Gives one character magic points back.
; HOW: Like the hit points, from the second three amounts. All is done with words: the bytes behind the two
; numbers in the record go along in the sums.
; WAITS: no.
; Entry: row, twice the character's row; his record. Exit: his magic points and the byte behind.
    %at($C28EAB, $C28EA8)
MenuHealMagicPoints:
    php
    rep #$30
    lda.b menu_work_28,x
    bit.w effect_strength
    bvc .L1
    lda.w menu_work+9,y
.L1:
    sta.w shown_magic_points,x
    clc
    adc.w menu_work+7,y
    cmp.w menu_work+9,y
    bcc .L2
    lda.w menu_work+9,y
.L2:
    sta.w menu_work+7,y
    plp
    rts

; @routine C2:8ECC MenuHealAmounts
; WHAT IT DOES: Works out how much each of the three characters gets back, for both kinds.
; HOW: The strength at $0DBF times the number at $0DC0. With bit 7 of the strength all six amounts are the
; same. Without it each gets a little more by chance: a number from the table of random numbers, picked by
; the frame count, times the strength and one, divided by 256. With bit 7 of $0DC0 the sum is made negative.
; WAITS: no.
; Entry: nothing. Exit: the last amount.
    %at($C28ECC, $C28EC9)
MenuHealAmounts:
    phb
    php
    sep #$30
    pea.w $0000
    plb
    plb
    lda.w effect_strength
    bpl .L2
    and.b #$7F
    sta.w WRMPYA
    lda.w effect_amount
    and.b #$0F
    sta.w WRMPYB
    xba
    rep #$20
    ldy.b #$0A
    lda.w RDMPYL
.L1:
    sta.w menu_work_22,y
    dey
    dey
    bpl .L1
    jmp.w .L5
.L2:
    sta.w WRMPYA
    lda.w effect_amount
    and.b #$1F
    sta.w WRMPYB
    ldx.w menu_frame_count
    rep #$20
    lda.l random_numbers,x
    sta.b menu_work+2
    lda.l random_numbers_next+1,x
    sta.b menu_work+4
    lda.l random_numbers_next+3,x
    sta.b menu_work+6
    lda.w RDMPYL
    sta.b menu_work+8
    sep #$20
    ldx.b #$05
    ldy.b #$00
    lda.w effect_strength
    inc a
    sta.w WRMPYA
.L3:
    sep #$20
    lda.b menu_work+2,x
    sta.w WRMPYB
    nop
    nop
    rep #$20
    lda.w RDMPYH
    and.w #$00FF
    clc
    adc.b menu_work+8
    bit.w effect_strength
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.w menu_work_22,y
    iny
    iny
    dex
    bpl .L3
.L5:
    plp
    plb
    rts

; @routine C2:8F55 MenuHealAndShow
; WHAT IT DOES: Heals and lets the numbers jump up over the figures.
; HOW: The healing, the colours of the numbers, then the showing.
; WAITS: until the numbers have gone.
; Entry: nothing. Exit: 0.
    %at($C28F55, $C28F52)
MenuHealAndShow:
    php
    rep #$30
    jsr.w MenuHeal
    ldx.w #ver($CB9C,$CA36)
    ldy.w #$9588
    lda.w #$0007
    mvn $7E,$FF
    jsr.w MenuShowNumbers
    plp
    rts

; @routine C2:8F6C MenuShowNumbers
; WHAT IT DOES: Lets the numbers jump up over the figures of those who got something.
; HOW: The digits are sent to the video memory. For each of the party the two amounts are turned into digits;
; whoever has one gets his figure's place on the screen noted at $0F57. $0F5D says which kinds there are. A
; task of its own moves the numbers.
; WAITS: until that task has ended.
; Entry: nothing. Exit: 0.
    %at($C28F6C, $C28F69)
MenuShowNumbers:
    php
    sep #$20
    jsl MenuBarTiles
    ldx.w #ver($FC5A,$FD39)
    jsr.w MenuQueueTransfer
    lda.w target_row
    sta.b member_row
    inc.w palettes_changed
    rep #$30
    stz.w numbers_shown_count
    stz.w number_kinds
    stz.b member_row
    stz.b menu_work
.L1:
    stz.b menu_work+4
    jsr.w MenuHitPointDigits
    jsr.w MenuMagicPointDigits
    lda.b menu_work+4
    beq .L2
    jsr.w MenuCopyChosenMember
    lda.w member_copy
    jsr.w MenuFigureSlot
    ldx.b menu_work
    lda.w figure_place,y
    sta.w number_figure_line,x
    inc.w numbers_shown_count
    inc.b menu_work
    inc.b menu_work
.L2:
    inc.b member_row
    lda.b member_row
    cmp.b party_count
    bcc .L1
    lda.w #lo16(MenuNumbersTask)
    ldx.w #$0038
    jsr.w MenuTaskStart
    plp
.L3:
    jsr.w MenuTaskPause
    lda.b menu_tasks+56
    bne .L3
    rts

; @routine C2:8FCB MenuHitPointDigits
; WHAT IT DOES: Turns the hit points a character got into digits.
; HOW: The amount of the row at $71 is made a decimal number and put into the next place of the same list.
; An amount with its top bit set is none.
; WAITS: no.
; Entry: nothing. Exit: nothing; $04 goes up if there is a number.
    %at($C28FCB, $C28FC8)
MenuHitPointDigits:
    lda.b member_row
    asl a
    adc.w #lo16(WorldRunScript)
    tay
    lda.w menu_work,y
    bmi .L1
    lda.w #$0002
    sta.b number_count
    jsr.w MenuNumberToDecimal
    ldx.b menu_work
    lda.b block_width
    sta.w shown_hit_points,x
    lda.w #$0001
    sta.w number_kinds
    inc.b menu_work+4
.L1:
    rts

; @routine C2:8FEF MenuMagicPointDigits
; WHAT IT DOES: Turns the magic points a character got into digits.
; HOW: As for the hit points, but from one byte, and with the second list.
; WAITS: no.
; Entry: nothing. Exit: nothing; $04 goes up if there is a number.
    %at($C28FEF, $C28FEC)
MenuMagicPointDigits:
    lda.b member_row
    asl a
    adc.w #$0F69
    tay
    lda.w menu_work,y
    bmi .L1
    lda.w #$0001
    sta.b number_count
    jsr.w MenuNumberToDecimal
    ldx.b menu_work
    lda.b block_width
    sta.w shown_magic_points,x
    lda.w number_kinds
    ora.w #$0002
    sta.w number_kinds
    inc.b menu_work+4
.L1:
    rts

; @routine C2:9016 MenuNumbersTask
; WHAT IT DOES: The task that lets the numbers jump up: first the hit points, then the magic points.
; HOW: Each kind that is there is run through a list of heights. The hit points have up to four digits, the
; magic points two, and each has its own sound.
; WAITS: the parts it calls do, a frame at a time.
; Entry: nothing. Exit: it ends itself.
    %at($C29016, $C29013)
MenuNumbersTask:
    sep #$30
    lsr.w number_kinds
    bcc .L1
    stz.w number_height_step
    lda.b #$03
    sta.w number_last_digit
    stz.b menu_work_pointer
    lda.b #$06
    jsr.w MenuJumpNumbers
.L1:
    lsr.w number_kinds
    bcc .L2
    lda.b #$2A
    sta.w number_height_step
    lda.b #$01
    sta.w number_last_digit
    lda.b #$06
    sta.b menu_work_pointer
    lda.b #$07
    jsr.w MenuJumpNumbers
.L2:
    jmp.w MenuTaskEnd

; @routine C2:9047 MenuJumpNumbers
; WHAT IT DOES: Lets the numbers of one kind jump up and stand for a while.
; HOW: A sound, then a frame for each height in the table until one with bit 7. In every frame the high bits
; of the sprites are cleared and all numbers there are get drawn at that height above the figures' places.
; WAITS: one frame for each height.
; Entry: the sound's number; where in the heights at $0F60, the last digit's number at $0F61, where in the
; amounts at $16. Exit: nothing.
    %at($C29047, $C29044)
MenuJumpNumbers:
    jsr.w MenuSoundLowerVoices
    bra .L2
.L1:
    jsr.w MenuTaskPause
.L2:
    sep #$30
    stz.w sprite_high_table+8
    stz.w sprite_high_table+9
    stz.w sprite_high_table+10
    ldx.w number_height_step
    inc.w number_height_step
    lda.l number_heights,x
    bpl .L3
    rts
.L3:
    sta.b menu_work+4
    stz.b menu_work+5
    rep #$20
    lda.w numbers_shown_count
    sta.b menu_work_22
    stz.b heal_figure_offset
    ldx.b menu_work_pointer
    ldy.b menu_zero
.L4:
    lda.w shown_hit_points,x
    sta.b block_width
    bmi .L5
    lda.w number_last_digit
    sta.b menu_work
    jsr.w MenuDrawNumber
.L5:
    inc.b heal_figure_offset
    inc.b heal_figure_offset
    inx
    inx
    dec.b menu_work_22
    bne .L4
    bra .L1

; @routine C2:9093 MenuDrawNumber
; WHAT IT DOES: Draws one number as sprites over a figure.
; HOW: From the highest digit to the lowest, eight dots apart. Noughts at the front are passed over; the
; first digit drawn sets how far to the left the number begins, so that it stands in the middle.
; WAITS: no.
; Entry: the next free sprite's offset; the digits at $8A, the first digit's number at $00. Exit: the offset
; after the last sprite.
    %at($C29093, $C29090)
MenuDrawNumber:
    phx
    php
    sep #$30
    stz.b menu_work+2
.L1:
    lda.b menu_work
    lsr a
    tax
    bcs .L2
    lda.b block_width,x
    and.b #$0F
    bra .L3
.L2:
    lda.b block_width,x
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
.L3:
    bne .L4
    ldx.b menu_work
    beq .L4
    ldx.b menu_work+2
    beq .L6
.L4:
    ldx.b menu_work+2
    bne .L5
    pha
    ldx.b menu_work
    lda.l number_first_columns,x
    sta.b menu_work+1
    pla
.L5:
    clc
    adc.b #$74
    sta.w sprite_table+130,y
    lda.b #$31
    sta.w sprite_table+131,y
    ldx.b heal_figure_offset
    lda.w number_figure_column,x
    clc
    adc.b menu_work+1
    sta.w sprite_table+128,y
    lda.w number_figure_line,x
    sec
    sbc.b menu_work+4
    sta.w sprite_table+129,y
    inc.b menu_work+2
.L6:
    iny
    iny
    iny
    iny
    lda.b menu_work+1
    clc
    adc.b #$08
    sta.b menu_work+1
    dec.b menu_work
    bpl .L1
    plp
    plx
    rts
