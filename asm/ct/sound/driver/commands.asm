; commands.asm: the commands the S-CPU gives through the four ports, but for
; those that start songs and effects or send data.

org !AT_ClearPorts

; @routine SPC:07A8 ClearPorts
; WHAT IT DOES: Empties the ports the S-CPU writes, so that a command is taken once.
; HOW: Bit 4 of the control register clears ports 0 and 1; the timers stay on.
; WAITS: no.
; Entry: nothing. Exit: A, X and Y kept.
ClearPorts:
    mov !CONTROL,#$13
    mov !CONTROL,#$03
    ret

org !AT_QueueCommand

; @routine SPC:0892 QueueCommand
; WHAT IT DOES: Takes a command from the S-CPU while the driver is busy with a tick, to
; be run when it is done, so that the S-CPU does not have to wait.
; HOW: Port 0 not 0 is a command, read until two reads agree. The songs' commands ($10
; to $17) and a transfer ($FE) stay in the ports for PollCommand, since the S-CPU sends
; data after them. Any other is copied with its three parameters to the end of
; vCommandQueue, the ports are cleared and the command answered in port 0. The sixteenth
; place is used again and again once the queue is full.
; WAITS: no.
; Entry: nothing. Exit: X kept.
QueueCommand:
    mov.b a,!PORT0
    beq .done
    cmp.b a,!PORT0
    bne QueueCommand
    cmp a,#$FE
    beq .done
    cmp a,#$10
    bcc .queue
    cmp a,#$18
    bcc .done
.queue:
    push x
    mov.b x,!zQueueEnd
    mov.w !vCommandQueue+x,a
    mov y,a
    mov.b a,!PORT1
    mov.w !vCommandQueue+1+x,a
    mov.b a,!PORT2
    mov.w !vCommandQueue+2+x,a
    mov.b a,!PORT3
    mov.w !vCommandQueue+3+x,a
    mov a,x
    clrc
    adc a,#$04
    cmp a,#$40
    bcs .full
    mov.b !zQueueEnd,a
.full:
    pop x
    call ClearPorts
    mov.b !PORT0,y
.done:
    ret

; @routine SPC:08CD RunQueuedCommands
; WHAT IT DOES: Runs the commands QueueCommand has kept, in their order.
; HOW: Each goes to zCommand on, where RunCommand expects it, up to the first 0; then
; the queue is emptied. A song command, which would go to MainLoop from here, is never
; in it.
; WAITS: as long as the commands do.
; Entry: nothing. Exit: nothing kept.
RunQueuedCommands:
    mov x,#$00
.next_command:
    mov.w a,!vCommandQueue+x
    beq .clear
    mov.b !zCommand,a
    mov.w a,!vCommandQueue+1+x
    mov.b !zParam1,a
    mov.w a,!vCommandQueue+2+x
    mov.b !zParam2,a
    mov.w a,!vCommandQueue+3+x
    mov.b !zParam2+1,a
    push x
    call RunCommand
    pop a
    clrc
    adc a,#$04
    mov x,a
    cmp x,#$40
    bne .next_command
.clear:
    mov a,x
    beq .empty
    mov a,#$00
.clear_next:
    mov.w !vCommandQueue-4+x,a
    dec x
    dec x
    dec x
    dec x
    bne .clear_next
.empty:
    mov.b !zQueueEnd,a
    ret

org !AT_PollCommand

; @routine SPC:0B96 PollCommand
; WHAT IT DOES: Looks for a command from the S-CPU and carries it out.
; HOW: Port 0 not 0 is a command, read until two reads agree; all four ports are kept in
; zCommand on and the ports cleared. Falls into RunCommand.
; WAITS: as long as the command does.
; Entry: nothing. Exit: true when the command goes to MainLoop, having started a song,
; instead of returning.
PollCommand:
    mov.b x,!PORT0
    bne .compare
    ret
.read_again:
    mov.b x,!PORT0
.compare:
    cmp.b x,!PORT0
    bne .read_again
    movw ya,!PORT2
    movw !zParam2,ya
    movw ya,!PORT0
    movw !zCommand,ya
    call ClearPorts

; @routine SPC:0BAC RunCommand
; WHAT IT DOES: Runs the command in zCommand.
; HOW: $80 up is answered in port 0 and goes to RunControlCommand. $10 to $1F go through
; SongCommands by RET, with the routine SongChecks names, if any, pushed on top so that
; it runs first: AnswerSong for the songs. Those answer for themselves; the numbers
; among them without a meaning are never answered. The rest is answered and does
; nothing.
; WAITS: as long as the command does.
; Entry: zCommand on, the command and its three parameters. Exit: true when the command
; goes to MainLoop, having started a song, instead of returning.
RunCommand:
    mov.b x,!zCommand
    mov a,x
    bpl .below_80
    mov.b !PORT0,x
    jmp RunControlCommand
.below_80:
    cmp x,#$10
    bcc .answer_only
    cmp x,#$20
    bcs .answer_only
    and a,#$0F
    asl a
    mov y,a
    mov.w a,SongCommands+1+y
    push a
    mov.w a,SongCommands+y
    push a
    mov.w a,SongChecks+1+y
    beq .go
    push a
    mov.w a,SongChecks+y
    push a
    ; to what runs first or to the song's own routine
.go:
    ret
.answer_only:
    mov.b !PORT0,x
    ret

org !AT_RunControlCommand

; @routine SPC:0DFB RunControlCommand
; WHAT IT DOES: Runs a command from $80 up: volumes, tempo, pitch, pause, stop, echo,
; transfers.
; HOW: $80 to $8F and $F0 to $FF share ControlCommands, entered by RET; $90 to $EF do
; nothing.
; WAITS: as long as the command does.
; Entry: X the command. Exit: nothing kept.
RunControlCommand:
    cmp x,#$F0
    bcs .known
    cmp x,#$90
    bcs .done
.known:
    mov a,x
    and a,#$1F
    asl a
    mov y,a
    mov.w a,ControlCommands+1+y
    push a
    mov.w a,ControlCommands+y
    push a
    ; to the command's routine or back
.done:
    ret

org !AT_SetLoudness

; @routine SPC:0EE6 SetLoudness
; WHAT IT DOES: Command $8E: makes everything about twice as loud, or as loud as usual
; again.
; HOW: The DSP's main volume goes to $7F instead of $40, and MainLoop doubles the
; echo's.
; WAITS: no.
; Entry: zParam1 0 for usual, else loud. Exit: nothing kept.
SetLoudness:
    mov a,#$FF
    clrc
    adc.b a,!zParam1
    mov1 !zSoundFlags.3,c
    bcs .loud
    mov a,#$40
    bra .write
.loud:
    mov a,#$7F
.write:
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#$1C
    jmp WriteDsp

; @routine SPC:0F00 SetMono
; WHAT IT DOES: Command $F3: chooses mono or stereo sound, the player's setting.
; HOW: A bit that WriteVoice looks at; every volume is worked out again.
; WAITS: no.
; Entry: zParam1 0 for stereo, else mono. Exit: nothing kept.
SetMono:
    mov.b a,!zParam1
    bne .mono
    clr1 !zSoundFlags.0
    bra .done
.mono:
    set1 !zSoundFlags.0
.done:
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0F0E StopSounds
; WHAT IT DOES: Command $F0: stops everything.
; HOW: StopMusic, StopUpperEffects, StopLowerEffects.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StopSounds:
    call StopMusic
    call StopUpperEffects
    jmp StopLowerEffects

; @routine SPC:0F17 StopMusic
; WHAT IT DOES: Command $F1: stops the music. Also the end of a fade to silence.
; HOW: The voices no effect has are keyed off and lose echo, pitch modulation and noise.
; No song plays or is kept aside from here on.
; WAITS: no.
; Entry: nothing. Exit: X kept.
StopMusic:
    mov.b a,!zEffectVoices
    eor a,#$FF
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    mov a,#$00
    mov.b !zMusicVoices,a
    mov.b !zMusicEcho,a
    mov.b !zMusicPitchMod,a
    mov.b !zMusicNoise,a
    dec a
    mov.b !zSongNow,a
    mov.b !zSavedSong,a
    mov.b !zSong,a
    ret

; @routine SPC:0F3C StopEffects
; WHAT IT DOES: Command $F2: stops the effect on one of the two pairs of voices.
; HOW: Bit 0 of the parameter says which: 1 goes to StopLowerEffects, 0 falls into
; StopUpperEffects.
; WAITS: no.
; Entry: zParam1. Exit: nothing kept.
StopEffects:
    bbs !zParam1.0,StopLowerEffects

; @routine SPC:0F3F StopUpperEffects
; WHAT IT DOES: Stops the effect on voices 6 and 7.
; HOW: The voices are keyed off, and their tracks go on at StoppedTrack, whose only byte
; ends them two ticks later: EndTrack then gives the voices back to the music.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StopUpperEffects:
    mov.b a,!zEffectVoices
    and a,#$C0
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEffectStarted,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    mov.b !zTemp2,a
    mov x,#$1E
    mov !zVoiceBit,#$80
.next_track:
    asl.b !zTemp2
    bcc .not_playing
    mov a,#StoppedTrack&255
    mov.b !zTrackPos+x,a
    mov a,#StoppedTrack>>8
    mov.b !zTrackPos+1+x,a
    mov a,#$02
    mov.b !zTrackWait+x,a
.not_playing:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbc !zVoiceBit.5,.next_track
    ret

; @routine SPC:0F71 StopLowerEffects
; WHAT IT DOES: Stops the effect on voices 4 and 5.
; HOW: As StopUpperEffects.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StopLowerEffects:
    mov.b a,!zEffectVoices
    and a,#$30
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEffectStarted,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    asl a
    asl a
    mov.b !zTemp2,a
    mov x,#$1A
    mov !zVoiceBit,#$20
.next_track:
    asl.b !zTemp2
    bcc .not_playing
    mov a,#StoppedTrack&255
    mov.b !zTrackPos+x,a
    mov a,#StoppedTrack>>8
    mov.b !zTrackPos+1+x,a
    mov a,#$02
    mov.b !zTrackWait+x,a
.not_playing:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.next_track
    ret

; @routine SPC:0FA5 SetMutedVoices
; WHAT IT DOES: Command $F4: silences the music voices of a mask, and only those, while
; they play on.
; HOW: WriteVoice writes 0 for them; every volume is worked out again.
; WAITS: no.
; Entry: zParam1 the voices. Exit: nothing kept.
SetMutedVoices:
    mov !zMutedVoices,!zParam1
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:0FAC UnmuteVoices
; WHAT IT DOES: Command $F8: lets silenced music voices be heard again.
; HOW: They leave zMutedVoices and are marked.
; WAITS: no.
; Entry: zParam1 the voices. Exit: nothing kept.
UnmuteVoices:
    mov.b a,!zParam1
    tclr !zMutedVoices,a
    tset !zVolumeChanged,a
    ret

; @routine SPC:0FB5 MuteVoices
; WHAT IT DOES: Command $F9: silences more music voices.
; HOW: They go into zMutedVoices and are marked.
; WAITS: no.
; Entry: zParam1 the voices. Exit: nothing kept.
MuteVoices:
    mov.b a,!zParam1
    tset !zMutedVoices,a
    tset !zVolumeChanged,a
    ret

; @routine SPC:0FBE PauseSounds
; WHAT IT DOES: Command $F5: holds all sound where it is, or lets it go on.
; HOW: To pause, every voice's envelope is switched off, so that it stands still, its
; volumes go to 0 in the DSP and in zVoiceLevels, and a bit makes MainLoop do nothing on
; a tick but write the DSP and answer. To go on, the envelopes are switched on, the bit
; is cleared and all volumes are worked out again.
; WAITS: no.
; Entry: zParam1 0 to go on, else pause. Exit: nothing kept.
PauseSounds:
    mov.b a,!zParam1
    beq .go_on
    mov y,#!DSP_ENVELOPE
.next_envelope:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$7F
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope
    mov x,#$00
    mov y,#!DSP_VOLUME_LEFT
.next_volume:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    inc y
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$0F
    mov y,a
    bpl .next_volume
    set1 !zSoundFlags.4
    mov a,#$00
    mov.b !zVolumeChanged,a
    mov.b !zKeyOn,a
    mov y,#$10
.clear_level:
    mov.w !zVoiceLevels-1+y,a
    dbnz y,.clear_level
    ret
.go_on:
    mov y,#!DSP_ENVELOPE
.next_envelope_on:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    or a,#$80
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope_on
    clr1 !zSoundFlags.4
    mov !zVolumeChanged,#$FF
    ret

org !AT_SetFastForward

; @routine SPC:129D SetFastForward
; WHAT IT DOES: Command $F6: runs music and effects as fast as they will go, or at their
; own speed again.
; HOW: Timer 0 is set to its shortest period, and TickTracks makes every timer tick a
; tick of both.
; WAITS: no.
; Entry: zParam1 0 for normal, else fast. Exit: nothing kept.
SetFastForward:
    mov.b a,!zParam1
    clrc
    adc a,#$FF
    mov1 !zModeFlags.5,c
    bcs .fast
    mov a,#$2A
    bra .set_timer
.fast:
    mov a,#$01
.set_timer:
    mov !CONTROL,#$02
    mov.b !TIMER0,a
    mov !CONTROL,#$03
    ret

; @routine SPC:12B6 SetSongLevel
; WHAT IT DOES: Command $88: tells the song how far things have come in the game, for
; music that follows what happens.
; HOW: The song's conditional jumps (sequence command $FA) are taken up to this level.
; WAITS: no.
; Entry: zParam1 the level, 0 to 15. Exit: nothing kept.
SetSongLevel:
    mov.b a,!zParam1
    and a,#$0F
    mov.b !zSongLevel,a
    ret

; @routine SPC:12BD SetDriverMode
; WHAT IT DOES: Command $FF: switches the level report, or gives the sound processor
; back to the console.
; HOW: The first parameter is 1 for the level report, on when the second is not 0; $F0
; switches the DSP to reset, muted, with echo writes off, and jumps to the boot program.
; The transfers come here with $F0 when the S-CPU was reset.
; WAITS: no.
; Entry: zParam1, zParam2. Exit: nothing kept; never after $F0.
SetDriverMode:
    mov.b a,!zParam1
    cmp a,#$01
    bne .not_report
    mov.b a,!zParam2
    clrc
    adc a,#$FF
    mov1 !zModeFlags.7,c
.done:
    ret
.not_report:
    cmp a,#$F0
    bne .done
    mov a,#$E0
    mov y,#!DSP_FLAGS
    call WriteDsp
    mov !CONTROL,#$80
    jmp !BOOT_ROM

; @routine SPC:12DD NoCommand
; WHAT IT DOES: What a command number without a meaning does: nothing.
; HOW: A RET. The sequence commands that end a slur and a roll come here too:
; FindNextNote has done their work.
; WAITS: no.
; Entry: nothing. Exit: everything kept.
NoCommand:
    ret
