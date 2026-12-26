; Event commands that leave the field for a scene of its own, and those that open, change and close
; shapes drawn over the field with the screen's windows.

; @routine C0:3F26 EventDrawPolygon
; WHAT IT DOES: Event command $FE: draws a shape with straight edges over the screen that changes into
; another one over a number of frames, such as the light of a door that opens.
; HOW: Eight pairs of bytes follow the number of frames: a value at the start and at the end. For each
; the start, in 256ths, and the step per frame are put into the list the effect works with. The high byte
; of the start comes from the script; its low byte is always 0.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C03F26, $C03F26)
EventDrawPolygon:
    tyx
    inx
    lda.l script_data,x
    sta.b direction_index_or_shape_frames
    sta.l corners_frames_left
    inx
    stx.b script_position_kept
    stz.b way_from_column
    stz.b direction_distance_1_or_shape_place
    stz.b direction_distance_2
    lda.b #$08
    sta.b direction_or_pose_wanted
.L1:
    ldx.b script_position_kept
    lda.l script_data,x
    sta.b way_from_row
    inx
    lda.l script_data,x
    inx
    stx.b script_position_kept
    xba
    lda.b #$00
    rep #$20
    sec
    sbc.b way_from_column
    beq .L3
    bcs .L2
    eor.w #$FFFF
    inc a
    sta.w WRDIVL
    sep #$20
    lda.b direction_index_or_shape_frames
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDDIVL
    eor.w #$FFFF
    inc a
    bra .L3
.L2:
    sta.w WRDIVL
    sep #$20
    lda.b direction_index_or_shape_frames
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w RDDIVL
.L3:
    ldx.b direction_distance_1_or_shape_place
    sta.l corner_speeds,x
    lda.b way_from_column
    sta.l corner_places,x
    inx
    inx
    stx.b direction_distance_1_or_shape_place
    sep #$20
    dec.b direction_or_pose_wanted
    bne .L1
    lda.b #$06
    sta.b screen_effect
    ldx.b script_position_kept
    clc
    rts

; @routine C0:3FAF EventSpecialScene
; WHAT IT DOES: Event command $FF: leaves the field for one of the game's special scenes, or does one of
; 20 further commands that work on the field itself.
; HOW: A second byte from $90 on is a further command, found through a table. With a smaller one the
; picture fades to black, the field going on meanwhile, the screen's transfers are switched off, and the
; scene program, or for $80 to $8F one of four other programs, takes over with a fresh stack.
; WAITS: for the frames of the fade.
; Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry clear;
; none for a scene.
    %at($C03FAF, $C03FAF)
EventSpecialScene:
    tyx
    inx
    lda.l script_data,x
    sta.b field_scratch_df
    cmp.b #$90
    bcs .L7
    lda.b field_brightness
    beq .L2
    bmi .L2
.L1:
    dec.b field_brightness
    jsr.w MapWalkAndScroll
    jsl FieldMoveColoursEntry
    jsr.w FieldWaitForBlank
    lda.b field_brightness
    cmp.b #$01
    bpl .L1
.L2:
    jsr.w FieldDarkenScreen
    ldx.w #$06FF
    txs
    tdc
    xba
    lda.b field_scratch_df
    bmi .L3
    jml SystemSceneStartEntry
.L3:
    cmp.b #$80
    bne .L4
    jml FieldTunnelLongEntry
.L4:
    cmp.b #$81
    bne .L5
    jml FieldTunnelMiddleEntry
.L5:
    cmp.b #$82
    bne .L6
    jml FieldTunnelShortEntry
.L6:
    jml FieldTunnelFlickeringEntry
.L7:
    tdc
    xba
    lda.b field_scratch_df
    sec
    sbc.b #$90
    asl a
    tax
    jsr.w (EventSpecialCommand,x)
    clc
    rts

; @routine C0:4036 EventLightGrows
; WHAT IT DOES: Event command $FF $90: a bright shape grows over the screen.
; HOW: Keeps the two coordinates and the size to reach, and starts the effect; the frame loop does the
; rest.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C04036, $C04036)
EventLightGrows:
    tyx
    inx
    inx
    lda.l script_data,x
    sta.b effect_circle_x
    inx
    lda.l script_data,x
    sta.b effect_circle_y
    inx
    lda.l script_data,x
    sta.b effect_circle_last_radius
    stz.b window_shape_step
    lda.b #$01
    sta.b screen_effect
    inx
    rts

; @routine C0:4055 EventLightShrinks
; WHAT IT DOES: Event command $FF $91: the bright shape shrinks away again.
; HOW: Starts the effect that goes back from the size reached.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C04055, $C04055)
EventLightShrinks:
    tyx
    inx
    inx
    lda.b #$02
    sta.b screen_effect
    rts

; @routine C0:405D EventGateFirst
; WHAT IT DOES: Event command $FF $92: shows the first movement of a time gate and takes it away when it
; is over.
; HOW: Starts the gate with movement 1 in form 0, reads the command again each frame, and clears what the
; gate used on the screen at the end.
; WAITS: for the gate, by stopping the script for the frame.
; Entry: y = the command. Exit: this command again or the next one.
    %at($C0405D, $C0405D)
EventGateFirst:
    lda.b screen_effect
    beq .L3
    cmp.b #$03
    bne .L1
    lda.w window_shape_work_50
    beq .L2
.L1:
    tyx
    rts
.L2:
    stz.b screen_effect
    lda.b #$00
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    sta.w second_window_right
    lda.b #$80
    trb.b line_effect_channels
    tyx
    inx
    inx
    rts
.L3:
    lda.w window_shape_work_50
    beq .L4
    tyx
    rts
.L4:
    stz.w window_shape_work_51
    lda.b #$01
    sta.w window_shape_work_50
    ldx.w #$17C8
    stx.w window_shape_work_52
    lda.b #$7F
    sta.w window_shape_work_54
    lda.b #$03
    sta.b screen_effect
    lda.b #$00
    sta.w window_shape_step
    tyx
    rts

; @routine C0:40B3 EventGateFirstToBlack
; WHAT IT DOES: Event command $FF $94: shows the first movement of a time gate and leaves the screen dark
; after it.
; HOW: Starts the gate with movement 1 in form 3 and reads the command again each frame.
; WAITS: for the gate, by stopping the script for the frame.
; Entry: y = the command. Exit: this command again or the next one.
    %at($C040B3, $C040B3)
EventGateFirstToBlack:
    lda.b screen_effect
    beq .L3
    cmp.b #$03
    bne .L1
    lda.w window_shape_work_50
    beq .L2
.L1:
    tyx
    rts
.L2:
    stz.b field_brightness
    stz.b screen_effect
    tyx
    inx
    inx
    rts
.L3:
    lda.w window_shape_work_50
    beq .L4
    tyx
    rts
.L4:
    stz.w window_shape_work_51
    lda.b #$01
    sta.w window_shape_work_50
    ldx.w #$17C8
    stx.w window_shape_work_52
    lda.b #$7F
    sta.w window_shape_work_54
    lda.b #$03
    sta.b screen_effect
    lda.b #$03
    sta.w window_shape_step
    tyx
    rts

; @routine C0:40EF EventGateSecond
; WHAT IT DOES: Event command $FF $93: shows the second movement of a time gate and takes it away when it
; is over.
; HOW: Starts the gate with movement 2 in form 1, reads the command again each frame, and clears what the
; gate used on the screen at the end.
; WAITS: for the gate, by stopping the script for the frame.
; Entry: y = the command. Exit: this command again or the next one.
    %at($C040EF, $C040EF)
EventGateSecond:
    lda.b screen_effect
    beq .L3
    cmp.b #$03
    bne .L1
    lda.w window_shape_work_50
    beq .L2
.L1:
    tyx
    rts
.L2:
    stz.b screen_effect
    lda.b #$00
    sta.l lines_map_layers+2
    sta.l lines_map_layers+3
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    sta.w second_window_right
    lda.b #$80
    trb.b line_effect_channels
    tyx
    inx
    inx
    rts
.L3:
    lda.w window_shape_work_50
    beq .L4
    tyx
    rts
.L4:
    stz.w window_shape_work_51
    lda.b #$02
    sta.w window_shape_work_50
    ldx.w #$17C8
    stx.w window_shape_work_52
    lda.b #$7F
    sta.w window_shape_work_54
    lda.b #$03
    sta.b screen_effect
    lda.b #$01
    sta.w window_shape_step
    tyx
    rts

; @routine C0:4145 EventGateSecondToBlack
; WHAT IT DOES: Event command $FF $95: shows the second movement of a time gate and leaves the screen
; dark after it.
; HOW: Starts the gate with movement 2 in form 2 and reads the command again each frame.
; WAITS: for the gate, by stopping the script for the frame.
; Entry: y = the command. Exit: this command again or the next one.
    %at($C04145, $C04145)
EventGateSecondToBlack:
    lda.b screen_effect
    beq .L3
    cmp.b #$03
    bne .L1
    lda.w window_shape_work_50
    beq .L2
.L1:
    tyx
    rts
.L2:
    stz.b field_brightness
    stz.b screen_effect
    tyx
    inx
    inx
    rts
.L3:
    lda.w window_shape_work_50
    beq .L4
    tyx
    rts
.L4:
    stz.w window_shape_work_51
    lda.b #$02
    sta.w window_shape_work_50
    ldx.w #$17C8
    stx.w window_shape_work_52
    lda.b #$7F
    sta.w window_shape_work_54
    lda.b #$03
    sta.b screen_effect
    lda.b #$02
    sta.w window_shape_step
    tyx
    rts

; @routine C0:4181 EventRestartGame
; WHAT IT DOES: Event command $FF $96: starts the whole game over, as after switching on.
; HOW: Waits for the vertical blank, switches the screen's transfers off, and goes to the start-up
; program with a fresh stack.
; WAITS: for the vertical blank.
; Entry: y goes on. Exit: none.
    %at($C04181, $C04181)
EventRestartGame:
    lda.w RDNMI
    bpl EventRestartGame
    jsr.w FieldDarkenScreen
    ldx.w #$06FF
    txs
    jml SystemPowerOnRegisters

; @routine C0:4191 EventTintGrows
; WHAT IT DOES: Event command $FF $97: a coloured shape grows over the screen.
; HOW: The same as for the bright shape, with another effect.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C04191, $C04191)
EventTintGrows:
    tyx
    inx
    inx
    lda.l script_data,x
    sta.b effect_circle_x
    inx
    lda.l script_data,x
    sta.b effect_circle_y
    inx
    lda.l script_data,x
    sta.b effect_circle_last_radius
    stz.b window_shape_step
    lda.b #$04
    sta.b screen_effect
    inx
    rts

; @routine C0:41B0 EventTintShrinks
; WHAT IT DOES: Event command $FF $98: the coloured shape shrinks away again.
; HOW: Starts the effect that goes back from the size reached.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041B0, $C041B0)
EventTintShrinks:
    lda.b #$05
    bra EventStartEffect

; @routine C0:41B4 EventStartEffect7
; WHAT IT DOES: Event command $FF $99: starts the screen effect number 7.
; HOW: The common part with the number.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041B4, $C041B4)
EventStartEffect7:
    lda.b #$07
    bra EventStartEffect

; @routine C0:41B8 EventStartEffect9
; WHAT IT DOES: Event command $FF $9A: starts the screen effect number 9.
; HOW: The common part with the number.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041B8, $C041B8)
EventStartEffect9:
    lda.b #$09

; @routine C0:41BA EventStartEffect
; WHAT IT DOES: Starts a screen effect; the common part of five commands.
; HOW: The frame loop goes by the number that is set here.
; WAITS: no.
; Entry: a = the effect, y = the command. Exit: the next command.
    %at($C041BA, $C041BA)
EventStartEffect:
    sta.b screen_effect
    tyx
    inx
    inx
    rts

; @routine C0:41C0 EventStartEffect11
; WHAT IT DOES: Event command $FF $9B: starts the screen effect number 11.
; HOW: The common part with the number.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041C0, $C041C0)
EventStartEffect11:
    lda.b #$0B
    bra EventStartEffect

; @routine C0:41C4 EventEndTint
; WHAT IT DOES: Event command $FF $9C: takes the coloured shape and the colour mixed into the screen away
; at once.
; HOW: Starts the effect that is only the end of the shrinking one.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041C4, $C041C4)
EventEndTint:
    lda.b #$0E
    bra EventStartEffect

; @routine C0:41C8 EventRunEffect12
; WHAT IT DOES: Event command $FF $9E: starts the screen effect number 12 and waits until it is over.
; HOW: Waits first for any other effect to end. The effect sets the number 13 when it is done, which also
; is what the command leaves behind.
; WAITS: for the effect, by stopping the script for the frame.
; Entry: y = the command. Exit: this command again or the next one.
    %at($C041C8, $C041C8)
EventRunEffect12:
    lda.b screen_effect
    beq .L2
    cmp.b #$0D
    beq .L1
    tyx
    rts
.L1:
    tyx
    inx
    inx
    rts
.L2:
    lda.b #$0C
    sta.b screen_effect
    tyx
    rts

; @routine C0:41DC EventAllowPush
; WHAT IT DOES: Event command $FF $9D: says that the push of an object is over, so that the next can
; begin.
; HOW: Clears the flag that is set while an object is pushed aside; the game's own script for the push
; ends with this.
; WAITS: no.
; Entry: y = the command. Exit: the next command.
    %at($C041DC, $C041DC)
EventAllowPush:
    lda.b #$02
    trb.b field_state_switches
    tyx
    inx
    inx
    rts

; The jump table of EventSpecialScene.
    %at($C0400E, $C0400E)
EventSpecialCommand:
    dw lo16(EventLightGrows)
    dw lo16(EventLightShrinks)
    dw lo16(EventGateFirst)
    dw lo16(EventGateSecond)
    dw lo16(EventGateFirstToBlack)
    dw lo16(EventGateSecondToBlack)
    dw lo16(EventRestartGame)
    dw lo16(EventTintGrows)
    dw lo16(EventTintShrinks)
    dw lo16(EventStartEffect7)
    dw lo16(EventStartEffect9)
    dw lo16(EventStartEffect11)
    dw lo16(EventEndTint)
    dw lo16(EventAllowPush)
    dw lo16(EventRunEffect12)
    dw lo16(EventMarkSaveMemory)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
