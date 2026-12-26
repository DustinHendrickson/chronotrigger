; The flyer of the ending flight: its picture made larger and smaller, the four ready pictures it is shown in
; later, and the two small companions that move beside it.

; @routine 7E:8850 SceneFlyerDraw
; WHAT IT DOES: Draws the scaled flyer as large sprites with its middle at the flyer's place, and cuts it out
; of the picture with a window.
; HOW: Half the size is taken from the place. The window's line table gets the lines above the flyer, its
; height and its left and right edges. The small flyer has 8 sprites, the large one 16.
; WAITS: no. It runs as a task of the frame or of the vertical blank.
; Entry: nothing. Exit: the Y register as the sprite routine left it.
    %ram_at($7E8850, $7E87E0)
SceneFlyerDraw:
    sep #$20
    lda.b scene_work_4c
    lsr a
    sta.b scene_scratch+4
    lda.w object_b_work_04
    sec
    sbc.b scene_scratch+4
    sta.b sprite_offset_y
    lsr a
    sta.l flyer_window_above_1
    adc.b #$00
    sta.l flyer_window_above_2
    lda.w object_b_work_02
    sec
    sbc.b scene_work_4c
    sta.b sprite_offset_x
    sta.l flyer_window_left_1
    sta.l flyer_window_left_2
    clc
    adc.b #$40
    bcc .L1
    lda.b #$FF
.L1:
    sta.l flyer_window_right_1
    sta.l flyer_window_right_2
    stz.b sprite_offset_x+1
    stz.b sprite_offset_y+1
    lda.b flyer_is_large
    bne .L2
    lda.b #$10
    sta.l flyer_window_lines_1
    sta.l flyer_window_lines_2
    rep #$20
    lda.w #ver($88B9,$8849)
    jsl SceneDrawLargeParts
    rts
.L2:
    lda.b #$20
    sta.l flyer_window_lines_1
    sta.l flyer_window_lines_2
    rep #$20
    lda.w #ver($88DA,$886A)
    jsl SceneDrawLargeParts
    rts

; @routine 7E:891B SceneFlyerPickPicture
; WHAT IT DOES: Picks the picture of the flyer that fits the way it is turned.
; HOW: Adds half a step to the angle and goes on into the routine that works out the place.
; WAITS: no.
; Entry: carry goes into the sum. Exit: nothing.
    %ram_at($7E891B, $7E88AB)
SceneFlyerPickPicture:
    lda.w view_angle
    adc.w #$0010

; @routine 7E:8921 SceneFlyerSetPicture
; WHAT IT DOES: Turns an angle into the place of the flyer's picture for it.
; HOW: 32 pictures go round the circle; the pictures are 1 KB apart.
; WAITS: no.
; Entry: angle 0 to 1023, what is above does not count. Exit: nothing.
    %ram_at($7E8921, $7E88B1)
SceneFlyerSetPicture:
    and.w #$03E0
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$1200
    sta.w scene_work_4e

; @routine 7E:892F SceneFlyerDone
; WHAT IT DOES: Nothing: the return two routines share.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E892F, $7E88BF)
SceneFlyerDone:
    rts

; @routine 7E:8930 SceneFlyerScale
; WHAT IT DOES: Makes the flyer's picture in its present size, unless the last one still waits to be sent. It
; is what the main loop runs during the ending flight.
; HOW: The large flyer has twice the lines and bytes of the small one. 2048 through the scale is the size on
; the screen. The scaling routine makes the picture and the copy routine written at the start puts it into
; the order of tiles. The smaller the picture, the fewer sprites the list for it is set to draw.
; WAITS: no.
; Entry: carry goes into the division. Exit: carry, or whether the scale is 256 or more.
    %ram_at($7E8930, $7E88C0)
SceneFlyerScale:
    lda.b scaler_picture_waits
    bne SceneFlyerDone
    lda.b flyer_is_large
    bne .L1
    lda.w #$0020
    sta.b scaler_lines
    lda.w #$0400
    sta.b scaler_size
    bra .L2
.L1:
    lda.w #$0800
    sta.b scaler_size
    lda.w #$0040
    sta.b scaler_lines
.L2:
    lda.w object_b_work_00
    and.w #$01FF
    sta.b scaler_scale
    sta.b figure_tiles_at_or_flyer_scale
    lda.b scene_work_4e
    sta.b scaler_picture
    pea.w $007F
    plb
    ldx.w #$0200
    stx.b scaler_target_or_whirl_scroll
    stx.b scaler_next_or_whirl_row_y
    lda.b scaler_scale
    sta.b scene_scratch+2
    lda.w #$0800
    jsr.w SceneDivideHighByte
    lda.b scene_scratch+4
    sta.b scene_work_4c
    lda.b scaler_scale
    asl a
    sta.b scaler_step
    lda.w #$0004
    sta.b scaler_blocks_or_whirl_turn
    jsl SystemScalePicture
    phd
    jsr.w ScenePictureToTiles
    pld
    plb
    ldx.b figure_tiles_at_or_flyer_scale
    sep #$20
    lda.b flyer_is_large
    bne .L4
    lda.b #$09
    cpx.w #$0080
    bcc .L3
    lda.b #$03
    cpx.w #$0100
    bcc .L3
    lda.b #$02
.L3:
    sta.l small_flyer_sprites
    bra .L6
.L4:
    lda.b #$11
    cpx.w #$0080
    bcc .L5
    lda.b #$05
    cpx.w #$0100
    bcc .L5
    lda.b #$02
.L5:
    sta.l large_flyer_sprites
.L6:
    rep #$20
    inc.b scaler_picture_waits
    rts

; @routine 7E:89C0 SceneFlyerUploadScaled
; WHAT IT DOES: Sends the flyer's scaled picture to video memory once a new one is ready.
; HOW: One copy, 1 KB for the small flyer and 2 KB for the large one.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E89C0, $7E8950)
SceneFlyerUploadScaled:
    lda.b scaler_picture_waits
    beq .L1
    ldx.w #$5800
    stx.w VMADDL
    ldy.b scaler_size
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

; @routine 7E:9BB8 SceneCompanionStart
; WHAT IT DOES: Gives the two companions of the flyer their first motion and their places on the screen.
; HOW: The place is one word, the column in its low byte and the row in its high one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9BB8, $7E9B48)
SceneCompanionStart:
    pea.w $007E
    plb
    rep #$20
    ldx.w #$0000
    jsr.w SceneCompanionNextMotion
    lda.w #$7080
    sta.b companion_x,x
    ldx.w #$0002
    jsr.w SceneCompanionNextMotion
    lda.w #$60A0
    sta.b companion_x,x
    sep #$20
    plb
    rts

; @routine 7E:9BD8 SceneCompanionNextMotion
; WHAT IT DOES: Picks the next motion of a companion: one of four at random, or the last one when the script
; has asked for the end.
; HOW: A motion is a list of times and pictures. The random number is thrown again when it is 5 or more,
; which two bits never are; the fifth motion of the table is only reached through the script.
; WAITS: no.
; Entry: companion 0 or 2. Exit: nothing.
    %ram_at($7E9BD8, $7E9B68)
SceneCompanionNextMotion:
    lda.b companions_leave
    beq .L1
    lda.w #ver($A60A,$A59A)
    bra .L2
.L1:
    jsr.w SceneRandomByte
    and.w #$0003
    cmp.w #$0005
    bpl .L1
    asl a
    tay
    lda.w companion_motions,y
.L2:
    sta.b companion_motion_place,x
    lda.w #$0001
    sta.b companion_frames_left,x
    rts

; @routine 7E:9BF9 SceneCompanionDraw
; WHAT IT DOES: Moves the two companions on and draws them.
; HOW: When a picture's time is up the next time and picture of the list come; a time of 0 ends the list and
; a new motion is picked. While they are drawn, the test in the sprite routine that leaves out what is below
; the screen is taken out of it, and put back afterwards.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the sprite routine left it.
    %ram_at($7E9BF9, $7E9B89)
SceneCompanionDraw:
    phk
    plb
    lda.w #$E0C9
    sta.w sprites_unused_test
    ldx.w #$0000
.L1:
    dec.b companion_frames_left,x
    bne .L4
.L2:
    inc.b companion_motion_place,x
    inc.b companion_motion_place,x
    lda.b (companion_motion_place,x)
    and.w #$00FF
    bne .L3
    jsr.w SceneCompanionNextMotion
    bra .L2
.L3:
    sta.b companion_frames_left,x
    inc.b companion_motion_place,x
.L4:
    lda.b companion_x,x
    sta.b sprite_offset_x
    lda.b rival_orders_or_companion_y,x
    sta.b sprite_offset_y
    lda.w sprites_below_branch
    sta.b scene_scratch
    lda.w #$EAEA
    sta.w sprites_below_branch
    lda.b (companion_motion_place,x)
    pea.w $7E00
    plb
    phx
    jsr.w SceneDrawLargeSprites
    plx
    plb
    lda.b scene_scratch
    sta.w sprites_below_branch
    inx
    inx
    cpx.w #$0004
    bne .L1
    lda.w #$E0A9
    sta.w sprites_unused_test
    rts

; @routine 7E:9C58 SceneFlyerDrawPicture
; WHAT IT DOES: Draws the flyer in one of its four ready pictures, cuts it out with the window, and lets a
; small part of it move.
; HOW: When the script asks for another picture a task to send it is started. The place is the object's and
; the sway, both turned round. The window's line table gets the edges and the picture's width and height.
; Every fourth frame two sprites of the list get the next of three pairs of tiles.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the sprite routine left it.
    %ram_at($7E9C58, $7E9BE8)
SceneFlyerDrawPicture:
    stz.b sprite_offset_x
    stz.b sprite_offset_y
    sep #$20
    lda.b flyer_ready_picture
    cmp.b flyer_ready_picture_shown
    beq .L1
    sta.b flyer_ready_picture_shown
    ldx.w #ver($9CE2,$9C72)
    jsr.w SceneAddBlankTask
.L1:
    lda.w object_b_work_02
    clc
    adc.b rival_screen_y_or_sway_x
    eor.b #$FF
    inc a
    sta.b sprite_offset_x
    sta.l flyer_window_left_1
    sta.l flyer_window_left_2
    clc
    adc.b figures_left_or_flyer_width
    sta.l flyer_window_right_1
    sta.l flyer_window_right_2
    lda.w object_b_work_04
    clc
    adc.b rival_speed_or_sway_y
    eor.b #$FF
    inc a
    sta.b sprite_offset_y
    lsr a
    sta.l flyer_window_above_1
    adc.b #$00
    sta.l flyer_window_above_2
    lda.b rival_ready_or_flyer_height
    lsr a
    sta.l flyer_window_lines_1
    adc.b #$00
    sta.l flyer_window_lines_2
    inc.b figures_turned_or_flyer_frames
    lda.b figures_turned_or_flyer_frames
    cmp.b #$04
    bne .L3
    stz.b figures_turned_or_flyer_frames
    lda.b flyer_part_step
    inc a
    cmp.b #$03
    bmi .L2
    lda.b #$00
.L2:
    sta.b flyer_part_step
    asl a
    asl a
    ora.b #$E0
    sta.l flyer_part_tile_1
    inc a
    inc a
    sta.l flyer_part_tile_2
.L3:
    lda.b flyer_ready_picture
    rep #$20
    and.w #$0003
    asl a
    asl a
    asl a
    tax
    lda.l flyer_ready_sprites,x
    jmp.w SceneDrawLargeSprites

; @routine 7E:9CE2 SceneFlyerUploadPicture
; WHAT IT DOES: Sends the picture of the flyer the script has asked for, and notes its width and height.
; HOW: A table of eight bytes a picture gives where its 2 KB of tiles lie, its sprites and its size. The task
; then ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E9CE2, $7E9C72)
SceneFlyerUploadPicture:
    lda.w flyer_ready_picture
    rep #$20
    and.w #$0003
    asl a
    asl a
    asl a
    tax
    lda.l flyer_ready_tiles,x
    sta.w A1T7L
    lda.w #$0800
    sta.w DAS7L
    ldy.w #$5800
    sty.w VMADDL
    ldy.w #$1801
    sty.w DMAP7
    sep #$20
    lda.l flyer_ready_widths,x
    sta.b figures_left_or_flyer_width
    lda.l flyer_ready_heights,x
    sta.b rival_ready_or_flyer_height
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    jmp.w SceneEndBlankTask

; @routine 7E:A03D SceneDrawLargeSprites
; WHAT IT DOES: Puts a list of large sprites into the list for the next picture, leaving out those below the
; screen.
; HOW: The list is read through the port to work RAM: a count, one more than there are, then tile, colors,
; column and row of each. The branch that leaves out a sprite is taken away by the routine for the companions
; while it draws.
; WAITS: no.
; Entry: list its place in the first 64 KB of work RAM. Exit: the offset behind the last sprite.
    %ram_at($7EA03D, $7E9FCD)
SceneDrawLargeSprites:
    sta.w WMADDL
    sep #$20
    ldy.b sprite_list_next
    ldx.b sprite_bits_next
    stz.w WMADDH
    lda.w WMDATA
    sta.b sprites_left
.L1:
    dec.b sprites_left
    beq SceneDrawSpritesEnd
    lda.w WMDATA
    sta.w sprite_table+2,y
    lda.w WMDATA
    sta.w sprite_table+3,y
    lda.w WMDATA
    clc
    adc.b sprite_offset_x
    sta.w sprite_table,y
    lda.w WMDATA
    rep #$21
    and.w #$00FF
    adc.b sprite_offset_y
    cmp.w #$00E0
    bcs .L1
    sep #$20
    sta.w sprite_table+1,y
    lda.w scene_over_or_bank_start,x
    lsr a
    sec
    ror a
    sta.w scene_over_or_bank_start,x
    iny
    iny
    iny
    iny
    tya
    and.b #$0F
    bne .L1
    inx
    bra .L1

; @routine 7E:A090 SceneDrawSpritesTest
; WHAT IT DOES: Ends the drawing of a list of sprites after a test whose result is not used. Nothing reaches
; it.
; HOW: The instruction loads or compares the number of the screen's lines, whichever the routine for the
; companions has put there; neither changes anything that counts. Goes on into the ending.
; WAITS: no.
; Entry: high the place in the list's last part, sprite the offset of the next sprite. Exit: nothing.
    %ram_at($7EA090, $7EA020)
SceneDrawSpritesTest:
    lda.b #$E0

; @routine 7E:A092 SceneDrawSpritesEnd
; WHAT IT DOES: Notes how far the list of sprites for the next picture is filled.
; HOW: Stores the two places.
; WAITS: no.
; Entry: high the place in the list's last part, sprite the offset of the next sprite. Exit: nothing.
    %ram_at($7EA092, $7EA022)
SceneDrawSpritesEnd:
    rep #$20
    stx.b sprite_bits_next
    sty.b sprite_list_next
    rts
