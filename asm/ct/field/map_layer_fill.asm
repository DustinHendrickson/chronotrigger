; Drawing a whole layer of the map at once when a place comes up, and sending it to video memory. A layer
; that moves with the player is drawn as far as the picture reaches; one that drifts by itself is drawn
; whole, so that no strips are needed later.

; @routine C0:75A0 MapClearLayerBuffer
; WHAT IT DOES: Empties the buffer a layer is drawn in, so that it can be sent as a layer with nothing on it.
; HOW: The first 32 bytes come from the start of the objects' tiles in ROM, which are all 0. Then what is
; there is copied behind itself six times, twice as much each time, up to 2048 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C075A0, $C075A0)
MapClearLayerBuffer:
    rep #$20
    phb
    ldx.w #$0000
    ldy.w #$C800
    lda.w #$001F
    mvn $7E,$D2
    ldx.w #$C800
    lda.w #$001F
    mvn $7E,$7E
    ldx.w #$C800
    lda.w #$003F
    mvn $7E,$7E
    ldx.w #$C800
    lda.w #$007F
    mvn $7E,$7E
    ldx.w #$C800
    lda.w #$00FF
    mvn $7E,$7E
    ldx.w #$C800
    lda.w #$01FF
    mvn $7E,$7E
    ldx.w #$C800
    lda.w #$03FF
    mvn $7E,$7E
    plb
    sep #$20
    rts

; @routine C0:75E9 MapDrawLayer1
; WHAT IT DOES: Draws layer 1 for the part of the map that is shown first.
; HOW: 32 rows of 16 tiles from the picture's first column and row on, one after the other into a buffer.
; WAITS: no.
; Entry: the picture's place on the map is chosen. Exit: nothing.
    %at($C075E9, $C075E9)
MapDrawLayer1:
    rep #$20
    lda.w #$C800
    sta.w WMADDL
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.b view_top
    sta.b strip_row_or_ground_properties
    lda.b #$20
    sta.b strip_rest_or_ground_marks
.L1:
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer1Row
    inc.b strip_row_or_ground_properties
    dec.b strip_rest_or_ground_marks
    bne .L1
    rts

; @routine C0:78EC MapDrawLayer2
; WHAT IT DOES: Draws layer 2 when a place comes up.
; HOW: Three ways: whole, if the layer drifts by itself; from its own place on the map, if it scrolls at
; half of layer 1's speed, and then only the rows the picture shows; or from the same place as layer 1. A
; layer drawn whole that is higher than wide gets a tile map that is higher than wide too.
; WAITS: no.
; Entry: the picture's place on the map is chosen. Exit: nothing.
    %at($C078EC, $C078EC)
MapDrawLayer2:
    rep #$20
    lda.w #$C800
    sta.w WMADDL
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.w layers_drawn_whole
    bit.b #$02
    beq .L1
    brl .L7
.L1:
    lda.w layer2_at_half_speed
    bmi .L2
    rep #$20
    bra .L3
.L2:
    rep #$20
    brl .L5
.L3:
    sep #$20
    lda.b view_top
    sta.b strip_row_or_ground_properties
    lda.b #$20
    sta.b strip_rest_or_ground_marks
.L4:
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    inc.b strip_row_or_ground_properties
    dec.b strip_rest_or_ground_marks
    bne .L4
    rts
.L5:
    sep #$20
    lda.b slow_view_left
    sta.b strip_column_or_ground_shape
    lda.b slow_view_top
.L6:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    lda.b slow_view_left
    sta.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b slow_view_bottom
    bcc .L6
    beq .L6
    rts
.L7:
    sep #$20
    stz.b strip_column_or_ground_shape
    lda.b #$00
.L8:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    stz.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L8
    beq .L8
    lda.w layer2_width
    cmp.b #$10
    bne .L10
    lda.w layer2_height
    cmp.b #$10
    bne .L12
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b #$00
.L9:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    stz.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L9
    beq .L9
    rts
.L10:
    lda.b #$20
    sta.b strip_column_or_ground_shape
    lda.b #$00
.L11:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    lda.b #$20
    sta.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L11
    beq .L11
    rts
.L12:
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b #$20
.L13:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer2Row
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$3F
    bcc .L13
    beq .L13
    lda.b #$02
    sta.b bg2_map_size
    rts

; @routine C0:7CB5 MapDrawLayer3
; WHAT IT DOES: Draws layer 3 when a place comes up.
; HOW: Whole, if the layer drifts by itself, otherwise from the same place as layer 1. A layer drawn whole
; that is higher than wide gets a tile map that is higher than wide too.
; WAITS: no.
; Entry: the picture's place on the map is chosen. Exit: nothing.
    %at($C07CB5, $C07CB5)
MapDrawLayer3:
    rep #$20
    lda.w #$C800
    sta.w WMADDL
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.w layers_drawn_whole
    bit.b #$04
    beq .L1
    bra .L3
.L1:
    lda.b view_top
    sta.b strip_row_or_ground_properties
    lda.b #$20
    sta.b strip_rest_or_ground_marks
.L2:
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer3Row
    inc.b strip_row_or_ground_properties
    dec.b strip_rest_or_ground_marks
    bne .L2
    rts
.L3:
    stz.b strip_column_or_ground_shape
    lda.b #$00
.L4:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer3Row
    stz.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L4
    beq .L4
    lda.w layer3_width
    cmp.b #$10
    bne .L6
    lda.w layer3_height
    cmp.b #$10
    bne .L8
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b #$00
.L5:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer3Row
    stz.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L5
    beq .L5
    rts
.L6:
    lda.b #$20
    sta.b strip_column_or_ground_shape
    lda.b #$00
.L7:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer3Row
    lda.b #$20
    sta.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$1F
    bcc .L7
    beq .L7
    rts
.L8:
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b #$20
.L9:
    sta.b strip_row_or_ground_properties
    lda.b #$10
    sta.b strip_tiles_or_ground_heights
    jsr.w MapDrawLayer3Row
    lda.b #$00
    sta.b strip_column_or_ground_shape
    lda.b strip_row_or_ground_properties
    inc a
    cmp.b #$3F
    bcc .L9
    beq .L9
    lda.b #$02
    sta.b bg3_map_size
    rts

; @routine C0:7F58 MapSendLayer3SecondPage
; WHAT IT DOES: Sends the buffer to the second half of layer 3's tile map.
; HOW: Leaves the rest to the common part.
; WAITS: no.
; Entry: the buffer is drawn. Exit: nothing.
    %at($C07F58, $C07F58)
MapSendLayer3SecondPage:
    ldx.w #$7400
    bra MapSendPageTo

; @routine C0:7F5D MapSendLayer3FirstPage
; WHAT IT DOES: Sends the buffer to the start of layer 3's tile map.
; HOW: Leaves the rest to the common part.
; WAITS: no.
; Entry: the buffer is drawn. Exit: nothing.
    %at($C07F5D, $C07F5D)
MapSendLayer3FirstPage:
    ldx.w #$7000

; @routine C0:7F60 MapSendPageTo
; WHAT IT DOES: Sends a page of 32 by 32 tiles from the buffer to a place in video memory.
; HOW: Notes the target and goes on.
; WAITS: no.
; Entry: x = the video memory address. Exit: nothing.
    %at($C07F60, $C07F60)
MapSendPageTo:
    stx.b video_copy_place

; @routine C0:7F62 MapSendPage
; WHAT IT DOES: Sends a page of 32 by 32 tiles from the buffer to the place in video memory that is set.
; HOW: 2048 bytes.
; WAITS: no.
; Entry: the video memory address, in work RAM. Exit: nothing.
    %at($C07F62, $C07F62)
MapSendPage:
    ldx.w #$0800
    stx.b video_copy_size

; @routine C0:7F67 MapSendBuffer
; WHAT IT DOES: Sends the buffer a layer is drawn in to video memory.
; HOW: Notes the source and how to transfer, then has channel 7 do it.
; WAITS: no; the transfer holds the processor until it is over.
; Entry: the video memory address and the length, in work RAM. Exit: nothing.
    %at($C07F67, $C07F67)
MapSendBuffer:
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$C800
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    brl FieldCopyToVideo

; @routine C0:7F77 MapSendTwoPages
; WHAT IT DOES: Sends two pages of 32 by 32 tiles from the buffer, for a layer that was drawn whole.
; HOW: 4096 bytes.
; WAITS: no.
; Entry: the video memory address, in work RAM. Exit: nothing.
    %at($C07F77, $C07F77)
MapSendTwoPages:
    ldx.w #$1000
    stx.b video_copy_size
    bra MapSendBuffer
