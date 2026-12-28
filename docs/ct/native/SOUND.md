# The sound

`src/sound/sound.h` is the door for the rest of the game. Behind it the rules of the original's sound program run on the audio
thread as native C and play a synthesizer of the game's own.

| File | What |
|---|---|
| `sound/sound.h` | the commands by name, the requests, and what the game hears back |
| `sound/sound_request.c`, `song_play.c`, `sound_start.c` | the game's side: a request becomes a message |
| `sound/message.h` | the messages, and the one small answer that comes back |
| `sound/driver/*.c` | the rules, file by file as in the record: tracks, notes, slides, vibrato, fades, songs, effects |
| `sound/synth.c` | the voices, at 96,120 Hz: samples, envelopes, noise, pitch bent by another voice, echo |
| `sound/sound_state.c` | the sound's part of the quick save |
| `data/sound_tables.h`, `tools/convert/sound.py` | songs and effects as events, instruments as 16-bit sound |

## Time

A step is due every 5.25 ms, which is 168 frames of 32,040 a second: both went by one clock in the original. `sound_mix` counts the
frames it makes and runs a step whenever they are used up, so that no clock of the computer comes into it. A tempo is added to
a clock at each step, and each time that runs over there is a music tick. The effects have a clock of their own at a fixed
tempo. The game's fades go on every seventh step.

The original did not always get done in time. A step that took longer than 5.25 ms held up the next, which then began at once;
where two beats of the clock had gone by meanwhile, one of them was lost. So the songs with the most going on are played a little
slower than they are written, and 0x47 clearly slower for some seconds. That is the pace they are known by. How long a step
took is worked out from what goes on in it, in clocks of the sound processor as they are counted in its program
(`driver/main.c`, `driver/tracks.c`): so much for the step itself, for each track, event, fade and voice, for each turn of a
vibrato or tremolo, and for each volume and pitch that changes. The effects are not counted, so they never slow a song down.

The fast staff roll sets the sound program's timer to its shortest. A song that begins ends the fast forward but not the short
timer, so its steps last just as long as their work, and the staff roll's music plays more than twice as fast as it is written.

The voices get their new pitches one after the other within a step, some half a millisecond apart, at the times that count
gives. It is heard where several voices play the same in different octaves: moved a little against each other they do not all add
up, as they would if they changed together.

## Requests and answers

A request is a message in a queue; nobody waits. The game asks four things of the sound: the steps left of a fade of the
music, the song's mark, which of its tracks still play, and whether an effect sounds. The sound program puts them into eight
bytes after each step, with the number of the last message it has carried out. Until that is the last one sent, the game's
side answers with what the messages under way will make of it (`SoundOutlook`), so that an answer is right at once.

Which song plays, which is kept aside and which set of effects is there is known to the sound program itself. A song that is
asked for while it plays goes on.

## Data

A track is a list of events of 12 bytes. Jumps, loops and tracks that go on with an effect name the event by its number. The
first event of all is an end of a track, for a track that has to stop. The samples are written out as 16-bit values, with as
many passes of their loop as it takes until the loop comes out the same again. The songs, their settings and drum kits, the
effects and the instruments are the same in both versions; the American one has two songs more, so its record serves both
languages.

## No limits of the console

**Voices.** The original has eight for all. An effect took one or two of them from the song, on one of two lines: voices 6 and
7, or 4 and 5. Here the song has its eight, and every effect has two of its own: there is a slot for each of the 256 effects on
each of the two lines, 512 in all. An effect started again on its line takes its own slot, and the two sets of effects are never
there together, since a change of the set ends the effects of the one before. So there is no effect without a slot, and none is
ever dropped or ends for want of one. Only slots in use cost any work. What that changes:

- No part of the song falls silent under an effect. Its vibrato and tremolo do not stand still meanwhile, its noise keeps its
  own rate, and no note after an effect is struck where a slur should carry it.
- An effect that comes to its end by itself is left to it, whatever starts after it. Before, the next one on its line cut
  it off.
- An effect begins with the next tick. Before, it always waited one more, for the voice it took to fall silent. Now it does so
  only when it is started again while its own voices still sound.

**The sound memory.** Every sample, all songs and both sets of effects are always there.

- Nothing is sent, so there is no silence before a song, and nothing waits for a transfer.
- Any sample can take the place of a song's first one (`SOUND_OTHER_SAMPLE`). Before, one longer than that was refused.
- The effects sound right under song 63 too, whose data was longer than its room and lay over theirs.

**The highest sound.** The original made one frame of sound 32,040 times a second, so it had nothing above 16 kHz. An
instrument is a sample, and a note played faster than its sample was recorded has more to it than that: 28 hundredths of
what the songs play, by loudness, in their first half minute. In the original that did not only get lost. It folded back
down as tones that are in no instrument, some as loud as the note.

The frame is still what everything goes by: envelopes, pitches, steps, the echo's length. But the engine takes three
frames of sound for each (`mix_fine`), and a voice is read there too, by the engine's curve (`nshvc_sound_curve`): the
original's soft bell, ended where the sample's own sound ends. So a note has all that is in its sample, and nothing
that is not. Up to 8 kHz the songs together are as they were to a tenth of a decibel; a song made of very high notes, as
0x43, loses the false low ones. The noise has nothing between its values, so it is a wave through them. The movies' sound,
recorded at 37,800 Hz, is heard whole as well.

**The echo's memory.** A new length of the echo made the sound program wait and empty it. Now what is on its way in the echo is
still heard, at its own time, and what comes after goes in at the new length (`synth_echo_length`).

**Time.** All that is due in a step is done in it, however much that is. A command never waits for the end of a transfer, and
the echo's length changes at once.

**The queue of requests** holds 4096 from one look at it to the next, 190 times a second, where the game sends a few in a frame. It
is emptied as well when there is nothing to hear the sound with. So no request is lost.

**The pause.** The original's could only stop the envelopes: samples and echo ran on unheard, a note just struck was lost, and
an effect asked for meanwhile was not played. The game never uses it, but the pause screen does. Here all of it stands still,
faded out and in within 8 ms, and goes on from the same place.

### What still ends an effect

These belong to the game and not to the machine:

- the same effect started again on its line, which starts anew
- effect 0xFF, a stop, or a fade to nothing, for a line
- the start of a song and a change of the set of effects, for both lines
- the next effect on its line, for the 68 effects of the two sets that have no end of their own. The game counts on it, and
  they would sound for ever. The converter finds them by following their loops.

### What else stays

- Only the upper voice of an effect can be bent, by the lower one of the same effect and by nothing else.
- The song is held within the loudest a stream can be by itself, and each effect by itself, so that a loud effect does not
  change the song in the mix.
- The song's eight tracks, its pace in steps, the four places for loops in a track, one song kept aside at a time, and the
  highest pitch of a voice are what the music was written with. None of them leaves anything of it out.

The two lines still have a volume each, and the upper one its pitch. There is one echo for all, as there was.

## The original's faults that are kept

- An instrument command that the look ahead meets counts as a note, so that a tie behind it does not hold the note before it
  (`FindNextNote`).
- A vibrato or tremolo to both sides without a delay only goes up and back (`TurnLfo`).
- A vibrato at its full depth turns over at its very top to as much below the note.
- A volume of the music that is set at once is heard in the song's last track only with its next change, or when the upper
  line's volume is set with it (`SetVolumes`).
- A fade upwards can end one short of the volume it was to reach (`fade_start`).
- The loud mode turns over an echo from half its volume up (`echo_level`), and a voice that its tremolo takes past the
  loudest a side can be is turned over there (`WriteVoice`).
- A song that begins leaves what it does not set itself as the song before had it: the volumes and sides of its tracks, the
  echo, and fades of these that are under way.
- The song kept aside always comes back with a fade from a sixteenth of its volume.
- The staff roll's fast steps, as above.
- Song 19 names an instrument that is not there just before its drums begin. No note is played with it.

## Mono

`SOUND_MONO` is the player's setting. Mono plays both sides alike, at the volume of a voice in the middle.

## The quick save

Everything the rules and the synthesizer keep is in one group of the state (`system/state.h`). When a pause begins the sound
program puts a copy of it aside; the quick save takes that, with what the game's side knows of it. After loading the sound
program takes the copy up again and goes on in the middle of the note. Without a copy the last song asked for begins anew.
