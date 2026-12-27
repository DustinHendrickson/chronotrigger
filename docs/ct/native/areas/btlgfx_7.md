# The battle's display, lot 7 (touch): what is decided

`battle_touch.c` has no routine of the original in it, so none is without a native form. What a touch does stands in [TOUCH.md](../TOUCH.md), "In a battle"; here is how
it is done and what goes beyond that.

## How it reaches the menu

- **It never gives an order.** It moves the cursors of the menu and adds BUTTON_A or BUTTON_B to `battle_buttons.presses`. The menu's next turn, every fourth frame, deals with
  them as with the pad's.
- **One press at a time.** Until the menu has dealt with a button that was added here nothing more is moved. A finger that is lifted meanwhile is dealt with afterwards.
- **A finger belongs to what it came down on**: the commands, a list, the targets, and the member whose they are. When another of these has come under it, it does nothing more.
- **What takes more than one turn** waits in `later`: back from a target to a line of the list behind it, for example. It goes back a step in each turn and then does what the touch
  was for. After a second, or when the member has lost the turn, it is dropped.

## Commands

- A touch on a command in another member's open window makes that window the active one and chooses there.
- An enemy touched at the commands begins an attack with the hand at that enemy. A second touch strikes. As with the pad's own button for it, the command that is kept for the next
  turn stays.

## Lists

- A finger that has gone 8 lines takes the list along, a line for each 12 it goes, which is how far apart the lines are seen. A quick one leaves it rolling; the next finger stops it
  and does nothing else.
- The items can be drawn up to the last one there is. The pages, and the pad, go on behind it, where the list has room.
- The techniques have pages by touch, which the pad has not.
- Both buttons for the pages are there as soon as a list is longer than its window, also at its ends, so that the others do not move under the thumb.

## Targets

- **One target** is taken by one touch: the hand goes there while the finger lies on it, and lifting it strikes. A finger drawn off all targets takes nothing.
- **An area round the one that is aimed at** (reaches 0B, 0C, 0D, 0F, 12, 1A) is shown first: a touch aims, the hands show who is in it, and one more on the same enemy, or Done,
  strikes.
- **A group that cannot be changed** wants a touch on any of it, or Done.
- A member is a target on the line of the panel too, when the panel is seen.
- A touch on the windows behind the choice, or on another member whose turn it is, gives the choice up and does what it does there.
- A fighter is where the sprites are, with the place where the hand points and the box the fighter stands in for those that are part of the ground's
  picture; 16 dots beside it still count. The nearest counts, of two the smaller, and else the one in front.

## The controls

- **Run** is there also while an action is shown, so that a finger that holds it need not be lifted and put down again. It is not there where nobody can run.
- **The arrow** is there only for a message that waits for the player. It takes the place of Done, and what it confirms is taken off the menu's presses, so that it does not also
  choose something. A touch on the band does the same, and one anywhere while nobody has a window.
- `free_from` and `free_to` leave the band's lines out whether it is shown or not, so that the buttons stay where they are when a message comes.
