# The menus, lot E: touch

`menu_touch.c` has no routine of the original in it. It is all there is of fingers in the menus: MenuReadButtons asks MenuTouchHand once a frame, and that answers as the pad would, with the hand's place, a button or a direction. MenuTouchGame says which controls
stand beside the picture.

## What is done with a finger

- **Everywhere.** A touch counts where it is lifted. What is chosen without harm is taken at once: a member, a word, a place to wear something, yes or no, a letter. Where it matters what is taken (a thing, a technique, somebody to be healed, a setting, a saved game,
  a ware, the battle mode) the first touch leads the hand there, which shows what it is, and a touch where the hand is takes it. A finger that stays takes the hand along.
- **Lists** go along with the finger, and by a window more behind a quick one; a touch stops them. The hand comes back to the row of the window it was on. A finger that has stayed first goes through the rows, and the list goes on at its first and last row.
- **First screen.** The six pictures: the hand goes with the finger, and lifting it opens. A swipe sideways goes to the next choice, a touch on the panel opens the present one.
- **Equipment.** A member, then a place, then the thing. A swipe goes to the next member. The list beside the places can be touched before it is open; the member's window goes back.
- **The bag.** A second touch on a thing uses it, or shows its facts. Held for a moment it is taken hold of, and let go on another it changes places with that; let go where it was it stays taken, and the next touch says where to. The control Move takes hold as well.
  The word at the right sorts. A touch beside those to be healed closes their window.
- **Techniques.** A member, then a technique, then whom it is for. A swipe, or a touch on the words, goes to single, double or triple ones, from the list too.
- **Settings.** The signs are touched. The speeds, the colour and the gauge's form are touched where they stand at the right and follow the finger; the hand goes there and comes back by itself. A line of the player's own buttons is touched for the next button;
  Done, a touch elsewhere on the screen or going to another line keeps what was changed, Back does not. Reset gives all of them the standard layout again.
- **Order and exchange.** A member is taken and let go on another, or both are touched one after the other. Let go anywhere else, everything stays.
- **Shop.** Words, wares, members and places are touched, whichever of them is on. How many: a finger sideways counts by one, up and down by ten, and so do the controls; Done buys or sells.
- **Names.** The hand goes with the finger, and the letter it is lifted from is written. In Japanese a stroke up or down turns the page. A touch on the name brings the system's keyboard.
- **Saved games.** New Game and New Game + are touched each by itself. Delete is there while the hand is on a saved game.

## How it is made

- **place_groups** has what belongs together among the hand's places, and how far around the hand a finger means it. Where the hand stands is asked of hand_places in each frame. `place_in_use` says which places have anything now.
- **step_touches** has a row for each step that waits for the player: its groups, swipes and controls. A step without a row does nothing for a finger. Using an item has no step of its own (`step_meant`).
- **An errand** is what takes more than a frame. The hand is led in one frame and confirm is pressed in the next, because the steps go by what the hand was on before. An errand looks at how things stand and does the next thing; a new finger, another screen or a second
  gone by ends it.
- **Ways** (`find_way`) lead to what is seen but belongs to another step. The button that leads there is pressed and the touch is kept until its step has come.
- **Lists** are moved by pushing the hand against their edge, so every screen moves its own list. With more than two rows to go repeat_afresh leaves the gliding out.
- **A finger that comes and goes** while windows glide counts when the step asks again, unless that is more than twelve frames later.

## What others have to know

- A new step that waits for the player needs a row in step_touches; a list needs its first row in sight in place_groups and its end in list_end.
- The controls are worked out in MenuTouchHand, so MenuTouchGame changes nothing.
- Move (BUTTON_Y) and, among the player's own buttons, Done (BUTTON_A) are read from `pad_touched(0)`, for the pad has no such button there.
- Reset (SPOT_RESET, BUTTON_START) is only on the page of the player's own buttons and gives them the standard layout. A second touch on the buttons' sign puts the standard one in force and keeps the player's own.
