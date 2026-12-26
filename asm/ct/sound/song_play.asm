; Playing a song: what of its samples is there already, and the room for the others.

; @routine C7:01A1 SoundPlaySong
; WHAT IT DOES: Commands $10, $11, $14 and $15: plays a song.
; HOW: Tells the sound program first; when that song is playing already, it is all done with that. Of the
; samples that were sent for the song before, those the new one needs too stay, the others are dropped, and
; the ones that stay are moved together. Then the missing samples are sent, and the song itself. With nothing
; missing the samples are left as they lie.
; WAITS: for the sound program all the way through.
; Entry: the request: song in the second byte; the caller's Y, X and A. A song past the last does nothing.
; Exit: nothing.
    %at($C701A1, $C701A1)
SoundPlaySong:
    sep #$20
    lda.b sound_value_1
    cmp.l sound_song_count
    bcs SoundRequestDone
    jsr.w SoundSongKeepsOther
    jsr.w SoundAnnounceSong
    lda.b sound_value_1
    sta.b sound_song_loading
    rep #$20
    ldx.w #$0020
.L1:
    stz.w sound_needed_samples-2,x
    stz.w sound_needed_samples+30,x
    dex
    dex
    bne .L1
    ldy.w #$0020
.L2:
    lda.w sound_missing_place,y
    bne .L3
    dey
    dey
    bne .L2
.L3:
    sty.b sound_length_scratch
    lda.w #$1F00
    sta.b sound_data_pointer
    lda.w #$1F20
    sta.b sound_data_bank
    lda.b sound_song_low_byte
    and.w #$FF00
    lsr a
    lsr a
    lsr a
    tax
    adc.w #$0020
    sta.b sound_song_list_end
.L4:
    lda.l sound_song_samples,x
    beq .L8
    sta.b (sound_data_pointer)
    inc.b sound_data_pointer
    inc.b sound_data_pointer
    ldy.b sound_length_scratch
    beq .L6
.L5:
    cmp.w sound_missing_place,y
    beq .L7
    dey
    dey
    bne .L5
.L6:
    sta.b (sound_data_bank)
    inc.b sound_data_bank
    inc.b sound_data_bank
.L7:
    inx
    inx
    cpx.b sound_song_list_end
    bne .L4
.L8:
    lda.w sound_missing_samples
    bne .L9
    jmp.w SoundSendSong
.L9:
    rep #$20
    ldx.w #$0000
.L10:
    lda.b sound_slot_samples,x
    beq .L13
    ldy.w #$0000
.L11:
    cmp.w sound_needed_samples,y
    beq .L12
    iny
    iny
    cpy.w #$0020
    bne .L11
    stz.b sound_slot_samples,x
.L12:
    inx
    inx
    cpx.w #$0020
    bne .L10
.L13:
    ldx.w #$0000
.L14:
    lda.b sound_slot_samples,x
    beq .L15
    inx
    inx
    cpx.w #$0020
    bne .L14
.L15:
    stx.b sound_length_scratch
    ldx.w #$0020
.L16:
    lda.b sound_missing_place,x
    bne .L17
    dex
    dex
    bne .L16
.L17:
    cpx.b sound_length_scratch
    bne .L18
    jmp.w SoundSendSamples
.L18:
    sep #$20
    lda.b #$07
    sta.w APUIO1
    ldy.w #$0000
    sty.b sound_length_scratch
.L19:
    rep #$20
    lda.w sound_slot_samples,y
    bne .L24
    tyx
    bra .L21
.L20:
    lda.b sound_slot_samples,x
    bne .L22
.L21:
    inx
    inx
    cpx.w #$0020
    bne .L20
    brl .L27
.L22:
    lda.b sound_slot_places,x
    sep #$20
    sta.w APUIO2
    xba
    sta.w APUIO3
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b sound_length_scratch
    bne .L23
    inc.b sound_length_scratch
    lda.b #$07
    cmp.w APUIO1
    bne .L25
.L23:
    rep #$20
    lda.b sound_slot_samples,x
    sta.w sound_slot_samples,y
    stz.b sound_slot_samples,x
    lda.w sound_slot_places,y
    sep #$20
    sta.w APUIO2
    xba
    sta.w APUIO3
    xba
    rep #$20
    clc
    adc.b sound_slot_lengths,x
    sta.w sound_slot_places+2,y
    sep #$20
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    rep #$20
    lda.b sound_slot_lengths,x
    sta.w sound_slot_lengths,y
    sep #$20
    sta.w APUIO2
    xba
    sta.w APUIO3
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
.L24:
    iny
    iny
    cpy.w #$0020
    bne .L19
    bra .L27
.L25:
    sep #$20
    lda.b #$00
    sta.w APUIO2
    sta.w APUIO3
    lda.b sound_step_count
    jsr.w SoundStep
    rep #$20
    ldy.w #$0020
    lda.b sound_song_loading
    inc a
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
if !JP == 0
.L26:
    lda.l sound_song_addresses+247,x
else
.L26:
    lda.l sound_song_addresses+241,x
endif
    sta.w sound_needed_samples-2,y
    sta.w sound_needed_samples+30,y
    lda.w #$0000
    sta.w sound_missing_place,y
    sta.w sound_slot_samples+30,y
    sta.w sound_slot_places,y
    dex
    dex
    dey
    dey
    bne .L26
.L27:
    sep #$20
    lda.b #$E0
    sta.b sound_step_count

; @routine C7:0A39 SoundAnnounceSong
; WHAT IT DOES: Tells the sound program which song comes, and whether it has to be loaded at all.
; HOW: A table gives each song's volume and echo delay; another delay than the present one changes the
; samples' limit first. The request is sent until an answer comes. When port 1 answers with $FF the song is
; playing already: the sound program is told to go on without data, and the request ends here.
; WAITS: until the sound program has answered; with the song playing already also until it has gone on.
; Entry: the request; the caller's Y, X and A. Exit: true when the request has ended, so that the caller must
; go no further; the count for the first block is ready.
    %at($C70A39, $C70A39)
SoundAnnounceSong:
    php
    rep #$20
    lda.b sound_value_1
    and.w #$007F
    asl a
    tax
    sep #$20
    lda.l sound_song_settings+1,x
    sta.b sound_value_2
    lda.l sound_song_settings,x
    and.b #$0F
    sta.b sound_value_3
    cmp.b sound_echo_delay
    beq .L1
    jsr.w SoundEchoDelay
.L1:
    lda.b sound_value_3
    sta.w APUIO3
    lda.b sound_value_2
    sta.w APUIO2
    lda.b sound_value_1
    sta.w APUIO1
    lda.b sound_command
    sta.w APUIO0
    ldx.w #$0400
.L2:
    cmp.w APUIO0
    beq .L3
    dex
    bne .L2
    bra .L1
.L3:
    inc a
    and.b #$7F
    sta.b sound_step_count
    lda.w APUIO1
    bpl .L5
    lda.b sound_step_count
    sta.w APUIO0
    dec a
.L4:
    cmp.w APUIO0
    beq .L4
    pla
    pla
    pla
    jmp.w SoundRequestDone
.L5:
    plp
    rts
