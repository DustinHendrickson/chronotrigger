; The shaded ground of the dialogue window: a colour for each of its lines, light above the middle and dark
; below.

; @routine FD:D52D FieldMakeDialogueShades
; WHAT IT DOES: Works out the shades of the dialogue window's ground, line by line, for both sets of line
; tables.
; HOW: Half the window, 40 lines, is divided by the 8 shades: each shade gets 5 lines. From the top the
; lightest shade fades to nothing, then the darkness grows to the bottom. The list comes out 90 lines long,
; more than the window's 80. It is copied for the second set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDD52D, $FDD52D)
FieldMakeDialogueShades:
    lda.b #$28
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b #$08
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    sep #$10
    ldx.b #$00
    lda.l RDDIVL
    asl a
    sta.b field_scratch_count
    sta.b field_scratch_row
    lda.l RDMPYL
    asl a
    sta.b field_scratch_df
    lda.b #$E8
.L1:
    sta.b field_scratch_e1
.L2:
    cpx.b field_scratch_count
    beq .L3
    lda.b field_scratch_e1
    sta.w dialogue_shades_one+1,x
    lda.b #$01
    sta.w dialogue_shades_one,x
    inx
    inx
    bra .L2
.L3:
    lda.b field_scratch_count
    clc
    adc.b field_scratch_row
    sta.b field_scratch_count
    lda.b field_scratch_e1
    dec a
    cmp.b #$E0
    beq .L4
    bra .L1
.L4:
    lda.b field_scratch_count
    clc
    adc.b field_scratch_df
    sta.b field_scratch_count
.L5:
    cpx.b field_scratch_count
    beq .L6
    lda.b #$E0
    sta.w dialogue_shades_one+1,x
    lda.b #$81
    sta.w dialogue_shades_one,x
    inx
    inx
    bra .L5
.L6:
    lda.b #$E0
    sta.b field_scratch_e1
    bra .L9
.L7:
    sta.b field_scratch_e1
.L8:
    cpx.b field_scratch_count
    beq .L9
    lda.b field_scratch_e1
    sta.w dialogue_shades_one+1,x
    lda.b #$81
    sta.w dialogue_shades_one,x
    inx
    inx
    bra .L8
.L9:
    lda.b field_scratch_count
    clc
    adc.b field_scratch_row
    sta.b field_scratch_count
    lda.b field_scratch_e1
    cmp.b #$E9
    beq .L10
    inc a
    bra .L7
.L10:
    rep #$30
    ldx.w #$1538
    ldy.w #$1600
    lda.w #$00FF
    mvn $7F,$7F
    sep #$20
    rts

; @routine FD:D7AD FieldMakeDialogueShadesOld
; WHAT IT DOES: An older form of the routine that shades the dialogue window's ground: for the lines the
; window has open now, and for the first set of tables only. Nothing is known to call it.
; HOW: The same steps with half the open window's lines in place of 40, the table 8 bytes lower and in the
; first bank of work RAM. With a number of lines that 8 does not divide, the lines left over get no colour.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDD7AD, $FDD7AD)
FieldMakeDialogueShadesOld:
    lda.l bank0(dialogue_window_open_lines)
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b #$08
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    sep #$10
    ldx.b #$00
    lda.l RDDIVL
    asl a
    sta.b old_shade_work
    sta.b old_shade_work+2
    lda.l RDMPYL
    asl a
    sta.b old_shade_work+4
    lda.b #$E8
.L1:
    sta.b old_shade_work+6
.L2:
    cpx.b old_shade_work
    beq .L3
    lda.b old_shade_work+6
    sta.w old_dialogue_shades_one+1,x
    lda.b #$01
    sta.w old_dialogue_shades_one,x
    inx
    inx
    bra .L2
.L3:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+2
    sta.b old_shade_work
    lda.b old_shade_work+6
    dec a
    cmp.b #$E0
    beq .L4
    bra .L1
.L4:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+4
    sta.b old_shade_work
.L5:
    cpx.b old_shade_work
    beq .L6
    lda.b #$E0
    sta.w old_dialogue_shades_one+1,x
    lda.b #$81
    sta.w old_dialogue_shades_one,x
    inx
    inx
    bra .L5
.L6:
    lda.b #$E0
    sta.b old_shade_work+6
    bra .L9
.L7:
    sta.b old_shade_work+6
.L8:
    cpx.b old_shade_work
    beq .L9
    lda.b old_shade_work+6
    sta.w old_dialogue_shades_one+1,x
    lda.b #$81
    sta.w old_dialogue_shades_one,x
    inx
    inx
    bra .L8
.L9:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+2
    sta.b old_shade_work
    lda.b old_shade_work+6
    cmp.b #$E9
    beq .L10
    inc a
    bra .L7
.L10:
    rep #$10
    rts

; @routine FD:D848 FieldMakeDialogueShadesOldTwo
; WHAT IT DOES: The same older form for the second set of tables. Nothing is known to call it.
; HOW: As the one before, 200 bytes higher.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDD848, $FDD848)
FieldMakeDialogueShadesOldTwo:
    lda.l bank0(dialogue_window_open_lines)
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b #$08
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    sep #$10
    ldx.b #$00
    lda.l RDDIVL
    asl a
    sta.b old_shade_work
    sta.b old_shade_work+2
    lda.l RDMPYL
    asl a
    sta.b old_shade_work+4
    lda.b #$E8
.L1:
    sta.b old_shade_work+6
.L2:
    cpx.b old_shade_work
    beq .L3
    lda.b old_shade_work+6
    sta.w old_dialogue_shades_two+1,x
    lda.b #$01
    sta.w old_dialogue_shades_two,x
    inx
    inx
    bra .L2
.L3:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+2
    sta.b old_shade_work
    lda.b old_shade_work+6
    dec a
    cmp.b #$E0
    beq .L4
    bra .L1
.L4:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+4
    sta.b old_shade_work
.L5:
    cpx.b old_shade_work
    beq .L6
    lda.b #$E0
    sta.w old_dialogue_shades_two+1,x
    lda.b #$81
    sta.w old_dialogue_shades_two,x
    inx
    inx
    bra .L5
.L6:
    lda.b #$E0
    sta.b old_shade_work+6
    bra .L9
.L7:
    sta.b old_shade_work+6
.L8:
    cpx.b old_shade_work
    beq .L9
    lda.b old_shade_work+6
    sta.w old_dialogue_shades_two+1,x
    lda.b #$81
    sta.w old_dialogue_shades_two,x
    inx
    inx
    bra .L8
.L9:
    lda.b old_shade_work
    clc
    adc.b old_shade_work+2
    sta.b old_shade_work
    lda.b old_shade_work+6
    cmp.b #$E9
    beq .L10
    inc a
    bra .L7
.L10:
    rep #$10
    rts
