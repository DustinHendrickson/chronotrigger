; The three map layers moving by whole pixels: each routine takes one layer one way, pixel by pixel, keeps
; its place and notes when a new row or column of 8-pixel tiles comes into view.

; @routine C0:944B MapLayer1Right
; WHAT IT DOES: Scrolls the view on layer 1 to the right.
; HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new right column is noted
; to be drawn.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C0944B, $C0944B)
MapLayer1Right:
    lda.b layer1_pixels_right
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg1_scroll_across
    inx
    stx.b bg1_scroll_across
    lda.b layer1_pixel_x
    cmp.b #$0F
    bne .L3
    inc.b view_left
    inc.b view_right
    lda.b #$01
    sta.b right_edge_new
    lda.b #$FF
.L3:
    cmp.b #$07
    bne .L4
    inc.b view_left
    inc.b view_right
    lda.b #$01
    sta.b right_edge_new
    lda.b #$07
.L4:
    inc a
    sta.b layer1_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:947D MapLayer1Left
; WHAT IT DOES: Scrolls the view on layer 1 to the left.
; HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new left column is noted to
; be drawn.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C0947D, $C0947D)
MapLayer1Left:
    lda.b layer1_pixels_left
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg1_scroll_across
    dex
    stx.b bg1_scroll_across
    lda.b layer1_pixel_x
    bne .L3
    dec.b view_right
    dec.b view_left
    lda.b #$01
    sta.b left_edge_new
    lda.b #$10
.L3:
    cmp.b #$08
    bne .L4
    dec.b view_right
    dec.b view_left
    lda.b #$01
    sta.b left_edge_new
    lda.b #$08
.L4:
    dec a
    sta.b layer1_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:94AD MapLayer1Down
; WHAT IT DOES: Scrolls the view on layer 1 down.
; HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new lower row is noted to
; be drawn.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C094AD, $C094AD)
MapLayer1Down:
    lda.b layer1_pixels_down
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg1_scroll_down
    inx
    stx.b bg1_scroll_down
    lda.b layer1_pixel_y
    cmp.b #$0F
    bne .L3
    inc.b view_top
    inc.b view_bottom
    lda.b #$01
    sta.b lower_edge_new
    lda.b #$FF
.L3:
    cmp.b #$07
    bne .L4
    inc.b view_top
    inc.b view_bottom
    lda.b #$01
    sta.b lower_edge_new
    lda.b #$07
.L4:
    inc a
    sta.b layer1_pixel_y
    dec.b spot_x
    bne .L2
    rts

; @routine C0:94DF MapLayer1Up
; WHAT IT DOES: Scrolls the view on layer 1 up.
; HOW: A pixel at a time. Every 8 pixels the view's two edges go on by one, and a new upper row is noted to
; be drawn.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C094DF, $C094DF)
MapLayer1Up:
    lda.b layer1_pixels_up
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg1_scroll_down
    dex
    stx.b bg1_scroll_down
    lda.b layer1_pixel_y
    bne .L3
    dec.b view_top
    dec.b view_bottom
    lda.b #$01
    sta.b upper_edge_new
    lda.b #$10
.L3:
    cmp.b #$08
    bne .L4
    dec.b view_top
    dec.b view_bottom
    lda.b #$01
    sta.b upper_edge_new
    lda.b #$08
.L4:
    dec a
    sta.b layer1_pixel_y
    dec.b spot_x
    bne .L2
    rts

; @routine C0:950F MapLayer2Right
; WHAT IT DOES: Scrolls the view on layer 2 to the right.
; HOW: A pixel at a time. Every 8 pixels a new right column is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C0950F, $C0950F)
MapLayer2Right:
    lda.b layer2_pixels_right
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg2_scroll_across
    inx
    stx.b bg2_scroll_across
    lda.b layer2_pixel_x
    cmp.b #$0F
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L3
    lda.b #$02
    tsb.b right_edge_new
.L3:
    lda.b #$FF
.L4:
    cmp.b #$07
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L5
    lda.b #$02
    tsb.b right_edge_new
.L5:
    lda.b #$07
.L6:
    inc a
    sta.b layer2_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:9545 MapLayer2Left
; WHAT IT DOES: Scrolls the view on layer 2 to the left.
; HOW: A pixel at a time. Every 8 pixels a new left column is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C09545, $C09545)
MapLayer2Left:
    lda.b layer2_pixels_left
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg2_scroll_across
    dex
    stx.b bg2_scroll_across
    lda.b layer2_pixel_x
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L3
    lda.b #$02
    tsb.b left_edge_new
.L3:
    lda.b #$10
.L4:
    cmp.b #$08
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L5
    lda.b #$02
    tsb.b left_edge_new
.L5:
    lda.b #$08
.L6:
    dec a
    sta.b layer2_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:9579 MapLayer2Down
; WHAT IT DOES: Scrolls the view on layer 2 down.
; HOW: A pixel at a time. Every 8 pixels a new lower row is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C09579, $C09579)
MapLayer2Down:
    lda.b layer2_pixels_down
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg2_scroll_down
    inx
    stx.b bg2_scroll_down
    lda.b layer2_pixel_y
    cmp.b #$0F
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L3
    lda.b #$02
    tsb.b lower_edge_new
.L3:
    lda.b #$FF
.L4:
    cmp.b #$07
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L5
    lda.b #$02
    tsb.b lower_edge_new
.L5:
    lda.b #$07
.L6:
    inc a
    sta.b layer2_pixel_y
    dec.b spot_x
    bne .L2
    rts

; @routine C0:95AF MapLayer2Up
; WHAT IT DOES: Scrolls the view on layer 2 up.
; HOW: A pixel at a time. Every 8 pixels a new upper row is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C095AF, $C095AF)
MapLayer2Up:
    lda.b layer2_pixels_up
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg2_scroll_down
    dex
    stx.b bg2_scroll_down
    lda.b layer2_pixel_y
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L3
    lda.b #$02
    tsb.b upper_edge_new
.L3:
    lda.b #$10
.L4:
    cmp.b #$08
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L5
    lda.b #$02
    tsb.b upper_edge_new
.L5:
    lda.b #$08
.L6:
    dec a
    sta.b layer2_pixel_y
    dec.b spot_x
    bne .L2
    rts

; @routine C0:95E3 MapLayer2SlowRight
; WHAT IT DOES: Scrolls layer 2 to the right on a map where it goes at half the speed of layer 1.
; HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
; right column is noted to be drawn.
; WAITS: no.
; Entry: the number of steps is set. Exit: nothing.
    %at($C095E3, $C095E3)
MapLayer2SlowRight:
    lda.b layer2_pixels_right
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    lda.b layer2_pixel_x
    cmp.b #$1F
    bne .L3
    inc.b slow_view_left
    inc.b slow_view_right
    lda.b #$02
    tsb.b right_edge_new
    lda.b #$FF
.L3:
    cmp.b #$0F
    bne .L4
    inc.b slow_view_left
    inc.b slow_view_right
    lda.b #$02
    tsb.b right_edge_new
    lda.b #$0F
.L4:
    inc a
    sta.b layer2_pixel_x
    and.b #$01
    bne .L5
    ldx.b bg2_scroll_across
    inx
    stx.b bg2_scroll_across
.L5:
    dec.b spot_x
    bne .L2
    rts

; @routine C0:9619 MapLayer2SlowLeft
; WHAT IT DOES: Scrolls layer 2 to the left on a map where it goes at half the speed of layer 1.
; HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
; left column is noted to be drawn.
; WAITS: no.
; Entry: the number of steps is set. Exit: nothing.
    %at($C09619, $C09619)
MapLayer2SlowLeft:
    lda.b layer2_pixels_left
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    lda.b layer2_pixel_x
    bne .L3
    dec.b slow_view_right
    dec.b slow_view_left
    lda.b #$02
    tsb.b left_edge_new
    lda.b #$20
.L3:
    cmp.b #$10
    bne .L4
    dec.b slow_view_right
    dec.b slow_view_left
    lda.b #$02
    tsb.b left_edge_new
    lda.b #$10
.L4:
    dec a
    sta.b layer2_pixel_x
    and.b #$01
    bne .L5
    ldx.b bg2_scroll_across
    dex
    stx.b bg2_scroll_across
.L5:
    dec.b spot_x
    bne .L2
    rts

; @routine C0:964D MapLayer2SlowDown
; WHAT IT DOES: Scrolls layer 2 down on a map where it goes at half the speed of layer 1.
; HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
; lower row is noted to be drawn.
; WAITS: no.
; Entry: the number of steps is set. Exit: nothing.
    %at($C0964D, $C0964D)
MapLayer2SlowDown:
    lda.b layer2_pixels_down
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    lda.b layer2_pixel_y
    cmp.b #$1F
    bne .L3
    inc.b slow_view_top
    inc.b slow_view_bottom
    lda.b #$02
    tsb.b lower_edge_new
    lda.b #$FF
.L3:
    cmp.b #$0F
    bne .L4
    inc.b slow_view_top
    inc.b slow_view_bottom
    lda.b #$02
    tsb.b lower_edge_new
    lda.b #$0F
.L4:
    inc a
    sta.b layer2_pixel_y
    and.b #$01
    bne .L5
    ldx.b bg2_scroll_down
    inx
    stx.b bg2_scroll_down
.L5:
    dec.b spot_x
    bne .L2
    rts

; @routine C0:9683 MapLayer2SlowUp
; WHAT IT DOES: Scrolls layer 2 up on a map where it goes at half the speed of layer 1.
; HOW: A step at a time, two for a pixel. Every 16 steps the layer's own two edges go on by one, and a new
; upper row is noted to be drawn.
; WAITS: no.
; Entry: the number of steps is set. Exit: nothing.
    %at($C09683, $C09683)
MapLayer2SlowUp:
    lda.b layer2_pixels_up
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    lda.b layer2_pixel_y
    bne .L3
    dec.b slow_view_top
    dec.b slow_view_bottom
    lda.b #$02
    tsb.b upper_edge_new
    lda.b #$20
.L3:
    cmp.b #$10
    bne .L4
    dec.b slow_view_top
    dec.b slow_view_bottom
    lda.b #$02
    tsb.b upper_edge_new
    lda.b #$10
.L4:
    dec a
    sta.b layer2_pixel_y
    and.b #$01
    bne .L5
    ldx.b bg2_scroll_down
    dex
    stx.b bg2_scroll_down
.L5:
    dec.b spot_x
    bne .L2
    rts

; @routine C0:96B7 MapLayer3Right
; WHAT IT DOES: Scrolls the view on layer 3 to the right.
; HOW: A pixel at a time. Every 8 pixels a new right column is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C096B7, $C096B7)
MapLayer3Right:
    lda.b layer3_pixels_right
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg3_scroll_across
    inx
    stx.b bg3_scroll_across
    lda.b layer3_pixel_x
    cmp.b #$0F
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L3
    lda.b #$04
    tsb.b right_edge_new
.L3:
    lda.b #$FF
.L4:
    cmp.b #$07
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L5
    lda.b #$04
    tsb.b right_edge_new
.L5:
    lda.b #$07
.L6:
    inc a
    sta.b layer3_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:96ED MapLayer3Left
; WHAT IT DOES: Scrolls the view on layer 3 to the left.
; HOW: A pixel at a time. Every 8 pixels a new left column is noted to be drawn, unless the layer moves by
; itself.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C096ED, $C096ED)
MapLayer3Left:
    lda.b layer3_pixels_left
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    ldx.b bg3_scroll_across
    dex
    stx.b bg3_scroll_across
    lda.b layer3_pixel_x
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L3
    lda.b #$04
    tsb.b left_edge_new
.L3:
    lda.b #$10
.L4:
    cmp.b #$08
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L5
    lda.b #$04
    tsb.b left_edge_new
.L5:
    lda.b #$08
.L6:
    dec a
    sta.b layer3_pixel_x
    dec.b spot_x
    bne .L2
    rts

; @routine C0:9721 MapLayer3Down
; WHAT IT DOES: Scrolls the view on layer 3 down.
; HOW: A pixel at a time. Every 8 pixels a new lower row is noted to be drawn, unless the layer moves by
; itself. A count goes along with it, four a pixel, that nothing in the field reads.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C09721, $C09721)
MapLayer3Down:
    lda.b layer3_pixels_down
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    inc.b layer3_wave_line
    inc.b layer3_wave_line
    inc.b layer3_wave_line
    inc.b layer3_wave_line
    ldx.b bg3_scroll_down
    inx
    stx.b bg3_scroll_down
    lda.b layer3_pixel_y
    cmp.b #$0F
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L3
    lda.b #$04
    tsb.b lower_edge_new
.L3:
    lda.b #$FF
.L4:
    cmp.b #$07
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L5
    lda.b #$04
    tsb.b lower_edge_new
.L5:
    lda.b #$07
.L6:
    inc a
    sta.b layer3_pixel_y
    dec.b spot_x
    bne .L2
    rts

; @routine C0:975F MapLayer3Up
; WHAT IT DOES: Scrolls the view on layer 3 up.
; HOW: A pixel at a time. Every 8 pixels a new upper row is noted to be drawn, unless the layer moves by
; itself. A count goes along with it, four a pixel, that nothing in the field reads.
; WAITS: no.
; Entry: the number of pixels is set. Exit: nothing.
    %at($C0975F, $C0975F)
MapLayer3Up:
    lda.b layer3_pixels_up
    bne .L1
    rts
.L1:
    sta.b spot_x
.L2:
    dec.b layer3_wave_line
    dec.b layer3_wave_line
    dec.b layer3_wave_line
    dec.b layer3_wave_line
    ldx.b bg3_scroll_down
    dex
    stx.b bg3_scroll_down
    lda.b layer3_pixel_y
    bne .L4
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L3
    lda.b #$04
    tsb.b upper_edge_new
.L3:
    lda.b #$10
.L4:
    cmp.b #$08
    bne .L6
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L5
    lda.b #$04
    tsb.b upper_edge_new
.L5:
    lda.b #$08
.L6:
    dec a
    sta.b layer3_pixel_y
    dec.b spot_x
    bne .L2
    rts
