; tables.asm: the driver's tables. The numbers and sequences are cut from the user's own
; copy of the game; the lists of routines and registers are written out.

org !AT_TransferModes

; TransferModes: the routine that takes each kind of transfer block.
TransferModes:
    dw SkipTransfer
    dw ReceiveBytes
    dw ReceiveWords
    dw ReceiveTriples
    dw SkipTransfer
    dw ReceiveWhilePlaying
    dw SkipTransfer
    dw MoveBlocks

; TrackCommands: the routine of each sequence command $C4 to $FF.
TrackCommands:
    dw SetTrackVolume
    dw FadeTrackVolume
    dw SetTrackPan
    dw FadeTrackPan
    dw SetSlide
    dw SetVibrato
    dw StopVibrato
    dw SetTremolo
    dw StopTremolo
    dw SetPanLoop
    dw StopPanLoop
    dw SetNoiseFrequency
    dw NoiseOn
    dw NoiseOff
    dw PitchModOn
    dw PitchModOff
    dw EchoOn
    dw EchoOff
    dw SetOctave
    dw RaiseOctave
    dw LowerOctave
    dw SetTranspose
    dw AddTranspose
    dw SetDetune
    dw SetInstrument
    dw SetAttack
    dw SetDecay
    dw SetSustainLevel
    dw SetSustainRate
    dw ResetEnvelope
    dw StartLoop
    dw EndLoop
    dw SlurOn
    dw NoCommand
    dw RollOn
    dw NoCommand
    dw SetNoteLength
    dw PlayEffectTrack1
    dw PlayEffectTrack2
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw EndTrack
    dw SetTempo
    dw FadeTempo
    dw SetEchoVolume
    dw FadeEchoVolume
    dw SetSongVolume
    dw JumpOnPass
    dw JumpTrack
    dw FadeEchoFeedback
    dw FadeEchoFilter
    dw SetSongMark
    dw JumpAtLevel
    dw PercussionOn
    dw PercussionOff
    dw SetExpression
    dw EndTrack
    dw EndTrack

; TrackCommandLengths: how many bytes follow each sequence command.
TrackCommandLengths:
    incbin "TrackCommandLengths.bin"

; PeekCommands: what the look-ahead does at each sequence command; 0 steps over it.
PeekCommands:
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw EndSlurAndRoll
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw PeekEndLoop
    dw EndSlurAndRoll
    dw EndSlurAndRoll
    dw EndSlurAndRoll
    dw EndSlurAndRoll
    dw !NOTHING
    dw PeekEffectTrack1
    dw PeekEffectTrack2
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw PeekJumpOnPass
    dw PeekJump
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw PeekJumpAtLevel
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING

; SongCommands: the routine of each command $10 to $1F.
SongCommands:
    dw PlaySong
    dw PlaySongPart2
    dw NoCommand
    dw NoCommand
    dw SaveAndPlaySong
    dw SaveAndPlaySongPart2
    dw NoCommand
    dw NoCommand
    dw PlayUpperEffect
    dw PlayLowerEffect
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand

; SongChecks: what runs before that routine; 0 nothing.
SongChecks:
    dw AnswerSong
    dw AnswerSong
    dw !NOTHING
    dw !NOTHING
    dw AnswerSong
    dw AnswerSong
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING

; ControlCommands: the routine of each command $80 to $8F and $F0 to $FF.
ControlCommands:
    dw SetAllVolumes
    dw SetMusicVolume
    dw SetUpperVolume
    dw SetLowerVolume
    dw NoCommand
    dw SetTempoAndPitchScale
    dw SetTempoScale
    dw SetPitchScale
    dw SetSongLevel
    dw SetEffectPitch
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw SetLoudness
    dw NoCommand
    dw StopSounds
    dw StopMusic
    dw StopEffects
    dw SetMono
    dw SetMutedVoices
    dw PauseSounds
    dw SetFastForward
    dw NoCommand
    dw UnmuteVoices
    dw MuteVoices
    dw NoCommand
    dw NoCommand
    dw SetEchoDelay
    dw WriteDspDirect
    dw ReceiveTransfer
    dw SetDriverMode

; DspShadowRegisters: the DSP registers written every timer tick; the last first.
DspShadowRegisters:
    db !DSP_KEY_ON
    db !DSP_PITCH_MOD
    db !DSP_NOISE
    db !DSP_FLAGS
    db !DSP_KEY_OFF
    db !DSP_ECHO_ON
    db !DSP_ECHO_LEFT
    db !DSP_ECHO_RIGHT
    db !DSP_ECHO_FEEDBACK
    db !DSP_ECHO_FILTER
    db !DSP_ECHO_FILTER+16
    db !DSP_ECHO_FILTER+32
    db !DSP_ECHO_FILTER+48
    db !DSP_ECHO_FILTER+64
    db !DSP_ECHO_FILTER+80
    db !DSP_ECHO_FILTER+96
    db !DSP_ECHO_FILTER+112

; DspShadowSources: the direct page byte each is written from.
DspShadowSources:
    db !zKeyOn
    db !zPitchModOn
    db !zNoiseOn
    db !zDspFlags
    db !zKeyOff
    db !zEchoOn
    db !zEchoLevel
    db !zEchoLevel
    db !zEchoFeedback+1
    db !zEchoFilter+1
    db !zEchoFilter+3
    db !zEchoFilter+5
    db !zEchoFilter+7
    db !zEchoFilter+9
    db !zEchoFilter+11
    db !zEchoFilter+13
    db !zEchoFilter+15

org !AT_NoteFrequencies

; NoteFrequencies: DSP pitch of the twelve semitones and of the next octave's first.
NoteFrequencies:
    incbin "NoteFrequencies.bin"

; VibratoRanges: how much higher a pitch is one to twelve semitones up in 1/256; 0 for twice.
VibratoRanges:
    incbin "VibratoRanges.bin"

; EchoFilters: four echo filters of eight taps.
EchoFilters:
    incbin "EchoFilters.bin"

; NoteLengths: the fourteen note lengths in ticks.
NoteLengths:
    incbin "NoteLengths.bin"

; StoppedTrack: a sequence that is only its end.
StoppedTrack:
    incbin "StoppedTrack.bin"

; PulseWave: the pulse wave as a sample: a silent block, then the loop of four; StepPulseWave turns its first 32 samples round one by one.
PulseWave:
    incbin "PulseWave.bin"
