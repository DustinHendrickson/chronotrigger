; The game's requests to the sound program: four bytes in work RAM, and who looks after which.

; @routine C7:0004 SoundDoorRequest
; WHAT IT DOES: Door for all of the game's sound: carries out the request at $7E:1E00.
; HOW: A jump at a fixed place at the head of the bank.
; WAITS: for the sound program, as the request needs.
; Entry: the request, four bytes. Exit: nothing.
    %at($C70004, $C70004)
SoundDoorRequest:
    jmp.w SoundRequest

; @routine C7:0140 SoundRequest
; WHAT IT DOES: Carries out the sound request at $7E:1E00, with every register kept for the caller.
; HOW: Saves the registers, turns to its own direct page at $1E00 and data bank 0, and goes on into the
; choice. The registers are pulled again where every path ends.
; WAITS: for the sound program, as the request needs.
; Entry: the request, four bytes. Exit: nothing.
    %at($C70140, $C70140)
SoundRequest:
    phb
    phd
    php
    rep #$20
    rep #$10
    pha
    phx
    phy
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$1E00
    phx
    pld

; @routine C7:0155 SoundTakeRequest
; WHAT IT DOES: Looks at the command of a sound request and hands it to the routine for its kind.
; HOW: Nothing is done while a song is being loaded. $10 to $17 go through a table: $10, $11, $14 and $15
; play a song, the others do nothing. $18 to $2F (effects) and $80 up (settings) are sent as they are. $30 to
; $3F are short for a song at full volume. $70 loads another set of effects and $71 another sample into the
; song that plays. All others do nothing.
; WAITS: for the sound program, as the request needs.
; Entry: the request; the caller's Y, X and A, saved before. Exit: nothing.
    %at($C70155, $C70155)
SoundTakeRequest:
    sep #$20
    lda.b sound_song_loading
    bpl SoundRequestDone
    lda.b sound_command
    beq SoundRequestDone
    bmi .L2
    cmp.b #$10
    bcc SoundRequestDone
    cmp.b #$18
    bcs .L1
    and.b #$0F
    asl a
    xba
    lda.b #$00
    pha
    xba
    pha
    plx
    jmp.w (SoundSongRequestTable,x)
.L1:
    cmp.b #$30
    bcs .L3
.L2:
    jmp.w SoundSendCommand
.L3:
    cmp.b #$40
    bcs .L4
    jmp.w SoundSongByNumber
.L4:
    cmp.b #$70
    bne .L5
    jmp.w SoundChangeEffects
.L5:
    cmp.b #$71
    bne SoundRequestDone
    jmp.w SoundOtherSample

; @routine C7:0192 SoundRequestDone
; WHAT IT DOES: The end of every sound request: marks it as done and gives the caller its registers back.
; HOW: Clears the command, so that the same request is not carried out twice, and pulls what was pushed at
; the start.
; WAITS: no.
; Entry: the caller's Y, X and A. Exit: nothing; every register is as the caller had it.
    %at($C70192, $C70192)
SoundRequestDone:
    sep #$20
    stz.b sound_command
    rep #$20
    rep #$10
    ply
    plx
    pla
    plp
    pld
    plb
    rtl

; @routine C7:061C SoundSendCommand
; WHAT IT DOES: Sends a command that needs no data with it: an effect, a fade, a setting.
; HOW: Parameters go into ports 3, 2 and 1, then the command into port 0. When no answer has come after 1024
; looks all is sent again, unless the command has become 0 meanwhile. After $FC, another echo delay, the
; limit of the samples is worked out again and samples the longer echo buffer has overwritten are forgotten.
; WAITS: until the sound program has answered.
; Entry: the request; the caller's Y, X and A. Exit: nothing.
    %at($C7061C, $C7061C)
SoundSendCommand:
    sep #$20
    lda.b sound_value_3
    sta.w APUIO3
    lda.b sound_value_2
    sta.w APUIO2
    lda.b sound_value_1
    sta.w APUIO1
    lda.b sound_command
    ldx.w #$0400
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    beq .L2
    dex
    bne .L1
    lda.b sound_command
    beq .L3
    bra SoundSendCommand
.L2:
    cmp.b #$FC
    bne .L3
    lda.b sound_value_1
    and.b #$0F
    cmp.b sound_echo_delay
    beq .L3
    jsr.w SoundEchoDelay
.L3:
    jmp.w SoundRequestDone

; @routine C7:071D SoundSongByNumber
; WHAT IT DOES: Commands $30 to $3F: turns the short form into the full request for one of the first sixteen
; songs.
; HOW: A table gives the four bytes of the request; then the choice begins anew with them.
; WAITS: for the sound program, as playing a song does.
; Entry: the command; the caller's Y, X and A. Exit: nothing.
    %at($C7071D, $C7071D)
SoundSongByNumber:
    rep #$20
    and.w #$000F
    asl a
    asl a
    tax
    lda.l sound_short_songs+2,x
    sta.b sound_value_2
    lda.l sound_short_songs,x
    sta.b sound_command
    jmp.w SoundTakeRequest

; @routine C7:0734 SoundSongKeepsOther
; WHAT IT DOES: Sees to it that songs of a list keep the song before them aside: $10 becomes $14, $11 becomes
; $15.
; HOW: Looks the song up in a list that ends with a byte from $80 up. In this game the list is empty.
; Commands from $14 up have the bit already.
; WAITS: no.
; Entry: the request. Exit: the command may have bit 2.
    %at($C70734, $C70734)
SoundSongKeepsOther:
    php
    sep #$20
    lda.b sound_command
    cmp.b #$14
    bcs .L2
    ldx.w #$0000
.L1:
    lda.l sound_songs_keeping_other,x
    bmi .L3
    cmp.b sound_value_1
    beq .L2
    inx
    bra .L1
.L2:
    lda.b #$04
    ora.b sound_command
    sta.b sound_command
.L3:
    plp
    rts

; @routine C7:09FD SoundEchoDelay
; WHAT IT DOES: Notes another echo delay and what it leaves for the samples.
; HOW: The echo buffer ends at $F100 and takes 2 KB for each step of the delay; where it begins is the
; samples' limit. Samples beyond it are then forgotten.
; WAITS: no.
; Entry: the delay, 0 to 15. Exit: nothing.
    %at($C709FD, $C709FD)
SoundEchoDelay:
    php
    sep #$20
    sta.b sound_echo_delay
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$F1
    sta.b sound_sample_limit
    jsr.w SoundForgetSamples
    plp
    rts

; @routine C7:0A12 SoundForgetSamples
; WHAT IT DOES: Forgets the samples that the echo buffer has overwritten.
; HOW: Looks for the first sample whose end lies at or beyond the limit; this one and all behind it lose
; number, length and place, so that they are sent again when a song needs them.
; WAITS: no.
; Entry: the limit. Exit: the record is right again.
    %at($C70A12, $C70A12)
SoundForgetSamples:
    php
    sep #$20
    ldx.w #$0000
.L1:
    lda.b sound_slot_places+3,x
    beq .L4
    cmp.b sound_sample_limit
    bcs .L2
    inx
    inx
    cpx.w #$0020
    bne .L1
    bra .L4
.L2:
    lda.b #$00
.L3:
    sta.b sound_slot_samples,x
    sta.b sound_slot_lengths,x
    sta.b sound_slot_places+2,x
    inx
    cpx.w #$0020
    bne .L3
.L4:
    plp
    rts

; The jump table of SoundTakeRequest.
    %at($C70AD9, $C70AD9)
SoundSongRequestTable:
    dw lo16(SoundPlaySong)
    dw lo16(SoundPlaySong)
    dw lo16(SoundRequestDone)
    dw lo16(SoundRequestDone)
    dw lo16(SoundPlaySong)
    dw lo16(SoundPlaySong)
    dw lo16(SoundRequestDone)
    dw lo16(SoundRequestDone)
