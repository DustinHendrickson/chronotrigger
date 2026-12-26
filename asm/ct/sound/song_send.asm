; A song on its way to the sound program: samples, their tables, the notes, the drum kit.

; @routine C7:0008 SoundDoorSamples
; WHAT IT DOES: Door to the sending of the missing samples.
; HOW: A jump at a fixed place at the head of the bank. Nothing found calls it.
; WAITS: for the sound program, as the routine behind it does.
; Entry: the caller's Y, X and A, saved before. Exit: nothing.
    %at($C70008, $C70008)
SoundDoorSamples:
    jmp.w SoundSendSamples

; @routine C7:000C SoundDoorSong
; WHAT IT DOES: Door to the sending of a song without its samples.
; HOW: A jump at a fixed place at the head of the bank. Nothing found calls it.
; WAITS: for the sound program, as the routine behind it does.
; Entry: the caller's Y, X and A, saved before. Exit: nothing.
    %at($C7000C, $C7000C)
SoundDoorSong:
    jmp.w SoundSendSong

; @routine C7:0326 SoundSendSamples
; WHAT IT DOES: Sends the samples a song still needs, behind those that are there.
; HOW: Looks for the first free slot, or drops all samples when every slot is taken. Then each missing sample
; gets the next slot and is sent. The slots behind the last one are cleared and the first free byte is noted.
; Goes on into the sending of the song.
; WAITS: for the sound program all the way through.
; Entry: the list of missing samples; the caller's Y, X and A. Exit: nothing.
    %at($C70326, $C70326)
SoundSendSamples:
    sep #$20
    stz.b sound_unread_flag
    ldx.w #$0000
.L1:
    lda.b sound_slot_samples,x
    beq .L3
    inx
    inx
    cpx.w #$0020
    bne .L1
    lda.b #$00
.L2:
    sta.b sound_missing_place+1,x
    dex
    bne .L2
.L3:
    ldy.w #$0000
.L4:
    rep #$20
    lda.w sound_missing_samples,y
    beq .L5
    sta.b sound_slot_samples,x
    stx.b sound_slot
    sty.b sound_missing_place
    jsr.w SoundSendSample
    ldx.b sound_slot
    ldy.b sound_missing_place
    iny
    iny
    inx
    inx
    cpy.w #$0020
    bne .L4
    bra .L7
.L5:
    rep #$20
    lda.b sound_slot_places,x
    sta.b sound_first_free
.L6:
    lda.w #$0000
    sta.b sound_slot_places+2,x
    sta.b sound_slot_lengths,x
    inx
    inx
    cpx.w #$0020
    bne .L6
.L7:
    sep #$20
    lda.b #$E0
    sta.b sound_step_count

; @routine C7:037B SoundSendSong
; WHAT IT DOES: Sends all of a song but its samples: the samples' directory, tunings and envelopes, the
; sequences, and the drum kit; then has it play.
; HOW: The directory is made here, the words for each sample come from tables by the sample's number. The
; slot of the song's first sample is noted, for the exchange of it later. If another set of effects was
; loaded meanwhile, the first is put back, and also when a song before this one was so long that it lay over
; the effects; a song that long is noted. A block that is not taken is ended and opened again. At the end
; echo buffer and samples are compared once more, and other requests are let through again.
; WAITS: for the sound program all the way through; for the last answer only 1024 looks.
; Entry: the samples are in place; the caller's Y, X and A. Exit: nothing.
    %at($C7037B, $C7037B)
SoundSendSong:
    rep #$20
    lda.w #$1F80
    sta.b sound_data_pointer
    ldx.w #$0000
.L1:
    lda.w sound_needed_samples,x
    beq .L6
    ldy.w #$0000
.L2:
    cmp.w sound_slot_samples,y
    beq .L3
    iny
    iny
    cpy.w #$0040
    bne .L2
    lda.w #$0000
    bra .L4
.L3:
    phx
    dec a
    asl a
    tax
    lda.w sound_slot_places,y
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    clc
    adc.l sound_sample_loops,x
    sta.b (sound_data_pointer)
    plx
    bra .L5
.L4:
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    sta.b (sound_data_pointer)
.L5:
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    inx
    inx
    cpx.w #$0020
    bne .L1
.L6:
    sep #$20
    lda.b #$1E
    sta.w APUIO3
    lda.b #$80
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$02
    cmp.w APUIO1
    beq .L7
    jsr.w SoundEndBlock
    bra .L6
.L7:
    ldx.w #$0000
.L8:
    lda.w sound_directory,x
    sta.w APUIO1
    lda.w sound_directory+1,x
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    inx
    inx
    cpx.w #$0040
    bne .L8
    lda.b #$E0
    sta.b sound_step_count
.L9:
    sep #$20
    lda.b #$1F
    sta.w APUIO3
    lda.b #$40
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$02
    cmp.w APUIO1
    beq .L10
    jsr.w SoundEndBlock
    bra .L9
.L10:
    ldy.w #$0000
.L11:
    rep #$20
    lda.w sound_needed_samples,y
    dec a
    asl a
    tax
    lda.l sound_sample_tunings,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    iny
    iny
    cpy.w #$0020
    bne .L11
    lda.b #$E0
    sta.b sound_step_count
.L12:
    sep #$20
    lda.b #$1F
    sta.w APUIO3
    lda.b #$C0
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$02
    cmp.w APUIO1
    beq .L13
    jsr.w SoundEndBlock
    bra .L12
.L13:
    ldy.w #$0000
.L14:
    rep #$20
    lda.w sound_needed_samples,y
    dec a
    asl a
    tax
    lda.l sound_sample_envelopes,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    iny
    iny
    cpy.w #$0020
    bne .L14
    lda.b #$E0
    sta.b sound_step_count
    lda.w sound_needed_samples
    bne .L15
    jmp.w .L18
.L15:
    ldx.w #$0020
.L16:
    cmp.b sound_missing_place,x
    beq .L17
    dex
    dex
    bne .L16
.L17:
    dex
    dex
    stx.b sound_first_sample_slot
.L18:
    sep #$20
    lda.b sound_effect_set
    clc
    adc.b #$FF
    lda.b #$00
    rol a
    cmp.b sound_effect_set_loaded
    beq .L19
    sta.b sound_effect_set
    sta.b sound_effect_set_loaded
    inc.b sound_effects_overwritten
.L19:
    lda.b sound_effects_overwritten
    beq .L20
    jsr.w SoundSendEffects
.L20:
    sep #$20
    lda.b #$20
    sta.w APUIO3
    lda.b #$00
    sta.w APUIO2
    lda.b #$03
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$03
    cmp.w APUIO1
    beq .L21
    jsr.w SoundEndBlock
    bra .L20
.L21:
    rep #$20
    lda.b sound_song_loading
    and.w #$00FF
    sta.b sound_index_scratch
    asl a
    clc
    adc.b sound_index_scratch
    tax
    sep #$20
    lda.l sound_song_addresses,x
    sta.b sound_data_pointer
    lda.l sound_song_addresses+1,x
    sta.b sound_data_pointer+1
    lda.l sound_song_addresses+2,x
    sta.b sound_data_bank
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch
    iny
    bne .L22
    inc.b sound_data_bank
.L22:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch+1
    iny
    bne .L23
    inc.b sound_data_bank
.L23:
    ldx.b sound_length_scratch
    cpx.w #$0F00
    bcc .L24
    inc.b sound_effects_overwritten
.L24:
    rep #$20
    tya
    clc
    adc.b sound_length_scratch
    sep #$20
    bcc .L29
.L25:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    bne .L26
    inc.b sound_data_bank
.L26:
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    bne .L27
    inc.b sound_data_bank
.L27:
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    bne .L28
    inc.b sound_data_bank
.L28:
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bpl .L25
    bra .L30
.L29:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bpl .L29
.L30:
    lda.b #$E0
    sta.b sound_step_count
.L31:
    rep #$20
    lda.b sound_song_loading
    and.w #$00FF
    sta.b sound_index_scratch
    asl a
    clc
    adc.b sound_index_scratch
    asl a
    asl a
    sta.b sound_index_scratch
    asl a
    clc
    adc.b sound_index_scratch
    tay
    sep #$20
if !JP == 0
    lda.b #$71
else
    lda.b #$2B
endif
    sta.b sound_data_pointer
    lda.b #$18
    sta.b sound_data_pointer+1
    lda.b #$C7
    sta.b sound_data_bank
    lda.b #$F1
    sta.w APUIO3
    lda.b #$20
    sta.w APUIO2
    lda.b #$03
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$03
    cmp.w APUIO1
    beq .L32
    jsr.w SoundEndBlock
    bra .L31
.L32:
    ldx.w #$000C
.L33:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    bne .L33
    sep #$20
    lda.b #$E0
    ldx.w #$0400
    sta.w APUIO1
    sta.w APUIO0
.L34:
    cmp.w APUIO0
    beq .L35
    dex
    bne .L34
.L35:
    sta.b sound_song_loading
    jsr.w SoundForgetSamples
    jmp.w SoundRequestDone

; @routine C7:0655 SoundSendSample
; WHAT IT DOES: Sends one sample to the place its slot has.
; HOW: A table gives the address of each sample, which begins with its length. Length and end are noted; the
; end is the next slot's place. Three bytes go in each step. A sample that goes over the end of a bank is
; read on in the next one.
; WAITS: for the sound program after every step.
; Entry: the slot, with the sample's number in it. Exit: the sample is there.
    %at($C70655, $C70655)
SoundSendSample:
    php
.L1:
    rep #$20
    ldx.b sound_slot
    lda.b sound_slot_samples,x
    dec a
    sta.b sound_index_scratch
    asl a
    clc
    adc.b sound_index_scratch
    tax
    sep #$20
    lda.l sound_sample_addresses,x
    sta.b sound_data_pointer
    lda.l sound_sample_addresses+1,x
    sta.b sound_data_pointer+1
    lda.l sound_sample_addresses+2,x
    sta.b sound_data_bank
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    ldx.b sound_slot
    lda.b sound_slot_places,x
    sta.w APUIO2
    lda.b sound_slot_places+1,x
    sta.w APUIO3
    lda.b #$03
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b #$03
    cmp.w APUIO1
    beq .L2
    jsr.w SoundEndBlock
    bra .L1
.L2:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch
    sta.b sound_slot_lengths,x
    clc
    adc.b sound_slot_places,x
    sta.b sound_slot_places+2,x
    iny
    bne .L3
    inc.b sound_data_bank
.L3:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch+1
    sta.b sound_slot_lengths+1,x
    adc.b sound_slot_places+1,x
    sta.b sound_slot_places+3,x
    iny
    bne .L4
    inc.b sound_data_bank
.L4:
    ldx.b sound_length_scratch
    rep #$20
    tya
    clc
    adc.b sound_length_scratch
    sep #$20
    bcc .L9
.L5:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    bne .L6
    inc.b sound_data_bank
.L6:
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    bne .L7
    inc.b sound_data_bank
.L7:
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    bne .L8
    inc.b sound_data_bank
.L8:
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L5
    bra .L10
.L9:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L9
.L10:
    lda.b #$E0
    sta.b sound_step_count
    plp
    rts

; @routine C7:0755 SoundOtherSample
; WHAT IT DOES: Command $71: puts another sample in the place of the song's first one, while the song plays
; on.
; HOW: Only when a song's samples are there and the new one is not longer than the old. It is sent over the
; old one, then its entries in the directory, the tunings and the envelopes. The old end stays noted.
; WAITS: for the sound program all the way through.
; Entry: the request: the sample's number, from 1, in the second byte; the caller's Y, X and A. Exit:
; nothing.
    %at($C70755, $C70755)
SoundOtherSample:
    ldx.b sound_slot_samples
    beq .L1
    sep #$20
    lda.b sound_value_1
    bne .L2
.L1:
    jmp.w SoundRequestDone
.L2:
    rep #$20
    dec a
    and.w #$00FF
    sta.b sound_index_scratch
    asl a
    sta.b sound_value_2
    clc
    adc.b sound_index_scratch
    tax
    sep #$20
    lda.l sound_sample_addresses,x
    sta.b sound_data_pointer
    lda.l sound_sample_addresses+1,x
    sta.b sound_data_pointer+1
    lda.l sound_sample_addresses+2,x
    sta.b sound_data_bank
    ldy.b sound_data_pointer
    stz.b sound_data_pointer
    stz.b sound_data_pointer+1
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch
    iny
    bne .L3
    inc.b sound_data_bank
.L3:
    lda.b [sound_data_pointer],y
    sta.b sound_length_scratch+1
    iny
    bne .L4
    inc.b sound_data_bank
.L4:
    rep #$20
    ldx.b sound_first_sample_slot
    lda.b sound_length_scratch
    clc
    adc.b sound_slot_places,x
    dec a
    cmp.b sound_slot_places+2,x
    bcc .L5
    jmp.w SoundRequestDone
.L5:
    sep #$20
    lda.b #$FE
    jsr.w SoundStep
    sta.b sound_step_count
    ldx.b sound_first_sample_slot
    lda.b sound_slot_places,x
    sta.w APUIO2
    lda.b sound_slot_places+1,x
    sta.w APUIO3
    lda.b #$05
    sta.w APUIO1
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    rep #$20
    lda.b sound_length_scratch
    sta.b sound_slot_lengths,x
    ldx.b sound_length_scratch
    tya
    clc
    adc.b sound_length_scratch
    sep #$20
    bcc .L10
.L6:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    bne .L7
    inc.b sound_data_bank
.L7:
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    bne .L8
    inc.b sound_data_bank
.L8:
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    bne .L9
    inc.b sound_data_bank
.L9:
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L6
    bra .L11
.L10:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L10
.L11:
    lda.b #$1E
    sta.w APUIO3
    lda.b #$80
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b #$E0
    jsr.w SoundStep
    sta.b sound_step_count
    ldx.b sound_first_sample_slot
    rep #$20
    lda.b sound_slot_places,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    rep #$20
    lda.b sound_slot_places,x
    ldx.b sound_value_2
    clc
    adc.l sound_sample_loops,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    lda.b #$1F
    sta.w APUIO3
    lda.b #$40
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b #$E0
    jsr.w SoundStep
    sta.b sound_step_count
    rep #$20
    lda.l sound_sample_tunings,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    lda.b #$1F
    sta.w APUIO3
    lda.b #$C0
    sta.w APUIO2
    lda.b #$02
    sta.w APUIO1
    lda.b #$E0
    jsr.w SoundStep
    sta.b sound_step_count
    rep #$20
    lda.l sound_sample_envelopes,x
    sep #$20
    sta.w APUIO1
    xba
    sta.w APUIO2
    lda.b sound_step_count
    jsr.w SoundStep
    lda.b #$E0
    ldx.w #$0400
    sta.w APUIO1
    sta.w APUIO0
.L12:
    cmp.w APUIO0
    beq .L13
    dex
    bne .L12
.L13:
    cmp.w APUIO0
    beq .L13
    ldx.b sound_first_sample_slot
    lda.b sound_value_1
    sta.b sound_slot_samples,x
    jmp.w SoundRequestDone

; @routine C7:09DA SoundStep
; WHAT IT DOES: One step of sending data: gives the sound program the count and waits for it to be taken.
; HOW: The count goes into port 0 and comes back from there. The next one goes round after $7F.
; WAITS: for the sound program, without a limit.
; Entry: the count; the data is in the other ports. Exit: the next count.
    %at($C709DA, $C709DA)
SoundStep:
    php
    sep #$20
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    inc a
    and.b #$7F
    plp
    rts

; @routine C7:09EA SoundEndBlock
; WHAT IT DOES: Goes past a block that the sound program has not taken, so that it can be opened again.
; HOW: One step with the present count; the next count is the one that ends a block.
; WAITS: for the sound program, without a limit.
; Entry: the count. Exit: the count is $E0.
    %at($C709EA, $C709EA)
SoundEndBlock:
    php
    sep #$20
    lda.b sound_step_count
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    lda.b #$E0
    sta.b sound_step_count
    plp
    rts
