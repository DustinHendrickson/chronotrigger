; The bike race's traffic with the picture memory: the bikes' scaled pictures, the boost gauge and the strip
; across the road, and the main loop's work that makes the scaled pictures.

; @routine 7E:44FE SceneRaceSplitScreen
; WHAT IT DOES: Moves the line where the race's screen changes from the backdrop to the road, and sends the
; boost gauge.
; HOW: The horizon is halved, once down and once up, and put into the three tables that change the screen's
; registers down the picture.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E44FE, $7E44FE)
SceneRaceSplitScreen:
    lda.w horizon_line_or_title_wave
    lsr a
    sta.l split_matrix_upper
    sta.l split_layers_upper
    sta.l split_scroll_upper
    adc.b #$00
    sta.l split_matrix_lower
    sta.l split_layers_lower
    sta.l split_scroll_lower
    jmp.w SceneRaceSendGauge

; @routine 7E:4643 SceneRaceStripBlank
; WHAT IT DOES: Fills a strip across the race's road with the road map's first tile, once: it happens shortly
; before the bikes reach the end of the course.
; HOW: A vertical blank task that ends itself. The tiles come from a stretch of zeros in the ROM.
; WAITS: no; it runs in the vertical blank.
; Entry: s1 the task's place in the list. Exit: true: the task list goes on past the caller.
    %ram_at($7E4643, $7E4643)
SceneRaceStripBlank:
    ldx.w #$0000
    stx.w A1T7L
    lda.b #$D2
    bra SceneRaceSendStrip

; @routine 7E:464D SceneRaceStripRestore
; WHAT IT DOES: Puts the strip across the race's road back as it was when the race was set up.
; HOW: A vertical blank task that ends itself. The tiles were saved behind the program.
; WAITS: no; it runs in the vertical blank.
; Entry: s1 the task's place in the list. Exit: true: the task list goes on past the caller.
    %ram_at($7E464D, $7E464D)
SceneRaceStripRestore:
    ldx.w #ver($C995,$C8AD)
    stx.w A1T7L
    lda.b #$7E

; @routine 7E:4655 SceneRaceSendStrip
; WHAT IT DOES: Sends the 19 tiles of the strip across the race's road, then ends the task.
; HOW: The road's map is written down one of its columns, low bytes only.
; WAITS: no; it runs in the vertical blank.
; Entry: bank the bank the tiles lie in, their place already set; s2 the task's place in the list. Exit:
; nothing.
    %ram_at($7E4655, $7E4655)
SceneRaceSendStrip:
    sta.w A1B7
    ldx.w #$1800
    stx.w DMAP7
    lda.b #$02
    sta.w VMAIN
    ldx.w #$0B00
    stx.w VMADDL
    ldx.w #$0013
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    jmp.w SceneEndBlankTask

; @routine 7E:51D1 SceneRaceScaleBikes
; WHAT IT DOES: The main loop's work in the bike race: makes the scaled picture of each bike that has asked
; for one.
; HOW: The player's request is looked at first, then the rival's; each is marked as done afterwards.
; WAITS: only as SceneRaceScaleBike does.
; Entry: nothing. Exit: the carry of the last compare or of the scaling.
    %ram_at($7E51D1, $7E51D1)
SceneRaceScaleBikes:
    lda.w flight_scroll_y
    cmp.w #$0001
    bne .L1
    ldx.w #$1400
    jsr.w SceneRaceScaleBike
    sta.w flight_scroll_y
.L1:
    lda.w flight_offset_x
    cmp.w #$0001
    bne .L2
    ldx.w #$140E
    jsr.w SceneRaceScaleBike
    sta.w flight_offset_x
.L2:
    rts

; @routine 7E:51F4 SceneRaceScaleBike
; WHAT IT DOES: Makes one bike's scaled picture in the buffer the vertical blank sends.
; HOW: The 14 bytes of the request are the scaler's settings. The scaler draws the picture as lines of dots,
; and the long unrolled loop in work RAM turns them into tiles.
; WAITS: until the vertical blank has sent the picture made before.
; Entry: request where the bike's request lies. Exit: a the number for "done"; c the scaler's carry.
    %ram_at($7E51F4, $7E51F4)
SceneRaceScaleBike:
    ldy.w #$001F
    lda.w #$000D
    mvn $00,$00
    pea.w $007F
    plb
    ldx.w #$0200
    stx.b scaler_target_or_whirl_scroll
    stx.b scaler_next_or_whirl_row_y
    lda.b scaler_scale
    asl a
    sta.b scaler_step
    jsl SystemScalePicture
.L1:
    lda.b picture_waits_or_whirl_y
    bne .L1
    inc.b picture_waits_or_whirl_y
    phd
    jsr.w ScenePictureToTiles
    pld
    plb
    lda.w #$0002
    rts

; @routine 7E:5221 SceneRaceSendBikes
; WHAT IT DOES: Sends a finished bike picture to the sprites' tiles, the player's or the rival's, one a
; frame.
; HOW: Each has a place of its own, 2 KB long. Sending frees the buffer for the next picture.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5221, $7E5221)
SceneRaceSendBikes:
    lda.b player_picture_ready
    beq .L1
    stz.b player_picture_ready
    ldx.w #$4000
    ldy.w #$0800
    bra .L2
.L1:
    lda.b rival_ready_or_flyer_height
    beq .L3
    stz.b rival_ready_or_flyer_height
    ldx.w #$4400
    ldy.w #$0800
.L2:
    stx.w VMADDL
    sty.w DAS7L
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0C00
    stx.w A1T7L
    lda.b #$00
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    stz.b picture_waits_or_whirl_y
.L3:
    rts

; @routine 7E:5261 SceneRaceSendGauge
; WHAT IT DOES: Sends the two tiles of the race's boost gauge.
; HOW: 64 bytes from the tiles in work RAM where the gauge is drawn.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5261, $7E5261)
SceneRaceSendGauge:
    ldx.w #$5180
    stx.w VMADDL
    ldx.w #$0040
    stx.w DAS7L
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$E100
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    rts
