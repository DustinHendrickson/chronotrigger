# The menus (src/ct/menu), the core: routines without a native form

Each is merged into the routine named, or left out for the reason given. Those of the lots are in menu_a.md to menu_d.md ([menu_lots.md](menu_lots.md)).

- `C2:8000` MenuOpenEntry: a door for other banks; MenuOpen is called by its name
- `C2:8002` MenuReadPadEntry: the same for MenuReadPad
- `C2:8006` MenuReadPadFar: the same
- `C2:8004` MenuFieldHelperEntry: a door to the thirteen jobs, each of which has its own name in menu.h
- `C2:800A` MenuFieldHelperFar: the same
- `C2:8C36` MenuFieldJob: the switch over those jobs' numbers
- `C2:8C4D` MenuFieldJobDone: the end of that switch
- `C2:8C5A` MenuFieldJobNothing: for numbers that are no job
- `C2:8CCE` MenuOrderDone: a shared way back; merged into MenuTakeFromParty and its neighbours
- `C2:832F` MenuStartField: sent the program into the field; MenuOpen answers MENU_GAME_BEGINS, and GameMain goes on
- `C2:821E` MenuTaskPause: is flow_wait; MenuTaskPauseFrames waits longer
- `C2:8472` MenuTimerInterrupt: did nothing
- `C2:ED6F` MenuCommandRecord: copied a command's bytes; the converter has made records of them (`menu_commands`)
- `C2:F362` MenuCommandBytesWide: the same with 16 bit registers
- `C2:8395` MenuQueueCount: counted copies that waited; nothing waits
- `C2:83A2` MenuQueueFree: found room for one more
- `C2:86A9` MenuSendColours: colours are changed in `picture.colours`
- `C2:8A96` MenuUnusedReturn: nothing reaches it
- `C2:8B85` MenuHandPlace: merged into the drawing of each hand
- `C2:8BA6` MenuTimesFour: turned a hand's number into the place of its sprite
- `C2:E97C` MenuPadTask: no slot ever ran it; MenuReadButtons is called by the steps
- `C2:EA27` MenuCursorEntry: is `hand_places[menu_cursor]`
- `C2:EFD3` MenuTextNothing: no text has its code; MenuTextCode reads on
- `C2:F00E` MenuTextPastTwo: stepped over what a code had read; merged into MenuTextCode
- `C2:F01E` MenuTextPastFour: the same
- `C2:F0C1` MenuTextHex: no text has its code
- `C2:F227` MenuHexWrite: for that code alone
- `C2:F24C` MenuHexDigitsWrite: the same
- `C2:F269` MenuHexDigitWrite: the same
- `C2:EAD6` MenuSoundAsked: asked the sound program twice in a frame; SoundRequest takes every request
- `C2:9512` MenuClearMemory: cleared the pages; merged into MenuTransfersReset
- `C2:9542` MenuLoadTiles: tools/convert/menu_pictures.py has made the tiles
- `C2:960B` MenuUnpackTiles, `C2:9653` MenuFillUpperPlanes, `C2:9678` MenuFillThirdPlane: the same
- `C2:962E` MenuFillFourthPlane: the same; for a window design that is chosen, too
- `7E:9690` MenuBlockMove: is memcpy
- `FF:FBD3` MenuSaveSlotFind: is `saved[place]`

Left out besides:

- The game's reset with L, R, Select and Start (in `C2:840E` MenuVerticalBlank): closing the window or the pause screen does that.
- The stray bytes behind the last window of the equipment screen's list of commands: they drew nothing.
