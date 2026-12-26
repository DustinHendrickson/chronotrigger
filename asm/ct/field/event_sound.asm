; Event commands for music and sound effects.

; @routine C0:3C11 EventPlayEffect
; WHAT IT DOES: Event command $E8: plays a sound effect.
; HOW: Hands the number to the sound bank, with the place between left and right set to the middle.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C03C11, $C03C11)
EventPlayEffect:
    iny
    tyx
    sty.b script_position_kept
    lda.l script_data,x
    sta.w sound_value_1
    lda.b #$80
    sta.w sound_value_2
    lda.b #$18
    sta.w sound_command
    jsl SoundDoorRequest
    ldx.b script_position_kept
    inx
    clc
    rts

; @routine C0:3C2F EventPlayMusic
; WHAT IT DOES: Event command $EA: starts a piece of music.
; HOW: Notes the number as that of the music playing, and hands it to the sound bank.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C03C2F, $C03C2F)
EventPlayMusic:
    iny
    tyx
    lda.l script_data,x
    sta.l song_playing
    sta.w sound_value_1
    lda.b #$10
    sta.w sound_command
    stx.b script_position_kept
    jsl SoundDoorRequest
    ldx.b script_position_kept
    inx
    clc
    rts

; @routine C0:3C4C EventMusicVolume
; WHAT IT DOES: Event command $EB: changes the volume of the music, over some time.
; HOW: The command's two bytes are the time and the volume to reach. Both pairs of effect voices are set
; to full volume at once after it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C03C4C, $C03C4C)
EventMusicVolume:
    iny
    tyx
    lda.l script_data,x
    sta.w sound_value_1
    inx
    lda.l script_data,x
    sta.w sound_value_2
    lda.b #$FF
    sta.w sound_value_3
    lda.b #$81
    sta.w sound_command
    stx.b script_position_kept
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
    ldx.b script_position_kept
    inx
    clc
    rts

; @routine C0:3C98 EventSoundCommand
; WHAT IT DOES: Event command $EC: sends any command to the sound bank.
; HOW: The command's three bytes are the sound command and its first two values.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C03C98, $C03C98)
EventSoundCommand:
    iny
    tyx
    lda.l script_data,x
    sta.w sound_command
    inx
    lda.l script_data,x
    sta.w sound_value_1
    inx
    lda.l script_data,x
    sta.w sound_value_2
    inx
    stx.b script_position_kept
    jsl SoundDoorRequest
    ldx.b script_position_kept
    clc
    rts

; @routine C0:3CBC EventWaitMusicFade
; WHAT IT DOES: Event command $ED: waits until the music's change of volume is over.
; HOW: The sound program says in the second port how many steps are left.
; WAITS: for the sound program, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, carry clear.
    %at($C03CBC, $C03CBC)
EventWaitMusicFade:
    tyx
    lda.w APUIO1
    bne .L1
    inx
.L1:
    clc
    rts

; @routine C0:3CC5 EventWaitMusic
; WHAT IT DOES: Event command $EE: waits until the music is over.
; HOW: The sound program says in the low four bits of the fourth port which voices the music still uses.
; WAITS: for the sound program, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, carry clear.
    %at($C03CC5, $C03CC5)
EventWaitMusic:
    tyx
    lda.w APUIO3
    and.b #$0F
    bne .L1
    inx
.L1:
    clc
    rts
