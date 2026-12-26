; Drawing the edges the scrolling has brought into view: a row or column of tiles for each layer that needs
; one. The layers' tile maps in video memory are rings of 64 columns and 32 rows, and the view's corner in
; them goes along.

; @routine C0:979B MapDrawRightEdge
; WHAT IT DOES: Draws the new right column of each layer that needs one.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes on by one column.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C0979B, $C0979B)
MapDrawRightEdge:
    lda.b right_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1RightColumnStrip
    lda.b layer1_map_column
    inc a
    and.b #$3F
    sta.b layer1_map_column
    lda.b right_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawLayer2RightColumnStrip
    lda.b layer2_map_corner
    inc a
    and.b #$3F
    sta.b layer2_map_corner
    lda.b right_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3RightColumnStrip
    lda.b layer3_map_corner
    inc a
    and.b #$3F
    sta.b layer3_map_corner
.L3:
    rts

; @routine C0:97CC MapDrawRightEdgeSlow
; WHAT IT DOES: Draws the new right column of each layer that needs one, on a map where layer 2 goes at half
; the speed.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes on by one column.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C097CC, $C097CC)
MapDrawRightEdgeSlow:
    lda.b right_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1RightColumnStrip
    lda.b layer1_map_column
    inc a
    and.b #$3F
    sta.b layer1_map_column
    lda.b right_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawSlowLayer2RightColumnStrip
    lda.b layer2_map_corner
    inc a
    and.b #$3F
    sta.b layer2_map_corner
    lda.b right_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3RightColumnStrip
    lda.b layer3_map_corner
    inc a
    and.b #$3F
    sta.b layer3_map_corner
.L3:
    rts

; @routine C0:97FD MapDrawLeftEdge
; WHAT IT DOES: Draws the new left column of each layer that needs one.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes back by one column.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C097FD, $C097FD)
MapDrawLeftEdge:
    lda.b left_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1LeftColumnStrip
    lda.b layer1_map_column
    dec a
    and.b #$3F
    sta.b layer1_map_column
    lda.b left_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawLayer2LeftColumnStrip
    lda.b layer2_map_corner
    dec a
    and.b #$3F
    sta.b layer2_map_corner
    lda.b left_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3LeftColumnStrip
    lda.b layer3_map_corner
    dec a
    and.b #$3F
    sta.b layer3_map_corner
.L3:
    rts

; @routine C0:982E MapDrawLeftEdgeSlow
; WHAT IT DOES: Draws the new left column of each layer that needs one, on a map where layer 2 goes at half
; the speed.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes back by one column.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C0982E, $C0982E)
MapDrawLeftEdgeSlow:
    lda.b left_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1LeftColumnStrip
    lda.b layer1_map_column
    dec a
    and.b #$3F
    sta.b layer1_map_column
    lda.b left_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawSlowLayer2LeftColumnStrip
    lda.b layer2_map_corner
    dec a
    and.b #$3F
    sta.b layer2_map_corner
    lda.b left_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3LeftColumnStrip
    lda.b layer3_map_corner
    dec a
    and.b #$3F
    sta.b layer3_map_corner
.L3:
    rts

; @routine C0:985F MapDrawLowerEdge
; WHAT IT DOES: Draws the new lower row of each layer that needs one.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes on by one row.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C0985F, $C0985F)
MapDrawLowerEdge:
    lda.b lower_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1LowerRowStrip
    lda.b layer1_map_row
    inc a
    and.b #$1F
    sta.b layer1_map_row
    lda.b lower_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawLayer2LowerRowStrip
    lda.b layer2_map_corner+1
    inc a
    and.b #$1F
    sta.b layer2_map_corner+1
    lda.b lower_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3LowerRowStrip
    lda.b layer3_map_corner+1
    inc a
    and.b #$1F
    sta.b layer3_map_corner+1
.L3:
    rts

; @routine C0:9890 MapDrawLowerEdgeSlow
; WHAT IT DOES: Draws the new lower row of each layer that needs one, on a map where layer 2 goes at half the
; speed.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes on by one row.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C09890, $C09890)
MapDrawLowerEdgeSlow:
    lda.b lower_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1LowerRowStrip
    lda.b layer1_map_row
    inc a
    and.b #$1F
    sta.b layer1_map_row
    lda.b lower_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawSlowLayer2LowerRowStrip
    lda.b layer2_map_corner+1
    inc a
    and.b #$1F
    sta.b layer2_map_corner+1
    lda.b lower_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3LowerRowStrip
    lda.b layer3_map_corner+1
    inc a
    and.b #$1F
    sta.b layer3_map_corner+1
.L3:
    rts

; @routine C0:98C1 MapDrawUpperEdge
; WHAT IT DOES: Draws the new upper row of each layer that needs one.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes back by one row.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C098C1, $C098C1)
MapDrawUpperEdge:
    lda.b upper_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1UpperRowStrip
    lda.b layer1_map_row
    dec a
    and.b #$1F
    sta.b layer1_map_row
    lda.b upper_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawLayer2UpperRowStrip
    lda.b layer2_map_corner+1
    dec a
    and.b #$1F
    sta.b layer2_map_corner+1
    lda.b upper_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3UpperRowStrip
    lda.b layer3_map_corner+1
    dec a
    and.b #$1F
    sta.b layer3_map_corner+1
.L3:
    rts

; @routine C0:98F2 MapDrawUpperEdgeSlow
; WHAT IT DOES: Draws the new upper row of each layer that needs one, on a map where layer 2 goes at half the
; speed.
; HOW: The notes the scrolling made say which layers; each drawn one's corner in the ring of video memory
; goes back by one row.
; WAITS: no.
; Entry: the notes. Exit: nothing.
    %at($C098F2, $C098F2)
MapDrawUpperEdgeSlow:
    lda.b upper_edge_new
    bit.b #$01
    beq .L1
    jsr.w MapDrawLayer1UpperRowStrip
    lda.b layer1_map_row
    dec a
    and.b #$1F
    sta.b layer1_map_row
    lda.b upper_edge_new
.L1:
    bit.b #$02
    beq .L2
    jsr.w MapDrawSlowLayer2UpperRowStrip
    lda.b layer2_map_corner+1
    dec a
    and.b #$1F
    sta.b layer2_map_corner+1
    lda.b upper_edge_new
.L2:
    bit.b #$04
    beq .L3
    jsr.w MapDrawLayer3UpperRowStrip
    lda.b layer3_map_corner+1
    dec a
    and.b #$1F
    sta.b layer3_map_corner+1
.L3:
    rts
