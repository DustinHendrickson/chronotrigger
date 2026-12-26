; Waiting for frames in the battle's graphics, and what is spread over them: sounds the effects ask
; for, the pause, and large transfers to video memory in parts. The frame's work in the vertical
; blank clears a mark; the program outside of it sets the mark and waits.

; @routine CD:3B5F BattleGfxPlayAskedSound
; WHAT IT DOES: Plays the sound an effect has asked for, if there is one.
; HOW: The request is a mark, the sound and its place between the speakers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD3B5F, $CD3B5F)
BattleGfxPlayAskedSound:
    lda.w effect_sound_wait
    beq .L1
    stz.w effect_sound_wait
    lda.w effect_sound
    ldx.w effect_sound_place
    jmp.w BattleGfxPlaySound
.L1:
    rts

; @routine CD:3B71 BattleGfxPlaySound
; WHAT IT DOES: Plays a sound.
; HOW: Gives the order to the sound program.
; WAITS: only as far as the sound program does.
; Entry: the sound, its place between the speakers ($80 is the middle). Exit: nothing.
    %at($CD3B71, $CD3B71)
BattleGfxPlaySound:
    sta.w sound_value_1
    lda.b #$18
    sta.w sound_command
    txa
    sta.w sound_value_2
    jsl SoundDoorRequest
    rts

; @routine CD:3B82 BattleGfxWaitRasterLine
; WHAT IT DOES: Waits until the picture is drawn down to a line, and to the end of the line's drawing.
; HOW: Waits for the vertical blank to be over and then, line by line, for the end of each horizontal
; blank, and looks at the line counter. Only the counter's lower byte is looked at.
; WAITS: for the raster line.
; Entry: the line. Exit: nothing.
    %at($CD3B82, $CD3B82)
BattleGfxWaitRasterLine:
    sta.b screen_scratch
.L1:
    lda.l HVBJOY
    bmi .L1
.L2:
    lda.l HVBJOY
    and.b #$40
    beq .L2
.L3:
    lda.l HVBJOY
    and.b #$40
    bne .L3
    lda.l SLHV
    lda.l STAT78
    lda.l OPVCT
    cmp.b screen_scratch
    bcc .L3
    rts

; @routine CD:3E3B BattleGfxWaitFrames
; WHAT IT DOES: Waits a number of frames while the battle menus go on.
; HOW: Waits for one frame at a time; 0 counts as 256.
; WAITS: that many frames.
; Entry: the frames in the low byte; the high byte and the carry only pass through. Exit: the high byte
; and the carry as the menus leave them.
    %at($CD3E3B, $CD3E3B)
BattleGfxWaitFrames:
    pha
    jsr.w BattleGfxWaitFrameWithMenus
    pla
    dec a
    bne BattleGfxWaitFrames
    rts

; @routine CD:3E44 BattleGfxHoldWhilePaused
; WHAT IT DOES: Holds the battle while the game is paused.
; HOW: Stops the music, waits frame by frame until the pause is over, and lets the music go on. The
; frame's work reads the button that sets and ends the pause.
; WAITS: until the pause is over; not at all without one.
; Entry: nothing. Exit: nothing.
    %at($CD3E44, $CD3E44)
BattleGfxHoldWhilePaused:
    lda.w battle_paused
    beq .L3
    lda.b #$F5
    sta.w sound_command
    sta.w sound_value_1
    sta.w play_time_stopped
    jsl SoundDoorRequest
.L1:
    inc.w frame_wait_mark
.L2:
    lda.w frame_wait_mark
    bne .L2
    lda.w battle_paused
    bne .L1
    stz.w play_time_stopped
    lda.b #$F5
    sta.w sound_command
    stz.w sound_value_1
    jsl SoundDoorRequest
.L3:
    rts

; @routine CD:3E75 BattleGfxWaitFrameWithMenus
; WHAT IT DOES: Waits a frame and then lets the battle menus do a step.
; HOW: Two calls.
; WAITS: one frame, longer in a pause.
; Entry: only the high byte of the accumulator, and the carry. Exit: the same two as the menus leave
; them.
    %at($CD3E75, $CD3E75)
BattleGfxWaitFrameWithMenus:
    jsr.w BattleGfxEffectWaitFrame
    jsl BattleGfxMenuStepEntry
    rts

; @routine CD:3E7D BattleGfxEffectWaitFrame
; WHAT IT DOES: Waits a frame, and prints a letter of an explanation if one is being printed.
; HOW: Sets a mark that the frame's work in the vertical blank clears.
; WAITS: one frame, longer in a pause.
; Entry: only the high byte of the accumulator, and the carry. Exit: the low byte as it was; the high
; byte and the carry as the printing leaves them.
    %at($CD3E7D, $CD3E7D)
BattleGfxEffectWaitFrame:
    pha
    inc.w frame_wait_mark
.L1:
    jsr.w BattleGfxHoldWhilePaused
    lda.w frame_wait_mark
    bne .L1
    jsr.w BattleGfxPrintHelpLetter
    pla
    rts

; @routine CD:3E8E BattleGfxSendToVideoMemory
; WHAT IT DOES: Copies bytes to video memory.
; HOW: With the last DMA channel.
; WAITS: no; it has to be called in the vertical blank.
; Entry: the source's bank and address, the word of video memory; the number of bytes in a scratch
; word. Exit: nothing.
    %at($CD3E8E, $CD3E8E)
BattleGfxSendToVideoMemory:
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    sty.w VMADDL
    stx.w A1T7L
    sta.w A1B7
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.b screen_scratch
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    plb
    rts

; @routine CD:3EB4 BattleGfxSendAskedPart
; WHAT IT DOES: Sends the part of a large transfer that is waiting, if there is one.
; HOW: Belongs to the frame's work; clears the mark the waiting program looks at.
; WAITS: no.
; Entry: a byte that is handed on. Exit: that byte, or the low byte of the target.
    %at($CD3EB4, $CD3EB4)
BattleGfxSendAskedPart:
    lda.w transfer_part_waits
    beq .L1
    ldx.w transfer_part_size
    stx.b screen_scratch
    ldx.w transfer_source
    ldy.w transfer_target
    lda.w transfer_source_bank
    jsr.w BattleGfxSendToVideoMemory
    stz.w transfer_part_waits
.L1:
    rts

; @routine CD:3ECE BattleGfxSendInPartsFar
; WHAT IT DOES: The transfer in parts for callers in other banks.
; HOW: Calls it.
; WAITS: a frame for each part.
; Entry: the bank in the low byte, the source, the target. Exit: 0 and the carry of the last sum.
    %at($CD3ECE, $CD3ECE)
BattleGfxSendInPartsFar:
    jsr.w BattleGfxSendInParts
    rtl

; @routine CD:3ED2 BattleGfxSendInParts
; WHAT IT DOES: Sends a large block to video memory in parts, one a frame.
; HOW: Waits for a transfer already under way, then leaves each part to the frame's work: 1 KB, or 4 KB
; while the frame's work leaves out the sprites and tile maps for it. A mark says that the transfer is
; under way, so that nobody else starts one.
; WAITS: a frame for each part.
; Entry: the bank in the low byte, the source, the word of video memory; the number of bytes in a
; scratch word. Exit: 0, and the carry, which is set if the last part was a full one.
    %at($CD3ED2, $CD3ED2)
BattleGfxSendInParts:
    inc.w transfer_busy
    phx
    phy
    pha
    ldx.b shake_setting
    phx
.L1:
    lda.w transfer_part_waits
    beq .L2
    jsr.w BattleGfxWaitFrameWithMenus
    bra .L1
.L2:
    plx
    stx.w transfer_size_left
    pla
    sta.w transfer_source_bank
    ply
    sty.w transfer_target
    plx
    stx.w transfer_source
    stz.w transfer_last_part
.L3:
    lda.w long_transfer
    beq .L7
    rep #$20
    lda.w transfer_size_left
    cmp.w #$1000
    beq .L4
    bcc .L4
    lda.w #$1000
    sta.w transfer_part_size
    bra .L5
.L4:
    sta.w transfer_part_size
    inc.w transfer_last_part
.L5:
    tdc
    sep #$20
    inc.w transfer_part_waits
.L6:
    jsr.w BattleGfxWaitFrameWithMenus
    lda.w transfer_part_waits
    bne .L6
    rep #$20
    lda.w transfer_source
    clc
    adc.w #$1000
    sta.w transfer_source
    lda.w transfer_target
    clc
    adc.w #$0800
    sta.w transfer_target
    lda.w transfer_size_left
    sec
    sbc.w #$1000
    sta.w transfer_size_left
    bra .L11
.L7:
    rep #$20
    lda.w transfer_size_left
    cmp.w #$0400
    beq .L8
    bcc .L8
    lda.w #$0400
    sta.w transfer_part_size
    bra .L9
.L8:
    sta.w transfer_part_size
    inc.w transfer_last_part
.L9:
    tdc
    sep #$20
    inc.w transfer_part_waits
.L10:
    jsr.w BattleGfxWaitFrameWithMenus
    lda.w transfer_part_waits
    bne .L10
    rep #$20
    lda.w transfer_source
    clc
    adc.w #$0400
    sta.w transfer_source
    lda.w transfer_target
    clc
    adc.w #$0200
    sta.w transfer_target
    lda.w transfer_size_left
    sec
    sbc.w #$0400
    sta.w transfer_size_left
.L11:
    tdc
    sep #$20
    lda.w transfer_last_part
    bne .L12
    jmp.w .L3
.L12:
    stz.w transfer_busy
    rts
