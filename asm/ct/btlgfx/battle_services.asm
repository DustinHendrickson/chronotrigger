; The battle display's front doors: the jumps other banks come in by, the numbered services, and
; the wait for a frame.

; @routine C1:0000 BattleGfxStartEntry
; WHAT IT DOES: The door by which the field program starts a battle's display.
; HOW: Jumps on.
; WAITS: as the battle's start does.
; Entry: nothing. Exit: nothing.
    %at($C10000, $C10000)
BattleGfxStartEntry:
    jmp.w BattleGfxGoToStart

; @routine C1:0003 BattleGfxServiceEntry
; WHAT IT DOES: The door to the numbered display services, used all through the battle's logic.
; HOW: Jumps on.
; WAITS: as the service does.
; Entry: a, the service's number in the low byte. Exit: the high byte of A and the carry as the
; service leaves them.
    %at($C10003, $C10003)
BattleGfxServiceEntry:
    jmp.w BattleGfxService

; @routine C1:0006 BattleGfxLeaveEntry
; WHAT IT DOES: The door by which the battle goes back to the program that started it.
; HOW: Jumps on. What the battle's start had pushed is pulled over there.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C10006, $C10006)
BattleGfxLeaveEntry:
    jmp.w BattleGfxGoToLeave

; @routine C1:0009 BattleGfxFrameTransferEntry
; WHAT IT DOES: The door to one of the display jobs done in the vertical blank.
; HOW: Jumps on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10009, $C10009)
BattleGfxFrameTransferEntry:
    jmp.w BattleGfxGoToFrameTransfer

; @routine C1:000C BattleGfxFrameSpritesEntry
; WHAT IT DOES: The door to the second of the display jobs done in the vertical blank.
; HOW: Jumps on.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C1000C, $C1000C)
BattleGfxFrameSpritesEntry:
    jmp.w BattleGfxGoToFrameSprites

; @routine C1:000F BattleGfxStartStepEntry
; WHAT IT DOES: The door to the loading of fonts and window tiles, a step at a time, while a
; battle starts.
; HOW: Jumps on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1000F, $C1000F)
BattleGfxStartStepEntry:
    jmp.w BattleGfxGoToStartStep

; @routine C1:0012 BattleGfxMenuStepEntry
; WHAT IT DOES: The door by which the waits of the effect program keep the battle menus alive.
; HOW: Jumps on.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the same two as the menus leave them.
    %at($C10012, $C10012)
BattleGfxMenuStepEntry:
    jmp.w BattleGfxMenuStep

; @routine C1:0015 BattleGfxNothingEntry
; WHAT IT DOES: Nothing. No code is known to come here.
; HOW: Jumps to a return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10015, $C10015)
BattleGfxNothingEntry:
    jmp.w BattleGfxServiceDone

; @routine C1:0018 BattleGfxTextServiceEntry
; WHAT IT DOES: The door to the second, one-entry table of services: splitting up a line of text.
; HOW: Jumps on.
; WAITS: no.
; Entry: a, the service's number. Exit: the high byte of A.
    %at($C10018, $C10018)
BattleGfxTextServiceEntry:
    jmp.w BattleGfxTextService

; @routine C1:001B BattleGfxGoToStart
; WHAT IT DOES: Goes on to the battle's start in another bank.
; HOW: A long jump.
; WAITS: as the battle's start does.
; Entry: nothing. Exit: nothing.
    %at($C1001B, $C1001B)
BattleGfxGoToStart:
    jml BattleGfxOpen

; @routine C1:001F BattleGfxGoToLeave
; WHAT IT DOES: Goes on to the battle's end in another bank.
; HOW: A long jump.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C1001F, $C1001F)
BattleGfxGoToLeave:
    jml BattleGfxClose

; @routine C1:0023 BattleGfxStart
; WHAT IT DOES: Service 0: sets up the whole display of a battle and brings it up.
; HOW: Fills the battle's variables, draws the panel at the bottom, works out where everyone
; stands, readies the sprite table, loads the first picture of every fighter, and starts the
; opening effect. Then it asks over and over whether that is done, and goes on to the last step.
; WAITS: until the opening effect says that it is done.
; Entry: nothing. Exit: the high byte of A and the carry as the last step leaves them.
    %at($C10023, $C10023)
BattleGfxStart:
    jsl BattleGfxStartRecords
    jsr.w BattleGfxDrawPanel
    jsr.w BattleGfxFindAllBoxes
    jsl BattleGfxStartSprites
    jsr.w BattleGfxDrawAllFighters
    jsl BattleGfxScreenLiveEntry
    jsl BattleGfxScreenOpenEntry
.L1:
    jsl BattleGfxScreenMovingEntry
    bne .L1
    jmp.w BattleGfxPartyReadyPose

; @routine C1:0045 BattleGfxService
; WHAT IT DOES: Carries out one of the ten display services by its number: 0 sets up the display,
; 1 puts a character in the line of those who may choose, 2 takes one out, 3 runs one frame of the
; battle, 5 answers a question about where fighters stand, 6 clears the fallen away, 7 finds the
; targets of a group kind; the others play the battle's actions.
; HOW: Twice the number is the index in the table of routines. X, Y and the number come back.
; WAITS: as the service does.
; Entry: a, the number. Exit: the number, with the high byte and the carry the service leaves.
    %at($C10045, $C10045)
BattleGfxService:
    pha
    phx
    phy
    asl a
    tax
    jsr.w (BattleGfxServiceTable,x)
    ply
    plx
    pla

; @routine C1:0050 BattleGfxServiceDone
; WHAT IT DOES: Nothing: the return at the end of the services.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10050, $C10050)
BattleGfxServiceDone:
    rts

; @routine C1:0065 BattleGfxTextService
; WHAT IT DOES: Carries out a service of the second table, which has one entry only.
; HOW: Twice the number is the index in the table of routines.
; WAITS: no.
; Entry: a, the number, 0. Exit: the high byte of A.
    %at($C10065, $C10065)
BattleGfxTextService:
    asl a
    tax
    jsr.w (BattleGfxEmptyService,x)
    rtl

; @routine C1:006D BattleGfxClearFallen
; WHAT IT DOES: Service 6: takes the fighters that have fallen off the field.
; HOW: The work is done in another bank.
; WAITS: as that routine does.
; Entry: the high byte of A. Exit: the high byte of A, and the carry.
    %at($C1006D, $C1006D)
BattleGfxClearFallen:
    jsl BattleGfxRemoveFallen
    rts

; @routine C1:0072 BattleGfxGoToStartStep
; WHAT IT DOES: Goes on to the loading of fonts and window tiles.
; HOW: A long jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10072, $C10072)
BattleGfxGoToStartStep:
    jml BattleGfxStartVramStep

; @routine C1:0076 BattleGfxGoToFrameTransfer
; WHAT IT DOES: Goes on to the first of the vertical blank's display jobs.
; HOW: A long jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10076, $C10076)
BattleGfxGoToFrameTransfer:
    jml BattleGfxBlankTransfers

; @routine C1:007A BattleGfxGoToFrameSprites
; WHAT IT DOES: Goes on to the second of the vertical blank's display jobs.
; HOW: A long jump.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C1007A, $C1007A)
BattleGfxGoToFrameSprites:
    jml BattleGfxFrameWork

; @routine C1:007E BattleGfxWaitFrame
; WHAT IT DOES: Waits until the battle's vertical blank has run once.
; HOW: Raises a flag that the vertical blank takes down, and has the effect program do its
; between-frames step until the flag is down.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1007E, $C1007E)
BattleGfxWaitFrame:
    inc.b battle_frame_awaited
.L1:
    jsl BattleGfxScreenIdleEntry
    lda.b battle_frame_awaited
    bne .L1
    rts

; The jump table of BattleGfxService.
    %at($C10051, $C10051)
BattleGfxServiceTable:
    dw lo16(BattleGfxStart)
    dw lo16(BattleGfxQueueMember)
    dw lo16(BattleGfxRemoveMember)
    dw lo16(BattleGfxFrame)
    dw lo16(BattleGfxShowAction)
    dw lo16(BattleGfxQuestion)
    dw lo16(BattleGfxClearFallen)
    dw lo16(BattleGfxFindGroup)
    dw lo16(BattleGfxPartyVictoryPose)
    dw lo16(BattleGfxPartyEscapePose)

; The jump table of BattleGfxTextService.
    %at($C1006B, $C1006B)
BattleGfxEmptyService:
    dw lo16(BattleGfxSplitMarks)
