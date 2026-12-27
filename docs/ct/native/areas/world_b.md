# The world maps, lot B: the Epoch and its screens

Routines without a native form:

- `C2:6F33` WorldMultiplySigned: the needle is turned in float
- `C2:4A58` WorldTilesBelowPlace: WorldGroundBelow (walker_steps.c)
- `C2:5699` WorldPlaceNameDraw, its copies to video memory: the letters are written into the tiles themselves
- `C2:63DF` to `C2:65B2` WorldBuildEraPicture, WorldSampleTiles, WorldSampleBit, WorldDrawEraPicture, WorldDrawEraBlock, WorldSendEraTileMap: WorldDrawPlane (map_draw.c) has the whole world as one plane

## How the parts lie together

- **The Epoch's states** are EpochState in world_craft.h. WorldEpochNotePlace writes where it is into `game.travel.epoch`, and the fractions of a dot into
  `world_epoch_part`, so that the shadow goes along evenly. WorldEpochCanLand and WorldDactylsCanLand are the rules for landing, for the buttons and for the touch controls.
- **The dial**: `world_dial` has the era the needle rests on (`era`, for the signs), the one it goes to (`goes_to`, `goal`, `speed`) and its angle. The needle runs first of
  all the dial's objects, so that the signs go by what it says in the same frame. Whether an era is the party's own is asked by its place, not by its number: the party can be in a
  world that the dial does not have. After a choice the needle takes nothing more.
- **The needle** is window 0 with edges in fractions. The edges next to its first and last corner are a hair wide, and give it its points.
- **The ripple** and **the era's map** are laid anew in each frame for all rows that are seen; **the tilted ground** only when its script draws, and so for all rows
  there can be.
- **The era's map** has no sea: the original left its colours out (0x0F, 0x2F and 0x24 to 0x2B, in world 0x1F3 0x40 to 0x4E), and the backdrop's blue is what is seen there. WorldDrawPlane draws all,
  and era_map.c takes those colours out of the plane's tiles. The tilted ground keeps them. The colours are those the world opened with.
- **The backdrop** goes from black to the brightest blue once, 32 shades of 7 lines. A high picture has the first shade above and the last one below. Its lines are of the fixed colour, which
  WorldShowLines leaves alone as long as no script has light by lines.
- **The place's name** and the era's are written by the same writer, `world_name_writer`: after the era's map the place's name is written again (`place_name_again`).
- **In another language** WorldScreenLanguageChanged writes the dial's sprite tiles or the era's name again.
- **Touch**: an era's target is a square of 24 dots about its sign's place. A tap on the party's own era is refused, as the button is. "Go" is there while the needle rests on another era.
