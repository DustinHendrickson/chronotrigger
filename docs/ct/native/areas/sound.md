# Sound

Record: `src/ct/sound/` and its `driver/`. Native: `native/ct/src/sound/`. The synthesizer (`synth.c`), the messages
(`message.h`), the sound's part of the quick save (`sound_state.c`) and the converter (`tools/convert/sound.py`) are new.
How it is made and where it differs is in [SOUND.md](../SOUND.md).

## No native form

The song and the effects are never sent anywhere: they are there from the start.

- `C7:0008` SoundDoorSamples, `C7:0326` SoundSendSamples, `C7:0655` SoundSendSample: a transfer; the converter decodes every
  sample
- `C7:0922` SoundSendEffects: a transfer; both sets of effects are always there
- `C7:09DA` SoundStep, `C7:09EA` SoundEndBlock: a transfer
- `C7:09FD` SoundEchoDelay, `C7:0A12` SoundForgetSamples: the room that the echo leaves for samples; there is always room
- `SPC:07A3` WriteDsp, `SPC:07A8` ClearPorts: hardware only; the synthesizer has functions of its own
- `SPC:0892` QueueCommand, `SPC:08CD` RunQueuedCommands: the messages are a queue of their own
- `SPC:0415` TickInTransfer, `SPC:0464` TickMusicInTransfer: the music goes on without them
- `SPC:100E` ReceiveTransfer, `SPC:107C` ReceiveTriples, `SPC:10EC` ReceiveWhilePlaying, `SPC:1167` ReceiveWords, `SPC:11B2`
  ReceiveBytes, `SPC:11E4` SkipTransfer, `SPC:1206` MoveBlocks, `SPC:1275` NextTransferWord: a transfer
- `SPC:12F9` WaitEchoTime, `SPC:1316` StartEchoChange, `SPC:1326` CountEchoTime, `SPC:1352` BeginEchoDelay, `SPC:1397`
  FinishEchoDelay: they wait while the echo's memory changes size
- `SPC:12BD` SetDriverMode, `SPC:1438` ReportLevels: nothing reaches them: no request of the game has command 0xFF
- `SPC:12F2` WriteDspDirect: nothing reaches it: no request of the game has command 0xFD
- `SPC:1BBC` FindEffectTrack: the converter puts the track's first event into the event that goes on with it

The highest level that a song has tested for (`SPC:1CFB` JumpAtLevel, port 2) is read by nobody in the game and is not kept.

## Merged

- `C7:000C` SoundDoorSong, `C7:037B` SoundSendSong: in PlaySong of the driver, which has the song's volume and echo from its
  table
- `C7:0000` SoundDoorStart: in SoundStart
- `C7:0004` SoundDoorRequest, `C7:0155` SoundTakeRequest, `C7:0192` SoundRequestDone, `C7:071D` SoundSongByNumber: in
  SoundRequest
- `C7:061C` SoundSendCommand: is SoundSendDirect
- `C7:0734` SoundSongKeepsOther, `C7:0A39` SoundAnnounceSong: in SoundPlaySong; the list of songs that keep the one before
  them is empty in both versions
- `C7:0755` SoundOtherSample: is SetOtherSample of the driver
- `SPC:0B96` PollCommand: in sound_tick
- `SPC:0BAC` RunCommand, `SPC:0DFB` RunControlCommand, `SPC:0EE6` SetLoudness, `SPC:12B6` SetSongLevel: in RunMessage
- `SPC:0BD8` SaveAndPlaySong, `SPC:0BDB` PlaySong, `SPC:0BE0` SaveAndPlaySongPart2, `SPC:0BE3` PlaySongPart2, `SPC:0D29`
  AnswerSong: in PlaySong
- `SPC:0D45` PlayUpperEffect, `SPC:0D51` PlayLowerEffect: in StartEffect
- `SPC:0F3C` StopEffects: in StopSounds; `SPC:0F3F` StopUpperEffects, `SPC:0F71` StopLowerEffects: are StopEffects(line)
- `SPC:0FAC` UnmuteVoices, `SPC:0FB5` MuteVoices: in SetMutedVoices
- `SPC:0E11` SetAllVolumes, `SPC:0E1A` SetMusicVolume, `SPC:0E22` SetUpperVolume, `SPC:0E2A` SetLowerVolume, `SPC:0E2F`
  SetLayerVolume: are SetVolumes
- `SPC:0E5F` FadeStep: in fade_start
- `SPC:0E7F` SetTempoAndPitchScale: in RunMessage
- `SPC:1722` SetTempo, `SPC:1732` FadeTempo, `SPC:1791` SetEchoVolume, `SPC:179A` FadeEchoVolume: in RunTrackCommand; the
  converter has made the tempos up already
- `SPC:175F` SetTrackVolume: in FadeTrackVolume; `SPC:17BA` SetTrackPan: in FadeTrackPan
- `SPC:1A21` UpdateEcho, `SPC:1A48` UpdateNoise, `SPC:1AAA` UpdatePitchMod: in play_step
- `SPC:1AFC` SetAttack, `SPC:1B2A` SetDecay, `SPC:1B3D` SetSustainLevel, `SPC:1B4F` SetSustainRate: in RunTrackCommand
- `SPC:0753` ReadTrackByte, `SPC:12DD` NoCommand, `SPC:17FD` AddTranspose, `SPC:1801` SetTranspose, `SPC:19FA` RaiseOctave,
  `SPC:1A04` LowerOctave, `SPC:1A0E` SetOctave, `SPC:1A15` EchoOn, `SPC:1A2C` EchoOff, `SPC:1A3C` NoiseOn, `SPC:1A68`
  NoiseOff, `SPC:1AB5` PitchModOff, `SPC:1AC5` PercussionOn, `SPC:1AC9` PercussionOff, `SPC:1B9A` RollOn, `SPC:1BA8`
  PlayEffectTrack1, `SPC:1BAC` PlayEffectTrack2, `SPC:1BAE` GoToEffectTrack, `SPC:1BEE` JumpTrack, `SPC:1CEF` SetNoteLength,
  `SPC:1CF2` SetDetune, `SPC:1CF6` SetSongMark, `SPC:1D4A` EndTrack: in RunTrackCommand
- `SPC:1BD9` PeekEffectTrack1, `SPC:1BDD` PeekEffectTrack2, `SPC:1BE1` PeekEffectTrack, `SPC:1BFC` PeekJump, `SPC:1C39`
  PeekJumpOnPass, `SPC:1CC9` PeekEndLoop, `SPC:1D2A` PeekJumpAtLevel: in FindNextNote

## Limits lifted

What each means is in [SOUND.md](../SOUND.md), "No limits of the console".

- `SPC:0D5B` StartEffect: a slot and two voices for every effect on every line; it takes none from the song, waits for no other
  voice, and is not refused in a pause
- `SPC:1A21` UpdateEcho, `SPC:1A48` UpdateNoise, `SPC:1AAA` UpdatePitchMod: no voices taken from the song; a noise of its own for
  the song and each effect
- `C7:0755` SoundOtherSample: a sample of any length
- `SPC:132E` SetEchoDelay: no wait, and what is in the echo is still heard
- `SPC:0FBE` PauseSounds: all stands still and goes on from the same place; no note is lost
- `SPC:129D` SetFastForward: the effects do not slow the staff roll's music
- `C7:037B` SoundSendSong, `C7:0326` SoundSendSamples, `C7:0922` SoundSendEffects: nothing is sent, and no room is shared
