; tracks.asm: reading a track's sequence: notes, rests, ties and commands,
; and the look-ahead that decides whether a note is held into the next.

org !AT_StepTrack

; @routine SPC:0507 StepTrack
; WHAT IT DOES: Reads a track on when its last event has run out: takes every command up
; to the next note, tie or rest and starts that.
; HOW: Commands ($C4 up) run until one ends the track or a note comes. The byte modulo
; 14 picks the length from NoteLengths, unless a command has set one. Notes are below
; $A8, the byte over 14 a semitone in the track's octave; octave, semitone and
; transposition less 10 make the semitone number. On a track that plays the drum kit the
; semitone is a drum's number, and SetDrum gives note, instrument and pan. A note starts
; vibrato and tremolo anew, works out from its pitch how far the vibrato reaches (a
; semitone, or an effect's own range by VibratoRanges), and keys the voice on, but not
; in a slur under way and not while an effect has the voice. $A8 to $B5 are ties, which
; only wait. $B6 up are rests, which end here. After a note or a tie FindNextNote looks
; ahead for what follows, to hold the note into a tie, slur or roll, and a slide the
; track has asked for is worked out as a 24-bit step per tick. Music and effects have
; masks of their own for all of this.
; WAITS: no.
; Entry: X the track, also in zTrack; zVoiceBit its voice. Exit: X kept. An ended track
; returns from here too: EndTrack drops the way back into this loop.
StepTrack:
    call ReadTrackByte
    cmp a,#$C4
    bcc .event
    call RunTrackCommand
    bra StepTrack
    ; a note or tie or rest: its length unless a command has set one
.event:
    mov.b y,!zTrackWait+x
    bne .note
    mov x,#$0E
    div ya,x
    mov.b x,!zTrack
    mov.w a,NoteLengths+y
    mov.b !zTrackWait+x,a
.note:
    mov.b a,!zParam
    cmp a,#$A8
    bcc .play
    cmp a,#$B6
    bcc .to_look_ahead
    ret
.to_look_ahead:
    jmp .look_ahead
.play:
    mov y,#$00
    mov x,#$0E
    div ya,x
    mov.b !zParam,a
    mov.b x,!zTrack
    cmp x,#$10
    bcs .from_octave
    mov.b a,!zVoiceBit
    and.b a,!zPercussion
    beq .from_octave
    call SetDrum
    bra .transpose
.from_octave:
    mov.w a,!vOctave+x
    clrc
    adc.b a,!zParam
.transpose:
    clrc
    adc.w a,!vTranspose+x
    setc
    sbc a,#$0A
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.b a,!zMath
    mov.w !vPitch+x,a
    mov.b a,!zMath+1
    mov.w !vPitch+1+x,a
    mov.w a,!vVibratoDepth+x
    beq .tremolo
    mov.b !zParam,a
    call RestartVibrato
    cmp x,#$10
    bcs .effect_range
    mov y,#$00
    bra .scale_range
.effect_range:
    mov.w a,!vVibratoDelay+x
    mov y,a
    ; how far the vibrato reaches from this note
.scale_range:
    mov.w a,VibratoRanges+y
    mov y,a
    bne .part_of_pitch
    movw ya,!zMath
    bra .store_range
.part_of_pitch:
    mov.b !zTemp+2,y
    mov.b a,!zMath+1
    mul ya
    movw !zTemp,ya
    mov.b a,!zMath
    mov.b y,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp
.store_range:
    mov.w !vVibratoRange+x,a
    mov a,y
    mov.w !vVibratoRange+1+x,a
.tremolo:
    mov.w a,!vTremoloDepth+x
    beq .clear_levels
    mov.b !zParam,a
    call RestartTremolo
    mov a,#$00
.clear_levels:
    mov.w !vVibratoPitch+x,a
    mov.w !vVibratoPitch+1+x,a
    mov.w !vTremoloLevel+x,a
    mov.w !vTremoloLevel+1+x,a
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    mov.w !vSlideStepLow+x,a
    cmp x,#$10
    bcs .effect
    or !zMusicStarted,!zVoiceBit
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .look_ahead
    mov.b a,!zVoiceBit
    and.b a,!zMusicRoll
    bne .key_on
    mov.b a,!zVoiceBit
    and.b a,!zMusicSlur
    beq .key_on
    and.b a,!zMusicSlurred
    bne .mark_changed
    or !zMusicSlurred,!zVoiceBit
    bra .key_on
.effect:
    or !zEffectStarted,!zVoiceBit
    mov.b a,!zVoiceBit
    and.b a,!zEffectRoll
    bne .key_on
    mov.b a,!zVoiceBit
    and.b a,!zEffectSlur
    beq .key_on
    and.b a,!zEffectSlurred
    bne .mark_changed
    or !zEffectSlurred,!zVoiceBit
.key_on:
    or !zKeyOn,!zVoiceBit
.mark_changed:
    or !zVolumeChanged,!zVoiceBit
    or !zPitchChanged,!zVoiceBit
    call WriteInstrument
    ; the note is held into a tie or slur or roll
.look_ahead:
    call FindNextNote
    mov y,a
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect_ahead
    cmp y,#$B6
    bcs .before_rest
    cmp y,#$A8
    bcc .before_note
    tset !zMusicHold,a
    bra .slide
.before_rest:
    tclr !zMusicSlur,a
    tclr !zMusicRoll,a
.before_note:
    tclr !zMusicHold,a
    mov.b a,!zMusicSlur
    or.b a,!zMusicRoll
    and.b a,!zVoiceBit
    tset !zMusicHold,a
    bra .slide
    ; the same for the effects' masks
.effect_ahead:
    cmp y,#$B6
    bcs .effect_before_rest
    cmp y,#$A8
    bcc .effect_before_note
    tset !zEffectHold,a
    bra .slide
.effect_before_rest:
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
.effect_before_note:
    tclr !zEffectHold,a
    mov.b a,!zEffectSlur
    or.b a,!zEffectRoll
    and.b a,!zVoiceBit
    tset !zEffectHold,a
    ; a slide the track asked for: the way to its note
.slide:
    mov.w a,!vSlideInterval+x
    beq .done
    clrc
    adc.w a,!vNote+x
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.w a,!vPitch+1+x
    mov y,a
    mov.w a,!vPitch+x
    movw !zTemp,ya
    movw ya,!zMath
    setc
    subw ya,!zTemp
    movw !zTemp,ya
    push p
    bcs .divide
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
    ; over its ticks as a 24-bit step
.divide:
    mov.w a,!vSlideTime+x
    bne .ticks
    mov !zTemp+2,#$00
    bra .sign
.ticks:
    mov x,a
    mov.b a,!zTemp+1
    mov y,#$00
    div ya,x
    mov.b !zTemp+2,a
    mov.b a,!zTemp
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
.sign:
    pop p
    bcs .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    eor !zTemp+2,#$FF
    incw !zTemp
    bne .store_step
    inc.b !zTemp+2
.store_step:
    mov.b x,!zTrack
    mov.b a,!zTemp
    mov.w !vSlideStepLow+x,a
    mov.b a,!zTemp+1
    mov.w !vSlideStep+x,a
    mov.b a,!zTemp+2
    mov.w !vSlideStep+1+x,a
    mov a,#$00
    mov.w !vSlideInterval+x,a
    mov.w !vSlideFraction+x,a
.done:
    ret

org !AT_SetDrum

; @routine SPC:0720 SetDrum
; WHAT IT DOES: Turns a track's voice into one of the song's twelve drums, so that one
; track can play them all.
; HOW: DrumKit holds three bytes a drum: its instrument, the note it is played at, and
; its pan, doubled like a pan command's; a pan of $80 up leaves the track where it
; stands. SetInstrument gives the track the drum's instrument.
; WAITS: no.
; Entry: X the track, zParam the drum's number, 0 to 11. Exit: A the note, also in
; zParam; X kept.
SetDrum:
    mov.b a,!zParam
    mov y,#$03
    mul ya
    mov y,a
    mov.w a,!DrumKit+2+y
    bmi .keep_pan
    asl a
    mov.w !vPan+1+x,a
.keep_pan:
    mov.w a,!DrumKit+1+y
    mov.b !zParam,a
    mov.w a,!DrumKit+y
    call SetInstrument
    mov.b a,!zParam
    ret

; @routine SPC:073D RunTrackCommand
; WHAT IT DOES: Runs a sequence command: finds its routine, reads its first parameter
; and goes there.
; HOW: The routine's address from TrackCommands is pushed for the RET that goes to it. A
; command whose length in TrackCommandLengths is not 0 has a first byte to read, so the
; code falls into ReadTrackByte and that RET goes to the routine; the others get 0.
; WAITS: no.
; Entry: A the command, $C4 up, with the carry set; X the track, also in zTrack. Exit: X
; kept; true when the track ended (the way back is dropped off the stack then).
RunTrackCommand:
    sbc a,#$C4
    mov.b !zParam,a
    asl a
    mov y,a
    mov.w a,TrackCommands+1+y
    push a
    mov.w a,TrackCommands+y
    push a
    mov.b y,!zParam
    mov.w a,TrackCommandLengths+y
    bne ReadTrackByte
    ret

; @routine SPC:0753 ReadTrackByte
; WHAT IT DOES: Takes the next byte of a track's sequence.
; HOW: Reads through zTrackPos, keeps the byte in zParam and moves the position on.
; WAITS: no.
; Entry: X the track. Exit: A the byte, X and Y kept.
ReadTrackByte:
    mov a,(!zTrackPos+x)
    mov.b !zParam,a
    inc.b !zTrackPos+x
    bne .done
    inc.b !zTrackPos+1+x
    ; to the command's routine when RunTrackCommand fell in here
.done:
    ret

; @routine SPC:075E FindNextNote
; WHAT IT DOES: Looks ahead in a track for its next note, tie or rest without playing
; anything, so the note in hand knows how it will end.
; HOW: Walks from the track's position with zPointer. Each command's entry in
; PeekCommands is a routine, entered by RET with the way back to the loop pushed before
; it, or 0 for a command that is stepped over by its length. Loops and jumps are
; followed as they will go, loop slots with zPeekDepth. A command that starts or ends a
; slur or a roll ends the one under way here, not when it is reached. So does an
; instrument change, which is not stepped over: its parameter is read as the next event,
; an original bug that does no harm, since instrument numbers read as notes, but it
; hides a tie that follows. The end of the track, and a move to an effect's sequence
; that does not exist, read as an end.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: A the note, tie or rest byte, or $EB
; for the end; X kept.
FindNextNote:
    mov.b a,!zTrackPos+x
    mov.b y,!zTrackPos+1+x
    movw !zPointer,ya
    mov.b a,!zLoopDepth+x
    mov.b !zPeekDepth,a
.next_event:
    mov y,#$00
.read_event:
    mov a,(!zPointer)+y
    cmp a,#$C4
    bcc .found
    incw !zPointer
    cmp a,#$EB
    beq .found
    setc
    sbc a,#$C4
    mov.b !zPeekCommand,a
    asl a
    mov y,a
    mov.w a,PeekCommands+1+y
    beq .step_over
    mov.b !zTemp,a
    mov a,#.next_event>>8
    push a
    mov a,#.next_event&255
    push a
    mov.b a,!zTemp
    push a
    mov.w a,PeekCommands+y
    push a
    mov y,#$00
    ret
.step_over:
    mov.b y,!zPeekCommand
    mov.w a,TrackCommandLengths+y
    beq .next_event
    mov y,a
.next_byte:
    incw !zPointer
    dbnz y,.next_byte
    bra .read_event
.found:
    ret

org !AT_EndTrack

; @routine SPC:1D4A EndTrack
; WHAT IT DOES: Sequence commands $EB to $EF, $FE and $FF: the end of a track.
; HOW: Drops the way back into StepTrack off the stack, so that this returns to who
; called StepTrack; falls into StopTrack.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept; always true, the track has
; ended.
EndTrack:
    pop a
    pop a

; @routine SPC:1D4C StopTrack
; WHAT IT DOES: Takes a track out of play. An effect's voice goes back to the music with
; this.
; HOW: A bit in zModeFlags tells TickTracks that the track is gone. Its voice leaves the
; mask of the voices in use; when the song's last voice goes, no song is playing any
; more, and the same song can be started again. An effect's voice is also taken out of
; the music's zMusicSlurred, an original slip: the effects' own mask stands beside it.
; Noise, pitch modulation and echo of the track are switched off.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
StopTrack:
    set1 !zModeFlags.3
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicVoices,a
    bne .switches
    mov !zSongNow,#$FF
    bra .switches
.effect:
    tclr !zEffectVoices,a
    tclr !zMusicSlurred,a
.switches:
    call NoiseOff
    call PitchModOff
    jmp EchoOff
