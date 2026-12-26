; The craft itself in the craft scene: its scaled picture, its sprites and the sparks and parts that move on
; it.

; @routine 7E:7F7D SceneCraftDrawShaking
; WHAT IT DOES: Draws the craft low over the ground, shaking up and down, from three lists of sprites.
; Nothing is known to reach it.
; HOW: A random number, cut to what the script allows, moves the craft down; a random bit moves its lower
; parts by one more. The object's place follows.
; WAITS: no.
; Entry: x a register the random numbers are mixed with, carry goes into the first sum. Exit: nothing.
    %ram_at($7E7F7D, $7E7F0D)
SceneCraftDrawShaking:
    lda.w object_b_work_02
    adc.w #$0080
    sta.b sprite_offset_x
    jsr.w SceneRandom
    and.b scene_work_4a
    clc
    adc.w #$00A8
    sta.b scene_work_46
    sta.w object_b_growing_or_flyer_angle
    sec
    sbc.w #$0028
    sta.b sprite_offset_y
    lda.w #ver($8109,$8099)
    jsl SceneDrawPartsClipped
    jsr.w SceneRandom
    and.w #$0001
    adc.b scene_work_46
    adc.w #$0012
    sta.b sprite_offset_y
    lda.w #ver($819B,$812B)
    jsl SceneDrawPartsClipped
    lda.b scene_work_46
    sec
    sbc.w #$0028
    sta.b sprite_offset_y
    lda.w #ver($8122,$80B2)
    jsl SceneDrawPartsClipped
    rts

; @routine 7E:8079 SceneCraftFlicker
; WHAT IT DOES: Makes the sparks at the back of the craft flicker: each frame their tiles are drawn anew.
; HOW: Writes into the list of sprites itself: two pairs of tile and colors, and then two groups of two
; sprites each, the first 56 and the second 192 dots to the side. The second group is done by going on into
; the routine for one.
; WAITS: no.
; Entry: a, x registers and carry the random numbers are mixed with. Exit: nothing.
    %ram_at($7E8079, $7E8009)
SceneCraftFlicker:
    phk
    plb
    rep #$20
    jsr.w SceneCraftPickSpark
    sta.w spark_1_tile
    jsr.w SceneCraftPickSpark
    sta.w spark_2_tile
    lda.w #ver($8112,$80A2)
    sta.l WMADDL
    lda.w #$0000
    sep #$20
    lda.b #$7E
    sta.l WMADDH
    lda.b #$38
    sta.b scene_scratch
    jsr.w SceneCraftTwoSparks
    lda.b #$C0
    sta.b scene_scratch

; @routine 7E:80A6 SceneCraftTwoSparks
; WHAT IT DOES: Writes two sprites of the craft's sparks, one of four pairs at random.
; HOW: The second is done by going on into the routine for one.
; WAITS: no.
; Entry: a, x registers and carry the random number is mixed with; the high byte of a goes into the offset.
; Exit: x the offset behind the pair, its low byte; the carry of the last sum.
    %ram_at($7E80A6, $7E8036)
SceneCraftTwoSparks:
    jsr.w SceneRandom
    and.b #$18
    tax
    jsr.w SceneCraftOneSpark

; @routine 7E:80AF SceneCraftOneSpark
; WHAT IT DOES: Writes one sprite of the craft's sparks through the port to work RAM.
; HOW: Four bytes from a table; the third, the place across, is moved to the group's side.
; WAITS: no.
; Entry: at the offset in the table. Exit: x the offset of the next; the carry of the sum.
    %ram_at($7E80AF, $7E803F)
SceneCraftOneSpark:
    lda.w spark_sprites,x
    sta.l WMDATA
    inx
    lda.w spark_sprites,x
    sta.l WMDATA
    inx
    lda.w spark_sprites,x
    clc
    adc.b scene_scratch
    sta.l WMDATA
    inx
    lda.w spark_sprites,x
    sta.l WMDATA
    inx
    rts

; @routine 7E:80D3 SceneCraftPickSpark
; WHAT IT DOES: Picks the tile and colors of a spark, one of four at random.
; HOW: Two bits of the random number are the offset in a table of words.
; WAITS: no.
; Entry: a, x registers and carry the random number is mixed with. Exit: a the tile and colors, x the offset,
; and the random number's carry.
    %ram_at($7E80D3, $7E8063)
SceneCraftPickSpark:
    jsr.w SceneRandom
    and.w #$0006
    tax
    lda.w spark_tiles,x
    sta.w scene_scratch
    rts

; @routine 7E:8205 SceneCraftDrawScaled
; WHAT IT DOES: Puts the craft's scaled picture on the screen as large sprites, its middle at the craft's
; place.
; HOW: 1024 through the scale is half the height of the picture; the round window gets three dots more. From
; scale 128 on the picture is small enough for four sprites instead of eight.
; WAITS: no.
; Entry: carry goes into the division. Exit: the Y register as the sprite routine left it.
    %ram_at($7E8205, $7E8195)
SceneCraftDrawScaled:
    lda.w object_b_work_00
    sta.b scene_scratch+2
    sta.w scaler_scale
    lda.w #$0400
    jsr.w SceneDivideHighByte
    lda.w object_b_work_04
    sec
    sbc.b scene_scratch+4
    sta.b sprite_offset_y
    lda.b scene_scratch+4
    adc.w #$0003
    sta.w craft_window_size
    lda.w object_b_work_02
    adc.w #$0004
    sta.b sprite_offset_x
    sep #$20
    lda.b #$09
    sta.l craft_sprites
    lda.w scaler_scale
    cmp.b #$80
    bcc .L1
    lda.b #$05
    sta.l craft_sprites
.L1:
    rep #$20
    lda.w #ver($82B0,$8240)
    jsl SceneDrawLargeParts
    rts

; @routine 7E:824A SceneCraftUpload
; WHAT IT DOES: Sends the craft's scaled picture to video memory once a new one is ready.
; HOW: One copy of 1 KB, 32 tiles.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E824A, $7E81DA)
SceneCraftUpload:
    lda.b scaler_picture_waits
    beq .L1
    ldx.w #$4000
    stx.w VMADDL
    ldy.w #$0400
    sty.w DAS7L
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0C00
    stx.w A1T7L
    stz.w A1B7
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    stz.b scaler_picture_waits
.L1:
    rts

; @routine 7E:8278 SceneCraftScale
; WHAT IT DOES: Makes the craft's picture in its present size, unless the last one still waits to be sent. It
; is what the main loop runs in the craft scene.
; HOW: Sets the scaling routine's numbers (where the picture is, how many lines, the step), runs it, and has
; the result put into the order of tiles by the copy routine that was written at the start.
; WAITS: no.
; Entry: carry is handed on. Exit: the carry of the scaling routine, or carry when nothing was done.
    %ram_at($7E8278, $7E8208)
SceneCraftScale:
    lda.b scaler_picture_waits
    bne .L1
    pea.w $007F
    plb
    lda.w #$0A00
    sta.b scaler_picture
    ldx.w #$0200
    stx.b scaler_target_or_whirl_scroll
    stx.b scaler_next_or_whirl_row_y
    lda.b scaler_scale
    asl a
    sta.b scaler_step
    lda.w #$0021
    sta.b scaler_lines
    lda.w #$0004
    sta.b scaler_blocks_or_whirl_turn
    lda.w #$0400
    sta.b scaler_size
    jsl SystemScalePicture
    phd
    jsr.w ScenePictureToTiles
    pld
    plb
    lda.w #$0001
    sta.b scaler_picture_waits
.L1:
    rts

; @routine 7E:835B SceneCraftDrawParts
; WHAT IT DOES: Draws the parts that move on the craft, picture after picture, at the craft's place.
; HOW: A list says for how many frames to show each picture and which list of sprites it is; a 0 ends it and
; it starts again.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the sprite routine left it.
    %ram_at($7E835B, $7E82EB)
SceneCraftDrawParts:
    pea.w $007E
    plb
    dec.b scene_work_4c
    bne .L3
.L1:
    inc.b scene_work_4e
    inc.b scene_work_4e
    lda.b (scene_work_4e)
    and.w #$00FF
    bne .L2
    lda.w #ver($84F6,$8486)
    sta.b scene_work_4e
    bra .L1
.L2:
    sta.b scene_work_4c
    inc.b scene_work_4e
.L3:
    ldx.w object_b_work_02
    stx.b sprite_offset_x
    ldx.w object_b_work_04
    stx.b sprite_offset_y
    lda.b (scene_work_4e)
    plb
    jsl SceneDrawPartsClipped
    rts
