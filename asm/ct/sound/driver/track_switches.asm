; track_switches.asm: the sequence commands that switch something on or off for
; a track's voice: echo, noise, pitch modulation, drum kit, slur, roll.
;
; Music and effects each have a mask. What the DSP gets is the music's, less
; the voices effects have taken, and the effects'.

org !AT_EchoOn

; @routine SPC:1A15 EchoOn
; WHAT IT DOES: Sequence command $D4: gives a track echo.
; HOW: Its voice goes into its mask; falls into UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOn:
    cmp x,#$10
    bcs .effect
    or !zMusicEcho,!zVoiceBit
    bra UpdateEcho
.effect:
    or !zEffectEcho,!zVoiceBit

; @routine SPC:1A21 UpdateEcho
; WHAT IT DOES: Works out which voices have echo.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zEchoOn.
UpdateEcho:
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicEcho
    or.b a,!zEffectEcho
    mov.b !zEchoOn,a
    ret

; @routine SPC:1A2C EchoOff
; WHAT IT DOES: Sequence command $D5: takes a track's echo away.
; HOW: Its voice leaves its mask; then UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicEcho,a
    bra UpdateEcho
.effect:
    tclr !zEffectEcho,a
    bra UpdateEcho

; @routine SPC:1A3C NoiseOn
; WHAT IT DOES: Sequence command $D0: makes a track play noise instead of its sample.
; HOW: Its voice goes into its mask; falls into UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOn:
    cmp x,#$10
    bcs .effect
    or !zMusicNoise,!zVoiceBit
    bra UpdateNoise
.effect:
    or !zEffectNoise,!zVoiceBit

; @routine SPC:1A48 UpdateNoise
; WHAT IT DOES: Works out which voices play noise, and how high it is.
; HOW: The DSP has one noise frequency: the effects' while one of them plays noise, else
; the song's. Voice 0 is dropped from the effects' mask, which none of them can be.
; WAITS: no.
; Entry: nothing. Exit: X kept, zNoiseOn, zDspFlags.
UpdateNoise:
    mov !zTemp,!zEffectNoise
    clr1 !zTemp.0
    mov.b a,!zDspFlags
    and a,#$E0
    mov.b y,!zEffectNoise
    bne .music_frequency
    or.b a,!zMusicNoiseClock
    bra .store_flags
.music_frequency:
    or.b a,!zEffectNoiseClock
.store_flags:
    mov.b !zDspFlags,a
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicNoise
    or.b a,!zTemp
    mov.b !zNoiseOn,a
    ret

; @routine SPC:1A68 NoiseOff
; WHAT IT DOES: Sequence command $D1: makes a track play its sample again.
; HOW: Its voice leaves its mask; then UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicNoise,a
    bra UpdateNoise
.effect:
    tclr !zEffectNoise,a
    bra UpdateNoise

; @routine SPC:1A78 SetNoiseFrequency
; WHAT IT DOES: Sequence command $CF: sets how high the noise is.
; HOW: One frequency for the song and one for the effects; then UpdateNoise. A byte over
; 31 is added to the frequency there is, so that it can be moved up or down.
; WAITS: no.
; Entry: X the track, A the frequency, 0 to 31, or 32 up a change; also in zParam. Exit:
; X kept.
SetNoiseFrequency:
    and a,#$1F
    cmp x,#$10
    bcs .effect
    cmp.b a,!zParam
    beq .store_music
    clrc
    adc.b a,!zMusicNoiseClock
    and a,#$1F
.store_music:
    mov.b !zMusicNoiseClock,a
    bra UpdateNoise
.effect:
    cmp.b a,!zParam
    beq .store_effect
    clrc
    adc.b a,!zEffectNoiseClock
    and a,#$1F
.store_effect:
    mov.b !zEffectNoiseClock,a
    bra UpdateNoise

; @routine SPC:1A98 PitchModOn
; WHAT IT DOES: Sequence command $D2: lets the voice below a track bend its pitch.
; HOW: Its voice goes into its mask; falls into UpdatePitchMod. Effects can have it on
; voices 5 and 7 alone: the voice below 4 or 6 is not of their pair.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOn:
    cmp x,#$10
    bcs .effect
    or !zMusicPitchMod,!zVoiceBit
    bra UpdatePitchMod
.effect:
    mov.b a,!zVoiceBit
    and a,#$50
    bne UpdatePitchMod
    or !zEffectPitchMod,!zVoiceBit

; @routine SPC:1AAA UpdatePitchMod
; WHAT IT DOES: Works out which voices have pitch modulation.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zPitchModOn.
UpdatePitchMod:
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicPitchMod
    or.b a,!zEffectPitchMod
    mov.b !zPitchModOn,a
    ret

; @routine SPC:1AB5 PitchModOff
; WHAT IT DOES: Sequence command $D3: ends a track's pitch modulation.
; HOW: Its voice leaves its mask; then UpdatePitchMod.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicPitchMod,a
    bra UpdatePitchMod
.effect:
    tclr !zEffectPitchMod,a
    bra UpdatePitchMod

; @routine SPC:1AC5 PercussionOn
; WHAT IT DOES: Sequence command $FB: makes a track play the song's drum kit: each note
; is another drum.
; HOW: The voice goes into zPercussion, which StepTrack looks at.
; WAITS: no.
; Entry: zVoiceBit the voice. Exit: A, X and Y kept.
PercussionOn:
    or !zPercussion,!zVoiceBit
    ret

; @routine SPC:1AC9 PercussionOff
; WHAT IT DOES: Sequence command $FC: makes a track play notes again.
; HOW: The voice leaves zPercussion. The last drum's instrument stays.
; WAITS: no.
; Entry: zVoiceBit the voice. Exit: X kept.
PercussionOff:
    mov.b a,!zVoiceBit
    tclr !zPercussion,a
    ret

org !AT_SlurOn

; @routine SPC:1B72 SlurOn
; WHAT IT DOES: Sequence command $E4: starts a slur: the notes run into each other and
; only the first is struck.
; HOW: The voice goes into the slur mask, its first note not yet had.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
SlurOn:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tset !zMusicSlur,a
    tclr !zMusicSlurred,a
    ret
.effect:
    tset !zEffectSlur,a
    tclr !zEffectSlurred,a
    ret

; @routine SPC:1B86 EndSlurAndRoll
; WHAT IT DOES: Ends a slur and a roll. FindNextNote does this when it sees one of
; sequence commands $E4 to $E7 or an instrument change ahead, so that the last note is
; let go.
; HOW: The voice leaves both masks.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EndSlurAndRoll:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicSlur,a
    tclr !zMusicRoll,a
    ret
.effect:
    tclr !zEffectSlur,a
    tclr !zEffectRoll,a
    ret

; @routine SPC:1B9A RollOn
; WHAT IT DOES: Sequence command $E6: starts a roll: every note is struck while the one
; before still sounds.
; HOW: The voice goes into the roll mask.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
RollOn:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tset !zMusicRoll,a
    ret
.effect:
    tset !zEffectRoll,a
    ret
