# The movies

The PlayStation version of 1999 has movies that the original does not. The native game plays them where that version does,
if the player has its disc. Without the disc it is whole without them.

Only the movies are taken from the disc, by `native/ct/tools/convert/movies.py`, sector for sector into files of their own
beside `game.dat`. The disc is the American one of Final Fantasy Chronicles (Rev 1). None of its files, and no picture from
them, is part of this repository.

| Movie (`movie/movie.h`) | On the disc | Beside game.dat | Frames | Time | What it shows |
|---|---|---|---|---|---|
| `MOVIE_OPENING` | `OP.STR` | `opening.str` | 2345 | 2:36 | the opening, up to the game's name |
| `MOVIE_ROBO` | `M1.STR` | `robo.str` | 335 | 0:22 | the dome in the future: the robot is found, Lucca takes up her tool |
| `MOVIE_REPTITES` | `M2.STR` | `reptites.str` | 545 | 0:36 | Reptites all round Crono; Ayla leaps in |
| `MOVIE_MASAMUNE` | `M3.STR` | `masamune.str` | 965 | 1:04 | Frog raises the Masamune, and the mountain splits |
| `MOVIE_MAGUS` | `M4.STR` | `magus.str` | 695 | 0:46 | Frog goes through the dark, flames light at his sides, Magus stands at the altar |
| `MOVIE_DACTYLS` | `M5.STR` | `dactyls.str` | 530 | 0:35 | the Dactyls come to the peak and carry all to the lair |
| `MOVIE_EPOCH` | `M6.STR` | `epoch.str` | 350 | 0:23 | the Epoch is boarded and takes off |
| `MOVIE_OCEAN_PALACE` | `M7.STR` | `ocean_palace.str` | 785 | 0:52 | Crono stands up against Lavos |
| `MOVIE_ENDING` | `ENOSP1.STR` | `ending.str` | 2390 | 2:39 | the wedding, what became of the others, the child in the wood |
| `MOVIE_ENDING_LAST` | `ENOSP2.STR` | `ending_last.str` | 470 | 0:31 | the year 1005: the kingdom's end, the sword taken |
| `MOVIE_ENDING_WRITTEN` | `ESP1.STR` | `ending_written.str` | 2390 | 2:39 | the wedding, with that version's staff in Japanese |
| `MOVIE_ENDING_LAST_WRITTEN` | `ESP2.STR` | `ending_last_written.str` | 470 | 0:31 | the year 1005, with what happens in Japanese |

The two of the end are on the disc with writing and without. A game in Japanese shows those with it, a game in English
those without. `ocean_palace.str` has a page of Japanese text in its pictures, on the American disc too.

## The form

All are alike: frames of 320 by 240, 15 a second, packed as the PlayStation's own decoder wants them (version 2), ten
sectors a frame at 150 sectors a second. The last of every eight sectors is sound: stereo, 37800 Hz, four bits a value. A
frame shows for four updates. The picture is on rows 30 to 207; those above and below it are black and are not drawn.

`movie_stream.c` reads a file on and tells frames from sound, `movie_frame.c` and `movie_sound.c` unpack them, and
`movie_smooth.c` takes the traces of the packing out. The disc's own data is what is played: nothing is converted
beforehand.

## Drawn larger

The picture is 320 by 178 dots. On macOS and iOS, **Pause → Cinematics** changes Cinematic Quality.
High uses a 160-channel Metal model and Medium uses 96 channels. Original shows the decoded picture
without smoothing, neural enlargement, sharpening or grain. Changes take effect when playback resumes.

**First launch with the movies installed.** The game tries High first, then Medium. It warms up on frame 60
of the opening and times frames 61 through 64, including unpacking, smoothing, inference and colour conversion.
Each must take at most 50 ms, leaving a quarter of the 15 fps interval for other work. If neither passes,
the game selects Original. It saves the choice in `cinematic.sav` beside the settings. Removing just that
file repeats the test. A manual choice overrides the test and persists across launches.

**Training.** In the existing `build/ct/movie-net` MLX workspace, run
`python3 ../../../native/ct/tools/movie_library.py`. It uses the native `look` decoder, scene list
`parts.json`, `net7.py`, `teach.py`, teacher weights and `shared.safetensors`. It samples up to three
frames per scene across all twelve files and holds one frame per file out of this training run.
The best of two epochs at 96 channels seeds the 160-channel model. Then run
`python3 ../../../native/ct/tools/movie_temporal.py` for four epochs per width. Keep those checkpoints for the sequence run below.
The game embeds both exports. It never trains during startup or playback.

The training run used 4,200 crops and 48 validation crops. Mean validation loss against the teacher
was 0.04038 for the shared 16-channel starting model, 0.03885 for Medium and 0.03816 for High.
These figures measure the training objective. The scene-specific CPU tables below use a separate test.

**Temporal stability.** The second run uses 1,160 crops of three consecutive frames and 152 validation
crops from scenes held out of this stage. It penalizes changes in quiet areas while preserving colour,
gradients and contrast from the original checkpoints. Epoch three gave the best combined score at both widths.

At playback, `movie_temporal.c` searches up to three source pixels in each direction for matching 8×8 blocks.
It blends the two brightness inputs only where both brightness and colour agree. Large changes, scene
boundaries, seeks, a change of model and a change of film discard history. The startup test includes this work.

The following values measure brightness jitter before the final shader, in levels out of 255. Each crop uses
the difference between the middle picture and the average of its neighbours, weighted towards quiet pixels
using the same source mask for every comparison. The source brightness plane scored 1.33 at native resolution.

| Model | Before | Training alone | Training and motion filtering |
|---|---:|---:|---:|
| Medium | 2.17 | 2.13 | 1.74 |
| High | 2.14 | 2.09 | 1.71 |

To reproduce the comparison from the MLX workspace after training, run

```sh
cc -O3 -dynamiclib -I../../../native/ct/src -I../../../../nativeshvc/include \
  ../../../native/ct/src/movie/movie_temporal.c -o temporal/filter.dylib
python3 ../../../native/ct/tools/movie_temporal.py --evaluate
```

### Sequence training for the shipped Metal weights

Run these commands from the same MLX workspace. The reference pass runs the game’s motion filter
on 385 seven-frame clips from the twelve movies. The first two frames establish history. For each
remaining frame it averages four Real-ESRGAN predictions after reversing the horizontal and vertical
flips. In the two versions of each ending, overlapping scenes stay in the same split.

```sh
python3 ../../../native/ct/tools/movie_reference.py
python3 ../../../native/ct/tools/movie_sequence.py
python3 ../../../native/ct/tools/movie_sequence.py --refine
python3 ../../../native/ct/tools/movie_sequence.py --select
python3 ../../../native/ct/tools/movie_sequence.py --select --test
```

The first pass trains on 313 clips and scores 37 validation clips after each epoch. It stopped after
12 epochs per width, five epochs past the best combined validation score. The next eight epochs start
from the best reconstruction and put more weight on quiet regions. The selection step checks eleven
blends using only validation scores. High uses 20% of the first pass and 80% of the refinement.
Medium uses the refinement alone. Copy `sequence/selected/cWIDTH/library.bin` to
`native/ct/models/cWIDTH.bin` for widths 96 and 160 before building.

The final test used 35 clips reserved for this stage. Earlier checkpoints may have seen frames from
these scenes. These numbers compare the previously shipped temporal models with the selected ones
using identical motion filtering and unsharpened model output. Jitter is the RMS brightness change
relative to the average of the two neighbouring frames, weighted toward quiet areas. Brightness error
is the mean absolute difference from the four-view reference. Both use a scale of 0 to 255.

| Tier | Previous jitter | Selected jitter | Previous brightness error | Selected brightness error |
|---|---:|---:|---:|---:|
| High | 1.082 | 0.982 | 2.748 | 2.676 |
| Medium | 1.099 | 0.999 | 2.812 | 2.723 |

From `native/ct`, run `sh tests/movie_playback.sh` with the disc assets installed for a separate
native test. It decodes 26 frames per file and measures the last 24, including conversion to RGB.
Each row gives the movie number, brightness jitter and horizontal edge contrast. These use brightness
alone for the mask. Timing excludes presentation. Run with the training process stopped.

**Enhanced playback**

1. A seven-layer network draws the picture at four times its size while the preceding frame shows.
   Metal Performance Shaders Graph runs the convolutions on Apple devices. Other hosts use the
   scene-specific C implementation in `movie_net.c` and `movie_net_weights.h`.
2. **The GPU makes it as large as the window, along its edges**, and a little sharper (`shaders/movie.shade`, after the first
   pass of AMD's FidelityFX Super Resolution 1.0).
3. Medium and High use a sharpening strength of 0.32 and skip the animated grain so a held picture stays
   still. The CPU path retains its original sharpening and 24 Hz grain.

## CPU playback on other hosts

**What the net has learnt.** It began as ArtCNN C4F16 DS, which draws clean lines, by way of the net that the Final Fantasy
VII port's films were taught with, and was then taught on these movies by the example of a net a hundred times as large
(Real-ESRGAN's realesr-general-x4v3), which cannot keep up in a game. That was done once, beforehand: neither the converter
nor the game does any of it. The large net shifts light and colour a little, so its examples were held to the disc's where
the picture is even. There are 19 tables of numbers, each for the scenes it draws best. They change at the cuts; where one
scene turns into another without a cut the two are mixed over ten frames. The frames with Japanese writing were taught too;
where there is none, the movies with writing use the tables of those without.

**How near it comes.** 330 frames were kept out of the teaching and drawn by the game's own code. All of them are nearer to
the large net's than evenly enlarged ones: 34.1 dB on the average against 27.4 for the brightness, 42.4 against 39.3 for the
colour. Over all 12,270 frames of the twelve movies a picture is never more than 1.5 of 255 shades lighter or darker than
the disc's.

**What it costs.** A frame is 20 ms of work on an M4 Pro, shared by two threads, of the 67 it shows. The game's own thread
spends about half a millisecond on a picture. When frames have to be waited for too long, ten more than not, the net rests,
and the GPU makes the first step too, a little softer. The net is then tried on a frame now and then that is not shown, and
comes back when three in a row were quick. With one core alone it is never used, nor in a window no wider than 640.

## Showing one

`Flow MoviePlay(Movie movie)` is all that the rest of the game calls. The picture that is there goes dark, a step a
frame, the sound is held, the movie plays, and then picture and sound are as they were. The A button, or a touch, skips
it: it fades out in half a second. The touch controls show the arrow that goes on with a dialogue meanwhile. The pause
screen stops a movie, and a quick save goes on in the middle of it.

It is over at once, in the same frame, when the movie's file is not there, and in the scenes that the title runs by itself
while nobody touches it (story byte 0x62 counts those), except for the opening.

## Where each belongs

Every movie comes just before the scene of the original that shows the same, and that scene plays after it as ever. The
places are given by the event script's number, the place, the object and its function, and the command in front of which
the call belongs, by its address in work RAM (`script_data` is $7F:2001) and its bytes. They are the same in both
languages.

| Movie | Script, place | Object, function | In front of | What is there |
|---|---|---|---|---|
| `MOVIE_OPENING` | $046, $1B1 | 0, 0 | $7F:2060 `FF 02` | the title scene, when it comes by itself; behind `EA 00` |
| `MOVIE_ROBO` | $15B, $0E2 | 8, 3 | $7F:2C68 `02 04 36` | the function's first command: all go to the robot, "Lucca: Let me get to work now, okay?" |
| `MOVIE_REPTITES` | $16C, $111 | 6, 4 | $7F:2528 `EB 20 00` | the function's first command: the music goes, Ayla comes |
| `MOVIE_MASAMUNE` | $025, $0A3 | 0, 0 | $7F:2438 `02 0A 38` | behind Frog's vow (`04 0A 37`): he raises the sword |
| `MOVIE_MAGUS` | $0FD, $0AC | 9, 1 | $7F:24E9 `87 01` | the function's first command: "Frog: Magus!!" |
| `MOVIE_DACTYLS` | $17E, $127 | 1, 1 | $7F:22D8 `5A 93` | all have mounted, the picture has gone (`F0 04`), and the flight over the world follows |
| `MOVIE_EPOCH` | $0A3, $0F3 | 16, 4 | $7F:278D `56 09 CD 00` | the picture is dark (`F0 01`); this way is gone on the first flight alone |
| `MOVIE_OCEAN_PALACE` | $0E3 to $0E6, $1A3 to $1A7 | 22, 3 | $7F:3116 `E3 00` | the function's first command: Crono steps out before Lavos |
| `MOVIE_ENDING`, then `MOVIE_ENDING_LAST` | none | scenes 10 and 14 | $7E:9314 (Japanese: $7E:92A4) `FD` | the ending flight's own script, where it stands still for good behind the staff roll |

What the record says for certain is what each scene shows, and so which movie belongs to it. The very frame at which the
PlayStation version changes to a movie is in its program, not in the record. For most the scene has one place that fits.
For three it has more than one: `MOVIE_ROBO` could also come as the dome is entered for the first time, `MOVIE_MAGUS` as
his dark hall is, and `MOVIE_ENDING_LAST` by itself elsewhere behind the end.


## Testing the quality setting

From `native/ct`, run the simulated timing and preference checks without a GPU.

```sh
cc -DCT_MOVIE_METAL -Isrc -I../../../nativeshvc/include tests/movie_quality.c src/movie/movie_quality.c -o build/test-quality
build/test-quality
```
