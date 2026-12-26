; The scripts of the world map: the interpreter, and its commands for jumping, calling, starting
; and stopping.

; @routine C2:0F63 WorldRunScript
; WHAT IT DOES: The routine of every object that is run by a script: runs its commands
; until one has to wait.
; HOW: A command's byte times two is the offset in the table of 83 routines. Each hands back
; how far the script goes on; 0 means it stops here for this frame and the same command
; runs again in the next. When a command is done its state in the slot is cleared.
; WAITS: no.
; Entry: the object's slot at $4E. Exit: carry set if the script is over and the object
; with it; x as the last command left it.
    %at($C20F63, $C20F63)
WorldRunScript:
    ldx.b world_current_object
    sep #$20
    lda.w world_object_script_bank,x
    sta.b world_script+2
    rep #$20
    lda.w world_object_script,x
    sta.b world_script
.L1:
    lda.b [world_script]
    and.w #$00FF
    asl a
    tax
    jsr.w (WorldScriptCommand,x)
    beq .L2
    clc
    adc.b world_script
    sta.b world_script
    ldx.b world_current_object
    sta.w world_object_script,x
    stz.w world_matrix_d_or_command_state,x
    bra .L1
.L2:
    sep #$20
    rts

; @routine C2:1169 WorldScriptHalt
; WHAT IT DOES: World script command 6: the script stops here for good, its object stays.
; HOW: It asks to stop for this frame, in every frame.
; WAITS: no.
; Entry: nothing. Exit: a is 0 and zero set.
    %at($C21169, $C21169)
WorldScriptHalt:
    tdc
    rts

; @routine C2:11F6 WorldScriptStartScript
; WHAT IT DOES: World script command 9: starts another script in an object of its own.
; HOW: The command holds the script's address and bank. The new object takes over this
; one's place and picture.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the new slot; carry set.
    %at($C211F6, $C211F6)
WorldScriptStartScript:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    jsr.w WorldStartScript
    rep #$20
    lda.w #$0004
    rts

; @routine C2:136A WorldScriptGoTo
; WHAT IT DOES: World script command 26: goes on at another place of the script.
; HOW: The place takes over the pointer, and the interpreter then adds 1, so the command
; holds an address one less than the target.
; WAITS: no.
; Entry: the script at $58. Exit: a, 1 byte on; zero clear.
    %at($C2136A, $C2136A)
WorldScriptGoTo:
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_script
    lda.w #$0001
    rts

; @routine C2:1807 WorldScriptRunRoutine
; WHAT IT DOES: World script command 52: runs a routine of this bank once.
; HOW: The command holds its address.
; WAITS: no.
; Entry: the script at $58; x and the carry go on to the routine. Exit: a, 3 bytes on; x and
; carry as the routine leaves them.
    %at($C21807, $C21807)
WorldScriptRunRoutine:
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_script_routine
    sep #$20
    jsr.w WorldCallScriptRoutine
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1819 WorldCallScriptRoutine
; WHAT IT DOES: Calls the routine a script named.
; HOW: Jumps through the pointer at $5B.
; WAITS: no.
; Entry: x and the carry, handed on. Exit: x and carry as the routine leaves them.
    %at($C21819, $C21819)
WorldCallScriptRoutine:
    jmp.w (world_script_routine)

; @routine C2:181C WorldScriptRunFarRoutine
; WHAT IT DOES: World script command 78: runs a routine of another bank once.
; HOW: The command holds its address and bank. All that the game's scripts name lie in one bank.
; WAITS: no.
; Entry: the script at $58; x and the carry go on to the routine. Exit: a, 4 bytes on; x and
; carry as the routine leaves them.
    %at($C2181C, $C2181C)
WorldScriptRunFarRoutine:
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_script_routine
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    sta.b world_script_routine+2
    jsl WorldCallFarScriptRoutine
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1836 WorldCallFarScriptRoutine
; WHAT IT DOES: Calls the routine in another bank that a script named.
; HOW: Jumps through the long pointer at $5B.
; WAITS: no.
; Entry: x and the carry, handed on. Exit: x and carry as the routine leaves them.
    %at($C21836, $C21836)
WorldCallFarScriptRoutine:
    jml.w [world_script_routine]

; @routine C2:1839 WorldScriptStartObject
; WHAT IT DOES: World script command 53: starts an object that is run by a routine of the
; engine: the leader, a follower, the Epoch and so on.
; HOW: The command holds the routine's address in this bank.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves them.
    %at($C21839, $C21839)
WorldScriptStartObject:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1848 WorldScriptCall
; WHAT IT DOES: World script command 54: runs a piece of script that comes back here.
; HOW: The place after the command is kept in the object's slot, which holds one, so a called
; piece cannot call another. The interpreter adds the 1 taken off the address.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 1 byte on; x, the slot; carry clear
; unless the place wrapped.
    %at($C21848, $C21848)
WorldScriptCall:
    ldx.b world_current_object
    lda.b world_script
    clc
    adc.w #$0003
    sta.w world_try_x,x
    ldy.w #$0001
    lda.b [world_script],y
    dec a
    sta.b world_script
    lda.w #$0001
    rts

; @routine C2:185F WorldScriptReturn
; WHAT IT DOES: World script command 55: goes back to where the piece of script was called.
; HOW: The place kept in the slot, less the 1 the interpreter adds.
; WAITS: no.
; Entry: the slot at $4E. Exit: a, 1 byte on; x, the slot; zero clear.
    %at($C2185F, $C2185F)
WorldScriptReturn:
    ldx.b world_current_object
    lda.w world_try_x,x
    dec a
    sta.b world_script
    lda.w #$0001
    rts

; @routine C2:1A2B WorldScriptHaltAgain
; WHAT IT DOES: World script command 65: the same as command 6.
; HOW: It asks to stop for this frame, in every frame.
; WAITS: no.
; Entry: nothing. Exit: a is 0 and zero set.
    %at($C21A2B, $C21A2B)
WorldScriptHaltAgain:
    tdc
    rts

; @routine C2:1A2D WorldScriptStartScriptInKeptSlot
; WHAT IT DOES: World script command 67: starts another script in one of the four slots that
; run before all others.
; HOW: The command holds the script's address and bank.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the new slot; carry set.
    %at($C21A2D, $C21A2D)
WorldScriptStartScriptInKeptSlot:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    jsr.w WorldStartScriptInKeptSlot
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1A43 WorldScriptStartObjectInKeptSlot
; WHAT IT DOES: World script command 66: starts an object that is run by a routine of the
; engine, in one of the four slots that run before all others.
; HOW: The command holds the routine's address in this bank.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves them.
    %at($C21A43, $C21A43)
WorldScriptStartObjectInKeptSlot:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    jsr.w WorldStartObjectInKeptSlot
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1C81 WorldScriptEnd
; WHAT IT DOES: World script command 82: the script is over and its object goes.
; HOW: Carry set goes all the way up to the loop over the objects, which frees the slot.
; WAITS: no.
; Entry: nothing. Exit: a is 0, zero and carry set.
    %at($C21C81, $C21C81)
WorldScriptEnd:
    tdc
    sec
    rts

; The jump table of WorldRunScript.
    %at($C20F91, $C20F91)
WorldScriptCommand:
    dw lo16(WorldScriptResetObject)
    dw lo16(WorldScriptSetColours)
    dw lo16(WorldScriptSetLayer)
    dw lo16(WorldScriptUpload)
    dw lo16(WorldScriptColours)
    dw lo16(WorldScriptOpenMap)
    dw lo16(WorldScriptHalt)
    dw lo16(WorldScriptSetTile)
    dw lo16(WorldScriptTakeOver)
    dw lo16(WorldScriptStartScript)
    dw lo16(WorldScriptClearField)
    dw lo16(WorldScriptCountFieldUp)
    dw lo16(WorldScriptCountFieldDown)
    dw lo16(WorldScriptSetField)
    dw lo16(WorldScriptSetFieldBits)
    dw lo16(WorldScriptClearFieldBits)
    dw lo16(WorldScriptClearByte)
    dw lo16(WorldScriptCountByteUp)
    dw lo16(WorldScriptCountByteDown)
    dw lo16(WorldScriptSetByte)
    dw lo16(WorldScriptSetByteBits)
    dw lo16(WorldScriptClearByteBits)
    dw lo16(WorldScriptCopyFieldToByte)
    dw lo16(WorldScriptCopyByteToField)
    dw lo16(WorldScriptCopyField)
    dw lo16(WorldScriptCopyByte)
    dw lo16(WorldScriptGoTo)
    dw lo16(WorldScriptLoop)
    dw lo16(WorldScriptIfFieldZero)
    dw lo16(WorldScriptIfFieldNotZero)
    dw lo16(WorldScriptIfFieldNot)
    dw lo16(WorldScriptIfField)
    dw lo16(WorldScriptIfFieldBits)
    dw lo16(WorldScriptIfNoFieldBits)
    dw lo16(WorldScriptIfByteZero)
    dw lo16(WorldScriptIfByteNotZero)
    dw lo16(WorldScriptIfByteNot)
    dw lo16(WorldScriptIfByte)
    dw lo16(WorldScriptIfByteBits)
    dw lo16(WorldScriptIfNoByteBits)
    dw lo16(WorldScriptFadeOut)
    dw lo16(WorldScriptFadeIn)
    dw lo16(WorldScriptIntoBlocks)
    dw lo16(WorldScriptFromBlocks)
    dw lo16(WorldScriptSetPlace)
    dw lo16(WorldScriptSkipByte)
    dw lo16(WorldScriptSetSpeedAcross)
    dw lo16(WorldScriptSetSpeedDown)
    dw lo16(WorldScriptSetPicture)
    dw lo16(WorldScriptMoveFrames)
    dw lo16(WorldScriptScrollMap)
    dw lo16(WorldScriptSendTiles)
    dw lo16(WorldScriptRunRoutine)
    dw lo16(WorldScriptStartObject)
    dw lo16(WorldScriptCall)
    dw lo16(WorldScriptReturn)
    dw lo16(WorldScriptWait)
    dw lo16(WorldScriptShowFrames)
    dw lo16(WorldScriptStopIfOlder)
    dw lo16(WorldScriptSound)
    dw lo16(WorldScriptSoundOther)
    dw lo16(WorldScriptSongIfFree)
    dw lo16(WorldScriptDrawLayer)
    dw lo16(WorldScriptGoToAcross)
    dw lo16(WorldScriptGoToDown)
    dw lo16(WorldScriptHaltAgain)
    dw lo16(WorldScriptStartObjectInKeptSlot)
    dw lo16(WorldScriptStartScriptInKeptSlot)
    dw lo16(WorldScriptPlaceOn)
    dw lo16(WorldScriptPlaceOff)
    dw lo16(WorldScriptAddToField)
    dw lo16(WorldScriptTakeFromField)
    dw lo16(WorldScriptAddToByte)
    dw lo16(WorldScriptTakeFromByte)
    dw lo16(WorldScriptSong)
    dw lo16(WorldScriptSoundAny)
    dw lo16(WorldScriptIfByteBelow)
    dw lo16(WorldScriptIfByteFrom)
    dw lo16(WorldScriptRunFarRoutine)
    dw lo16(WorldScriptCopyTiles)
    dw lo16(WorldScriptShowTile)
    dw lo16(WorldScriptScrollLayer)
    dw lo16(WorldScriptEnd)
