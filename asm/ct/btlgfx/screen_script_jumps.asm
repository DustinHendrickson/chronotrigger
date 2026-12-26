; Full-screen effects of battle, script opcodes: jumps, loops and calls. Most jumps go a number of
; bytes back, and so make a loop that waits for something, one step at a time.
; 
; `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
; part of the indexes made from operands.

; @routine CD:17E5 BattleGfxScreenBackUntilSignal
; WHAT IT DOES: Screen script opcode: goes back until the signal of the special effects comes.
; HOW: The operand is the number of bytes. The signal is cleared either way.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD17E5, $CD17E5)
BattleGfxScreenBackUntilSignal:
    lda.w script_signal
    bne .L1
    lda.b [screen_script_pointer]
    tax
    stx.b screen_scratch
    rep #$20
    lda.b screen_script_pointer
    sec
    sbc.b screen_scratch
    sta.b screen_script_pointer
    tdc
    sep #$20
.L1:
    stz.w script_signal
    rts

; @routine CD:1813 BattleGfxScreenBackWhileLoading
; WHAT IT DOES: Screen script opcode: goes back while graphics asked for are not loaded yet.
; HOW: The operand is the number of bytes.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD1813, $CD1813)
BattleGfxScreenBackWhileLoading:
    lda.w extra_tiles_wanted
    beq .L1
    lda.b [screen_script_pointer]
    tax
    stx.b screen_scratch
    rep #$20
    lda.b screen_script_pointer
    sec
    sbc.b screen_scratch
    sta.b screen_script_pointer
    tdc
    sep #$20
.L1:
    rts

; @routine CD:1A51 BattleGfxScreenGoBack
; WHAT IT DOES: Takes the script back by the second operand; the end of two conditional jumps.
; HOW: The number is a byte below the accumulator's high byte.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1A51, $CD1A51)
BattleGfxScreenGoBack:
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    tax
    stx.b screen_scratch
    rep #$20
    lda.b screen_script_pointer
    sec
    sbc.b screen_scratch
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:1A66 BattleGfxScreenBackUntilWide
; WHAT IT DOES: Screen script opcode: goes back until a circle has grown to its full radius.
; HOW: Operands: the circle, the number of bytes. The full radius is one of the shared variables.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD1A66, $CD1A66)
BattleGfxScreenBackUntilWide:
    lda.b [screen_script_pointer]
    tax
    lda.w circle_radius,x
    cmp.w script_variables+14
    beq .L1
    jmp.w BattleGfxScreenGoBack
.L1:
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:1A7A BattleGfxScreenBackUntilGone
; WHAT IT DOES: Screen script opcode: goes back until a circle has shrunk to nothing.
; HOW: Operands: the circle, the number of bytes.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD1A7A, $CD1A7A)
BattleGfxScreenBackUntilGone:
    lda.b [screen_script_pointer]
    tax
    lda.w circle_radius,x
    beq .L1
    jmp.w BattleGfxScreenGoBack
.L1:
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:1ABE BattleGfxScreenJumpByHighNibble
; WHAT IT DOES: Screen script opcode: jumps by the upper four bits of a shared variable.
; HOW: The operand is the variable; a list of addresses follows it.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1ABE, $CD1ABE)
BattleGfxScreenJumpByHighNibble:
    lda.b [screen_script_pointer]
    tax
    lda.w script_variables,x
    and.b #$F0
    lsr a
    lsr a
    lsr a
    bra BattleGfxScreenJumpFromList

; @routine CD:1ACB BattleGfxScreenJumpByLowNibble
; WHAT IT DOES: Screen script opcode: jumps by the lower four bits of a shared variable.
; HOW: The operand is the variable; a list of addresses follows it.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD1ACB, $CD1ACB)
BattleGfxScreenJumpByLowNibble:
    lda.b [screen_script_pointer]
    tax
    lda.w script_variables,x
    and.b #$0F
    asl a

; @routine CD:1AD4 BattleGfxScreenJumpFromList
; WHAT IT DOES: Goes on at an address from the list behind the opcode's operand.
; HOW: One less than the address is stored, as the engine adds 1 after every opcode.
; WAITS: no.
; Entry: twice the entry's number. Exit: 0.
    %at($CD1AD4, $CD1AD4)
BattleGfxScreenJumpFromList:
    rep #$20
    inc a
    tay
    lda.b [screen_script_pointer],y
    dec a
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:1B5E BattleGfxScreenJumpIfSpecialEnemy
; WHAT IT DOES: Screen script opcode: jumps if the battle has a special enemy of the first kind, one
; whose colours lie among the background's.
; HOW: The operand is the address. The top bit of the kind, which stops the sparing of its colours,
; does not matter here.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD1B5E, $CD1B5E)
BattleGfxScreenJumpIfSpecialEnemy:
    lda.w special_enemy_kind
    and.b #$7F
    cmp.b #$01
    beq BattleGfxScreenJump
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:1B6D BattleGfxScreenJump
; WHAT IT DOES: Screen script opcode: jumps.
; HOW: The operand is the address, a word.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1B6D, $CD1B6D)
BattleGfxScreenJump:
    rep #$20
    lda.b [screen_script_pointer]
    dec a
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:1E07 BattleGfxScreenBackWhileColors
; WHAT IT DOES: Screen script opcode: goes back while one of the last four colour changes still runs.
; HOW: The operand is the number of bytes. Their mode bytes are all 0 once they are through.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD1E07, $CD1E07)
BattleGfxScreenBackWhileColors:
    lda.w colour_change_entries+36
    ora.w colour_change_entries+24
    ora.w colour_change_entries+12
    ora.w colour_change_entries
    beq .L1
    lda.b [screen_script_pointer]
    tax
    stx.b screen_scratch
    rep #$20
    lda.b screen_script_pointer
    sec
    sbc.b screen_scratch
    sta.b screen_script_pointer
    tdc
    sep #$20
.L1:
    rts

; @routine CD:2518 BattleGfxScreenBackUntilVariable
; WHAT IT DOES: Screen script opcode: goes back until a shared variable is no longer 0.
; HOW: Operands: the variable, the number of bytes. So a screen script waits for an animation script.
; WAITS: no; the script goes round once a step.
; Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
    %at($CD2518, $CD2518)
BattleGfxScreenBackUntilVariable:
    lda.b [screen_script_pointer]
    tax
    lda.w script_variables,x
    bne .L1
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    tax
    stx.b screen_scratch
    rep #$20
    lda.b screen_script_pointer
    sec
    sbc.b screen_scratch
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts
.L1:
    ldy.b screen_script_pointer
    iny
    sty.b screen_script_pointer
    rts

; @routine CD:2EA2 BattleGfxScreenLoopStart
; WHAT IT DOES: Screen script opcode: starts a counted loop.
; HOW: The operand is how often to repeat; 1 is added, as the first time counts too. One loop a
; script, no loop inside a loop.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2EA2, $CD2EA2)
BattleGfxScreenLoopStart:
    ldx.b screen_script_record
    lda.b [screen_script_pointer]
    inc a
    sta.w script_loop_count,x
    rep #$20
    lda.b screen_script_pointer
    sta.w script_loop_start,x
    tdc
    sep #$20
    rts

; @routine CD:2EB5 BattleGfxScreenLoopEnd
; WHAT IT DOES: Screen script opcode: the end of a counted loop.
; HOW: Back to the start while times are left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2EB5, $CD2EB5)
BattleGfxScreenLoopEnd:
    ldx.b screen_script_record
    dec.w script_loop_count,x
    beq .L1
    ldy.w script_loop_start,x
    sty.b screen_script_pointer
    rts
.L1:
    ldy.b screen_script_pointer
    dey
    sty.b screen_script_pointer
    rts

; @routine CD:2EC8 BattleGfxScreenFrameLoopStart
; WHAT IT DOES: Screen script opcode: starts a counted loop that shows other tile maps each time.
; HOW: As the plain loop, and the script's frame offset starts at 0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2EC8, $CD2EC8)
BattleGfxScreenFrameLoopStart:
    ldx.b screen_script_record
    lda.b [screen_script_pointer]
    inc a
    sta.w script_loop_count,x
    rep #$20
    lda.b screen_script_pointer
    sta.w script_loop_start,x
    tdc
    sep #$20
    stz.w script_frame_offset,x
    rts

; @routine CD:2EDE BattleGfxScreenFrameLoopEnd
; WHAT IT DOES: Screen script opcode: the end of a counted loop that shows other tile maps each time.
; HOW: While times are left it goes back to the start with the frame offset one higher; at the end
; the offset is 0 again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2EDE, $CD2EDE)
BattleGfxScreenFrameLoopEnd:
    ldx.b screen_script_record
    dec.w script_loop_count,x
    beq .L1
    ldy.w script_loop_start,x
    sty.b screen_script_pointer
    inc.w script_frame_offset,x
    rts
.L1:
    stz.w script_frame_offset,x
    ldy.b screen_script_pointer
    dey
    sty.b screen_script_pointer
    rts

; @routine CD:2F4E BattleGfxScreenCall
; WHAT IT DOES: Screen script opcode: calls a part of the scripts.
; HOW: The operand is the address, a word. One place to come back to is kept, so a part cannot call
; another.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2F4E, $CD2F4E)
BattleGfxScreenCall:
    ldx.b screen_script_record
    rep #$20
    lda.b screen_script_pointer
    inc a
    sta.w script_return_place,x
    lda.b [screen_script_pointer]
    dec a
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; @routine CD:2F61 BattleGfxScreenReturn
; WHAT IT DOES: Screen script opcode: goes back behind the last call.
; HOW: The kept place is the last byte of the call, and the engine adds 1.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD2F61, $CD2F61)
BattleGfxScreenReturn:
    ldx.b screen_script_record
    rep #$20
    lda.w script_return_place,x
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts
