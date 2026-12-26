; A frame of walking and scrolling: from the step the pad or an event asks for to the pixels each of the
; map's three layers goes, and the bringing of the view to a whole tile. Steps are in 16ths of a pixel.

; @routine C0:87F1 MapDrawRightColumns
; WHAT IT DOES: Draws the column at the right edge of each layer once, when a map is set up, so that the
; first frame has something to send.
; HOW: Layer 2 has two ways of being drawn, by the kind of the map. Layers 2 and 3 are left out when they
; move on their own. Then the video addresses for the edges of all layers are worked out.
; WAITS: no.
; Entry: the map's layers are laid out. Exit: Y as the working out of the addresses left it.
    %at($C087F1, $C087F1)
MapDrawRightColumns:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1RightColumnStrip
    lda.b layers_drawn_whole
    bit.b #$02
    bne .L2
    lda.w layer2_at_half_speed
    bpl .L1
    jsr.w MapDrawSlowLayer2RightColumnStrip
    bra .L2
.L1:
    jsr.w MapDrawLayer2RightColumnStrip
.L2:
    lda.b layers_drawn_whole
    bit.b #$04
    bne .L3
    jsr.w MapDrawLayer3RightColumnStrip
.L3:
    jsr.w MapPlaceStrips
    pld
    rts

; @routine C0:881E MapWalkAndScroll
; WHAT IT DOES: One frame of the player's walking and the map's scrolling.
; HOW: The step begins as the push of the ground stood on. The pad adds to it when the player has control,
; the walls and objects around the leader change or stop it, the map's limits decide what the leader and what
; the view gets of it, and the layers go.
; WAITS: no.
; Entry: the pad has been read. Exit: nothing.
    %at($C0881E, $C0881E)
MapWalkAndScroll:
    lda.b #$80
    sta.w talk_object
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapStepFromGround
    stz.b pad_speed_x
    stz.b pad_speed_y
    lda.w choice_state
    bne .L1
    lda.w player_control
    beq .L1
    jsr.w MapWalkByPad
.L1:
    lda.w map_scrolling_on
    beq .L2
    sep #$10
    jsr.w MapStepAgainstWalls
    rep #$10
.L2:
    jsr.w MapLeaderStepAtEdges
    jsr.w MapViewStepAtLimits
    jsr.w MapLayerTravel
    jsr.w MapScrollLayers
    pld
    rts

; @routine C0:885A MapAlignViewToTile
; WHAT IT DOES: Scrolls the view, a pixel a frame, until its corner stands on a whole tile.
; HOW: Three states. 0: nothing to do. 1: chooses the way for each direction that is off a tile, by which
; half of the screen the leader stands in, moves the first pixel and goes to 2. 2: goes on, stops each
; direction when it is on a tile, and returns to 0 when both are. Any other state is set back to 0.
; WAITS: no.
; Entry: the state is in its place. Exit: nothing.
    %at($C0885A, $C0885A)
MapAlignViewToTile:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    lda.w view_align_step
    bne .L1
    pld
    rts
.L1:
    dec a
    beq .L2
    dec a
    beq .L8
    stz.w view_align_step
    pld
    rts
.L2:
    stz.b frame_step_x
    stz.b frame_step_y
    stz.b leader_step_x
    stz.b leader_step_y
    sep #$10
    ldx.w leader_object
    lda.b layer1_pixel_x
    beq .L4
    lda.w object_screen_x,x
    cmp.b #$80
    bcc .L3
    lda.b #$10
    sta.b frame_step_x
    bra .L4
.L3:
    lda.b #$F0
    sta.b frame_step_x
.L4:
    lda.b layer1_pixel_y
    bne .L5
    lda.b layer1_pixel_x
    bne .L7
    rep #$10
    stz.w view_align_step
    pld
    rts
.L5:
    lda.w object_screen_y,x
    cmp.b #$88
    bcc .L6
    lda.b #$10
    sta.b frame_step_y
    bra .L7
.L6:
    lda.b #$F0
    sta.b frame_step_y
.L7:
    rep #$10
    jsr.w MapLayerTravel
    jsr.w MapScrollLayers
    inc.w view_align_step
    pld
    rts
.L8:
    stz.b leader_step_x
    stz.b leader_step_y
    lda.b layer1_pixel_x
    bne .L9
    stz.b frame_step_x
.L9:
    lda.b layer1_pixel_y
    bne .L10
    stz.b frame_step_y
    lda.b layer1_pixel_x
    bne .L10
    stz.w view_align_step
    pld
    rts
.L10:
    jsr.w MapLayerTravel
    jsr.w MapScrollLayers
    pld
    rts

; @routine C0:88E5 MapStepFromGround
; WHAT IT DOES: Begins the frame's step with the push of the ground the leader stands on.
; HOW: Copies the push, which the last tile walked on has set, in both directions.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C088E5, $C088E5)
MapStepFromGround:
    lda.b ground_push_x
    sta.b frame_step_x
    lda.b ground_push_y
    sta.b frame_step_y
    rts

; @routine C0:9175 MapLeaderStepAtEdges
; WHAT IT DOES: Decides how far the leader itself goes: the step, but nothing where the map ends.
; HOW: Each direction has its own test of the leader's tile against the map's limits.
; WAITS: no.
; Entry: the step after the walls have had their say. Exit: nothing; the leader's movement is stored.
    %at($C09175, $C09175)
MapLeaderStepAtEdges:
    stz.b leader_step_x
    stz.b leader_step_y
    tdc
    xba
    lda.w leader_object
    tax
    lda.b frame_step_x
    beq .L3
    bpl .L1
    jsr.w ObjectReachedLeftEdge
    bcs .L3
    bra .L2
.L1:
    jsr.w ObjectReachedRightEdge
    bcs .L3
.L2:
    lda.b frame_step_x
    sta.b leader_step_x
.L3:
    lda.b frame_step_y
    beq .L6
    bpl .L4
    jsr.w ObjectReachedUpperEdge
    bcs .L6
    bra .L5
.L4:
    jsr.w ObjectReachedLowerEdge
    bcs .L6
.L5:
    lda.b frame_step_y
    sta.b leader_step_y
.L6:
    rts

; @routine C0:91AC MapLayerTravel
; WHAT IT DOES: Works out how many pixels each of the three layers scrolls this frame.
; HOW: While an event sends the view to a tile, the step is replaced by one towards it. Shaking is worked out
; if it is on. Layer 1 goes by the step; layers 2 and 3 go with it or on their own, each with its own drift,
; and an event can scroll any of them on top of that for a counted number of frames. The sums are 16ths of a
; pixel; whole pixels are taken out and what is left stays for the next frame. The shaking does not reach a
; layer that is on its own. An event's scrolling is cleared when its frames are over.
; WAITS: no.
; Entry: the frame's step. Exit: nothing; the pixels are stored as right, left, down and up for each layer.
    %at($C091AC, $C091AC)
MapLayerTravel:
    lda.b scroll_command_state
    beq .L6
    lda.b scroll_goal_column
    cmp.b view_left
    beq .L2
    bcc .L1
    lda.b #$10
    sta.b frame_step_x
    bra .L3
.L1:
    lda.b #$F0
    sta.b frame_step_x
    bra .L3
.L2:
    lda.b bg1_scroll_across
    and.b #$0F
    bne .L1
    lda.b #$01
    tsb.b scroll_goal_reached
.L3:
    lda.b scroll_goal_row
    cmp.b view_top
    beq .L5
    bcc .L4
    lda.b #$10
    sta.b frame_step_y
    bra .L6
.L4:
    lda.b #$F0
    sta.b frame_step_y
    bra .L6
.L5:
    lda.b bg1_scroll_down
    and.b #$0F
    bne .L4
    lda.b #$02
    tsb.b scroll_goal_reached
    lda.b scroll_goal_reached
    cmp.b #$03
    bne .L6
    lda.b #$02
    sta.b scroll_command_state
    stz.b scroll_goal_reached
.L6:
    lda.w map_shaking
    beq .L10
    lda.w play_time_frames
    bit.b #$01
    bne .L7
    and.b #$04
    asl a
    asl a
    sta.b shake_x
    lda.w play_time_frames
    and.b #$02
    asl a
    asl a
    asl a
    sta.b shake_y
    bra .L8
.L7:
    and.b #$04
    asl a
    asl a
    eor.b #$FF
    inc a
    sta.b shake_x
    lda.w play_time_frames
    and.b #$02
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    sta.b shake_y
.L8:
    lda.b view_left
    bne .L9
    stz.b shake_x
.L9:
    lda.b view_top
    bne .L10
    stz.b shake_y
.L10:
    lda.b frame_step_x
    clc
    adc.b layer1_travel_x
    clc
    adc.b event_scroll_1_x
    clc
    adc.b shake_x
    sta.b layer1_travel_x
    lda.b frame_step_y
    clc
    adc.b layer1_travel_y
    clc
    adc.b event_scroll_1_y
    clc
    adc.b shake_y
    sta.b layer1_travel_y
    lda.b layers_on_their_own
    bit.b #$02
    beq .L11
    clc
    lda.b layer2_drift_x
    adc.b layer2_travel_x
    clc
    adc.b event_scroll_2_x
    sta.b layer2_travel_x
    clc
    lda.b layer2_drift_y
    adc.b layer2_travel_y
    clc
    adc.b event_scroll_2_y
    sta.b layer2_travel_y
    bra .L12
.L11:
    lda.b frame_step_x
    clc
    adc.b layer2_drift_x
    clc
    adc.b layer2_travel_x
    clc
    adc.b event_scroll_2_x
    clc
    adc.b shake_x
    sta.b layer2_travel_x
    lda.b frame_step_y
    clc
    adc.b layer2_drift_y
    clc
    adc.b layer2_travel_y
    clc
    adc.b event_scroll_2_y
    clc
    adc.b shake_y
    sta.b layer2_travel_y
.L12:
    lda.b layers_on_their_own
    bit.b #$04
    beq .L13
    clc
    lda.b layer3_drift_x
    adc.b layer3_travel_x
    clc
    adc.b event_scroll_3_x
    sta.b layer3_travel_x
    clc
    lda.b layer3_drift_y
    adc.b layer3_travel_y
    clc
    adc.b event_scroll_3_y
    sta.b layer3_travel_y
    bra .L14
.L13:
    lda.b frame_step_x
    clc
    adc.b layer3_drift_x
    clc
    adc.b layer3_travel_x
    clc
    adc.b event_scroll_3_x
    clc
    adc.b shake_x
    sta.b layer3_travel_x
    lda.b frame_step_y
    clc
    adc.b layer3_drift_y
    clc
    adc.b layer3_travel_y
    clc
    adc.b event_scroll_3_y
    clc
    adc.b shake_y
    sta.b layer3_travel_y
.L14:
    lda.b layer1_travel_x
    bmi .L15
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer1_pixels_right
    stz.b layer1_pixels_left
    bra .L16
.L15:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer1_pixels_left
    stz.b layer1_pixels_right
.L16:
    lda.b layer1_travel_x
    and.b #$0F
    beq .L18
    lda.b layer1_travel_x
    bpl .L17
    ora.b #$F0
    bra .L18
.L17:
    and.b #$0F
.L18:
    sta.b layer1_travel_x
    lda.b layer1_travel_y
    bmi .L19
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer1_pixels_down
    stz.b layer1_pixels_up
    bra .L20
.L19:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer1_pixels_up
    stz.b layer1_pixels_down
.L20:
    lda.b layer1_travel_y
    and.b #$0F
    beq .L22
    lda.b layer1_travel_y
    bpl .L21
    ora.b #$F0
    bra .L22
.L21:
    and.b #$0F
.L22:
    sta.b layer1_travel_y
    lda.b layer2_travel_x
    bmi .L23
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer2_pixels_right
    stz.b layer2_pixels_left
    bra .L24
.L23:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer2_pixels_left
    stz.b layer2_pixels_right
.L24:
    lda.b layer2_travel_x
    and.b #$0F
    beq .L26
    lda.b layer2_travel_x
    bpl .L25
    ora.b #$F0
    bra .L26
.L25:
    and.b #$0F
.L26:
    sta.b layer2_travel_x
    lda.b layer2_travel_y
    bmi .L27
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer2_pixels_down
    stz.b layer2_pixels_up
    bra .L28
.L27:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer2_pixels_up
    stz.b layer2_pixels_down
.L28:
    lda.b layer2_travel_y
    and.b #$0F
    beq .L30
    lda.b layer2_travel_y
    bpl .L29
    ora.b #$F0
    bra .L30
.L29:
    and.b #$0F
.L30:
    sta.b layer2_travel_y
    lda.b layer3_travel_x
    bmi .L31
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer3_pixels_right
    stz.b layer3_pixels_left
    bra .L32
.L31:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer3_pixels_left
    stz.b layer3_pixels_right
.L32:
    lda.b layer3_travel_x
    and.b #$0F
    beq .L34
    lda.b layer3_travel_x
    bpl .L33
    ora.b #$F0
    bra .L34
.L33:
    and.b #$0F
.L34:
    sta.b layer3_travel_x
    lda.b layer3_travel_y
    bmi .L35
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer3_pixels_down
    stz.b layer3_pixels_up
    bra .L36
.L35:
    eor.b #$FF
    inc a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b layer3_pixels_up
    stz.b layer3_pixels_down
.L36:
    lda.b layer3_travel_y
    and.b #$0F
    beq .L38
    lda.b layer3_travel_y
    bpl .L37
    ora.b #$F0
    bra .L38
.L37:
    and.b #$0F
.L38:
    sta.b layer3_travel_y
    lda.b event_scroll_frames
    beq .L39
    dec.b event_scroll_frames
    bne .L39
    stz.b event_scroll_1_x
    stz.b event_scroll_1_y
    stz.b event_scroll_2_x
    stz.b event_scroll_2_y
    stz.b event_scroll_3_x
    stz.b event_scroll_3_y
.L39:
    rts

; @routine C0:93E1 MapScrollLayers
; WHAT IT DOES: Scrolls the three layers by the pixels worked out for them, and draws every row and column of
; tiles that comes into view.
; HOW: First each layer goes right, left, up and down, which notes the edges where a new row or column is
; needed. Then the four edges are drawn: upper, lower, left, right. Layer 2 has other routines on the maps
; where it goes at half the speed. At last the video addresses for the edges are worked out anew.
; WAITS: no.
; Entry: the pixels of the frame are set. Exit: nothing.
    %at($C093E1, $C093E1)
MapScrollLayers:
    stz.b right_edge_new
    stz.b left_edge_new
    stz.b lower_edge_new
    stz.b upper_edge_new
    jsr.w MapLayer1Right
    jsr.w MapLayer1Left
    jsr.w MapLayer1Up
    jsr.w MapLayer1Down
    lda.w layer2_at_half_speed
    bmi .L1
    jsr.w MapLayer2Right
    jsr.w MapLayer2Left
    jsr.w MapLayer2Up
    jsr.w MapLayer2Down
    bra .L2
.L1:
    jsr.w MapLayer2SlowRight
    jsr.w MapLayer2SlowLeft
    jsr.w MapLayer2SlowUp
    jsr.w MapLayer2SlowDown
.L2:
    jsr.w MapLayer3Right
    jsr.w MapLayer3Left
    jsr.w MapLayer3Up
    jsr.w MapLayer3Down
    stz.b lower_rows_wanted
    stz.b upper_rows_wanted
    stz.b right_columns_wanted
    stz.b left_columns_wanted
    lda.w layer2_at_half_speed
    bmi .L3
    jsr.w MapDrawUpperEdge
    jsr.w MapDrawLowerEdge
    jsr.w MapDrawLeftEdge
    jsr.w MapDrawRightEdge
    brl MapPlaceStrips
.L3:
    jsr.w MapDrawUpperEdgeSlow
    jsr.w MapDrawLowerEdgeSlow
    jsr.w MapDrawLeftEdgeSlow
    jsr.w MapDrawRightEdgeSlow
    brl MapPlaceStrips
