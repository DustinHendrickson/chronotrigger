; The bike race's set-up: pictures, colours, line transfers and the first tasks.

; @routine 7E:3B48 SceneRaceLoad
; WHAT IT DOES: Sets up the bike race, the one that is played and the one that is only watched.
; HOW: Starts the music, loads the fixed pictures and unpacks the bikes'. The bikes' tiles are put into
; pictures of points, and mirrored copies of those are written behind them. Then come the line transfers, the
; race's own numbers, and the two objects' scripts: one pair for the played race; for the watched one two
; scripts take turns for the first object, and the window is set up for a wipe. Last the first object's
; script is run once, the race's routines are written into the main loop and the ground's builder, the copy
; routine for the scaled bikes is made, and a few bytes at its end are fetched from video memory.
; WAITS: no; the light is off.
; Entry: the scene's number and flags in work RAM. Exit: nothing.
    %ram_at($7E3B48, $7E3B48)
SceneRaceLoad:
    lda.w scene_number
    and.b #$0F
    beq .L1
    inc.b scene_work_44
.L1:
    lda.w scene_number
    bit.b #$20
    bne .L2
    lda.b #$2C
    jsr.w SceneStartMusic
.L2:
    jsr.w SceneRaceLoadPictures
    ldx.w #$0A00
    stx.w unpack_target
    ldx.w #$0006
    jsr.w SceneUnpack
    ldx.w #$8A00
    stx.w unpack_target
    ldx.w #$0009
    jsr.w SceneUnpack
    rep #$20
    ldx.w #$0A00
    ldy.w #$3800
    lda.w #$2DFF
    phb
    mvn $7F,$7F
    ldx.w #$8A00
    ldy.w #$3808
    jsr.w SceneRacePlaceTile
    phx
    ldy.w #$3E08
    jsr.w SceneRacePlaceTile
    plx
    ldy.w #$4408
    jsr.w SceneRacePlaceTile
    ldy.w #$4C0C
    jsr.w SceneRacePlaceTile
    ldy.w #$520C
    jsr.w SceneRacePlaceTile
    sep #$20
    phd
    pea.w $2100
    pld
    lda.b #$01
    sta.b WMADDH
    ldx.w #$0020
    stx.w scene_unpack_buffer
    ldx.w #$5A00
    stx.b WMADDL
    ldy.w #$0A00
    jsr.w SceneRaceMirrorPicture
    jsr.w SceneRaceMirrorPicture
    jsr.w SceneRaceMirrorPicture
    ldy.w #$2C00
    jsr.w SceneRaceMirrorPicture
    jsr.w SceneRaceMirrorPicture
    ldx.w #$7800
    stx.b WMADDL
    ldy.w #$3800
    jsr.w SceneRaceMirrorPicture
    jsr.w SceneRaceMirrorPicture
    jsr.w SceneRaceMirrorPicture
    ldx.w #$0018
    stx.w scene_unpack_buffer
    ldx.w #$000C
    jsr.w SceneUnpack
    ldx.w #$AE00
    stx.b WMADDL
    ldy.w #$8A00
    lda.b #$0C
    sta.w mirror_blocks_or_row_place
.L3:
    jsr.w SceneRaceMirrorLines
    dec.w mirror_blocks_or_row_place
    bne .L3
    pld
    plb
    ldx.w #$3480
    stx.w DMAP7
    ldx.w #$F000
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$1000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$3480
    stx.w DMAP7
    ldx.w #$0C00
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$1200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$0A00
    stx.b scaler_end_or_whirl_x
    ldy.w #$3D45
    jsr.w SceneSetLineTransfers
    lda.b #$3F
    sta.w line_table_channels
    jsr.w SceneRaceSetUp
    lda.w scene_number
    bit.w #$0040
    bne .L4
    lda.w #$3F14
    sta.w object_a_script
    lda.w #$400A
    sta.w object_b_script
    lda.w #$0808
    sta.w scene_fade_frames
    sep #$20
    lda.b #$3E
    sta.w line_table_channels
    rep #$20
    stz.w race_points_or_text_place
    bra .L6
.L4:
    lda.w #$0808
    sta.w scene_fade_frames
    lda.w #$007E
    sta.w window_shape_work_54
    ldx.w #$E000
    stx.w window_shape_work_52
    stz.w window_shape_work_51
    sep #$20
    lda.b #$02
    sta.l window_wipe_kind_operand
    rep #$20
    lda.w #$0022
    sta.w W12SEL
    sta.w W34SEL
    sta.w WOBJSEL
    lda.w #$00FF
    sta.w WH1
    ldx.w #$0417
    stx.w TMW
    lda.w watched_race_count
    inc a
    sta.w watched_race_count
    lsr a
    bcs .L5
    lda.w #$404D
    sta.w object_a_script
    lda.w #$415E
    sta.w object_b_script
    bra .L6
.L5:
    lda.w #$40C3
    sta.w object_a_script
    lda.w #$415E
    sta.w object_b_script
.L6:
    phb
    jsr.w SceneObjectA
    lda.w #lo16(SceneRaceRoadStart)
    sta.w scales_start_routine
    lda.w #lo16(SceneRaceScaleBikes)
    sta.w main_loop_routine
    plb
    sep #$20
    lda.b #$7E
    sta.w WMADDH
    ldx.w #ver($B574,$B48C)
    stx.w WMADDL
    ldx.w #$0C00
    ldy.w #$0200
    jsl SceneWriteCopyRoutine
    ldx.w #$6460
    stx.w BG1SC
    lda.b #$68
    sta.w BG3SC
    lda.b #$77
    sta.w BG12NBA
    sta.w BG34NBA
    lda.b #$02
    sta.w CGWSEL
    ldx.w #$0417
    stx.w TM
    lda.b #$02
    sta.w VMAIN
    ldx.w #$0B00
    stx.w VMADDL
    ldx.w #$3980
    stx.w DMAP7
    ldx.w #ver($C995,$C8AD)
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0014
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine 7E:3D72 SceneRaceWipe
; WHAT IT DOES: A frame task: moves the wipe that opens and closes the watched race on by a step.
; HOW: Calls the wipe and points the window's line transfer at that of its two tables just written.
; WAITS: no.
; Entry: noise any number, for the wipe's random numbers. Exit: nothing.
    %ram_at($7E3D72, $7E3D72)
SceneRaceWipe:
    jsl SystemWindowWipeEntry
    sep #$20
    lda.w window_shape_work_51
    lsr a
    bcc .L1
    ldx.w #$3D64
    stx.w A1T0L
    rts
.L1:
    ldx.w #$3D6B
    stx.w A1T0L
    rts

; @routine 7E:3D8C SceneRaceLoadPictures
; WHAT IT DOES: Loads the race's fixed pictures: the road, the layers behind it, the sprites, and the
; colours.
; HOW: Clears a stretch of video memory first by a transfer that reads the same two bytes of 0 over and over.
; Then one piece of packed data after the other is unpacked and sent on; of the road's tiles each is doubled
; first.
; WAITS: no; the light is off.
; Entry: nothing. Exit: nothing.
    %ram_at($7E3D8C, $7E3D8C)
SceneRaceLoadPictures:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #$1809
    stx.w DMAP7
    ldx.w #$350B
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$1000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    stz.w unpack_target_high+1
    ldx.w #$2000
    stx.w unpack_target
    ldx.w #$000F
    jsr.w SceneUnpack
    jsr.w SceneCopyColours
    jsr.w SceneUnpackToHighRam
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$0015
    jsr.w SceneUnpack
    tdc
    sta.w scene_scratch
    lda.b #$19
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$0018
    jsr.w SceneUnpack
    jsl SceneDoubleTiles
    jsr.w SceneUploadMode7Map
    ldx.w #$001B
    jsr.w SceneUnpack
    jsl SceneDoubleTiles
    jsr.w SceneUploadMode7Map
    lda.b #$80
    sta.w VMAIN
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    ldx.w #$7000
    stx.w VMADDL
    ldx.w #$0027
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$7100
    stx.w VMADDL
    ldx.w #$002A
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #$0012
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    rep #$20
    ldx.w #$E100
    txy
    iny
    lda.w #$0000
    sta.l scene_over_or_bank_start,x
    lda.w #$003E
    phb
    mvn $7E,$7E
    plb
    sep #$20
    ldx.w #$3480
    stx.w DMAP7
    ldx.w #$0300
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0700
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$6000
    stx.w VMADDL
    ldx.w #$001E
    jsr.w SceneUnpack
    ldx.w #$0800
    stx.w unpacked_size
    jsl SceneSendUnpacked
    ldx.w #$6800
    stx.w VMADDL
    ldx.w #$0024
    jsr.w SceneUnpack
    ldx.w #$0800
    stx.w unpacked_size
    jsl SceneSendUnpacked
    ldx.w #$6400
    stx.w VMADDL
    ldx.w #$0021
    jsr.w SceneUnpack
    ldx.w #$0800
    stx.w unpacked_size
    jsl SceneSendUnpacked
    rts

; @routine 7E:3EB7 SceneRacePlaceTile
; WHAT IT DOES: Puts a small tile of 8 by 8 points into a picture 64 points wide.
; HOW: Eight block moves of a line each.
; WAITS: no.
; Entry: from the tile, to its place in the picture, both in bank $7F. Exit: the place after the tile.
    %ram_at($7E3EB7, $7E3EB7)
SceneRacePlaceTile:
    lda.w #$0008
    sta.b scene_scratch
.L1:
    lda.w #$0007
    mvn $7F,$7F
    tya
    clc
    adc.w #$0038
    tay
    dec.b scene_scratch
    bne .L1
    rts

; @routine 7E:3ECD SceneRaceMirrorPicture
; WHAT IT DOES: Writes a mirrored copy of a picture 24 lines high.
; HOW: Three times eight lines.
; WAITS: no.
; Entry: line the picture's first line in bank $7F; the work RAM port at the copy's place. Exit: the line
; after it.
    %ram_at($7E3ECD, $7E3ECD)
SceneRaceMirrorPicture:
    jsr.w SceneRaceMirrorLines
    jsr.w SceneRaceMirrorLines

; @routine 7E:3ED3 SceneRaceMirrorLines
; WHAT IT DOES: Writes a mirrored copy of eight lines of a picture.
; HOW: Of each line of 64 points, 32 are read backwards from the width given and written through the work RAM
; port; 32 points of 0 fill the line. The first point read lies just behind the width.
; WAITS: no.
; Entry: line the first line in bank $7F; the picture's width there too; the port at the copy's place. Exit:
; the line after the last.
    %ram_at($7E3ED3, $7E3ED3)
SceneRaceMirrorLines:
    ldx.w #$0008
.L1:
    phx
    rep #$20
    tya
    clc
    adc.w scene_unpack_buffer
    tax
    sep #$20
    phy
    ldy.w #$0020
.L2:
    lda.w second_bank_start,x
    sta.b WMDATA
    dex
    dey
    bne .L2
    ply
    ldx.w #$0004
    tdc
.L3:
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    sta.b WMDATA
    dex
    bne .L3
    rep #$21
    tya
    adc.w #$0040
    tay
    sep #$20
    plx
    dex
    bne .L1
    rts
