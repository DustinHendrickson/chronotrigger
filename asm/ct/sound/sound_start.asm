; At reset: the sound program and what goes with it, sent through the sound processor's boot program.

; @routine C7:0000 SoundDoorStart
; WHAT IT DOES: Door to the routine that starts the sound processor.
; HOW: A jump at a fixed place at the head of the bank.
; WAITS: for the sound processor, as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C70000, $C70000)
SoundDoorStart:
    jmp.w SoundStart

; @routine C7:0038 SoundStart
; WHAT IT DOES: Brings the sound processor up at reset: sends it the sound program, a set of effects and the
; samples that are always there, starts it, and sets up the record of what the sound processor holds.
; HOW: Writes $FF and $F0 to ports 0 and 1 until the boot program's $AA and $BB show: after a reset button
; the sound program is still running, and that pair sends it back to the boot program. Six blocks follow, by
; a table of their addresses and one of their targets: program to $0200, effects to $2F00, samples to $4700,
; their directory to $1E00, envelopes to $1F80, tunings to $1F00. Each has its length in front. Then the boot
; program is told to jump to $0200. The 256 bytes of the record are cleared from the top down, and the first
; free place for a song's samples is put after the fixed ones. The echo delay starts at 5, which puts the
; start of the echo buffer, the samples' limit, at $C900. No song is loaded.
; WAITS: for the sound processor after every byte, without a limit; then a short fixed pause.
; Entry: nothing. Exit: nothing; every register is as it was.
    %at($C70038, $C70038)
SoundStart:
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
    ldx.w #$BBAA
.L1:
    lda.b #$F0
    sta.w APUIO1
    lda.b #$FF
    sta.w APUIO0
    cpx.w APUIO0
    bne .L1
    ldx.w #$0000
    lda.l sound_boot_targets
    sta.w APUIO2
    lda.l sound_boot_targets+1
    sta.w APUIO3
    lda.b #$CC
    sta.w APUIO1
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    bne .L2
.L3:
    lda.b #$00
    xba
    lda.l sound_boot_blocks,x
    sta.b sound_data_pointer
    lda.l sound_boot_blocks+1,x
    sta.b sound_data_pointer+1
    lda.b #$C7
    sta.b sound_data_bank
    ldy.w #$0000
    lda.b [sound_data_pointer],y
    clc
    adc.b #$02
    sta.b sound_length_scratch
    iny
    lda.b [sound_data_pointer],y
    adc.b #$00
    sta.b sound_length_scratch+1
    iny
.L4:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    xba
    sta.w APUIO0
.L5:
    cmp.w APUIO0
    bne .L5
    inc a
    xba
    iny
    cpy.b sound_length_scratch
    bne .L4
    xba
    inc a
    inc a
    inc a
    bne .L6
    inc a
.L6:
    inx
    inx
    cpx.w #$000C
    beq .L8
    xba
    lda.l sound_boot_targets,x
    sta.w APUIO2
    lda.l sound_boot_targets+1,x
    sta.w APUIO3
    xba
    sta.w APUIO1
    sta.w APUIO0
.L7:
    cmp.w APUIO0
    bne .L7
    bra .L3
.L8:
    xba
    lda.b #$02
    sta.w APUIO3
    lda.b #$00
    sta.w APUIO2
    lda.b #$00
    sta.w APUIO1
    xba
    sta.w APUIO0
.L9:
    cmp.w APUIO0
    bne .L9
    xba
    sta.w APUIO0
    ldx.w #$0100
.L10:
    sta.w sound_command-1,x
    dex
    bne .L10
    rep #$20
    lda.l sound_fixed_samples
    clc
    adc.w #$4700
    sta.b sound_song_samples_start
    sta.b sound_slot_places
    sta.b sound_first_free
    ldx.w #$0800
.L11:
    dex
    bne .L11
    sep #$20
    lda.b #$00
    sta.b sound_unread_byte
    lda.b #$C7
    sta.b sound_home_bank
    lda.b #$05
    sta.b sound_echo_delay
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$F1
    sta.b sound_sample_limit
    stz.b sound_echo_delay_high
    lda.b #$E0
    sta.b sound_song_loading
    jmp.w SoundRequestDone
