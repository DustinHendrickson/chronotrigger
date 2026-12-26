; What the battle's screen needs besides the pictures: the tables that change the picture unit's registers
; from line to line, the waves of the last battle's scene, and the sprites that are not used.

; @routine CE:E18E BattleGfxSceneWaves
; WHAT IT DOES: Gives the second background of the last battle's scene its waves for this frame, or none.
; HOW: The waves are offsets of up to 2 dots, across and down, for 32 lines. A table in the ROM holds them
; twice, so that a counter can choose where to start; the start moves by one line every fourth frame. While a
; mark says that the scene stands still, all offsets are 0 and the counter rests.
; WAITS: no.
; Entry: a, of which only the high byte goes into the index. Exit: 0.
    %at($CEE18E, $CEE18E)
BattleGfxSceneWaves:
    lda.w scene_waves_off
    beq .L2
    tdc
    tax
    rep #$20
.L1:
    stz.w scene_waves,x
    inx
    inx
    cpx.w #$0080
    bne .L1
    tdc
    sep #$20
    rtl
.L2:
    phb
    lda.w scene_wave_step
    inc.w scene_wave_step
    lsr a
    lsr a
    and.b #$1F
    rep #$20
    asl a
    asl a
    clc
    adc.w #$E08E
    tax
    ldy.w #$CD47
    lda.w #$007F
    mvn $7E,$CE
    tdc
    sep #$20
    plb
    rtl

; @routine CE:EE6E BattleGfxLoadLineTables
; WHAT IT DOES: Loads the nine line tables of a layout of the battle's screen: map places, positions of three
; backgrounds, layers, colour mixing, picture mode, and the window edges of two frames.
; HOW: The layout's number picks a record of nine places in this bank, and from each 30 bytes go to work RAM.
; In the last battle the second background takes another table, a tenth word of the record, which adds the
; scene's waves.
; WAITS: no.
; Entry: a, the layout's number; the high byte goes into the index. Exit: 0; the low byte of the place behind
; the last table.
    %at($CEEE6E, $CEEE6E)
BattleGfxLoadLineTables:
    phb
    asl a
    tax
    rep #$20
    lda.l layout_record_places,x
    tax
    lda.l layout_records+16,x
    pha
    lda.l layout_records+14,x
    pha
    lda.l layout_records+12,x
    pha
    lda.l layout_records+10,x
    pha
    lda.l layout_records+8,x
    pha
    lda.l layout_records+6,x
    pha
    lda.w battle_scene_marks
    and.w #$0001
    beq .L1
    lda.l layout_scene_table,x
    bra .L2
.L1:
    lda.l layout_records+4,x
.L2:
    pha
    lda.l layout_records+2,x
    pha
    lda.l layout_records,x
    tax
    ldy.w #$C867
    lda.w #$001D
    mvn $7E,$CE
    ldy.w #$C894
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C8C1
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C8EE
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C91B
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C948
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C975
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C9A2
    lda.w #$001D
    plx
    mvn $7E,$CE
    ldy.w #$C9CF
    lda.w #$001D
    plx
    mvn $7E,$CE
    tdc
    sep #$20
    plb
    rtl

; @routine CE:F066 BattleGfxClearSprites
; WHAT IT DOES: Takes all sprites but the first four off the screen, before the frame's sprites are put in
; the list.
; HOW: Their line becomes 240, below the picture, in 31 blocks of four sprites side by side. The bits for
; size and the ninth bit across become "large, not beyond the border" for the same 124 sprites.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CEF066, $CEF02A)
BattleGfxClearSprites:
    sep #$10
    ldx.b #$10
    lda.b #$F0
.L1:
    sta.w sprite_table+13,x
    sta.w sprite_table+29,x
    sta.w sprite_table+45,x
    sta.w sprite_table+61,x
    sta.w sprite_table+77,x
    sta.w sprite_table+93,x
    sta.w sprite_table+109,x
    sta.w sprite_table+125,x
    sta.w sprite_table+141,x
    sta.w sprite_table+157,x
    sta.w sprite_table+173,x
    sta.w sprite_table+189,x
    sta.w sprite_table+205,x
    sta.w sprite_table+221,x
    sta.w sprite_table+237,x
    sta.w sprite_table+253,x
    sta.w sprite_table+269,x
    sta.w sprite_table+285,x
    sta.w sprite_table+301,x
    sta.w sprite_table+317,x
    sta.w sprite_table+333,x
    sta.w sprite_table+349,x
    sta.w sprite_table+365,x
    sta.w sprite_table+381,x
    sta.w sprite_table+397,x
    sta.w sprite_table+413,x
    sta.w sprite_table+429,x
    sta.w sprite_table+445,x
    sta.w sprite_table+461,x
    sta.w sprite_table+477,x
    sta.w sprite_table+493,x
    dex
    dex
    dex
    dex
    bne .L1
    rep #$20
    ldx.b #$1E
    lda.w #$AAAA
.L2:
    sta.w sprite_high_table,x
    dex
    dex
    bne .L2
    sta.w sprite_high_table+1
    tdc
    sep #$20
    rep #$10
    rtl
