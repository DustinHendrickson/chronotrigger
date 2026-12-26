; The start of the ending flight, scenes 10, 11, 14 and 15: the pictures, colors, scripts and registers it
; opens with, and the change to the second landscape.

; @routine 7E:8538 SceneFlightStart
; WHAT IT DOES: Sets up the ending flight for the four scenes that use it: tiles and maps of the landscape,
; tiles and colors of the flyer and of the letters, the scripts of the two objects, and the picture
; registers.
; HOW: The landscape's map comes in two halves, unpacked and sent one after the other. In scene 10 the
; flyer's pictures are put together tile by tile: a list of 320 numbers says which of the unpacked tiles
; comes next. Scenes 10 and 11 have scripts of their own and show names; 14 and 15 share a pair. Of the
; colors in use the first 120 are to be made black by carrying a 0 on over them, but the 0 is written with
; the wrong bank, and they all get the byte that is there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8538, $7E84C8)
SceneFlightStart:
    lda.b #$80
    sta.w VMAIN
    jsr.w SceneUnpackToHighRam
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #ver($0063,$0066)
    jsr.w SceneUnpack
    ldx.w #$0080
    jsr.w SceneSendWidenedTiles
    lda.b #$3F
    sta.l text_attributes
    lda.b #$7E
    sta.w WMADDH
    ldx.w #ver($B574,$B48C)
    stx.w WMADDL
    ldx.w #$0C00
    ldy.w #$0200
    jsl SceneWriteCopyRoutine
    lda.b #$80
    sta.w VMAIN
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #ver($007E,$0081)
    jsr.w SceneUnpack
    stz.w scene_scratch
    lda.b #$19
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    lda.b #$00
    sta.w VMAIN
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #ver($0081,$0084)
    jsr.w SceneUnpack
    jsl SceneSpaceTiles
    jsr.w SceneUploadMode7Map
    ldx.w #$00D2
    jsr.w SceneUnpack
    jsl SceneSpaceTiles
    jsr.w SceneUploadMode7Map
    ldx.w #$1000
    jsr.w SceneClearVideoLowBytes
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #ver($0087,$008A)
    jsr.w SceneUnpack
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    lda.l bank0(scene_number)
    and.b #$0F
    cmp.b #$0A
    beq .L1
    jmp.w .L3
.L1:
    ldx.w #$00BD
    jsr.w SceneUnpack
    ldx.w #$2200
    stx.w unpack_target
    ldx.w #ver($00B4,$0090)
    jsr.w SceneUnpack
    ldx.w #$2200
    stx.w WMADDL
    pea.w $007F
    plb
    rep #$20
    lda.w #$0140
    sta.w flyer_tiles_left
    lda.w #$2100
    tcd
    ldy.w #$D800
.L2:
    lda.b WMDATA
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$0200
    tax
    lda.w #$001F
    mvn $7F,$7F
    dec.w flyer_tiles_left
    bne .L2
    lda.w #$0000
    tcd
    sep #$20
    plb
    ldx.w #$E000
    stx.w A1T7L
    ldx.w #$0800
    stx.w DAS7L
    ldx.w #$5C00
    stx.w VMADDL
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    ldx.w #ver($9CE2,$9C72)
    jsr.w SceneAddBlankTask
.L3:
    stz.w unpack_target_high+1
    ldx.w #$0100
    stx.b scene_scratch
    ldy.w #$2000
    ldx.w #ver($0096,$009C)
    jsr.w SceneCopyPiece
    ldy.w #ver($C995,$C8AD)
    ldx.w #ver($0099,$009F)
    jsr.w SceneCopyPiece
    ldy.w #ver($CA95,$C9AD)
    ldx.w #ver($009C,$00A2)
    jsr.w SceneCopyPiece
    ldy.w #ver($CB95,$CAAD)
    ldx.w #ver($009F,$00A5)
    jsr.w SceneCopyPiece
    ldx.w #$0040
    stx.b scene_scratch
    ldy.w #$2100
    ldx.w #ver($0090,$0096)
    jsr.w SceneCopyPiece
    jsr.w SceneSetLetterColors
    ldx.w #$2180
    stx.w unpack_target
    ldx.w #ver($008A,$008D)
    jsr.w SceneUnpack
    jsr.w SceneCopyColours
    stz.w shown_palettes
    ldx.w #$2200
    ldy.w #$2201
    lda.b #$EE
    mvn $7E,$7E
    ldx.w #ver($9613,$95A3)
    ldy.w #ver($970F,$969F)
    lda.l bank0(scene_number)
    and.b #$0F
    cmp.b #$0A
    bne .L4
    ldx.w #ver($A651,$A5E1)
    stx.w race_points_or_text_place
    ldx.w #ver($90CF,$905F)
    ldy.w #ver($9341,$92D1)
    bra .L5
.L4:
    cmp.b #$0B
    bne .L5
    ldx.w #ver($A651,$A5E1)
    stx.w race_points_or_text_place
    ldx.w #ver($9450,$93E0)
    ldy.w #ver($97A6,$9736)
.L5:
    stx.w object_a_script
    sty.w object_b_script
    rep #$20
    phb
    jsr.w SceneObjectA
    lda.w #lo16(SceneFlightScales)
    sta.w scales_start_routine
    plb
    sep #$20
    jsl FieldClearPaletteSlotsEntry
    pea.w $0000
    pld
    ldx.w #$0001
    stx.b names_frames_left
    ldx.w #$0040
    stx.b names_pause
    ldx.w #$0140
    stx.b names_time
    lda.b #$01
    sta.w reset_by_buttons_off
    jsr.w SceneCompanionStart
    ldy.w #ver($8FEA,$8F7A)
    jsr.w SceneSetLineTransfers
    lda.b #$1F
    sta.w line_table_channels
    ldx.w #$0101
    stx.w scene_fade_frames
    lda.b #$C0
    sta.w M7SEL
    lda.b #$07
    sta.w BGMODE
    lda.b #$03
    sta.w WOBJSEL
    lda.b #$11
    sta.w TMW
    ldx.w #$1001
    stx.w TM
    ldx.w #$0502
    stx.w CGWSEL
    lda.b #$70
    sta.w BG1SC
    lda.b #$74
    sta.w BG2SC
    lda.b #$66
    sta.w BG12NBA
    rts

; @routine 7E:8752 SceneUploadMode7Map
; WHAT IT DOES: Sends 8 KB of an unpacked mode 7 map to video memory.
; HOW: Bytes into the low halves of the words, on from where video memory's address stands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8752, $7E86E2)
SceneUploadMode7Map:
    stz.w VMAIN
    ldx.w #$1800
    stx.w DMAP7
    ldx.w #$2200
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$2000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine 7E:8772 SceneSetLetterColors
; WHAT IT DOES: Sets the three colors of the letters made of sprites, light to dark, and a black background.
; HOW: Writes them into the colors the fades lead to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8772, $7E8702)
SceneSetLetterColors:
    pea.w $007E
    plb
    ldx.w #$77BD
    stx.w text_colour_kept
    ldx.w #$4631
    stx.w screen_palettes+484
    ldx.w #$1CE7
    stx.w screen_palettes+486
    ldx.w #$0000
    stx.w screen_palettes
    plb
    rts

; @routine 7E:8790 SceneFlightLoadLandscape
; WHAT IT DOES: Puts the landscape of the ending flight's other part into video memory, then the flyer's
; picture for scaling.
; HOW: The main loop gets the routine that scales the flyer, the transfers of the lines are stopped, and the
; map is unpacked and sent twice, to fill the whole of it. Goes on into the routine for the flyer's picture.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
    %ram_at($7E8790, $7E8720)
SceneFlightLoadLandscape:
    phd
    ldx.w #lo16(SceneFlyerScale)
    stx.w main_loop_routine
    pea.w $7E00
    plb
    sep #$20
    tdc
    sta.w HDMAEN
    jsr.w SceneCopyColours
    lda.b #$05
    sta.l split_mode_lines
    jsr.w SceneUnpackToHighRam
    ldx.w #ver($0084,$0087)
    jsr.w SceneUnpack
    jsl SceneDoubleTiles
    tdc
    sta.w VMAIN
    sta.w VMADDL
    sta.w VMADDH
    sta.w M7SEL
    jsr.w SceneUploadMode7Map
    jsr.w SceneUploadMode7Map
    bra SceneFlightUnpackFlyer

; @routine 7E:87CC SceneFlightLoadFlyer
; WHAT IT DOES: Gets the flyer's picture ready for scaling, with the landscape left as it is.
; HOW: The main loop gets the routine that scales the flyer and the transfers of the lines are stopped. Goes
; on into the routine for the picture.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
    %ram_at($7E87CC, $7E875C)
SceneFlightLoadFlyer:
    phd
    ldx.w #lo16(SceneFlyerScale)
    stx.w main_loop_routine
    pea.w $7E00
    plb
    sep #$20
    tdc
    sta.w HDMAEN

; @routine 7E:87DD SceneFlightUnpackFlyer
; WHAT IT DOES: Unpacks the flyer's picture, makes from it the mirrored set of tiles the scaling routine
; reads, and sets the flyer's colors.
; HOW: Fifteen rows of tiles, from the last to the first; each takes two calls of the routine that writes a
; row the other way round. The colors go to two places, since the flyer is drawn with two sets.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the Y register as the last copy left it.
    %ram_at($7E87DD, $7E876D)
SceneFlightUnpackFlyer:
    jsr.w SceneUnpackToHighRam
    ldx.w #$0A00
    stx.w unpack_target
    ldx.w #$00D8
    jsr.w SceneUnpack
    pea.w $007F
    plb
    phd
    pea.w $2100
    pld
    ldx.w #$0020
    stx.w scene_unpack_buffer
    lda.b #$01
    sta.b WMADDH
    ldx.w #$5600
    stx.b WMADDL
    ldx.w #$4E00
    stx.w mirror_blocks_or_row_place
    ldx.w #$000F
    stx.w mirror_rows_left
.L1:
    ldy.w mirror_blocks_or_row_place
    jsr.w SceneRaceMirrorLines
    jsr.w SceneRaceMirrorLines
    rep #$21
    lda.w mirror_blocks_or_row_place
    sbc.w #$03FF
    sta.w mirror_blocks_or_row_place
    sep #$20
    dec.w mirror_rows_left
    bne .L1
    pld
    plb
    ldx.w #$0A00
    stx.w scaler_end_or_whirl_x
    stz.w unpack_target_high+1
    ldx.w #$0020
    stx.b object_a_scratch
    ldy.w #$2100
    ldx.w #ver($00A5,$00AB)
    jsr.w SceneCopyPiece
    ldy.w #$2300
    ldx.w #ver($00A5,$00AB)
    jsr.w SceneCopyPiece
    jmp.w SceneFlightPartDone
