# world, lot A: the party and the Dactyls

What the files of this lot leave out, what they do otherwise, and what the rest of the world has to know of them. The rest is in [world.md](world.md).

## Routines without a native form

- `C2:1919` WorldScriptSongDone: the length of a script's command; steps have none
- `C2:2ED9` WorldOrderSound: the one waiting order for the sound program; SoundRequest takes every request at once

## Merged

Their tags stand over the function that does their work.

- What a table of routines led to, by the craft or by how the party travels, is a `switch` or an `if` in one function: the leader's (`leader_walk.c`, `leader_boarding.c`), the followers' (`follower_walk.c`, `follower_boarding.c`), getting on and off (`travel_change.c`), what is underfoot (`leader_place_triggers.c`).
- A follower's two states for a leg across and a leg up or down are one, FOLLOWER_WALKS, on foot and on the way to a craft: WorldFollowerWalks. Which leg it is on is told by its speed.
- The plan is two values: `walk.across_first` and `walk.legs`.
- `C2:4A58` WorldTilesBelowPlace is in `walker_steps.c`, beside the four tiles round a place.
- The music's fading out and in are one state: the song and the volume are asked for in the same frame.

## What the objects keep where

- `numbers[NUMBER_WHICH]`: 1 or 2, for the first or second follower, the Dactyl under them and its shadow. The scripts that start them set it.
- `numbers[NUMBER_STEPS]`: the pictures count a walker's steps in it; its lowest bit is the foot the next walking picture begins with. So a walker's scripts leave it alone.
- `game.travel.wings` has the followers' Dactyls in dots, `world_wings_exact` with the fraction, so that their shadows go along evenly.
- `world_map.frames_still` is set to 0 in the frame in which the leader or the leader's Dactyl sets out.

## Otherwise than in the record

- The Dactyl's test for a place to land looks at the four tiles round it. The record looks at the two below them as well, but there they are never looked up for a Dactyl and are always free. So the places where one can land are the same.
- A follower's tiles on its way, all distances and the test whether two things touch go round the world.
- An object is put just below the picture's last line, wherever that is, and counts as on the screen as far as the picture reaches.
- An event, an exit or a mark is found by the leader's big tile; of several at one place the first that is on counts.
