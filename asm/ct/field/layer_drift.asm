; Backgrounds that drift along by themselves, such as clouds and water, while the battle keeps the
; positions.

; @routine C0:2C41 FieldDriftLayers
; WHAT IT DOES: Moves the second and third background on by one frame, if they drift by themselves.
; HOW: Two bits say which of the two drift. Each direction has a signed speed in sixteenths of a pixel,
; which is added to a count; whole pixels go from the count to the background's position, which is kept
; twice. Only the second background's sideways movement is passed over when its count is 0; the others
; then add nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02C41, $C02C41)
FieldDriftLayers:
    phd
    phb
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    lda.b #$7F
    pha
    plb
    lda.w battle_drifting_layers
    bit.b #$02
    bne .L1
    brl .L11
.L1:
    clc
    lda.w battle_bg2_drift_across
    adc.w battle_bg2_rest_across
    sta.w battle_bg2_rest_across
    clc
    lda.w battle_bg2_drift_down
    adc.w battle_bg2_rest_down
    sta.w battle_bg2_rest_down
    lda.w battle_bg2_rest_across
    beq .L6
    bmi .L2
    lsr a
    lsr a
    lsr a
    lsr a
    rep #$20
    and.w #$00FF
    clc
    adc.w battle_bg2_across
    sta.w battle_bg2_across
    sta.l battle_scroll_home+4
    sep #$20
    bra .L3
.L2:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    stz.b field_scratch_word+1
    rep #$20
    lda.w battle_bg2_across
    sec
    sbc.b field_scratch_word
    sta.w battle_bg2_across
    sta.l battle_scroll_home+4
    sep #$20
.L3:
    lda.w battle_bg2_rest_across
    and.b #$0F
    beq .L5
    lda.w battle_bg2_rest_across
    bpl .L4
    ora.b #$F0
    bra .L5
.L4:
    and.b #$0F
.L5:
    sta.w battle_bg2_rest_across
.L6:
    lda.w battle_bg2_rest_down
    bmi .L7
    lsr a
    lsr a
    lsr a
    lsr a
    rep #$20
    and.w #$00FF
    clc
    adc.w battle_bg2_down
    sta.w battle_bg2_down
    sta.l battle_scroll_home+6
    sep #$20
    bra .L8
.L7:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    stz.b field_scratch_word+1
    rep #$20
    lda.w battle_bg2_down
    sec
    sbc.b field_scratch_word
    sta.w battle_bg2_down
    sta.l battle_scroll_home+6
    sep #$20
.L8:
    lda.w battle_bg2_rest_down
    and.b #$0F
    beq .L10
    lda.w battle_bg2_rest_down
    bpl .L9
    ora.b #$F0
    bra .L10
.L9:
    and.b #$0F
.L10:
    sta.w battle_bg2_rest_down
.L11:
    lda.w battle_drifting_layers
    bit.b #$04
    bne .L12
    brl .L21
.L12:
    clc
    lda.w battle_bg3_drift_across
    adc.w battle_bg3_rest_across
    sta.w battle_bg3_rest_across
    clc
    lda.w battle_bg3_drift_down
    adc.w battle_bg3_rest_down
    sta.w battle_bg3_rest_down
    lda.w battle_bg3_rest_across
    bmi .L13
    lsr a
    lsr a
    lsr a
    lsr a
    rep #$20
    and.w #$00FF
    clc
    adc.w battle_bg3_across
    sta.w battle_bg3_across
    sta.l battle_scroll_home+8
    sep #$20
    bra .L14
.L13:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    stz.b field_scratch_word+1
    rep #$20
    lda.w battle_bg3_across
    sec
    sbc.b field_scratch_word
    sta.w battle_bg3_across
    sta.l battle_scroll_home+8
    sep #$20
.L14:
    lda.w battle_bg3_rest_across
    and.b #$0F
    beq .L16
    lda.w battle_bg3_rest_across
    bpl .L15
    ora.b #$F0
    bra .L16
.L15:
    and.b #$0F
.L16:
    sta.w battle_bg3_rest_across
    lda.w battle_bg3_rest_down
    bmi .L17
    lsr a
    lsr a
    lsr a
    lsr a
    rep #$20
    and.w #$00FF
    clc
    adc.w battle_bg3_down
    sta.w battle_bg3_down
    sta.l battle_scroll_home+10
    sep #$20
    bra .L18
.L17:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b field_scratch_word
    stz.b field_scratch_word+1
    rep #$20
    lda.w battle_bg3_down
    sec
    sbc.b field_scratch_word
    sta.w battle_bg3_down
    sta.l battle_scroll_home+10
    sep #$20
.L18:
    lda.w battle_bg3_rest_down
    and.b #$0F
    beq .L20
    lda.w battle_bg3_rest_down
    bpl .L19
    ora.b #$F0
    bra .L20
.L19:
    and.b #$0F
.L20:
    sta.w battle_bg3_rest_down
.L21:
    plb
    pld
    rtl
