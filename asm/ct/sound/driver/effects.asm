; effects.asm: game effects, which take voices 6 and 7 or 4 and 5 from the
; music. The two pairs play at the same time.

org !AT_PlayUpperEffect

; @routine SPC:0D45 PlayUpperEffect
; WHAT IT DOES: Command $18: plays a game effect on voices 6 and 7, in place of the one
; that played there.
; HOW: Answers in port 0, then goes to StartEffect with track 15 and the pair's mask.
; WAITS: no.
; Entry: X the command; zParam1 the effect, zParam2 its pan. Exit: nothing kept.
PlayUpperEffect:
    mov.b !PORT0,x
    mov x,#$1E
    mov !zVoiceBit,#$80
    mov !zParam2+1,#$C0
    bra StartEffect

; @routine SPC:0D51 PlayLowerEffect
; WHAT IT DOES: Command $19: plays a game effect on voices 4 and 5, in place of the one
; that played there.
; HOW: Answers in port 0, then falls into StartEffect with track 13 and the pair's mask.
; WAITS: no.
; Entry: X the command; zParam1 the effect, zParam2 its pan. Exit: nothing kept.
PlayLowerEffect:
    mov.b !PORT0,x
    mov x,#$1A
    mov !zVoiceBit,#$20
    mov !zParam2+1,#$30

; @routine SPC:0D5B StartEffect
; WHAT IT DOES: Starts an effect on one of the two pairs of voices.
; HOW: The effect's two track addresses are at EffectTracks. The second goes to the
; pair's upper voice, the first to the next one down, or to the upper when there is no
; second: an address in page 0 leaves its track out, its skip stepping the table index
; back through a DEC Y that hides in the operand of a MOV. Each track starts with volume
; $46, the pan given, octave 6, instrument 2, no fades and a wait of two ticks. Then the
; voices of the effect before it and of this one are keyed off and lose what was held or
; marked, the old effect's tracks are stopped, and the voices are the effect's: the
; music's echo, noise and pitch modulation on them go off.
; WAITS: no.
; Entry: X the pair's upper track, zVoiceBit its voice, zParam2 + 1 the pair; zParam1
; the effect, zParam2 its pan. Exit: nothing kept. Ignored while paused.
StartEffect:
    bbc !zSoundFlags.4,.not_paused
    ret
.not_paused:
    mov !zPointer,!zParam1
    mov !zPointer+1,#$00
    asl.b !zPointer
    rol.b !zPointer+1
    asl.b !zPointer
    rol.b !zPointer+1
    mov a,#$00
    mov y,#!EffectTracks>>8
    addw ya,!zPointer
    movw !zPointer,ya
    mov y,#$03
    mov !zTemp2,#$00
    ; the effect's two tracks; the second first
.next_address:
    mov a,(!zPointer)+y
    beq .no_track
    mov.b !zTrackPos+1+x,a
    dec y
    mov a,(!zPointer)+y
    mov.b !zTrackPos+x,a
    or !zTemp2,!zVoiceBit
    call ResetTrack
    inc.b !zTrackWait+x
    mov a,#$46
    mov.w !vVolume+1+x,a
    mov.b a,!zParam2
    mov.w !vPan+1+x,a
    mov a,#$48
    mov.w !vOctave+x,a
    mov a,#$00
    mov.w !vVolumeFadeTime+x,a
    mov.w !vPanFadeTime+x,a
    mov.b !zTemp,y
    mov a,#$02
    call SetInstrument
    mov.b y,!zTemp
    dec x
    dec x
    lsr.b !zVoiceBit
    db !MOV_A_IMMEDIATE
    ; (hidden in the operand above)
.no_track:
    dec y
    dec y
    bpl .next_address
    mov.b a,!zEffectVoices
    and.b a,!zParam2+1
    or.b a,!zTemp2
    tclr !zKeyOn,a
    tclr !zEffectHold,a
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    tset !zKeyOff,a
    tclr !zEffectStarted,a
    mov.b !zParam,a
    mov x,#$1E
    mov !zVoiceBit,#$80
    ; the voices of the effect before
.stop_old:
    asl.b !zParam
    bcc .kept
    call StopTrack
.kept:
    dec x
    dec x
    lsr.b !zVoiceBit
    bbc !zVoiceBit.3,.stop_old
    mov.b a,!zTemp2
    tset !zEffectVoices,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    tclr !zMusicStarted,a
    ret
