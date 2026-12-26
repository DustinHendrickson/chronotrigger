# The sound driver

The sound processor (SPC700) runs a program of its own beside the game. The
S-CPU uploads it at reset, and from then on the two talk only through four
one-byte ports. The program is 7151 ($1BEF) bytes, which follow a length word:
at C7:24C5 in the American version and at C7:2433 in the Japanese. The bytes are
the same in both. It is loaded to $0200 of the sound processor's 64 KB and
entered there.

| What | Where |
|---|---|
| Assembly, one file per responsibility | `asm/ct/sound/driver/*.asm` |
| The same routines in C, same file names | `src/ct/sound/driver/*.c`, `driver.h` |
| Names: memory, registers, tables, routines, labels | `config/ct/spc/*.csv` |
| Code map, and proof that it is complete | `tools/ct/spcmap.py` |
| Writes the assembly from bytes, names and headers | `tools/ct/spcemit.py` |
| Assembles and compares with the ROM | `tools/ct/spcbuild.py` |
| Runs the C against the original bytes | `tools/ct/spcequiv.py` |

The driver has 152 routines in 6543 bytes and 15 tables in 608. Each routine has a
header above its C and its assembly that says what it does, how, and what it
takes and leaves.

## Memory

| Address | What |
|---|---|
| $0000 to $007F | the song's state: track positions, tempo, echo, key masks. Kept aside with the song |
| $0080 to $00D9 | the driver's own state: command, S-CPU fades, voices taken by effects, work bytes |
| $00F0 to $00FF | hardware: DSP, ports, timers |
| $0100 to $018F | echo filter fades, vibrato and tremolo delay and depth; the stack comes down from the top of the page |
| $0200 to $1543 | code |
| $1544 to $1721 | tables: routines by command, command lengths, the DSP registers to write |
| $1722 to $1D6C | code: the sequence commands |
| $1D6D to $1DEE | tables: pitches, vibrato ranges, echo filters, note lengths, the pulse wave |
| $1E00 | SampleDirectory, four bytes a sample |
| $1F00 | InstrumentTuning, two bytes an instrument |
| $1F80 | InstrumentAdsr, two bytes an instrument |
| $2000 | the song: header, then sequences |
| $2F00 | EffectTracks, two addresses per game effect, then the effects' sequences |
| $4700 up | samples: those always there, then the song's |
| up to $F0FF | the echo buffer, 2 KB for each 16 ms, ending at $F100 |
| $F120 to $F143 | the song's drum kit |
| $F160 to $F1B1 | the S-CPU's three volumes with their fades; sixteen waiting commands |
| $F200 to $F63F | per-track words and loop slots |
| $F800 to $FF8F | the song kept aside: a copy of $F200 to $F7FF, $0000 to $007F and $0100 to $018F |

A track is known by its offset, 0 to 30 in steps of 2, which is also the index of
its words: 0 to 14 are the song's eight tracks, 16 to 30 the effects', of which
only the last four are used. Tracks t and t + 16 share a voice. Two byte arrays
are often laced into one array of words, the second in the odd bytes.

At reset the S-CPU uploads six blocks through the console's boot program:

| Block | To | US | JP |
|---|---|---|---|
| the driver | $0200 | C7:24C3 | C7:2431 |
| a set of effects | $2F00 | C7:4309 | C7:4277 |
| the samples that stay | $4700 | C7:40B4 | C7:4022 |
| their directory | $1E00 | C7:42B7 | C7:4225 |
| their envelopes | $1F80 | C7:42DD | C7:424B |
| their tunings | $1F00 | C7:42F3 | C7:4261 |

A song brings its own instruments as numbers 32 up, its samples behind the fixed
ones, its sequences and its drum kit. Instrument 16 is the driver's own: a pulse
wave inside its image, which `StepPulseWave` changes by one sample a tick.

## Ports

A command is up to four bytes: the parameters in ports 1 to 3, then the command
in port 0. The driver reads port 0 until two reads agree, takes all four, clears
ports 0 and 1, and answers with the command in port 0, where it stands until the
next tick. Between ticks it looks all the time.

It also looks during a tick, after every track and every voice. A command found
there is answered at once, kept in a queue of sixteen (`QueueCommand`) and run
when the tick's tracks or voices are done (`RunQueuedCommands`). Commands $10 to
$17 and $FE stay in the ports until the driver is free, since data follows them.

| Command | Port 1 | Port 2 | Port 3 | What |
|---|---|---|---|---|
| $10 | song | volume | echo delay | play a song from its first set of tracks; the S-CPU then sends its data |
| $11 | song | volume | echo delay | the same from its second set |
| $14, $15 | song | volume | echo delay | as $10 and $11, but the song now playing is kept aside first |
| $18 | effect | pan | | play a game effect on voices 6 and 7 |
| $19 | effect | pan | | play one on voices 4 and 5 |
| $80 | time | volume | | set or fade all three volumes that follow |
| $81 | time | volume | | the music; at the end of a fade to 0 it stops |
| $82 | time | volume | | the effect on voices 6 and 7; stops likewise |
| $83 | time | volume | | the effect on voices 4 and 5; stops likewise |
| $85 | time | ratio | | $86 and $87 together |
| $86 | time | ratio | | tempo ratio: 0 as written, up to $7F faster, $80 to $FF slower |
| $87 | time | ratio | | pitch ratio of the music, the same way |
| $88 | level | | | how far things have come, 0 to 15: the song's conditional jumps go by it |
| $89 | ratio | | | raise the pitch of the effect on voices 6 and 7; 0 as written, $80 twice as high |
| $8E | loud | | | not 0 doubles the main and the echo volume |
| $F0, $F1 | | | | stop everything; the music |
| $F2 | pair | | | stop an effect: bit 0 clear voices 6 and 7, set voices 4 and 5 |
| $F3 | mono | | | 0 stereo, else mono |
| $F4 | voices | | | silence these voices of the music and no others |
| $F8, $F9 | voices | | | let these be heard again; silence these too |
| $F5 | pause | | | not 0 holds everything, 0 goes on |
| $F6 | fast | | | not 0 runs music and effects as fast as they go |
| $FC | delay | | | echo delay, 0 to 15 times 16 ms |
| $FD | register | value | | write a DSP register |
| $FE | | | | receive data |
| $FF | mode | on | | 1 level report; $F0 back to the boot program |

Other numbers do nothing. They are answered, but for those without a meaning
between $10 and $1F. Times count steps of seven timer ticks, about 37 ms; 0 is
at once.

A song command is answered in port 1 too: with the song's number, or with $FF
when that song is playing already. Then nothing is loaded, the S-CPU's next word
is thrown away and the music goes on (`AnswerSong`).

On every tick the driver puts out:

| Port | Normally | In report mode |
|---|---|---|
| 0 | 0 | a voice's level |
| 1 | steps left of a fade of the music's volume | a voice's level |
| 2 | bits 0 to 3 the song's mark (sequence command $F9), bits 4 to 7 the highest level the song has tested for | a voice's level |
| 3 | bits 4 to 7 the voices the effects have; bits 0 to 3 the song's, voices 4 to 7 folded onto 0 to 3 | a voice's level |

A level has the left side in bits 4 to 6 and the right in bits 0 to 2. Voices 0
to 3 and 4 to 7 take turns, bit 7 set for the second four.

### Sending data

After $10, $11, $14, $15 or $FE the driver takes blocks until it is told to stop.

1. The S-CPU opens a block with an address in ports 2 and 3, a kind in port 1 and a
   count in port 0: the command's number plus one, without bit 7. The driver
   answers with the kind in port 1 and the count in port 0.
2. For each step the S-CPU puts data in the ports and the next count in port 0,
   and waits until the driver answers with that count. Counts run from 0 to $7F
   and round again. At the first step port 1 answers $EE.
3. $E0 in port 0 ends the block and opens the next one in the same step, with its
   kind and address in the other ports. Kind $E0 ends the transfer instead.

| Kind | A step carries |
|---|---|
| 1 | one byte in port 1 |
| 2 | two bytes in ports 1 and 2 |
| 3 | three bytes in ports 1 to 3 |
| 5 | the same, and the music plays on meanwhile |
| 7 | moves within memory: the block's address is the source, then come a target, a length, and the source of the next move |
| others | nothing: the block is skipped, its steps answered |

An address below $1E00 is refused, so data cannot run over the driver. A block for
page $2F stops the effects first. $F0 in port 1 with $FF in port 0 in the middle of
a block means the S-CPU was reset: the driver returns to the boot program.

Kinds 2, 3 and 5 store with absolute addresses that the driver writes into its own
instructions before the block and moves on every 128 or 256 bytes; kind 7 does
the same with its copy loops. `config/ct/spc/patches.csv` names those operands.

### What the S-CPU does with it

The game calls C7:0000 at reset and C7:0004 for a command, which it leaves with
its parameters at $7E:1E00 to $1E03. $10 to $17 load a song: the S-CPU looks which
samples of the song now loaded the new one needs too, closes the gaps between
them with kind 7, sends the missing ones with kind 3, the directory, tunings and
envelopes with kind 2, and the sequences and drum kit. $70 loads one of the two
sets of effects over the other at $2F00, picked by its parameter, with kind 5, so
that the music goes on. $71 puts another sample in the place of the song's
first one. The rest from $18 up it passes on as it is.

## Clocks

Timer 0 ticks every 5.25 ms. On each tick `MainLoop` writes the DSP, puts out the
ports, and then:

- every seventh tick steps the S-CPU's fades (`StepSoundFades`);
- adds the song's tempo, scaled by the S-CPU's ratio, to a byte; each carry is
  one music tick: every music track, then the song's fades;
- adds $81 to a second byte; each carry is one effect tick, for tracks 24 to
  30, voices 4 to 7;
- works out volume and pitch of the voices that sound (`UpdateVoice`). While an
  effect plays, the music's vibrato and tremolo stand still, to save time.

Timer 1, at 16 ms, only measures the echo delay.

## Songs and tracks

A song starts with the address it was written for and an end address, then two sets
of eight track addresses. A track address equal to the end stands for no track.
Where a song lies less where it was written for is added to every address in it.

### Notes

| Byte | What |
|---|---|
| $00 to $A7 | a note: the byte over 14 is the semitone (0 to 11), the rest its length |
| $A8 to $B5 | a tie: the note goes on, the byte less $A8 its length |
| $B6 to $C3 | a rest, the byte less $B6 its length |
| $C4 to $FF | a command |

The 14 lengths are in `NoteLengths`. Command $E8 gives the next event another
length in ticks. A note is keyed off when two ticks are left, unless
`FindNextNote`, which reads ahead through loops and jumps, has found a tie, or a
slur or roll that goes on.

A track with the drum kit switched on plays drums: the semitone picks one of
twelve, and `DrumKit` gives its instrument, the note it is played at, and its pan.

### Commands

| Byte | Parameters | What |
|---|---|---|
| $C4 | volume | track volume, 0 to 127 |
| $C5 | ticks, volume | fade it |
| $C6 | pan | track pan, 0 left, $40 middle, $7F right; not for effects |
| $C7 | ticks, pan | fade it; not for effects |
| $C8 | ticks, semitones | the next note slides by so much |
| $C9 | delay, rate, depth | vibrato; the top two bits of the depth are the shape. For an effect the first byte is its range in semitones less one |
| $CA | | vibrato off |
| $CB | delay, rate, depth | tremolo |
| $CC | | tremolo off |
| $CD | ticks, depth | wander from side to side |
| $CE | | stop that |
| $CF | frequency | noise frequency, 0 to 31; from 32 up a change of it |
| $D0, $D1 | | noise on, off |
| $D2, $D3 | | pitch modulation on, off |
| $D4, $D5 | | echo on, off |
| $D6 | octave | set the octave |
| $D7, $D8 | | octave up, down |
| $D9 | semitones | transpose |
| $DA | semitones | transpose from where it is |
| $DB | amount | detune |
| $DC | instrument | instrument: sample, tuning, envelope |
| $DD, $DE | rate | attack (0 to 15), decay (0 to 7) |
| $DF, $E0 | value | sustain level (0 to 7), sustain rate (0 to 31) |
| $E1 | | the instrument's own envelope again |
| $E2 | count | start of a loop, played once more than the count; 0 loops for ever |
| $E3 | | end of a loop |
| $E4, $E5 | | slur on, off: only the first note is struck |
| $E6, $E7 | | roll on, off: every note is struck, none let go |
| $E8 | ticks | length of the next event |
| $E9, $EA | effect | go on with an effect's first, second sequence |
| $F0 | tempo | tempo |
| $F1 | ticks, tempo | fade it |
| $F2 | volume | echo volume, signed |
| $F3 | ticks, volume | fade it |
| $F4 | volume | volume of the whole song |
| $F5 | pass, address | jump on the given pass of a loop |
| $F6 | address | jump |
| $F7 | ticks, value | echo feedback, signed |
| $F8 | ticks, filter | one of four echo filters |
| $F9 | mark | the mark in port 2, 0 to 15 |
| $FA | level, address | jump if command $88 has set at least this level |
| $FB, $FC | | drum kit on, off |
| $FD | volume | a second volume for a music track, 0 to 127 |
| $EB to $EF, $FE, $FF | | end the track |

A track has four loop slots, used in a ring, so loops go four deep.

## Voices

Eight voices are shared by three layers. The song has all eight. One effect takes one
or both of voices 6 and 7, another one or both of 4 and 5, at the same time. They
take the voice from the song, whose track goes on unheard and gets the voice back
with its next note. `zEffectVoices` says which are taken.

Echo, noise and pitch modulation have a mask for the song and one for the effects; the
DSP gets the song's, less the voices taken, and the effects'. The one noise frequency
is the effects' while an effect uses it.

What a voice plays is worked out from the track's words only when something marks it in
`zVolumeChanged` or `zPitchChanged`:

- Volume: the track's volume with its tremolo, times the S-CPU's volume for the layer.
  A music voice is scaled by its second volume and by the song's too, or is 0 when it is
  silenced. The pan with its pan loop splits it left and right; mono plays both sides
  alike.
- Pitch: note and instrument tuning give the DSP pitch for octave 4, doubled or halved to
  the octave. A slide moves it and vibrato is added. The vibrato's level is a fraction of a
  range worked out with the note, so it is as wide in every octave: a semitone for music, one
  to twelve for an effect. The music is scaled by the pitch ratio, the upper effect
  by its own.

Vibrato, tremolo and pan loop each keep a level and a signed step added every tick and
turned round every so many ticks. A delayed vibrato or tremolo starts at a quarter of its
step and grows.

The registers the driver shadows go to the DSP together at the start of a tick, from
`DspShadowRegisters` and `DspShadowSources`: key on, key off, noise, pitch modulation,
echo switches, echo volume, feedback, filter, flags.

A new echo delay is safe only when the old one and the new one have gone round with echo
writes off. Command $FC stands still for that long. A song command starts the change
before it takes the song's data and counts the time that takes.

## How it differs from Final Fantasy VI's

This is a later version of the driver Final Fantasy VI has. Notes, most sequence commands,
loops, pitch, slides and the shape of an LFO are the same code or nearly. New or changed here:

- commands that come in during a tick are queued instead of waiting for its end;
- effects play in two pairs of voices with a volume each; there are no system sounds built
  into the driver, and an effect's pan is set when it starts;
- music can play on while data comes in; data kinds put their bytes in other ports, counts
  end a block with $E0 instead of $F0, and transfers write their own instructions;
- the drum kit, a track's second volume, jumps by a level instead of by voice, the
  loud mode, the driver's own pulse wave;
- the look-ahead goes through a table of routines and follows a jump by level;
- vibrato scales with the note; two of the older driver's bugs are gone: a delayed tremolo
  grows, and the look-ahead reports an end only for an effect that does not exist;
- a song that is asked for while it plays goes on; the kept song always comes back with a
  fade from $10.

## Oddities kept as they are

- `StopTrack` clears the song's "slur begun" bit for an effect track, not the effects'.
- `FindNextNote` reads an instrument command's parameter as the next event.
- `SetMusicVolume` marks every voice but 7.
- `WorkOutPitch` tests for a negative octave that cannot come out of its division.
- `TurnLfo`: a swing to both sides without a delay only goes up and back.
- `WaitEchoTime` runs the waiting commands from the first on, also when it was called
  by one of them, so those before it run twice. Two different echo delays waiting together
  would start each other over and over until the stack ran out.
- Four one-byte instructions hide in the operand of the instruction before
  them, so that a fall through skips them. The assembly writes the hiding opcode as `db`.

## Checks

    python3 tools/ct/spcmap.py            the map: every byte is code or a table, once
    python3 tools/ct/spcemit.py --check   the assembly is what map, names and headers give
    python3 tools/ct/spcbuild.py          assembles, compares all 7151 bytes
    python3 tools/ct/spcequiv.py          the C against the bytes; writes equiv.json
    python3 tools/ct/spcequiv.py --plant  shows that a planted bug is caught

`spcequiv.py` runs each routine's original bytes in an SPC700 interpreter and its C on the
same made-up states, with a DSP, timers and an S-CPU that sends commands and data. It
compares every access to memory and to the hardware, in order, with the values read and
written, the memory and DSP registers at the end, the way the routine ends, and its results.
Every instruction runs. Of the branches one goes the same way every time: the test for a
negative octave. States that no game can get into are left out: a write into the
driver's code outside the operands it is meant to write, or a stack that runs out. The two
timers' counts are random, so no claim is made about how long anything takes.
`spcmap.py` works out which registers any caller reads after a routine and fails if
`routines.csv` does not declare one of them.
