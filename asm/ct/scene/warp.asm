; The warp between places in time: the whirling ground with its waving columns, the round window that opens
; and shuts, and the flashes of its colours.

; @routine 7E:66DD SceneWarpSendColumns
; WHAT IT DOES: Sends the heights of the warp's columns to the picture memory, and sets two layers' scrolls.
; HOW: 128 bytes go to the map the screen mode takes its column heights from.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E66DD, $7E666D)
SceneWarpSendColumns:
    ldx.w #$7000
    stx.w VMADDL
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0043
    stx.w A1T7L
    lda.b #$00
    sta.w A1B7
    ldx.w #$0080
    stx.w DAS7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    lda.w whirl_window_1_shown
    sta.w BG3HOFS
    lda.w whirl_window_1_shown+1
    sta.w BG3HOFS
    lda.w object_b_work_02
    sta.w BG1VOFS
    lda.w object_b_work_02+1
    sta.w BG1VOFS
    rts

; @routine 7E:671F SceneWarpSetUp
; WHAT IT DOES: Sets up the warp: takes over the picture memory's map as it stands, starts the scripts of the
; two objects, the window, the layers and the colour effects.
; HOW: The first part of the map buffer is filled with one word by reading the picture chip's multiplier
; again and again; the rest is read back out of the picture memory. The short form has its own scripts, one
; more line table, a window on both layers, and slower colours.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E671F, $7E66AF)
SceneWarpSetUp:
    lda.b #$01
    stz.w M7A
    sta.w M7A
    lda.b #$01
    sta.w M7B
    stz.w A1B7
    lda.b #$34
    sta.w BBAD7
    ldx.w #$1400
    stx.w A1T7L
    ldx.w #$0280
    stx.w DAS7L
    lda.b #$81
    sta.w DMAP7
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$6140
    stx.w VMADDL
    lda.w RDVRAMH
    ldx.w #$3981
    stx.w DMAP7
    ldx.w #$1680
    stx.w A1T7L
    stz.w A1B7
    ldx.w #$0580
    stx.w DAS7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    lda.b #$11
    sta.w BG12NBA
    rep #$20
    ldx.w #ver($6902,$6892)
    ldy.w #ver($693A,$68CA)
    lda.w scene_number
    bit.w #$0040
    beq .L1
    ldx.w #ver($6898,$6828)
    ldy.w #ver($68A1,$6831)
.L1:
    stx.w object_a_script
    sty.w object_b_script
    phb
    jsr.w SceneObjectA
    stz.w whirl_map_target
    plb
    lda.w #$0000
    tcd
    sep #$20
    inc.b scene_work_3b
    jsr.w SceneWhirlUploadMap
    lda.b #$1C
    sta.l whirl_map_rows
    ldy.w #ver($685E,$67EE)
    jsr.w SceneSetLineTransfers
    lda.b #$33
    sta.w W12SEL
    ldx.w #$000E
    lda.w scene_number
    bit.b #$40
    beq .L2
    lda.b #$FF
    sta.w W12SEL
    lda.b #$06
    sta.l warp_effect_speed_1
    lda.b #$08
    sta.l warp_effect_speed_2
    lda.b #$08
    sta.l warp_effect_speed_3
    ldx.w #$000F
.L2:
    txa
    sta.w line_table_channels
    lda.b #$02
    sta.w BGMODE
    lda.b #$00
    sta.w BG1SC
    lda.b #$70
    sta.w BG3SC
    ldx.w #$1213
    stx.w TM
    ldx.w #$0102
    stx.w CGWSEL
    lda.b #$1F
    sta.w TMW
    ldx.w #$F808
    stx.w WH0
    lda.b #$FF
    sta.w WH3
    jsl FieldClearPaletteSlotsEntry
    lda.b #$50
    jsr.w SceneWarpColourEffects
    tdc
    sta.w colour_effect_from
    sta.w colour_effect_2_from
    sta.w colour_effect_to
    sta.w colour_effect_2_to
    inc a
    sta.w colour_effect_wait
    sta.w colour_effect_2_wait
    sta.w colour_effect_speed
    sta.w colour_effect_2_speed
    jsl FieldMoveColoursEntry
    lda.b #$7E
    sta.w window_shape_work_54
    ldx.w #$F1C4
    stx.w window_shape_work_52
    stz.w window_shape_work_51
    lda.b #$01
    sta.l window_wipe_kind_operand
    rts

; @routine 7E:6844 SceneWarpWindow
; WHAT IT DOES: A frame task: draws the next step of the warp's window and shows the table just finished.
; HOW: The window has two line tables that take turns; the step's lowest bit says which one is ready.
; WAITS: no.
; Entry: x is handed to the window's routine. Exit: nothing.
    %ram_at($7E6844, $7E67D4)
SceneWarpWindow:
    jsl SystemWindowWipe
    sep #$20
    lda.w window_shape_work_51
    lsr a
    bcc .L1
    ldx.w #ver($688A,$681A)
    stx.w A1T0L
    rts
.L1:
    ldx.w #ver($6891,$6821)
    stx.w A1T0L
    rts

; @routine 7E:69AF SceneWarpColumns
; WHAT IT DOES: A frame task: bends the warp's ground by moving its columns up and down like a tent, scrolls
; it, and makes the coarse dots of the start finer.
; HOW: The second object's script gives the slope; its lowest three bits are used. The heights rise by the
; slope over 16 columns and fall by it over the other 16. The mosaic goes down a step every 20 frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E69AF, $7E693F)
SceneWarpColumns:
    lda.w object_b_work_00
    and.w #$0007
    sta.w object_b_work_00
    eor.w #$FFFF
    inc a
    asl a
    asl a
    asl a
    sta.b scene_scratch
    ldx.w #$0000
.L1:
    lda.b scene_scratch
    clc
    adc.w object_b_work_00
    sta.b scene_scratch
    and.w #$03FF
    ora.w #$2000
    sta.w warp_column_heights,x
    inx
    inx
    cpx.w #$0020
    bne .L1
.L2:
    lda.b scene_scratch
    sec
    sbc.w object_b_work_00
    sta.b scene_scratch
    and.w #$03FF
    ora.w #$2000
    sta.w warp_column_heights,x
    inx
    inx
    cpx.w #$0040
    bne .L2
    lda.w whirl_window_1_shown
    clc
    adc.w object_b_work_00
    sta.w whirl_window_1_shown
    lda.w object_b_work_04
    lsr a
    lsr a
    sta.w whirl_window_2_shown
    dec.w object_b_work_04
    sep #$20
    dec.b warp_mosaic_frames
    bne .L3
    lda.b warp_mosaic_size
    beq .L3
    dec a
    sta.b warp_mosaic_size
    asl a
    asl a
    asl a
    sec
    rol a
    sta.w MOSAIC
    lda.b #$14
    sta.b warp_mosaic_frames
.L3:
    rts

; @routine 7E:6A23 SceneWarpShear
; WHAT IT DOES: A frame task: fills the line table that shifts the warp's picture, every second line by the
; slope and the lines between by nothing.
; HOW: Which lines are shifted changes from frame to frame.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6A23, $7E69B3)
SceneWarpShear:
    phk
    plb
    ldx.w #$0000
    lda.b frame_count
    lsr a
    lda.w object_b_work_00
    bcc .L2
.L1:
    sta.w warp_shift_table,x
    inx
    inx
    stz.w warp_shift_table,x
    inx
    inx
    cpx.w #$01C0
    bne .L1
    bra .L3
.L2:
    stz.w warp_shift_table,x
    inx
    inx
    sta.w warp_shift_table,x
    inx
    inx
    cpx.w #$01C0
    bne .L2
.L3:
    rts

; @routine 7E:6A51 SceneWarpColoursOut
; WHAT IT DOES: A frame task, the first of three in turn: once the first colour effect is over, it starts the
; same kind again and becomes the next task.
; HOW: Two effects run side by side, on the ground's and on the sprites' colours. Their speed is the number
; inside the instruction.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
    %ram_at($7E6A51, $7E69E1)
SceneWarpColoursOut:
    sep #$20
    lda.w colour_effect_kind
    beq .L1
    rts
.L1:
    lda.b #$50
    jsr.w SceneWarpColourEffects
    lda.b #$01
    sta.w colour_effect_speed
    sta.w colour_effect_2_speed
    lda.b #$01
    sta.w colour_effect_wait
    sta.w colour_effect_2_wait
    ldx.w #ver($6A74,$6A04)
    jmp.w SceneReplaceFrameTask

; @routine 7E:6A74 SceneWarpColoursBack
; WHAT IT DOES: A frame task, the second of three in turn: once the effect before is over, it starts the
; other kind and becomes the last task.
; HOW: As SceneWarpColoursOut.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
    %ram_at($7E6A74, $7E6A04)
SceneWarpColoursBack:
    sep #$20
    lda.w colour_effect_kind
    beq .L1
    rts
.L1:
    lda.b #$40
    jsr.w SceneWarpColourEffects
    lda.b #$04
    sta.w colour_effect_speed
    sta.w colour_effect_2_speed
    lda.b #$01
    sta.w colour_effect_wait
    sta.w colour_effect_2_wait
    ldx.w #ver($6A97,$6A27)
    jmp.w SceneReplaceFrameTask

; @routine 7E:6A97 SceneWarpColoursLast
; WHAT IT DOES: A frame task, the last of three in turn: once the effect before is over, it takes the sprites
; off the second screen, runs the effect the other way round, and ends itself.
; HOW: As SceneWarpColoursOut, with the two shades changed about.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
    %ram_at($7E6A97, $7E6A27)
SceneWarpColoursLast:
    sep #$20
    lda.w colour_effect_kind
    beq .L1
    rts
.L1:
    ldx.w #$0013
    stx.w TM
    lda.b #$40
    jsr.w SceneWarpColourEffects
    lda.b #$03
    sta.w colour_effect_speed
    sta.w colour_effect_2_speed
    lda.b #$01
    sta.w colour_effect_wait
    sta.w colour_effect_2_wait
    lda.b #$FF
    sta.w colour_effect_from
    sta.w colour_effect_2_from
    lda.b #$00
    sta.w colour_effect_to
    sta.w colour_effect_2_to
    jmp.w SceneEndFrameTask

; @routine 7E:6ACD SceneWarpColourEffects
; WHAT IT DOES: Prepares the warp's two colour effects, on 32 colours each.
; HOW: Fills the first two of the game's colour effects: from colour 32 and from colour 80 on.
; WAITS: no.
; Entry: kind which effect. Exit: nothing.
    %ram_at($7E6ACD, $7E6A5D)
SceneWarpColourEffects:
    sta.w colour_effect_kind
    sta.w colour_effect_2_kind
    lda.b #$20
    sta.w colour_effect_first
    lda.b #$50
    sta.w colour_effect_2_first
    lda.b #$20
    sta.w colour_effect_count
    sta.w colour_effect_2_count
    stz.w colour_effect_state
    stz.w colour_effect_2_state
    lda.b #$00
    sta.w colour_effect_step
    sta.w colour_effect_2_step
    lda.b #$00
    sta.w colour_effect_from
    sta.w colour_effect_2_from
    lda.b #$FF
    sta.w colour_effect_to
    sta.w colour_effect_2_to
    rts
