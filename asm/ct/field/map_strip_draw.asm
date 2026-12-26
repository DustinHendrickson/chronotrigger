; Drawing the strips of the map that come into view when the picture moves: a row below or above, a column
; at the right or the left, for each of the three layers. Each is drawn into its layer's own buffer, and a
; bit tells the vertical blank to send it.

; @routine C0:8243 MapDrawLayer1LowerRowStrip
; WHAT IT DOES: Draws the row of layer 1 below the picture, which comes into view next.
; HOW: 18 tiles from one column before the picture on.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08243, $C08243)
MapDrawLayer1LowerRowStrip:
    ldx.w #$C800
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_bottom
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer1Row
    lda.b #$01
    tsb.b lower_rows_wanted
    rts

; @routine C0:8263 MapDrawLayer2LowerRowStrip
; WHAT IT DOES: Draws the row of layer 2 below the picture, which comes into view next.
; HOW: The same for layer 2, where it moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08263, $C08263)
MapDrawLayer2LowerRowStrip:
    ldx.w #$D000
    stx.w WMADDL
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_bottom
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Row
    lda.b #$02
    tsb.b lower_rows_wanted
    rts

; @routine C0:8285 MapDrawSlowLayer2LowerRowStrip
; WHAT IT DOES: Draws the row of layer 2 below the picture, which comes into view next.
; HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
; half of layer 1's speed.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08285, $C08285)
MapDrawSlowLayer2LowerRowStrip:
    ldx.w #$D000
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b slow_view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b slow_view_bottom
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Row
    lda.b #$02
    tsb.b lower_rows_wanted
    rts

; @routine C0:82A5 MapDrawLayer3LowerRowStrip
; WHAT IT DOES: Draws the row of layer 3 below the picture, which comes into view next.
; HOW: The same for layer 3, which moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C082A5, $C082A5)
MapDrawLayer3LowerRowStrip:
    ldx.w #$D800
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_bottom
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer3Row
    lda.b #$04
    tsb.b lower_rows_wanted
    rts

; @routine C0:82C5 MapDrawLayer1UpperRowStrip
; WHAT IT DOES: Draws the row of layer 1 at the top of the picture, which comes into view next.
; HOW: 18 tiles from one column before the picture on.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C082C5, $C082C5)
MapDrawLayer1UpperRowStrip:
    ldx.w #$C800
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer1Row
    lda.b #$01
    tsb.b upper_rows_wanted
    rts

; @routine C0:82E5 MapDrawLayer2UpperRowStrip
; WHAT IT DOES: Draws the row of layer 2 at the top of the picture, which comes into view next.
; HOW: The same for layer 2, where it moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C082E5, $C082E5)
MapDrawLayer2UpperRowStrip:
    ldx.w #$D000
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Row
    lda.b #$02
    tsb.b upper_rows_wanted
    rts

; @routine C0:8305 MapDrawSlowLayer2UpperRowStrip
; WHAT IT DOES: Draws the row of layer 2 at the top of the picture, which comes into view next.
; HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
; half of layer 1's speed.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08305, $C08305)
MapDrawSlowLayer2UpperRowStrip:
    ldx.w #$D000
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b slow_view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b slow_view_top
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Row
    lda.b #$02
    tsb.b upper_rows_wanted
    rts

; @routine C0:8325 MapDrawLayer3UpperRowStrip
; WHAT IT DOES: Draws the row of layer 3 at the top of the picture, which comes into view next.
; HOW: The same for layer 3, which moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08325, $C08325)
MapDrawLayer3UpperRowStrip:
    ldx.w #$D800
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    dec a
    sta.b strip_column_or_ground_shape
    lda.b #$12
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer3Row
    lda.b #$04
    tsb.b upper_rows_wanted
    rts

; @routine C0:8345 MapDrawLayer1RightColumnStrip
; WHAT IT DOES: Draws the column of layer 1 at the right of the picture, which comes into view next.
; HOW: 15 tiles from one row above the picture down.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08345, $C08345)
MapDrawLayer1RightColumnStrip:
    ldx.w #$C880
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_right
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer1Column
    lda.b #$01
    tsb.b right_columns_wanted
    rts

; @routine C0:8365 MapDrawLayer2RightColumnStrip
; WHAT IT DOES: Draws the column of layer 2 at the right of the picture, which comes into view next.
; HOW: The same for layer 2, where it moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08365, $C08365)
MapDrawLayer2RightColumnStrip:
    ldx.w #$D080
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_right
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Column
    lda.b #$02
    tsb.b right_columns_wanted
    rts

; @routine C0:8385 MapDrawSlowLayer2RightColumnStrip
; WHAT IT DOES: Draws the column of layer 2 at the right of the picture, which comes into view next.
; HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
; half of layer 1's speed.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08385, $C08385)
MapDrawSlowLayer2RightColumnStrip:
    ldx.w #$D080
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b slow_view_right
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b slow_view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Column
    lda.b #$02
    tsb.b right_columns_wanted
    rts

; @routine C0:83A5 MapDrawLayer3RightColumnStrip
; WHAT IT DOES: Draws the column of layer 3 at the right of the picture, which comes into view next.
; HOW: The same for layer 3, which moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C083A5, $C083A5)
MapDrawLayer3RightColumnStrip:
    ldx.w #$D880
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_right
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer3Column
    lda.b #$04
    tsb.b right_columns_wanted
    rts

; @routine C0:83C5 MapDrawLayer1LeftColumnStrip
; WHAT IT DOES: Draws the column of layer 1 at the left of the picture, which comes into view next.
; HOW: 15 tiles from one row above the picture down.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C083C5, $C083C5)
MapDrawLayer1LeftColumnStrip:
    ldx.w #$C880
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer1Column
    lda.b #$01
    tsb.b left_columns_wanted
    rts

; @routine C0:83E5 MapDrawLayer2LeftColumnStrip
; WHAT IT DOES: Draws the column of layer 2 at the left of the picture, which comes into view next.
; HOW: The same for layer 2, where it moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C083E5, $C083E5)
MapDrawLayer2LeftColumnStrip:
    ldx.w #$D080
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Column
    lda.b #$02
    tsb.b left_columns_wanted
    rts

; @routine C0:8405 MapDrawSlowLayer2LeftColumnStrip
; WHAT IT DOES: Draws the column of layer 2 at the left of the picture, which comes into view next.
; HOW: As the one before it, but by layer 2's own place on the map, for places where that layer scrolls at
; half of layer 1's speed.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08405, $C08405)
MapDrawSlowLayer2LeftColumnStrip:
    ldx.w #$D080
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b slow_view_left
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b slow_view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer2Column
    lda.b #$02
    tsb.b left_columns_wanted
    rts

; @routine C0:8425 MapDrawLayer3LeftColumnStrip
; WHAT IT DOES: Draws the column of layer 3 at the left of the picture, which comes into view next.
; HOW: The same for layer 3, which moves together with layer 1.
; WAITS: no.
; Entry: the picture's edges on the map. Exit: nothing.
    %at($C08425, $C08425)
MapDrawLayer3LeftColumnStrip:
    ldx.w #$D880
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    lda.b view_left
    sta.b strip_column_or_ground_shape
    lda.b #$0F
    sta.b strip_tiles_or_ground_heights
    lda.b view_top
    dec a
    sta.b strip_row_or_ground_properties
    jsr.w MapDrawLayer3Column
    lda.b #$04
    tsb.b left_columns_wanted
    rts
