; Routines world scripts call to unpack pictures, to make a pattern,
; and to read and set what the game remembers.

; @routine C2:7860 WorldEmptyParty
; WHAT IT DOES: Takes all three members out of the party. Nothing is known to call it.
; HOW: $80 stands for an empty place.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27860, $C277B4)
WorldEmptyParty:
    lda.b #$80
    sta.l party_members
    sta.l party_members+1
    sta.l party_members+2
    rts

; @routine C2:786F WorldKeepParty
; WHAT IT DOES: Notes who is in the party.
; HOW: Three bytes are copied.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2786F, $C277C3)
WorldKeepParty:
    lda.l party_members
    sta.l bank0(world_party_kept)
    lda.l party_members+1
    sta.l bank0(world_party_kept)+1
    lda.l party_members+2
    sta.l bank0(world_party_kept)+2
    rts

; @routine C2:7888 WorldRestoreParty
; WHAT IT DOES: Puts the party back as it was noted. Nothing is known to call it.
; HOW: Three bytes are copied.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27888, $C277DC)
WorldRestoreParty:
    lda.l bank0(world_party_kept)
    sta.l party_members
    lda.l bank0(world_party_kept)+1
    sta.l party_members+1
    lda.l bank0(world_party_kept)+2
    sta.l party_members+2
    rts

; @routine C2:7AFC WorldUnpackTiles
; WHAT IT DOES: Unpacks one of the worlds' blocks of tiles into the second half of work RAM.
; HOW: The list has three bytes for each.
; WAITS: no.
; Entry: the offset in the list at $0008. Exit: X, the record's offset.
    %at($C27AFC, $C27A50)
WorldUnpackTiles:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.b world_look_x
    rep #$20
    lda.l world_packed_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_tiles_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:7B20 WorldUnpackSecondList
; WHAT IT DOES: Unpacks a block of another list into the second half of work RAM.
; HOW: That list too has three bytes for each.
; WAITS: no.
; Entry: the offset in the list at $0008. Exit: X, the record's offset.
    %at($C27B20, $C27A74)
WorldUnpackSecondList:
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$9000
    stx.w unpack_target
    ldx.b world_look_x
    rep #$20
    lda.l world_packed_layer_3,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_second_list_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:7B44 WorldSetFieldFlagA
; WHAT IT DOES: Sets bit 0 of byte $AA of what the game remembers.
; HOW: Read, set, written back. What the bit means is not to be seen here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27B44, $C27A98)
WorldSetFieldFlagA:
    lda.l story_flags_world_script_a
    ora.b #$01
    sta.l story_flags_world_script_a
    rts

; @routine C2:7B4F WorldSetFieldFlagB
; WHAT IT DOES: Sets bit 3 of byte $19A of what the game remembers.
; HOW: Read, set, written back. What the bit means is not to be seen here.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27B4F, $C27AA3)
WorldSetFieldFlagB:
    lda.l story_flags_world_script_b
    ora.b #$08
    sta.l story_flags_world_script_b
    rts

; @routine C2:7B5A WorldUnpackFourthSprites
; WHAT IT DOES: Unpacks the fourth block of sprite tiles into the second half of work RAM.
; HOW: The list has three bytes for each block, so its record begins at 9.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C27B5A, $C27AAE)
WorldUnpackFourthSprites:
    ldx.w #$9000
    stx.w unpack_target
    lda.b #$7F
    sta.w unpack_target_bank
    ldx.w #$0009
    rep #$20
    lda.l world_packed_sprite_tiles,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_sprites_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:7B7F WorldUnpackFourthColours
; WHAT IT DOES: Unpacks the fourth block of the worlds' list of colours to a place the caller names.
; HOW: The list has three bytes for each block, so its record begins at 9.
; WAITS: no.
; Entry: A and X, the bank and the place it goes to. Exit: nothing.
    %at($C27B7F, $C27AD3)
WorldUnpackFourthColours:
    stx.w unpack_target
    sta.w unpack_target_bank
    ldx.w #$0009
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:7B9F WorldUnpackNineteenthColours
; WHAT IT DOES: Unpacks the nineteenth block of the same list to a fixed place in work RAM.
; HOW: Its record begins at 54.
; WAITS: no.
; Entry: nothing. Exit: X, the record's offset.
    %at($C27B9F, $C27AF3)
WorldUnpackNineteenthColours:
    lda.b #$7E
    sta.w unpack_target_bank
    ldx.w #$C600
    stx.w unpack_target
    ldx.w #$0036
    rep #$20
    lda.l world_packed_colours,x
    sta.w unpack_source
    sep #$20
    lda.l world_packed_colours_banks,x
    sta.w unpack_source_bank
    jsl SystemUnpackDataEntry
    rts

; @routine C2:7BC4 WorldAskFieldFlag
; WHAT IT DOES: Tells a script whether bit 1 of byte $F7 of what the game remembers is set.
; HOW: The answer is 1 or 0. What the bit means is not to be seen here.
; WAITS: no.
; Entry: nothing. Exit: the answer at $0000.
    %at($C27BC4, $C27B18)
WorldAskFieldFlag:
    stz.b world_argument_1
    lda.l story_flags_world_script_ask
    bit.b #$02
    beq .L1
    inc.b world_argument_1
.L1:
    rts

; @routine C2:7BD1 WorldSetSharedByte
; WHAT IT DOES: Copies a script's answer to a byte outside the world map's own memory. What it is for is not
; to be seen here.
; HOW: One byte is copied.
; WAITS: no.
; Entry: the byte at $0000. Exit: nothing.
    %at($C27BD1, $C27B25)
WorldSetSharedByte:
    lda.b world_argument_1
    sta.l song_playing
    rts

; @routine C2:7BD8 WorldMakeBlockPattern
; WHAT IT DOES: Makes four patterns of dots of growing density, from nearly empty to nearly full.
; HOW: Eight tiles are cleared and the two behind them filled. Then the 32 bytes of a table go
; into the first bit plane, eight rows a pattern, each pattern into two tiles side by side.
; WAITS: no.
; Entry: nothing. Exit: X is 32, carry set.
    %at($C27BD8, $C27B2C)
WorldMakeBlockPattern:
    tdc
    sta.l unpacked_dot_patterns
    lda.b #$FF
    sta.l unpacked_full_tiles
    phb
    rep #$20
    ldx.w #$9000
    txy
    iny
    lda.w #$00FE
    mvn $7F,$7F
    ldx.w #$9100
    txy
    iny
    lda.w #$003E
    mvn $7F,$7F
    sep #$20
    ldy.w #$9000
    ldx.w #$0000
.L1:
    lda.l world_dot_patterns,x
    sta.w story_progress,y
    sta.w unpacked_object_tiles_next,y
    inx
    iny
    iny
    rep #$20
    tya
    and.w #$000F
    bne .L2
    clc
    tya
    adc.w #$0030
    tay
.L2:
    sep #$20
    cpx.w #$0020
    bcc .L1
    plb
    rts

; @routine C2:7C48 WorldSetFieldByteA
; WHAT IT DOES: Copies a script's answer to byte $CE of what the game remembers.
; HOW: One byte is copied.
; WAITS: no.
; Entry: the byte at $0000. Exit: nothing.
    %at($C27C48, $C27B9C)
WorldSetFieldByteA:
    lda.b world_argument_1
    sta.l story_byte_world_script_a
    rts

; @routine C2:7C4F WorldSetFieldByteB
; WHAT IT DOES: Copies a script's answer to byte $DA of what the game remembers.
; HOW: One byte is copied.
; WAITS: no.
; Entry: the byte at $0000. Exit: nothing.
    %at($C27C4F, $C27BA3)
WorldSetFieldByteB:
    lda.b world_argument_1
    sta.l story_byte_world_script_b
    rts
