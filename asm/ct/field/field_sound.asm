; What the map itself asks of the sound program: a place's music, doors and chests, and the change of
; music around a battle.

; @routine C0:1B53 FieldStartMusic
; WHAT IT DOES: Starts the music of the place that is being entered.
; HOW: The place's record names the song; a number with the top bit set leaves the music as it is. The
; music's volume is set to full first. If the flag for keeping the music is set, the song that was
; playing is asked for again.
; WAITS: only as the sound commands do.
; Entry: the record's offset, in work RAM. Exit: nothing.
    %at($C01B53, $C01B53)
FieldStartMusic:
    lda.l battle_song_off
    beq .L1
    lda.l song_playing
    bra .L2
.L1:
    lda.b #$00
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    ldx.b place_record_offset
    lda.l place_records,x
    bmi .L3
    sta.l song_playing
.L2:
    sta.w sound_value_1
    lda.b #$10
    sta.w sound_command
    jsl SoundDoorRequest
.L3:
    rts

; @routine C0:1B90 FieldPlayDoorSound
; WHAT IT DOES: Plays the sound of an opening door.
; HOW: The number of the sound is in work RAM, so a place can have its own.
; WAITS: only as the sound commands do.
; Entry: nothing. Exit: nothing.
    %at($C01B90, $C01B90)
FieldPlayDoorSound:
    lda.b door_sound

; @routine C0:1B92 FieldPlaySoundAtLeader
; WHAT IT DOES: Plays a sound that comes from where the party's leader stands on the screen.
; HOW: The leader's pixel column, its low byte, is the place between left and right.
; WAITS: only as the sound commands do.
; Entry: a: the sound's number. Exit: nothing.
    %at($C01B92, $C01B92)
FieldPlaySoundAtLeader:
    sta.w sound_value_1
    ldy.b leader_object
    lda.w object_screen_x,y
    sta.w sound_value_2
    lda.b #$19
    sta.w sound_command
    jsl SoundDoorRequest
    rts

; @routine C0:1BA7 FieldPlayChestSound
; WHAT IT DOES: Plays the sound of an opening treasure chest.
; HOW: The number of the sound is in work RAM, so a place can have its own.
; WAITS: only as the sound commands do.
; Entry: nothing. Exit: nothing.
    %at($C01BA7, $C01BA7)
FieldPlayChestSound:
    lda.b chest_sound
    bra FieldPlaySoundAtLeader

; @routine C0:1BAB FieldStartBattleMusic
; WHAT IT DOES: Changes from the place's music to the battle's.
; HOW: Usually the battle song is played with a command of its own, which lets the place's song be taken
; up again later. A battle whose flags keep the music only signals the song that a battle has begun.
; WAITS: only as the sound commands do.
; Entry: nothing. Exit: nothing.
    %at($C01BAB, $C01BAB)
FieldStartBattleMusic:
    phb
    phd
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    pha
    plb
    lda.l battle_options
    bit.b #$40
    bne .L1
    lda.b #$FF
    sta.w song_change_mark
    lda.b battle_song
    sta.w sound_value_1
    lda.b #$14
    sta.w sound_command
    jsl SoundDoorRequest
    pld
    plb
    rtl
.L1:
    lda.b #$01
    sta.w sound_value_1
    lda.b #$70
    sta.w sound_command
    jsl SoundDoorRequest
    pld
    plb
    rtl

; @routine C0:1BE6 FieldBringMusicBack
; WHAT IT DOES: Changes the music after a battle: back to the place's song, or to the song of defeat.
; HOW: The music is silenced at once, the other song is started, and the volume rises again. The place's
; song is taken up where it was left. After a lost battle that is not allowed, song $26 is played instead
; and rises more slowly. When the battle kept the music, the song is only told that the battle is over.
; The original takes the data bank and the direct page back from the stack in the wrong order, so both
; come back wrong; its caller has put away its own.
; WAITS: only as the sound commands do.
; Entry: nothing. Exit: nothing.
    %at($C01BE6, $C01BE6)
FieldBringMusicBack:
    phb
    phd
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    pha
    plb
    lda.l battle_result
    beq .L2
    dec a
    beq .L1
    dec a
    bra .L2
.L1:
    lda.l battle_options
    bit.b #$20
    bne .L2
    brl .L4
.L2:
    lda.l battle_options
    bit.b #$40
    bne .L3
    lda.b #$00
    sta.w song_change_mark
    lda.b #$00
    sta.w sound_value_1
    lda.b #$00
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    lda.l song_playing
    sta.w sound_value_1
    lda.b #$11
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$40
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$00
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$82
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$00
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$83
    sta.w sound_command
    jsl SoundDoorRequest
    plb
    pld
    rtl
.L3:
    lda.b #$00
    sta.w sound_value_1
    lda.b #$70
    sta.w sound_command
    jsl SoundDoorRequest
    plb
    pld
    rtl
.L4:
    lda.b #$00
    sta.w song_change_mark
    lda.b #$00
    sta.w sound_value_1
    lda.b #$00
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$26
    sta.w sound_value_1
    lda.b #$14
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$80
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$00
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$82
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$00
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$83
    sta.w sound_command
    jsl SoundDoorRequest
    plb
    pld
    rtl
