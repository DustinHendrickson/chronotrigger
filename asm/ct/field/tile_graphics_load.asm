; Fetching the pictures of the background: the tiles a place is made of, those of layer 3, the letters and
; frames of the dialogue window, and a few small sprites. Packed pictures are unpacked in work RAM and sent
; on by channel 7.

; @routine C0:6D2F MapLoadTiles
; WHAT IT DOES: Loads one of the six sets of tiles a place is made of into video memory.
; HOW: The number is at a pointer that goes along the place's list; $FF is an empty entry. The set is
; unpacked to work RAM and sent where the caller has said.
; WAITS: no.
; Entry: the pointer into the list, and the transfer's target, source and length. Exit: nothing.
    %at($C06D2F, $C06D2F)
MapLoadTiles:
    lda.b [field_list_pointer]
    cmp.b #$FF
    beq .L1
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l packed_sheet_addresses,x
    sta.w unpack_source
    lda.w #$3000
    sta.w unpack_target
    sep #$20
    lda.l packed_sheet_banks,x
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    jsr.w FieldCopyToVideo
.L1:
    rts

; @routine C0:6D65 MapLoadMovingTiles
; WHAT IT DOES: Unpacks the last two sets of a place's list. They stay in work RAM, from where the tiles
; that move are fetched picture by picture.
; HOW: Each number is read through the pointer, which goes on by one; $FF is an empty entry.
; WAITS: no.
; Entry: the pointer into the place's list, at its seventh entry. Exit: nothing.
    %at($C06D65, $C06D65)
MapLoadMovingTiles:
    lda.b [field_list_pointer]
    cmp.b #$FF
    beq .L1
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l packed_sheet_addresses,x
    sta.w unpack_source
    lda.w #$6000
    sta.w unpack_target
    sep #$20
    lda.l packed_sheet_banks,x
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
.L1:
    ldx.b field_list_pointer
    inx
    stx.b field_list_pointer
    lda.b [field_list_pointer]
    cmp.b #$FF
    beq .L2
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l packed_sheet_addresses,x
    sta.w unpack_source
    lda.w #$7000
    sta.w unpack_target
    sep #$20
    lda.l packed_sheet_banks,x
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
.L2:
    rts

; @routine C0:6DCF MapLoadLayer3Tiles
; WHAT IT DOES: Loads the tiles of layer 3 of the place the player comes to into video memory.
; HOW: The place's record gives the number of the set; it is unpacked and sent. With $FF there is none, and
; a switch notes that the place has no layer 3.
; WAITS: no.
; Entry: the place's record is chosen. Exit: nothing.
    %at($C06DCF, $C06DCF)
MapLoadLayer3Tiles:
    ldx.b place_record_offset
    lda.l place_layer_3_set_number,x
    cmp.b #$FF
    beq .L1
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    sta.b field_scratch_word
    tax
    lda.l packed_sheet_addresses,x
    sta.w unpack_source
    lda.w #$5080
    sta.w unpack_target
    sep #$20
    lda.l packed_sheet_banks,x
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    ldx.w #$5000
    stx.b video_copy_place
    ldx.w #$5080
    stx.b video_copy_from
    lda.b #$7F
    sta.b video_copy_bank
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$1000
    stx.b video_copy_size
    jsr.w FieldCopyToVideo
    rts
.L1:
    lda.b #$01
    sta.b layer_3_given_up
    rts

; @routine C0:6E27 MapLoadOtherLayer3Tiles
; WHAT IT DOES: Puts a fixed set of tiles in place of layer 3's.
; HOW: Unpacks it over the copy of layer 3's tiles in work RAM and sends the first 1024 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06E27, $C06E27)
MapLoadOtherLayer3Tiles:
    ldx.w #$0000
    stx.w unpack_source
    ldx.w #$5080
    stx.w unpack_target
    lda.b #$FD
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    ldx.w #$5000
    stx.b video_copy_place
    ldx.w #$5080
    stx.b video_copy_from
    lda.b #$7F
    sta.b video_copy_bank
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$0400
    stx.b video_copy_size
    jsr.w FieldCopyToVideo
    rts

; @routine C0:6E5C WindowLoadFrameTiles
; WHAT IT DOES: Loads the tiles of the dialogue window's frame, in the design the player has chosen.
; HOW: A table gives where each of the eight designs lies: 512 bytes for the window itself, and 128 after
; them for another place in video memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06E5C, $C06E5C)
WindowLoadFrameTiles:
    lda.l window_design
    rep #$20
    and.w #$0007
    asl a
    phb
    phk
    plb
    tax
    lda.w window_frame_addresses,x
    plb
    sta.b video_copy_from
    lda.w #$1F00
    sta.b video_copy_place
    lda.w #$0200
    sta.b video_copy_size
    sep #$20
    lda.b #$01
    sta.b video_copy_mode
    lda.b #$FF
    sta.b video_copy_bank
    jsr.w FieldCopyToVideo
    rep #$20
    lda.b video_copy_from
    clc
    adc.b video_copy_size
    sta.b video_copy_from
    lda.w #$4FC0
    sta.b video_copy_place
    lda.w #$0080
    sta.b video_copy_size
    sep #$20
    jsr.w FieldCopyToVideo
    rts

; @routine C0:6EB0 WindowSendTiles
; WHAT IT DOES: Sends 640 bytes of tiles from the drawing buffer to the part of video memory that lies
; before the window frame's.
; HOW: One transfer.
; WAITS: no.
; Entry: the buffer is drawn. Exit: nothing.
    %at($C06EB0, $C06EB0)
WindowSendTiles:
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$F000
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    ldx.w #$1D00
    stx.b video_copy_place
    ldx.w #$0280
    stx.b video_copy_size
    jsr.w FieldCopyToVideo
    rts

; @routine C0:6ECB DialogueSendLine
; WHAT IT DOES: Sends a drawn line of a dialogue's letters to video memory.
; HOW: Each of the window's lines has 1024 bytes; the number of the line picks the target.
; WAITS: no.
; Entry: the line is drawn, its number is in work RAM. Exit: nothing.
    %at($C06ECB, $C06ECB)
DialogueSendLine:
    ldx.w #$F000
    stx.b video_copy_from
    lda.b dialogue_line
    rep #$20
    and.w #$00FF
    xba
    asl a
    adc.w #$5800
    sta.b video_copy_place
    sep #$20
    ldx.w #$0400
    stx.b video_copy_size
    lda.b #$01
    sta.b video_copy_mode
    lda.b #$7E
    sta.b video_copy_bank
    jsr.w FieldCopyToVideo
    rts

; @routine C0:6EF1 WindowSendOtherTiles
; WHAT IT DOES: Sends 512 bytes of tiles from the drawing buffer to the part of video memory before the one
; above.
; HOW: One transfer.
; WAITS: no.
; Entry: the buffer is drawn. Exit: nothing.
    %at($C06EF1, $C06EF1)
WindowSendOtherTiles:
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$F000
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    ldx.w #$1C00
    stx.b video_copy_place
    ldx.w #$0200
    stx.b video_copy_size
    jsr.w FieldCopyToVideo
    rts

; @routine C0:6F0C FieldLoadSmallSprites
; WHAT IT DOES: Loads the tiles of the two small sprites the field always needs into the first rows of the
; sprites' video memory.
; HOW: Four pieces of 64 bytes: the upper and the lower half of each, one row of tiles apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F0C, $C06F0C)
FieldLoadSmallSprites:
    ldx.w #$9CF0
    stx.b video_copy_from
    ldx.w #$0000
    stx.b video_copy_place
    ldx.w #$0040
    stx.b video_copy_size
    lda.b #$01
    sta.b video_copy_mode
    lda.b #$FF
    sta.b video_copy_bank
    jsr.w FieldCopyToVideo
    ldx.w #$9D30
    stx.b video_copy_from
    ldx.w #$0100
    stx.b video_copy_place
    jsr.w FieldCopyToVideo
    ldx.w #$9D70
    stx.b video_copy_from
    ldx.w #$0030
    stx.b video_copy_place
    ldx.w #$0040
    stx.b video_copy_size
    lda.b #$01
    sta.b video_copy_mode
    lda.b #$FF
    sta.b video_copy_bank
    jsr.w FieldCopyToVideo
    ldx.w #$9DB0
    stx.b video_copy_from
    ldx.w #$0130
    stx.b video_copy_place
    jsr.w FieldCopyToVideo
    jsr.w FieldAfterSmallSprites
    rts

; @routine C0:6F5E WindowLoadPointerTiles
; WHAT IT DOES: Loads the last four tiles before the dialogue's letters.
; HOW: 64 bytes in one transfer.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F5E, $C06F5E)
WindowLoadPointerTiles:
    ldx.w #$9260
    stx.b video_copy_from
    ldx.w #$57E0
    stx.b video_copy_place
    ldx.w #$0040
    stx.b video_copy_size
    lda.b #$01
    sta.b video_copy_mode
    lda.b #$FF
    sta.b video_copy_bank
    jsr.w FieldCopyToVideo
    rts

; @routine C0:7154 FieldAfterSmallSprites
; WHAT IT DOES: Nothing. It is called when the small sprites are loaded.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C07154, $C07154)
FieldAfterSmallSprites:
    rts
