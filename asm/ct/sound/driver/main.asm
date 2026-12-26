; main.asm: the driver's start, its endless loop, and the clocks that turn
; timer ticks into music and effect ticks.

org !AT_DriverStart

; @routine SPC:0200 DriverStart
; WHAT IT DOES: Starts the sound driver once the S-CPU has uploaded it: clears its
; memory, silences the DSP, sets up its own pulse wave instrument, starts the timers,
; and goes to work.
; HOW: Zero page $00 to $EF to 0, and no song playing, started or kept ($FF). Echo
; volumes 0, no command waiting, the sample directory to its page, every voice's gain to
; a fixed $A0 (the envelopes do the work). Timer 0 runs at 5.25 ms, timer 1 at 16 ms for
; the echo delay. The echo buffer is set to delay 5, the three volumes to full without a
; fade, and instrument 16 becomes PulseWave: directory entry, envelope and tuning. The
; main volume goes up to $40 last. Falls into MainLoop.
; WAITS: for the echo buffer to turn over (SetEchoDelay).
; Entry: from the console's boot program after the upload. Exit: never.
DriverStart:
    clrp
    di
    mov x,#$FF
    mov sp,x
    mov a,#$00
    mov x,a
.clear_page:
    mov (x+),a
    cmp x,#$F0
    bne .clear_page
    dec.b !zSongNow
    decw !zSavedSong
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    mov x,#$40
.clear_queue:
    mov.w !vCommandQueue-4+x,a
    dec x
    dec x
    dec x
    dec x
    bne .clear_queue
    mov a,#!SampleDirectory>>8
    mov y,#!DSP_DIRECTORY
    call WriteDsp
    mov y,#!DSP_GAIN
    mov x,#$A0
    ; every voice's envelope is an ADSR; its gain is fixed
.next_gain:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_gain
    mov !CONTROL,#$30
    mov !TIMER0,#$2A
    mov !TIMER1,#$80
    mov !CONTROL,#$03
    mov !zParam1,#$05
    call SetEchoDelay
    dec.b !zKeyOff
    mov !zFadeDivider,#$07
    mov x,#$06
    ; the three volumes the S-CPU sets
.full_volume:
    mov a,#$FF
    mov.w !vLayerVolume-1+x,a
    inc a
    mov.w !vLayerFadeTime-2+x,a
    dec x
    dec x
    bne .full_volume
    mov a,#PulseWave&255
    mov.w !SampleDirectory+64,a
    mov a,#PulseWave>>8
    mov.w !SampleDirectory+65,a
    mov a,#PulseWave+9&255
    mov.w !SampleDirectory+66,a
    mov a,#PulseWave+9>>8
    mov.w !SampleDirectory+67,a
    mov a,#$FF
    mov.w !InstrumentAdsr+32,a
    mov a,#$E0
    mov.w !InstrumentAdsr+33,a
    mov a,#$E1
    mov.w !InstrumentTuning+32,a
    mov a,#$00
    mov.w !InstrumentTuning+33,a
    mov a,#$40
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#!DSP_MAIN_RIGHT
    call WriteDsp
    mov !zPulseAt,#$02

; @routine SPC:0299 MainLoop
; WHAT IT DOES: The driver's endless loop: takes the S-CPU's commands at once, and on
; every timer tick writes the DSP, answers the S-CPU, moves the sequences on and works
; out what the voices should sound like next.
; HOW: PollCommand until timer 0 has ticked. Then the shadow registers go to the DSP and
; the key masks are cleared. Port 1 answers with the steps left of the music's volume
; fade, port 2 with the song's mark in its low half and the highest level the song has
; tested for in its high half, port 3 with the voices in use: the effects' in the high
; half, the music's eight folded into the low half; in report mode ReportLevels answers
; instead. While paused nothing else happens. Otherwise every seventh tick steps the
; S-CPU's fades, TickTracks runs the sequences, and the commands that came in meanwhile
; run. Then each music voice that sounds and is not an effect's is worked out, then the
; upper pair of effect voices and the lower, each layer with its own volume, with a look
; at the ports after every voice. To save time the music's vibrato and tremolo are left
; out while an effect plays. At the end the waiting commands run once more and the pulse
; wave moves on.
; WAITS: for timer 0.
; Entry: jumped to with the stack empty, also by a command that starts a song. Exit:
; never.
MainLoop:
    call PollCommand
    mov.b y,!COUNTER0
    beq MainLoop
    mov y,#$11
    mov.b a,!zEchoVolume+1
    bbc !zSoundFlags.3,.echo_level
    asl a
    bcc .echo_level
    mov a,#$7F
    bra .echo_level
.echo_level:
    mov.b !zEchoLevel,a
    ; the last pair of the two tables first
.next_register:
    mov.w a,DspShadowRegisters-1+y
    mov.b !DSP_ADDRESS,a
    mov.w a,DspShadowSources-1+y
    mov x,a
    mov a,(x)
    mov.b !DSP_DATA,a
    dbnz y,.next_register
    mov.b !zKeyOff,y
    mov.b !zKeyOn,y
    bbs !zModeFlags.7,.report
    mov.b a,!zMusicVoices
    xcn a
    or.b a,!zMusicVoices
    and a,#$0F
    or.b a,!zEffectVoices
    mov y,a
    mov.b a,!zSongLevelTop
    xcn a
    or.b a,!zSongMark
    movw !PORT2,ya
    mov.w y,!vLayerFadeTime
    mov a,#$00
    movw !PORT0,ya
    bra .answered
.report:
    call ReportLevels
    ; nothing more while paused
.answered:
    bbs !zSoundFlags.4,MainLoop
    dec.b !zFadeDivider
    bne .fades_done
    mov !zFadeDivider,#$07
    call StepSoundFades
.fades_done:
    call TickTracks
    call RunQueuedCommands
    bbs !zSoundFlags.4,MainLoop
    mov x,#$00
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicVoices
    and.b a,!zMusicStarted
    mov.b !zVoiceQueue,a
    mov.w a,!vLayerVolume+1
    mov.b !zLayerVolume,a
    bra .take_music_voice
    ; music voices that sound and that no effect has
.update_music_voice:
    mov.b !zTrack,x
    mov.b a,!zEffectVoices
    bne .music_voice_only
    call UpdateVoice
    bra .music_voice_done
    ; without vibrato and tremolo while an effect plays
.music_voice_only:
    call WriteVoice
.music_voice_done:
    call QueueCommand
.next_music_voice:
    inc x
    inc x
    asl.b !zVoiceBit
.take_music_voice:
    lsr.b !zVoiceQueue
    bcs .update_music_voice
    bne .next_music_voice
    mov x,#$1E
    mov !zVoiceBit,#$80
    mov.b a,!zEffectVoices
    and.b a,!zEffectStarted
    mov.b !zVoiceQueue,a
    mov.w a,!vLayerVolume+3
    mov.b !zLayerVolume,a
    bra .take_upper_voice
    ; then the upper pair of effect voices from the top down
.update_upper_voice:
    mov.b !zTrack,x
    call UpdateVoice
    call QueueCommand
.next_upper_voice:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbs !zVoiceBit.5,.lower_pair
.take_upper_voice:
    asl.b !zVoiceQueue
    bcs .update_upper_voice
    bra .next_upper_voice
    ; the lower pair at a volume of its own
.lower_pair:
    mov.w a,!vLayerVolume+5
    mov.b !zLayerVolume,a
    bra .take_lower_voice
.update_lower_voice:
    mov.b !zTrack,x
    call UpdateVoice
    call QueueCommand
.next_lower_voice:
    dec x
    dec x
    lsr.b !zVoiceBit
.take_lower_voice:
    asl.b !zVoiceQueue
    bcs .update_lower_voice
    bne .next_lower_voice
    mov a,#$00
    mov y,a
    movw !zVolumeChanged,ya
    call RunQueuedCommands
    call StepPulseWave
    jmp MainLoop

; @routine SPC:0377 TickTracks
; WHAT IT DOES: Turns one timer tick into music and effect ticks: the song runs at its
; own tempo, the effects at a fixed one.
; HOW: The song's tempo, scaled by the S-CPU's ratio, is added to zMusicClock and a
; carry is a music tick. A ratio below $80 speeds up by twice the ratio's part of the
; tempo, held at $FF; $80 and up slows down to the ratio's part, at least 1; 0 leaves
; the tempo alone. A music tick runs every music track, then the song's fades, and
; forgets the changes on voices the effects have. Then $81 is added to zEffectClock the
; same way for tracks 12 to 15, the only ones the effects use. Fast forward ticks both
; every time. A tick counts the track's wait down: at 0 StepTrack reads on; at 2 the
; note is keyed off, unless held for a tie, slur or roll or, for the music, taken by an
; effect. The table of the two hold masks is indexed through an INC Y that hides in the
; operand of a MOV. After each track QueueCommand looks at the ports.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
TickTracks:
    bbs !zModeFlags.5,.music_tick
    mov.b a,!zTempo+1
    mov.b y,!zTempoScale+1
    beq .add_tempo
    mul ya
    mov a,y
    bbs !zTempoScale+1.7,.slower
    asl a
    clrc
    adc.b a,!zTempo+1
    bcc .add_tempo
    mov a,#$FF
    bra .add_tempo
    ; half speed and below: at least 1
.slower:
    bne .add_tempo
    inc a
.add_tempo:
    clrc
    adc.b a,!zMusicClock
    mov.b !zMusicClock,a
    bcc .effects
.music_tick:
    mov x,#$00
    mov !zVoiceBit,#$01
    mov !zVoiceQueue,!zMusicVoices
    bra .take_track
    ; one track's tick
.tick_track:
    mov.b !zTrack,x
    dec.b !zTrackWait+x
    bne .still_waiting
    clr1 !zModeFlags.3
    call StepTrack
    bbc !zModeFlags.3,.step_fades
    bra .next_track
.still_waiting:
    mov y,#$00
    cmp x,#$10
    bcs .look_at_hold
    db !MOV_A_IMMEDIATE
    ; Y picks the mask of music or effects (the INC Y is hidden in the operand above)
.look_at_hold:
    inc y
    mov a,#$02
    cbne !zTrackWait+x,.step_fades
    mov.w a,!zMusicHold+y
    and.b a,!zVoiceBit
    bne .step_fades
    mov.b a,!zVoiceBit
    eor a,#$FF
    and.w a,!zMusicStarted+y
    mov.w !zMusicStarted+y,a
    mov a,y
    bne .key_off
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .step_fades
.key_off:
    or !zKeyOff,!zVoiceBit
.step_fades:
    call StepTrackFades
    call QueueCommand
.next_track:
    inc x
    inc x
    asl.b !zVoiceBit
.take_track:
    lsr.b !zVoiceQueue
    bcs .tick_track
    bne .next_track
    cmp x,#$18
    bcs .done
    call StepSongFades
    mov.b a,!zEffectVoices
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    ; the effects have a clock of their own
.effects:
    bbs !zModeFlags.5,.effect_tick
    mov a,#$81
    clrc
    adc.b a,!zEffectClock
    mov.b !zEffectClock,a
    bcc .done
.effect_tick:
    mov x,#$18
    mov !zVoiceBit,#$10
    mov.b a,!zEffectVoices
    xcn a
    mov.b !zVoiceQueue,a
    bra .take_track
.done:
    ret

; @routine SPC:0415 TickInTransfer
; WHAT IT DOES: One timer tick of the music while the S-CPU sends data, so that a song
; goes on while sounds are loaded under it.
; HOW: MainLoop's tick without what needs the ports or the effects: the shadow
; registers, the S-CPU's fades, the music's tracks, and the music voices that no effect
; has. Nothing happens while paused.
; WAITS: no.
; Entry: from ReceiveWhilePlaying when timer 0 has ticked. Exit: nothing kept.
TickInTransfer:
    bbs !zSoundFlags.4,.done
    mov y,#$11
.next_register:
    mov.w a,DspShadowRegisters-1+y
    mov.b !DSP_ADDRESS,a
    mov.w a,DspShadowSources-1+y
    mov x,a
    mov a,(x)
    mov.b !DSP_DATA,a
    dbnz y,.next_register
    mov.b !zKeyOff,y
    mov.b !zKeyOn,y
    dec.b !zFadeDivider
    bne .fades_done
    mov !zFadeDivider,#$07
    call StepSoundFades
.fades_done:
    call TickMusicInTransfer
    mov x,#$00
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicVoices
    and.b a,!zMusicStarted
    mov.b !zVoiceQueue,a
    mov.w a,!vLayerVolume+1
    mov.b !zLayerVolume,a
    bra .take_voice
.update_voice:
    mov.b !zTrack,x
    call UpdateVoice
.next_voice:
    inc x
    inc x
    asl.b !zVoiceBit
.take_voice:
    lsr.b !zVoiceQueue
    bcs .update_voice
    bne .next_voice
    mov a,#$00
    mov y,a
    movw !zVolumeChanged,ya
.done:
    ret

; @routine SPC:0464 TickMusicInTransfer
; WHAT IT DOES: The music's half of TickTracks, for a tick inside a transfer.
; HOW: The same tempo and the same tick of each track, but without QueueCommand, since
; the ports carry the transfer's data, and without fast forward.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
TickMusicInTransfer:
    mov.b a,!zTempo+1
    mov.b y,!zTempoScale+1
    beq .add_tempo
    mul ya
    mov a,y
    bbs !zTempoScale+1.7,.slower
    asl a
    clrc
    adc.b a,!zTempo+1
    bcc .add_tempo
    mov a,#$FF
    bra .add_tempo
    ; half speed and below: at least 1
.slower:
    bne .add_tempo
    inc a
.add_tempo:
    clrc
    adc.b a,!zMusicClock
    mov.b !zMusicClock,a
    bcc .done
    mov x,#$00
    mov !zVoiceBit,#$01
    mov !zVoiceQueue,!zMusicVoices
    bra .take_track
.tick_track:
    mov.b !zTrack,x
    dec.b !zTrackWait+x
    bne .still_waiting
    clr1 !zModeFlags.3
    call StepTrack
    bbc !zModeFlags.3,.step_fades
    bra .next_track
.still_waiting:
    mov a,#$02
    cbne !zTrackWait+x,.step_fades
    mov.b a,!zMusicHold
    and.b a,!zVoiceBit
    bne .step_fades
    mov.b a,!zVoiceBit
    tclr !zMusicStarted,a
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .step_fades
    or !zKeyOff,!zVoiceBit
.step_fades:
    call StepTrackFades
.next_track:
    inc x
    inc x
    asl.b !zVoiceBit
.take_track:
    lsr.b !zVoiceQueue
    bcs .tick_track
    bne .next_track
    call StepSongFades
.done:
    ret

org !AT_StepPulseWave

; @routine SPC:0B5C StepPulseWave
; WHAT IT DOES: Changes the driver's own pulse wave a little every timer tick, so that
; instrument 16 has a tone that moves by itself.
; HOW: The wave has 64 samples of four bits. Each tick turns one of the first 32 from
; high to low, one after the other, and the next time through back to high, so the pulse
; grows narrower and wider. zPulseAt counts half bytes from the start of the block and
; steps over the header byte each block begins with. The last sample is done together
; with the first of the next round, which therefore starts at the second.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StepPulseWave:
    mov.b a,!zPulseAt
    cmp a,#$23
    beq .last
.turn:
    lsr a
    mov y,a
    mov a,#$70
    bcc .flip
    xcn a
    ; the upper half byte is the earlier sample
.flip:
    eor.w a,PulseWave+9+y
    mov.w PulseWave+9+y,a
    mov.b a,!zPulseAt
    inc a
    cmp a,#$24
    beq .first_again
    push a
    lsr a
    mov y,#$00
    mov x,#$09
    div ya,x
    mov a,y
    pop a
    bne .keep_place
    inc a
    inc a
    bra .keep_place
.first_again:
    mov a,#$03
.keep_place:
    mov.b !zPulseAt,a
    ret
    ; the last sample turns with one in the silent block before it
.last:
    mov a,#$70
    eor.w a,PulseWave+10
    mov.w PulseWave+10,a
    mov.b a,!zPulseAt
    bra .turn
