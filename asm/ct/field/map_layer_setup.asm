; Where the background's three layers start when a place comes up: how large their maps are, how far the
; picture may scroll, and which part of the map is shown first. Places on the map are counted in tiles of
; 16 dots, the picture's edges in halves of them.

; @routine C0:7399 MapSetSizes
; WHAT IT DOES: Works out what the layers' sizes and the place's limits mean for drawing and scrolling.
; HOW: For the width and height of each of the three layers it makes the mask that keeps a tile number
; inside the map: 16, 32 or 64 tiles; for 48 the mask is that of 64. The place's record gives the first and
; last column and row that may be seen; with the top bit of the first one set the whole of layer 1 may be.
; WAITS: no.
; Entry: the layers' sizes and the place's record. Exit: nothing.
    %at($C07399, $C07399)
MapSetSizes:
    lda.w layer1_width
    cmp.b #$40
    beq .L3
    cmp.b #$20
    beq .L1
    cmp.b #$30
    beq .L2
    lda.b #$0F
    sta.b layer1_column_mask
    bra .L4
.L1:
    lda.b #$1F
    sta.b layer1_column_mask
    bra .L4
.L2:
    lda.b #$3F
    sta.b layer1_column_mask
    bra .L4
.L3:
    lda.b #$3F
    sta.b layer1_column_mask
.L4:
    lda.w layer1_height
    cmp.b #$40
    beq .L7
    cmp.b #$20
    beq .L5
    cmp.b #$30
    beq .L6
    lda.b #$0F
    sta.b layer1_row_mask
    bra .L8
.L5:
    lda.b #$1F
    sta.b layer1_row_mask
    bra .L8
.L6:
    lda.b #$3F
    sta.b layer1_row_mask
    bra .L8
.L7:
    lda.b #$3F
    sta.b layer1_row_mask
.L8:
    lda.w layer2_width
    cmp.b #$40
    beq .L11
    cmp.b #$20
    beq .L9
    cmp.b #$30
    beq .L10
    lda.b #$0F
    sta.b layer2_column_mask
    bra .L12
.L9:
    lda.b #$1F
    sta.b layer2_column_mask
    bra .L12
.L10:
    lda.b #$3F
    sta.b layer2_column_mask
    bra .L12
.L11:
    lda.b #$3F
    sta.b layer2_column_mask
.L12:
    lda.w layer2_height
    cmp.b #$40
    beq .L15
    cmp.b #$20
    beq .L13
    cmp.b #$30
    beq .L14
    lda.b #$0F
    sta.b layer2_row_mask
    bra .L16
.L13:
    lda.b #$1F
    sta.b layer2_row_mask
    bra .L16
.L14:
    lda.b #$3F
    sta.b layer2_row_mask
    bra .L16
.L15:
    lda.b #$3F
    sta.b layer2_row_mask
.L16:
    lda.w layer3_width
    cmp.b #$40
    beq .L19
    cmp.b #$20
    beq .L17
    cmp.b #$30
    beq .L18
    lda.b #$0F
    sta.b layer3_column_mask
    bra .L20
.L17:
    lda.b #$1F
    sta.b layer3_column_mask
    bra .L20
.L18:
    lda.b #$3F
    sta.b layer3_column_mask
    bra .L20
.L19:
    lda.b #$3F
    sta.b layer3_column_mask
.L20:
    lda.w layer3_height
    cmp.b #$40
    beq .L23
    cmp.b #$20
    beq .L21
    cmp.b #$30
    beq .L22
    lda.b #$0F
    sta.b layer3_row_mask
    bra .L24
.L21:
    lda.b #$1F
    sta.b layer3_row_mask
    bra .L24
.L22:
    lda.b #$3F
    sta.b layer3_row_mask
    bra .L24
.L23:
    lda.b #$3F
    sta.b layer3_row_mask
.L24:
    ldx.w place_record_offset
    lda.l place_limit_left,x
    bmi .L25
    sta.b scroll_limit_left
    lda.l place_limit_top,x
    sta.b scroll_limit_top
    lda.l place_limit_right,x
    sta.b scroll_limit_right
    lda.l place_limit_bottom,x
    sta.b scroll_limit_bottom
    rts
.L25:
    stz.b scroll_limit_left
    stz.b scroll_limit_top
    lda.w layer1_width
    dec a
    sta.b scroll_limit_right
    lda.w layer1_height
    dec a
    sta.b scroll_limit_bottom
    rts

; @routine C0:74A6 MapPlacePicture
; WHAT IT DOES: Chooses the part of the map that is shown when a place comes up, with the player in the
; middle where the place's limits allow it.
; HOW: Columns and rows are worked out one after the other. If layer 2 scrolls at half of layer 1's speed,
; its own edges are half as far along. The three layers start at the top left of their tile maps in video
; memory, and the strips to be drawn when scrolling begins are placed for that.
; WAITS: no.
; Entry: the player's tile and the place's limits. Exit: nothing.
    %at($C074A6, $C074A6)
MapPlacePicture:
    jsr.w MapPlacePictureAcross
    jsr.w MapPlacePictureDown
    lda.w layer2_at_half_speed
    bpl .L1
    lda.b view_left
    lsr a
    and.b #$FE
    sta.b slow_view_left
    clc
    adc.b #$20
    sta.b slow_view_right
    lda.b view_top
    lsr a
    sta.b slow_view_top
    clc
    adc.b #$1C
    sta.b slow_view_bottom
.L1:
    rep #$20
    stz.b layer1_map_column
    stz.b layer2_map_corner
    stz.b layer3_map_corner
    sep #$20
    brl MapPlaceStrips

; @routine C0:74D4 MapRestartLayer1
; WHAT IT DOES: Puts layer 1 back to the start of its tile map in video memory.
; HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C074D4, $C074D4)
MapRestartLayer1:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    stz.b layer1_map_column
    stz.b bg1_scroll_across
    stz.b bg1_scroll_down

; @routine C0:74E1 MapPlaceStripsAfterRestart
; WHAT IT DOES: Works out where in video memory the next strips of the layers go, after one of them has
; been put back.
; HOW: Shared end of the three routines around it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C074E1, $C074E1)
MapPlaceStripsAfterRestart:
    sep #$20
    jsr.w MapPlaceStrips
    pld
    rts

; @routine C0:74E8 MapRestartLayer2
; WHAT IT DOES: Puts layer 2 back to the start of its tile map in video memory.
; HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C074E8, $C074E8)
MapRestartLayer2:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    stz.b layer2_map_corner
    stz.b bg2_scroll_across
    stz.b bg2_scroll_down
    bra MapPlaceStripsAfterRestart

; @routine C0:74F7 MapRestartLayer3
; WHAT IT DOES: Puts layer 3 back to the start of its tile map in video memory.
; HOW: Its place in the tile map and its scroll position become 0; the shared end works out the strips.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C074F7, $C074F7)
MapRestartLayer3:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    stz.b layer3_map_corner
    stz.b bg3_scroll_across
    stz.b bg3_scroll_down
    bra MapPlaceStripsAfterRestart

; @routine C0:7506 MapPlacePictureAcross
; WHAT IT DOES: Works out the first and last column shown, with the player in the middle unless the map's
; edge is too near.
; HOW: Within 8 tiles of the left limit the picture starts there; within 8 of the right one it ends there.
; WAITS: no.
; Entry: the player's column and the place's limits. Exit: nothing.
    %at($C07506, $C07506)
MapPlacePictureAcross:
    lda.b scroll_limit_left
    clc
    adc.b #$08
    sta.b layer_scratch_column
    lda.w arrival_column
    cmp.b layer_scratch_column
    beq .L1
    bcs .L2
    lda.b scroll_limit_left
    asl a
    sta.b view_left
    clc
    adc.b #$20
    sta.b view_right
    bra .L4
.L1:
    lda.b scroll_limit_left
    asl a
    sta.b view_left
    clc
    adc.b #$20
    sta.b view_right
    bra .L4
.L2:
    sec
    sbc.b #$08
    asl a
    sta.b view_left
    lda.b scroll_limit_right
    sec
    sbc.b #$08
    cmp.w arrival_column
    bcs .L3
    lda.b scroll_limit_right
    inc a
    asl a
    sta.b view_right
    sec
    sbc.b #$20
    sta.b view_left
    bra .L4
.L3:
    lda.b view_left
    clc
    adc.b #$20
    sta.b view_right
.L4:
    rts

; @routine C0:7553 MapPlacePictureDown
; WHAT IT DOES: Works out the first and last row shown, with the player in the middle unless the map's edge
; is too near.
; HOW: Within 8 tiles of the upper limit the picture starts there; within 6 of the lower one it ends there.
; WAITS: no.
; Entry: the player's row and the place's limits. Exit: nothing.
    %at($C07553, $C07553)
MapPlacePictureDown:
    lda.b scroll_limit_top
    clc
    adc.b #$08
    sta.b layer_scratch_column
    lda.w arrival_row
    cmp.b layer_scratch_column
    beq .L1
    bcs .L2
    lda.b scroll_limit_top
    asl a
    sta.b view_top
    clc
    adc.b #$1C
    sta.b view_bottom
    bra .L4
.L1:
    lda.b scroll_limit_top
    asl a
    sta.b view_top
    clc
    adc.b #$1C
    sta.b view_bottom
    bra .L4
.L2:
    sec
    sbc.b #$08
    asl a
    sta.b view_top
    lda.b scroll_limit_bottom
    sec
    sbc.b #$06
    cmp.w arrival_row
    bcs .L3
    lda.b scroll_limit_bottom
    inc a
    asl a
    sta.b view_bottom
    sec
    sbc.b #$1C
    sta.b view_top
    bra .L4
.L3:
    lda.b view_top
    clc
    adc.b #$1C
    sta.b view_bottom
.L4:
    rts

; @routine C0:7F7E MapClearLayerState
; WHAT IT DOES: Clears everything that is known about the layers and their scrolling.
; HOW: Fills the 256 bytes of that direct page with 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07F7E, $C07F7E)
MapClearLayerState:
    phd
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    ldx.w #$0100
    stx.b video_copy_size
    ldx.w #$1D00
    stx.b video_copy_from
    lda.b #$00
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    pld
    rts
