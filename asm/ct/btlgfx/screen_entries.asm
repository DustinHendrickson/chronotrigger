; The list of entries at the head of the battle's screen bank: other banks call these, each goes on to its
; routine.

; @routine CD:0000 BattleGfxScreenStartEntry
; WHAT IT DOES: Starts the battle's screen: colours, layers and the frame routines.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: nothing. Exit: nothing.
    %at($CD0000, $CD0000)
BattleGfxScreenStartEntry:
    jmp.w BattleGfxScreenStart

; @routine CD:0003 BattleGfxScreenLiveEntry
; WHAT IT DOES: Lets the frame routine do its whole work from the next frame on.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: nothing. Exit: nothing.
    %at($CD0003, $CD0003)
BattleGfxScreenLiveEntry:
    jmp.w BattleGfxScreenLive

; @routine CD:0006 BattleGfxScreenEndEntry
; WHAT IT DOES: Ends the battle on the screen and goes over to what comes after it.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a, of which only the high byte counts. Exit: nothing.
    %at($CD0006, $CD0006)
BattleGfxScreenEndEntry:
    jmp.w BattleGfxEndBattle

; @routine CD:0009 BattleGfxScreenWorkEntry
; WHAT IT DOES: Does the screen's work of a frame that need not wait for the vertical blank.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a, of which only the high byte counts, and carry. Exit: both as the work leaves them.
    %at($CD0009, $CD0009)
BattleGfxScreenWorkEntry:
    jmp.w BattleGfxScreenWork

; @routine CD:000C BattleGfxScreenOpenEntry
; WHAT IT DOES: Opens the battle windows from the edges of the picture.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD000C, $CD000C)
BattleGfxScreenOpenEntry:
    jmp.w BattleGfxOpenWindows

; @routine CD:000F BattleGfxScreenCloseEntry
; WHAT IT DOES: Closes the battle windows. Nothing is known to use this entry; the end of the battle calls
; the routine itself.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: nothing. Exit: nothing.
    %at($CD000F, $CD000F)
BattleGfxScreenCloseEntry:
    jmp.w BattleGfxCloseWindows

; @routine CD:0012 BattleGfxScreenMovingEntry
; WHAT IT DOES: Tells whether the battle windows still open or close.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: nothing. Exit: true when they stand still.
    %at($CD0012, $CD0012)
BattleGfxScreenMovingEntry:
    jmp.w BattleGfxWindowsStandStill

; @routine CD:0015 BattleGfxFourSpriteSetsEntry
; WHAT IT DOES: Loads the four sprite sets of an action.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the action's number of sprite sets. Exit: A's high byte.
    %at($CD0015, $CD0015)
BattleGfxFourSpriteSetsEntry:
    jmp.w BattleGfxLoadFourSpriteSets

; @routine CD:0018 BattleGfxScreenEffectEntry
; WHAT IT DOES: Starts a screen effect and goes on without waiting for it.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the effect's number. Exit: A's high byte.
    %at($CD0018, $CD0018)
BattleGfxScreenEffectEntry:
    jmp.w BattleGfxStartScreenEffect

; @routine CD:001B BattleGfxScreenShakeEntry
; WHAT IT DOES: Starts a shaking of the screen.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD001B, $CD001B)
BattleGfxScreenShakeEntry:
    jmp.w BattleGfxScreenShakeStart

; @routine CD:001E BattleGfxMessageStayEntry
; WHAT IT DOES: Shows a battle message and goes on. Nothing is known to use this entry.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the message. Exit: nothing.
    %at($CD001E, $CD001E)
BattleGfxMessageStayEntry:
    jmp.w BattleGfxMessageStay

; @routine CD:0021 BattleGfxMessageEntry
; WHAT IT DOES: Shows a battle message and waits until it has been read.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the message. Exit: A's high byte and carry.
    %at($CD0021, $CD0021)
BattleGfxMessageEntry:
    jmp.w BattleGfxMessage

; @routine CD:0024 BattleGfxDissolveEntry
; WHAT IT DOES: Makes a defeated enemy dissolve.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the battler. Exit: A's high byte.
    %at($CD0024, $CD0024)
BattleGfxDissolveEntry:
    jmp.w BattleGfxDissolveBattler

; @routine CD:0027 BattleGfxTechHelpEntry
; WHAT IT DOES: Shows the explanation of a tech above the windows.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the tech and carry. Exit: A's high byte and carry.
    %at($CD0027, $CD0027)
BattleGfxTechHelpEntry:
    jmp.w BattleGfxTechHelp

; @routine CD:002A BattleGfxTwoSpriteSetsEntry
; WHAT IT DOES: Loads the two sprite sets of an action.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the action's number of sprite sets. Exit: A's high byte.
    %at($CD002A, $CD002A)
BattleGfxTwoSpriteSetsEntry:
    jmp.w BattleGfxLoadTwoSpriteSets

; @routine CD:002D BattleGfxHelp11Entry
; WHAT IT DOES: Shows battle message 11, the explanation of an item, above the windows.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a what is explained and carry. Exit: A's high byte and carry.
    %at($CD002D, $CD002D)
BattleGfxHelp11Entry:
    jmp.w BattleGfxHelpMessage11

; @routine CD:0030 BattleGfxHelp12Entry
; WHAT IT DOES: Shows battle message 12, a second kind of explanation, above the windows.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a what is explained and carry. Exit: A's high byte and carry.
    %at($CD0030, $CD0030)
BattleGfxHelp12Entry:
    jmp.w BattleGfxHelpMessage12

; @routine CD:0033 BattleGfxEnemySpeechEntry
; WHAT IT DOES: Shows a line of an enemy's speech.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: a the line. Exit: A's high byte.
    %at($CD0033, $CD0033)
BattleGfxEnemySpeechEntry:
    jmp.w BattleGfxEnemySpeech

; @routine CD:0036 BattleGfxScreenIdleEntry
; WHAT IT DOES: Holds the battle while a full screen effect has the machine to itself.
; HOW: Goes on to the routine that does it.
; WAITS: as the routine it goes to.
; Entry: nothing. Exit: nothing.
    %at($CD0036, $CD0036)
BattleGfxScreenIdleEntry:
    jmp.w BattleGfxHoldForFullScreen

; @routine CD:0039 BattleGfxScreenStart
; WHAT IT DOES: Starts the battle's screen.
; HOW: Calls the routine in the other bank that does it.
; WAITS: as that routine does.
; Entry: nothing. Exit: nothing.
    %at($CD0039, $CD0039)
BattleGfxScreenStart:
    jsl BattleGfxStartScreen
    rtl

; @routine CD:003E BattleGfxScreenShakeStart
; WHAT IT DOES: Starts a shaking of the screen.
; HOW: Calls the routine in the other bank that does it; the kind of shaking lies in work RAM.
; WAITS: no.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD003E, $CD003E)
BattleGfxScreenShakeStart:
    jsl BattleGfxScreenOrder
    rtl
