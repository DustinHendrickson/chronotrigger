; The whirl scene's pattern: a tile map of 32 by 32 that is turned and scaled tile by tile, by the
; processor.

; @routine 7E:73C6 SceneWhirlSetTurn
; WHAT IT DOES: Works out the four numbers that turn and scale the pattern, and the point it turns about.
; HOW: The scale times the cosine stands for the steps along the lines and down them, times the sine for the
; steps across; the picture chip multiplies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E73C6, $7E7356)
SceneWhirlSetTurn:
    lda.w view_angle
    jsr.w SceneCosine
    php
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sep #$20
    sta.w M7A
    xba
    sta.w M7A
    lda.w view_size
    lsr a
    lsr a
    sta.w M7B
    sta.w M7B
    rep #$20
    lda.w MPYL
    lsr a
    lsr a
    lsr a
    plp
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b scaler_blocks_or_whirl_turn
    sta.b scaler_lines
    lda.w view_angle
    jsr.w SceneSine
    php
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sep #$20
    sta.w M7A
    xba
    sta.w M7A
    lda.w view_size
    lsr a
    lsr a
    sta.w M7B
    sta.w M7B
    rep #$20
    lda.w MPYL
    lsr a
    lsr a
    lsr a
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b scaler_picture_waits
    eor.w #$FFFF
    inc a
    sta.b scaler_picture
    lda.w view_scroll_x
    sta.b scaler_size
    sta.b scaler_scale
    lda.w view_scroll_y
    sta.b scaler_target_or_whirl_scroll
    sta.b scaler_step
    rts

; @routine 7E:7441 SceneWhirlTurnMap
; WHAT IT DOES: Makes the turned tile map: for each of the 32 places of 27 or 28 rows, the tile of the
; pattern that lies there. It is what the main loop runs in the whirl scene, over and over.
; HOW: The steps are written into the adding instructions of the loops first. The start is moved back by half
; the screen. Row and column are fractions; the high byte of the row goes through the multiplier (64 bytes a
; row), the high byte of the column is added, and the sum is the place in the pattern. No sum clears the
; carry first: it runs on from one to the next, and so into the caller.
; WAITS: no; the multiplier's time passes while the column is worked out.
; Entry: nothing. Exit: the carry of the last sum.
    %ram_at($7E7441, $7E73D1)
SceneWhirlTurnMap:
    lda.w #$001B
    sta.b whirl_rows_left
    lda.b scaler_blocks_or_whirl_turn
    asl a
    sta.l whirl_tile_step_x
    lda.b scaler_picture_waits
    asl a
    sta.l whirl_row_step_x
    lda.b scaler_lines
    sta.l whirl_row_step_y
    lda.b scaler_picture
    sta.l whirl_tile_step_y
    lda.b scaler_scale
    asl a
    asl a
    asl a
    asl a
    sec
    adc.b scaler_blocks_or_whirl_turn
    sec
    sbc.b scaler_picture
    asl a
    asl a
    asl a
    asl a
    asl a
    eor.w #$FFFF
    inc a
    sta.b tile_rows_left_or_whirl_row_x
    lda.b scaler_step
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scaler_picture
    sec
    adc.b scaler_blocks_or_whirl_turn
    asl a
    asl a
    asl a
    asl a
    eor.w #$FFFF
    inc a
    sta.b scaler_next_or_whirl_row_y
    lda.w #$0040
    sta.w WRMPYA
    ldy.w #$1400
.L1:
    lda.w #$0020
    sta.b whirl_tiles_left
    lda.b scaler_next_or_whirl_row_y
    adc.w #$0000
    sta.b scaler_next_or_whirl_row_y
    sta.b picture_waits_or_whirl_y
    lda.b tile_rows_left_or_whirl_row_x
    adc.w #$0000
    sta.b tile_rows_left_or_whirl_row_x
    sta.b scaler_end_or_whirl_x
.L2:
    lda.b picture_waits_or_whirl_y
    adc.w #$0000
    sta.b picture_waits_or_whirl_y
    xba
    sta.w WRMPYB
    lda.b scaler_end_or_whirl_x
    adc.w #$0000
    sta.b scaler_end_or_whirl_x
    xba
    and.w #$00FF
    adc.w RDMPYL
    and.w #$07FE
    tax
    lda.w scene_buffer_one,x
    sta.w scene_over_or_bank_start,y
    iny
    iny
    dec.b whirl_tiles_left
    bne .L2
    dec.b whirl_rows_left
    bne .L1
    inc.b scene_work_3b
    rts

; @routine 7E:783C SceneWhirlUploadMap
; WHAT IT DOES: Sends the turned tile map to video memory once a new one is ready.
; HOW: One copy of 2 KB. The place in video memory stands in the instruction and is another in the scene that
; shares the routine.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E783C, $7E77CC)
SceneWhirlUploadMap:
    lda.b scene_work_3b
    beq .L1
    ldx.w #$6000
    stx.w VMADDL
    ldy.w #$1801
    ldx.w #$1400
    sty.w DMAP7
    stx.w A1T7L
    lda.b #$80
    sta.w VMAIN
    stz.w A1B7
    ldx.w #$0800
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    stz.b scene_work_3b
.L1:
    rts
