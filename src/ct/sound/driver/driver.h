/*
 * driver.h: the sound driver's memory, hardware and routines.
 *
 * The driver runs on the console's sound processor, the SPC700, from $0200
 * of its own 64 KB of RAM. Every access to that RAM and to the hardware
 * registers in it goes through rd8 and wr8, which whoever runs this code
 * provides.
 *
 * A track is known by its offset into the per-track words: 0, 2 ... 14 are
 * the song's eight tracks and 16 ... 30 the effects' eight. Tracks n and
 * n + 16 play on the same DSP voice, and the effect wins.
 */
#ifndef CT_SOUND_DRIVER_H
#define CT_SOUND_DRIVER_H

#ifndef CT_TYPES_H
#define CT_TYPES_H
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
#endif

/* The sound processor's memory, one access a call. */
u8 rd8(u16 address);
void wr8(u16 address, u8 value);

/* Hands the processor back to the console's own boot program, which waits
   for a new upload. It never returns. */
_Noreturn void RunBootRom(void);

/* The hardware registers. */
enum {
    CONTROL = 0xF1, DSP_ADDRESS = 0xF2, DSP_DATA = 0xF3, PORT0 = 0xF4, PORT1 = 0xF5,
    PORT2 = 0xF6, PORT3 = 0xF7, TIMER0 = 0xFA, TIMER1 = 0xFB, COUNTER0 = 0xFD, COUNTER1 = 0xFE
};

/* The DSP's registers. The first five are a voice's: add its number times 16. */
enum {
    DSP_VOLUME_LEFT = 0x00, DSP_VOLUME_RIGHT = 0x01, DSP_PITCH = 0x02, DSP_SAMPLE = 0x04,
    DSP_ENVELOPE = 0x05, DSP_GAIN = 0x07, DSP_OUTPUT = 0x09,
    DSP_MAIN_LEFT = 0x0C, DSP_ECHO_FEEDBACK = 0x0D, DSP_MAIN_RIGHT = 0x1C,
    DSP_ECHO_LEFT = 0x2C, DSP_ECHO_RIGHT = 0x3C,
    DSP_KEY_OFF = 0x5C, DSP_FLAGS = 0x6C, DSP_PITCH_MOD = 0x2D, DSP_NOISE = 0x3D,
    DSP_ECHO_ON = 0x4D, DSP_DIRECTORY = 0x5D, DSP_ECHO_PAGE = 0x6D, DSP_ECHO_DELAY = 0x7D,
    DSP_VOICE = 0x10, DSP_END = 0x80, DSP_ECHO_WRITES_OFF = 0x20
};

/* The driver's memory (config/ct/spc/ram.csv says what each is for). */
enum {
    zSongOffset = 0x0000, zTrackPos = 0x0002, zKeyOn = 0x0022, zKeyOff = 0x0023,
    zMusicStarted = 0x0024, zEffectStarted = 0x0025, zTrackWait = 0x0026, zLoopDepth = 0x0027,
    zTempo = 0x0046, zMusicClock = 0x0048, zEffectClock = 0x0049, zTempoFadeTime = 0x004A,
    zTempoStep = 0x004B, zSongVolume = 0x004D, zEchoVolume = 0x004E, zEchoVolumeStep = 0x0050,
    zEchoVolumeFadeTime = 0x0052, zMusicVoices = 0x0053, zMusicEcho = 0x0054,
    zEffectEcho = 0x0055, zMusicNoise = 0x0056, zEffectNoise = 0x0057,
    zMusicPitchMod = 0x0058, zEffectPitchMod = 0x0059, zMusicHold = 0x005A,
    zEffectHold = 0x005B, zMusicSlur = 0x005C, zEffectSlur = 0x005D, zMusicSlurred = 0x005E,
    zEffectSlurred = 0x005F, zMusicRoll = 0x0060, zEffectRoll = 0x0061,
    zMusicNoiseClock = 0x0062, zEffectNoiseClock = 0x0063, zEchoFilter = 0x0065,
    zEchoFeedback = 0x0075, zEchoFilterFadeTime = 0x0077, zEchoFeedbackFadeTime = 0x0078,
    zEchoFeedbackStep = 0x0079, zSongMark = 0x007B, zPercussion = 0x007C, zSongNow = 0x0080,
    zEchoDelay = 0x0081, zEchoDelayOld = 0x0082, zEchoWaited = 0x0083, zEffectVoices = 0x0086,
    zSoundFlags = 0x0087, zModeFlags = 0x0088, zEchoOn = 0x0089, zNoiseOn = 0x008A,
    zPitchModOn = 0x008B, zDspFlags = 0x008C, zCommand = 0x008D, zParam1 = 0x008E,
    zParam2 = 0x008F, zVoiceBit = 0x0091, zPeekCommand = 0x0092, zPointer = 0x0093,
    zPointer2 = 0x0095, zTransferTo = 0x0097, zMoveTo = 0x0099, zTemp = 0x009B,
    zVoiceQueue = 0x00A3, zTemp2 = 0x00A4, zParam = 0x00A5, zTrack = 0x00A6,
    zMutedVoices = 0x00A7, zLayerVolume = 0x00A8, zTempoScale = 0x00A9,
    zTempoScaleStep = 0x00AB, zTempoScaleFadeTime = 0x00AD, zPitchScale = 0x00AE,
    zEffectPitchScale = 0x00B1, zPitchScaleStep = 0x00B2, zPitchScaleFadeTime = 0x00B4,
    zMath = 0x00B5, zMath2 = 0x00B7, zSongPart = 0x00B9, zPeekDepth = 0x00BA,
    zSavedSong = 0x00BB, zSong = 0x00BC, zFadeDivider = 0x00BD, zVoiceLevels = 0x00BE,
    zVolumeChanged = 0x00D0, zPitchChanged = 0x00D1, zSongLevel = 0x00D2,
    zSongLevelTop = 0x00D3, zQueueEnd = 0x00D7, zPulseAt = 0x00D8, zEchoLevel = 0x00D9,
    vEchoFilterStep = 0x0100, vVibratoDelay = 0x0110, vVibratoDelayLeft = 0x0111,
    vTremoloDelay = 0x0130, vTremoloDelayLeft = 0x0131, vSlideInterval = 0x0150,
    vVibratoDepth = 0x0151, vTremoloDepth = 0x0170, vPanLoopDepth = 0x0171,
    SampleDirectory = 0x1E00, InstrumentTuning = 0x1F00, InstrumentAdsr = 0x1F80,
    SongHeader = 0x2000, SongTracks = 0x2004, SongData = 0x2024, EffectTracks = 0x2F00,
    DrumKit = 0xF120, vLayerVolume = 0xF160, vLayerFadeTime = 0xF166,
    vLayerVolumeStep = 0xF16C, vCommandQueue = 0xF172, vOctave = 0xF200, vInstrument = 0xF201,
    vExpression = 0xF220, vLfoGrowth = 0xF221, vVolume = 0xF240, vVolumeStep = 0xF260,
    vPan = 0xF280, vPanStep = 0xF2A0, vVolumeFadeTime = 0xF2C0, vPanFadeTime = 0xF2C1,
    vVibratoRate = 0xF2E0, vVibratoTimer = 0xF2E1, vVibratoRange = 0xF300,
    vTremoloRate = 0xF320, vTremoloTimer = 0xF321, vPanLoopRate = 0xF340,
    vPanLoopTimer = 0xF341, vSlideTime = 0xF360, vTranspose = 0xF361, vTuning = 0xF380,
    vDetune = 0xF3A0, vNote = 0xF3A1, vSlideStep = 0xF3C0, vPanLoopStep = 0xF3E0,
    vVibratoStep = 0xF400, vVibratoStepNow = 0xF420, vTremoloStep = 0xF440,
    vTremoloStepNow = 0xF460, vVibratoLevel = 0xF480, vTremoloLevel = 0xF4A0,
    vPanLoopLevel = 0xF4C0, vSlideStepLow = 0xF4E0, vSlideFraction = 0xF4E1,
    vVibratoPitch = 0xF500, vPitch = 0xF520, vAdsr = 0xF540, vLoopPass = 0xF560,
    vLoopsLeft = 0xF580, vLoopStart = 0xF5C0, SavedTracks = 0xF800, SavedZeroPage = 0xFE00,
    SavedPageOne = 0xFF00
};

/* The tables in the driver's own image. */
enum {
    TransferModes = 0x1544, TrackCommands = 0x1554, TrackCommandLengths = 0x15CC,
    PeekCommands = 0x1608, SongCommands = 0x1680, SongChecks = 0x16A0,
    ControlCommands = 0x16C0, DspShadowRegisters = 0x1700, DspShadowSources = 0x1711,
    NoteFrequencies = 0x1D6D, VibratoRanges = 0x1D87, EchoFilters = 0x1D93,
    NoteLengths = 0x1DB3, StoppedTrack = 0x1DC1, PulseWave = 0x1DC2
};

/* The operands of the driver's own instructions that it writes (patches.csv). */
enum {
    Triples1 = 0x109B, Triples2 = 0x10A3, Triples3 = 0x10A9, Playing1 = 0x110B,
    Playing2 = 0x1113, Playing3 = 0x1119, Words1 = 0x1180, Words2 = 0x1188,
    MovePagesFrom = 0x122D, MovePagesTo = 0x1230, MoveRestFrom = 0x125B, MoveRestTo = 0x125E
};

enum {
    FIRST_EFFECT_TRACK = 0x10,                     /* offset of the effects' first track */
    LAST_TRACK = 0x1E, LAST_TRACK_BIT = 0x80,      /* the upper pair's upper track */
    LOWER_TRACK = 0x1A, LOWER_TRACK_BIT = 0x20,    /* the lower pair's */
    UPPER_VOICES = 0xC0, LOWER_VOICES = 0x30,      /* the two pairs an effect may take */
    NO_SONG = 0xFF, ALL = 0xFF, LOW_HALF = 0x0F,
    MAIN_VOLUME = 0x40, VOLUME_FULL = 0x7F,
    /* zSoundFlags */
    SOUND_MONO = 0x01, SOUND_LOUD = 0x08, SOUND_PAUSED = 0x10,
    /* zModeFlags */
    MODE_ECHO_WAIT = 0x01, MODE_ECHO_FIRST_WAIT = 0x02, MODE_TRACK_ENDED = 0x08,
    MODE_REPORT_HALF = 0x10, MODE_FAST = 0x20, MODE_REPORT = 0x80,
    /* sequence bytes: notes below $A8 count length by 14s, then ties, then rests */
    NOTE_LENGTHS = 14, NOTE_TIE = 0xA8, NOTE_REST = 0xB6, TRACK_COMMAND = 0xC4,
    /* the shape in bits 6 and 7 of a vibrato's or tremolo's depth */
    LFO_DOWN = 0x80, LFO_BOTH = 0xC0
};

/* The sequence commands the look-ahead knows. */
enum {
    COMMAND_INSTRUMENT = 0xDC, COMMAND_END_LOOP = 0xE3, COMMAND_SLUR_ON = 0xE4,
    COMMAND_SLUR_OFF = 0xE5, COMMAND_ROLL_ON = 0xE6, COMMAND_ROLL_OFF = 0xE7,
    COMMAND_EFFECT_1 = 0xE9, COMMAND_EFFECT_2 = 0xEA, COMMAND_END = 0xEB,
    COMMAND_JUMP_ON_PASS = 0xF5, COMMAND_JUMP = 0xF6, COMMAND_JUMP_AT_LEVEL = 0xFA
};

/* What a division leaves, as the processor's DIV does it: past a quotient
   of 511 both results are not a division's any more. */
typedef struct { u8 quotient, remainder; } Division;

static inline Division divide(u16 value, u8 by)
{
    u8 high = (u8)(value >> 8);
    Division d;

    if (high < by * 2) {
        d.quotient = (u8)(value / by);
        d.remainder = (u8)(value % by);
    } else {
        int over = value - by * 512;
        d.quotient = (u8)(255 - over / (256 - by));
        d.remainder = (u8)(by + over % (256 - by));
    }
    return d;
}

static inline u16 word(u8 low, u8 high) { return (u16)(low | high << 8); }
static inline u8 low_byte(u16 v) { return (u8)v; }
static inline u8 high_byte(u16 v) { return (u8)(v >> 8); }

/* The high byte of a product: a fraction of a value. */
static inline u8 scale(u8 value, u8 by) { return (u8)(value * by >> 8); }

/* Words: low byte first unless the name says otherwise. */
static inline u16 rd16(u16 address)
{
    u8 low = rd8(address);
    u8 high = rd8((u16)(address + 1));
    return word(low, high);
}

static inline u16 rd16_high_first(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low = rd8(address);
    return word(low, high);
}

static inline void wr16(u16 address, u16 value)
{
    wr8(address, low_byte(value));
    wr8((u16)(address + 1), high_byte(value));
}

/* A byte or a word of memory changed in place. */
static inline void set_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) | bits)); }
static inline void clear_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) & ~bits)); }
static inline void flip_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) ^ bits)); }

static inline void put_bit(u16 address, u8 bit, bool on)
{
    u8 rest = (u8)(rd8(address) & ~bit);
    wr8(address, on ? rest | bit : rest);
}

static inline void copy8(u16 to, u16 from) { wr8(to, rd8(from)); }
static inline void copy16(u16 to, u16 from) { copy8(to, from); copy8((u16)(to + 1), (u16)(from + 1)); }

static inline u8 increase(u16 address) { u8 v = (u8)(rd8(address) + 1); wr8(address, v); return v; }
static inline u8 decrease(u16 address) { u8 v = (u8)(rd8(address) - 1); wr8(address, v); return v; }

static inline u16 increase16(u16 address)
{
    u8 low = increase(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high + (low == 0));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline u16 decrease16(u16 address)
{
    u8 low = decrease(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high - (low == 0xFF));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline void negate16(u16 address)
{
    flip_bits(address, 0xFF);
    flip_bits((u16)(address + 1), 0xFF);
    (void)increase16(address);
}

static inline void halve16(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low;
    wr8((u16)(address + 1), high >> 1);
    low = rd8(address);
    wr8(address, (u8)(high << 7 | low >> 1));
}

static inline void double16(u16 address)
{
    u8 low = rd8(address);
    u8 high;
    wr8(address, (u8)(low << 1));
    high = rd8((u16)(address + 1));
    wr8((u16)(address + 1), (u8)(high << 1 | low >> 7));
}

/* A set of voices shifted by one place; what it held before. */
static inline u8 shift_down(u16 address) { u8 v = rd8(address); wr8(address, v >> 1); return v; }
static inline u8 shift_up(u16 address) { u8 v = rd8(address); wr8(address, (u8)(v << 1)); return v; }

/* Adds a step to a level, both words in 1/256, and gives its new high byte.
   Only that byte is heard: moved tells whether it is another one now. */
static inline u8 step_level(u16 level, u16 step, bool *moved)
{
    u8 low = rd8(level);
    u16 sum = (u16)(low + rd8(step));
    u8 high;

    wr8(level, low_byte(sum));
    high = rd8((u16)(level + 1));
    high = (u8)(high + rd8((u16)(step + 1)) + high_byte(sum));
    *moved = high != rd8((u16)(level + 1));
    wr8((u16)(level + 1), high);
    return high;
}

/* The routines, by file. */
/* main.c */
_Noreturn void DriverStart(void);
_Noreturn void MainLoop(void);
void TickTracks(void);
void TickInTransfer(void);
void TickMusicInTransfer(void);
void StepPulseWave(void);

/* song_fades.c */
void StepSongFades(void);
void SetTempo(u8 param);
void FadeTempo(u8 track, u8 param);
void SetSongVolume(u8 param);
void SetEchoVolume(u8 param);
void FadeEchoVolume(u8 track, u8 param);
void FadeEchoFeedback(u8 track, u8 param);
void FadeEchoFilter(u8 track, u8 param);
void SetSongMark(u8 param);

/* tracks.c */
void StepTrack(u8 track);
u8 SetDrum(u8 track);
bool RunTrackCommand(u8 track, u8 command);
u8 ReadTrackByte(u8 track);
u8 FindNextNote(u8 track);
bool EndTrack(u8 track);
void StopTrack(u8 track);

/* pitch.c */
void WorkOutPitch(u8 track, u8 note);
void WriteVoicePitch(u8 track);

/* dsp.c */
void WriteDsp(u8 dsp_register, u8 value);
void WriteDspDirect(void);

/* commands.c */
void ClearPorts(void);
void QueueCommand(void);
void RunQueuedCommands(void);
bool PollCommand(void);
bool RunCommand(void);
void RunControlCommand(u8 command);
void SetLoudness(void);
void SetMono(void);
void StopSounds(void);
void StopMusic(void);
void StopEffects(void);
void StopUpperEffects(void);
void StopLowerEffects(void);
void SetMutedVoices(void);
void UnmuteVoices(void);
void MuteVoices(void);
void PauseSounds(void);
void SetFastForward(void);
void SetSongLevel(void);
void SetDriverMode(void);
void NoCommand(void);

/* voices.c */
void StepTrackFades(u8 track);
void UpdateVoice(u8 track);
void WriteVoice(u8 track);
u16 TurnLfo(u8 growth);
u8 AddPan(u8 offset, u8 pan);

/* songs.c */
void SaveAndPlaySong(u8 command);
void PlaySong(u8 command);
void SaveAndPlaySongPart2(u8 command);
void PlaySongPart2(u8 command);
void StartSong(u8 command);
void ResetTrack(u8 track);
bool AnswerSong(u8 command);
void SaveSong(void);
void RestoreSong(void);

/* effects.c */
void PlayUpperEffect(u8 command);
void PlayLowerEffect(u8 command);
void StartEffect(u8 track);

/* sound_fades.c */
void SetAllVolumes(void);
void SetMusicVolume(void);
void SetUpperVolume(void);
void SetLowerVolume(void);
void SetLayerVolume(u8 layer);
u16 FadeStep(u8 distance, bool up);
void SetTempoAndPitchScale(void);
void SetTempoScale(void);
void SetPitchScale(void);
void SetEffectPitch(void);
void StepSoundFades(void);

/* transfer.c */
void ReceiveTransfer(u8 last);
void ReceiveTriples(u8 *count);
void ReceiveWhilePlaying(u8 *count);
void ReceiveWords(u8 *count);
void ReceiveBytes(u8 *count);
void SkipTransfer(u8 *count);
void MoveBlocks(u8 *count);
bool NextTransferWord(u8 *count);

/* echo_delay.c */
void WaitEchoTime(u16 delay);
void StartEchoChange(void);
void CountEchoTime(void);
void SetEchoDelay(void);
void BeginEchoDelay(void);
void FinishEchoDelay(void);

/* level_report.c */
void ReportLevels(void);

/* track_levels.c */
void SetExpression(u8 track, u8 param);
void SetTrackVolume(u8 track, u8 param);
void FadeTrackVolume(u8 track, u8 param);
void SetTrackPan(u8 track, u8 param);
void FadeTrackPan(u8 track, u8 param);

/* track_notes.c */
void SetSlide(u8 track, u8 param);
void AddTranspose(u8 track, u8 param);
void SetTranspose(u8 track, u8 param);
void RaiseOctave(u8 track);
void LowerOctave(u8 track);
void SetOctave(u8 track, u8 param);
void SetInstrument(u8 track, u8 instrument);
void WriteInstrument(u8 track);
void SetAttack(u8 track, u8 param);
void WriteEnvelope(u8 track);
void SetDecay(u8 track, u8 param);
void SetSustainLevel(u8 track, u8 param);
void SetSustainRate(u8 track, u8 param);
void ResetEnvelope(u8 track);
void SetNoteLength(u8 track, u8 param);
void SetDetune(u8 track, u8 param);

/* track_lfo.c */
void SetVibrato(u8 track, u8 param);
void RestartVibrato(u8 track);
void WorkOutLfoStep(u8 param);
u8 StartLfo(u8 delay, u8 other_growth);
void StopVibrato(u8 track, u8 param);
void SetTremolo(u8 track, u8 param);
void RestartTremolo(u8 track);
void StopTremolo(u8 track, u8 param);
void SetPanLoop(u8 track, u8 param);
void StopPanLoop(u8 track, u8 param);

/* track_switches.c */
void EchoOn(u8 track);
void UpdateEcho(void);
void EchoOff(u8 track);
void NoiseOn(u8 track);
void UpdateNoise(void);
void NoiseOff(u8 track);
void SetNoiseFrequency(u8 track, u8 param);
void PitchModOn(u8 track);
void UpdatePitchMod(void);
void PitchModOff(u8 track);
void PercussionOn(void);
void PercussionOff(void);
void SlurOn(u8 track);
void EndSlurAndRoll(u8 track);
void RollOn(u8 track);

/* track_jumps.c */
bool PlayEffectTrack1(u8 track, u8 effect);
bool PlayEffectTrack2(u8 track, u8 effect);
bool GoToEffectTrack(u8 track, u8 effect, u8 which);
u16 FindEffectTrack(u8 effect, u8 which);
bool PeekEffectTrack1(u8 offset);
bool PeekEffectTrack2(u8 offset);
bool PeekEffectTrack(u8 effect, u8 which);
void JumpTrack(u8 track, u8 param);
void PeekJump(u8 offset);
void JumpOnPass(u8 track, u8 pass);
void PeekJumpOnPass(u8 track);
void StartLoop(u8 track);
void EndLoop(u8 track);
void PeekEndLoop(u8 track);
void JumpAtLevel(u8 track, u8 param);
void PeekJumpAtLevel(u8 offset);

/* The first two bytes of a fade: its time, kept twice, and its target. */
static inline u8 read_fade(u8 track, u16 time, u8 ticks)
{
    wr8(time, ticks);
    wr8(zParam1, ticks);
    return ReadTrackByte(track);
}

#endif
