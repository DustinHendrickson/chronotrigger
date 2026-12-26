; The craft scene, number 6: a craft that flies over a ground scrolled line by line. Here are the start of
; its two pictures and the lists of tasks its scripts switch between.

; @routine 7E:78DD SceneCraftStart
; WHAT IT DOES: Sets up the craft scene: its tiles, maps and colors, the copy routine for the scaled picture
; of the craft, the scripts of its two objects, and the first picture of the craft.
; HOW: The mode 7 tiles are sent as bytes into the high halves of video memory's words and the map into the
; low halves. The copy routine is written into work RAM instruction by instruction. The main loop gets the
; routine that scales the craft; both it and the one that puts the craft's sprites are run once here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E78DD, $7E786D)
SceneCraftStart:
    sep #$20
    rep #$10
    ldx.w #$2000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    jsr.w SceneUnpackToHighRam
    ldx.w #ver($0066,$0069)
    jsr.w SceneUnpack
    tdc
    sta.w scene_scratch
    lda.b #$19
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #ver($0069,$006C)
    jsr.w SceneUnpack
    jsl SceneDoubleTiles
    ldx.w #$0000
    stx.w VMADDL
    tdc
    sta.w VMAIN
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    ldx.w #$2200
    stx.w scene_scratch+4
    lda.b #$7F
    sta.w scene_scratch+6
    ldx.w #$2000
    stx.w scene_scratch+8
    jsl SceneSendGiven
    jsl SceneSendGiven
    lda.b #$7E
    sta.w unpack_target_high+1
    ldx.w #$2020
    stx.w unpack_target
    ldx.w #ver($006C,$006F)
    jsr.w SceneUnpack
    rep #$20
    phb
    ldx.w #$20A0
    ldy.w #$2140
    lda.w #$003F
    mvn $7E,$7E
    plb
    lda.w #$0020
    sta.b scene_scratch
    ldy.w #$2180
    ldx.w #ver($006F,$0072)
    jsr.w SceneCopyPiece
    lda.w #$6F69
    sta.l screen_palettes
    sep #$20
    jsr.w SceneCopyColours
    jsl FieldClearPaletteSlotsEntry
    jsr.w SceneCraftMakeTables
    lda.b #$7F
    sta.w unpack_target_high+1
    ldx.w #$0A00
    stx.w unpack_target
    ldx.w #ver($0078,$007B)
    jsr.w SceneUnpack
    sep #$20
    lda.b #$7E
    sta.w WMADDH
    ldx.w #ver($B574,$B48C)
    stx.w WMADDL
    ldx.w #$0C00
    ldy.w #$0200
    jsl SceneWriteCopyRoutine
    rep #$30
    lda.w #ver($7C73,$7C03)
    sta.w object_a_script
    phb
    jsr.w SceneObjectA
    plb
    lda.w #ver($7CF3,$7C83)
    sta.w object_b_script
    lda.w #lo16(SceneCraftScale)
    sta.l main_loop_routine
    lda.w #$00A8
    sta.w scene_work_46
    sta.w object_b_growing_or_flyer_angle
    lda.w #$0000
    tcd
    inc.b scaler_picture_waits
    jsr.w SceneCraftDrawScaled
    jsr.w SceneCraftScale
    sep #$20
    pea.w $2100
    pld
    tdc
    pha
    plb
    lda.b #$13
    sta.b TM
    sta.b TMW
    sta.b TS
    lda.b #$E0
    sta.b COLDATA
    lda.b #$41
    sta.b SETINI
    lda.b #$22
    sta.b W12SEL
    sta.b WOBJSEL
    lda.b #$60
    sta.b BG1SC
    lda.b #$04
    sta.b BG12NBA
    rts

; @routine 7E:79F8 SceneCraftShowGround
; WHAT IT DOES: Switches the craft scene to the ground seen in perspective: a mode 7 picture whose every line
; has a scale of its own.
; HOW: The builder of the lines' scales is set to go up two lines a step and gets the routine that gives its
; start values. The task then ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E79F8, $7E7988)
SceneCraftShowGround:
    rep #$20
    lda.w #$00FF
    sta.w view_size
    lda.w #$0000
    sta.w view_scroll_y
    lda.w #$0070
    sta.w view_centre_y
    lda.l next_line_opcode_kept
    sta.l next_line_opcode
    lda.w #lo16(SceneCraftGroundScales)
    sta.l scales_start_routine
    sep #$20
    lda.b #$07
    sta.w BGMODE
    lda.b #$E0
    sta.w COLDATA
    ldy.w #ver($7B9C,$7B2C)
    jsr.w SceneSetLineTransfers
    lda.b #$1F
    sta.w line_table_channels
    jmp.w SceneEndBlankTask

; @routine 7E:7A35 SceneCraftShowSky
; WHAT IT DOES: Switches the craft scene to its first picture, the one the scene opens with: mode 1, the
; first layer and the sprites.
; HOW: The builder of the lines' scales gets the routine that works from both ends in turn, and the transfers
; that go on line by line are set. The task then ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E7A35, $7E79C5)
SceneCraftShowSky:
    rep #$20
    lda.w #lo16(SceneCraftSkyScales)
    sta.l scales_start_routine
    lda.w #$0080
    sta.w view_size
    sep #$20
    pea.w $2100
    pld
    lda.b #$E0
    sta.b COLDATA
    tdc
    sta.b TS
    sta.b TMW
    inc a
    sta.b BGMODE
    lda.b #$11
    sta.b TM
    ldy.w #ver($7BB6,$7B46)
    jsr.w SceneSetLineTransfers
    lda.b #$3F
    sta.w line_table_channels
    jmp.w SceneEndBlankTask

; @routine 7E:7A68 SceneCraftMakeTables
; WHAT IT DOES: Makes the tables the craft scene works with, sends the rest of its tiles and lays out the map
; of the second layer.
; HOW: 224 bytes from the sine table (every third) give the curve the ground's scale follows down the screen.
; Two runs of 32 bytes, one rising and one falling, are values for the color register. The map's rows
; alternate: 16 tiles upwards, the same 16 mirrored backwards; the high bytes come from the picture that was
; unpacked. Two rows of three tiles are put over it. At the end 2 KB of work RAM are filled with one value: a
; transfer that reads the picture chip's product, which does not change meanwhile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7A68, $7E79F8)
SceneCraftMakeTables:
    ldx.w #$0A00
    stx.b scaler_end_or_whirl_x
    ldx.w #$E060
    stx.w round_window_table
    lda.b #$7E
    sta.w round_window_bank
    pea.w $0000
    pld
    ldx.w #$0001
    stx.b scene_work_4c
    ldx.w #ver($84F6,$8486)
    stx.b scene_work_4e
    lda.b #$7E
    sta.w WMADDH
    ldx.w #$E260
    stx.w WMADDL
    lda.b #$E0
    sta.b scene_scratch+4
    ldx.w #$0000
.L1:
    lda.l fine_sine_table,x
    lsr a
    sta.b scene_scratch
    lda.b #$FF
    sec
    sbc.b scene_scratch
    sta.w WMDATA
    inx
    inx
    inx
    dec.b scene_scratch+4
    bne .L1
    pea.w $2100
    pld
    lda.b #$7E
    sta.b WMADDH
    ldx.w #$E000
    stx.b WMADDL
    lda.b #$E0
    ldx.w #$0020
.L2:
    sta.b WMDATA
    inc a
    dex
    bne .L2
    ldx.w #$E030
    stx.b WMADDL
    ldx.w #$0020
.L3:
    sta.b WMDATA
    dec a
    dex
    bne .L3
    pea.w $0000
    pld
    jsr.w SceneUnpackToHighRam
    ldx.w #ver($0072,$0075)
    jsr.w SceneUnpack
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4400
    stx.w VMADDL
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #ver($007B,$007E)
    jsr.w SceneUnpack
    ldx.w #$5000
    stx.w VMADDL
    jsl SceneSendUnpacked
    ldx.w #ver($0075,$0078)
    jsr.w SceneUnpack
    ldx.w #$6000
    stx.w VMADDL
    ldx.w #$0200
    stx.w WMADDL
    ldy.w #$0007
    lda.b #$90
    sta.b scene_scratch
.L4:
    ldx.w #$0010
.L5:
    lda.b scene_scratch
    sta.w VMDATAL
    lda.w WMDATA
    sta.w VMDATAH
    inc.b scene_scratch
    dex
    bne .L5
    ldx.w #$0010
.L6:
    dec.b scene_scratch
    lda.b scene_scratch
    sta.w VMDATAL
    lda.w WMDATA
    sta.w VMDATAH
    dex
    bne .L6
    lda.b scene_scratch
    clc
    adc.b #$10
    sta.b scene_scratch
    dey
    bne .L4
    lda.b #$00
    sta.w VMAIN
    ldx.w #$6056
    stx.w VMADDL
    lda.b #$B7
    sta.w VMDATAL
    inc a
    sta.w VMDATAL
    inc a
    sta.w VMDATAL
    ldx.w #$6076
    stx.w VMADDL
    lda.b #$C7
    sta.w VMDATAL
    inc a
    sta.w VMDATAL
    inc a
    sta.w VMDATAL
    pea.w $4300
    pld
    lda.b #$7F
    sta.b A1B7
    ldx.w #$0200
    stx.b A1T7L
    lda.b #$34
    sta.b BBAD7
    ldx.w #$0800
    stx.b DAS7L
    lda.b #$80
    sta.b DMAP7
    sta.w MDMAEN
    rts

; @routine 7E:7ED1 SceneCraftTasksGround
; WHAT IT DOES: Sets the list of the tasks that run each frame while the ground is seen in perspective.
; HOW: Clears the list, then copies five words over its start by going on into the routine for that.
; WAITS: no.
; Entry: nothing. Exit: the address behind what was copied.
    %ram_at($7E7ED1, $7E7E61)
SceneCraftTasksGround:
    jsr.w SceneFrameTasksClear
    ldx.w #ver($7EC7,$7E57)
    lda.w #$0009
    bra SceneFrameTasksCopy

; @routine 7E:7EE8 SceneCraftTasksSky
; WHAT IT DOES: Sets the list of the tasks that run each frame in the scene's first picture.
; HOW: Clears the list, then copies six words over its start by going on into the routine for that.
; WAITS: no.
; Entry: nothing. Exit: the address behind what was copied.
    %ram_at($7E7EE8, $7E7E78)
SceneCraftTasksSky:
    jsr.w SceneFrameTasksClear
    ldx.w #ver($7EDC,$7E6C)
    lda.w #$000B

; @routine 7E:7EF1 SceneFrameTasksCopy
; WHAT IT DOES: Copies a list of frame tasks over the start of the one in use.
; HOW: A block move.
; WAITS: no.
; Entry: last the number of bytes less one, from where they lie. Exit: the address behind what was copied.
    %ram_at($7E7EF1, $7E7E81)
SceneFrameTasksCopy:
    ldy.w #$0920
    mvn $7E,$7E
    rts

; @routine 7E:7EF8 SceneFrameTasksClear
; WHAT IT DOES: Empties the list of the tasks that run each frame.
; HOW: Copies 32 zero bytes from the ROM over it.
; WAITS: no.
; Entry: nothing. Exit: the address behind the list.
    %ram_at($7E7EF8, $7E7E88)
SceneFrameTasksClear:
    ldx.w #$0000
    ldy.w #$0920
    lda.w #$001F
    mvn $7E,$D2
    rts

; @routine 7E:7F05 SceneVblankTasksClear
; WHAT IT DOES: Empties the list of the tasks that run in the vertical blank.
; HOW: Copies 16 zero bytes from the ROM over it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7F05, $7E7E95)
SceneVblankTasksClear:
    ldx.w #$0000
    ldy.w #$0940
    lda.w #$000F
    mvn $7E,$D2
    rts
