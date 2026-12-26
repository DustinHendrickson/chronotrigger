; track_jumps.asm: loops and jumps in a track, and their twins for the
; look-ahead, which move zPointer and zPeekDepth and leave the track alone.
;
; A track has four loop slots and uses them in a ring; its depth is the
; number of the slot in use among those of all tracks, or, before its
; first loop, the last slot number of the ring's start.

org !AT_PlayEffectTrack1

; @routine SPC:1BA8 PlayEffectTrack1
; WHAT IT DOES: Sequence command $E9: goes on with the first track of a game effect.
; HOW: Falls into GoToEffectTrack with offset 0.
; WAITS: no.
; Entry: X the track, A the effect. Exit: X kept; true when the track ended.
PlayEffectTrack1:
    mov y,#$00
    bra GoToEffectTrack

; @routine SPC:1BAC PlayEffectTrack2
; WHAT IT DOES: Sequence command $EA: goes on with the second track of a game effect.
; HOW: Falls into GoToEffectTrack with offset 2.
; WAITS: no.
; Entry: X the track, A the effect. Exit: X kept; true when the track ended.
PlayEffectTrack2:
    mov y,#$02

; @routine SPC:1BAE GoToEffectTrack
; WHAT IT DOES: Moves a track to one of an effect's two sequences.
; HOW: The address from EffectTracks becomes the track's position. An address of 0 ends
; the track through EndTrack.
; WAITS: no.
; Entry: X the track, A the effect, Y 0 or 2. Exit: X kept; true when the track ended.
GoToEffectTrack:
    call FindEffectTrack
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
    mov a,y
    bne .done
    jmp EndTrack
.done:
    ret

; @routine SPC:1BBC FindEffectTrack
; WHAT IT DOES: Finds the sequence of one of an effect's two tracks.
; HOW: Four bytes an effect in EffectTracks; the address is worked out in zPointer2.
; WAITS: no.
; Entry: A the effect, Y 0 or 2. Exit: YA the sequence's address, X kept.
FindEffectTrack:
    mov !zPointer2+1,#$00
    asl a
    rol.b !zPointer2+1
    asl a
    rol.b !zPointer2+1
    mov.b !zPointer2,a
    mov a,y
    mov y,#!EffectTracks>>8
    addw ya,!zPointer2
    movw !zPointer2,ya
    mov y,#$00
    mov a,(!zPointer2)+y
    push a
    inc y
    mov a,(!zPointer2)+y
    mov y,a
    pop a
    ret

; @routine SPC:1BD9 PeekEffectTrack1
; WHAT IT DOES: The look-ahead's $E9: the track goes over to an effect's first sequence.
; HOW: The effect from the sequence, then PeekEffectTrack with offset 0.
; WAITS: no.
; Entry: Y 0, zPointer after the command. Exit: as PeekEffectTrack.
PeekEffectTrack1:
    mov a,(!zPointer)+y
    bra PeekEffectTrack

; @routine SPC:1BDD PeekEffectTrack2
; WHAT IT DOES: The look-ahead's $EA: the track goes over to an effect's second
; sequence.
; HOW: The effect from the sequence, then falls into PeekEffectTrack with offset 2.
; WAITS: no.
; Entry: Y 0, zPointer after the command. Exit: as PeekEffectTrack.
PeekEffectTrack2:
    mov a,(!zPointer)+y
    mov y,#$02

; @routine SPC:1BE1 PeekEffectTrack
; WHAT IT DOES: What the look-ahead does where a track goes over to an effect's
; sequence.
; HOW: FindEffectTrack's address goes to zPointer. When there is no such sequence the
; return address is dropped, so that FindNextNote's caller gets $EB, the end of the
; track, straight from here: the note before is let go.
; WAITS: no.
; Entry: A the effect, Y 0 or 2. Exit: X kept; true with A $EB, one level up, when there
; is no such sequence.
PeekEffectTrack:
    call FindEffectTrack
    movw !zPointer,ya
    mov a,y
    bne .done
    pop a
    pop a
    mov a,#$EB
.done:
    ret

; @routine SPC:1BEE JumpTrack
; WHAT IT DOES: Sequence command $F6: goes on somewhere else, the way a song repeats for
; ever.
; HOW: The target, low byte first, plus zSongOffset. In an effect's track it would be
; moved by the song's offset too.
; WAITS: no.
; Entry: X the track, A the target's low byte. Exit: X kept.
JumpTrack:
    mov y,a
    call ReadTrackByte
    mov a,y
    mov.b y,!zParam
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
    ret

; @routine SPC:1BFC PeekJump
; WHAT IT DOES: The look-ahead's $F6, and the end of PeekJumpOnPass.
; HOW: The target at zPointer, Y bytes on, plus zSongOffset, becomes zPointer.
; WAITS: no.
; Entry: Y 0 or 1. Exit: X kept.
PeekJump:
    mov a,(!zPointer)+y
    push a
    inc y
    mov a,(!zPointer)+y
    mov y,a
    pop a
    addw ya,!zSongOffset
    movw !zPointer,ya
    ret

; @routine SPC:1C09 JumpOnPass
; WHAT IT DOES: Sequence command $F5: leaves a loop for another place on a given pass,
; for repeats with different endings.
; HOW: Three bytes: the pass and the target. The slot's count of passes must equal the
; first; then, if this is the loop's last pass, its slot is given up, and the track goes
; to the target plus zSongOffset.
; WAITS: no.
; Entry: X the track, A the pass. Exit: X kept.
JumpOnPass:
    mov.b !zTemp+2,a
    call ReadTrackByte
    mov.b !zTemp,a
    call ReadTrackByte
    mov.b !zTemp+1,a
    mov.b y,!zLoopDepth+x
    mov.w a,!vLoopPass+y
    cbne !zTemp+2,.done
    mov.w a,!vLoopsLeft+y
    dec a
    bne .jump
    mov a,x
    asl a
    dec a
    dec.b !zLoopDepth+x
    cbne !zLoopDepth+x,.jump
    clrc
    adc a,#$04
    mov.b !zLoopDepth+x,a
.jump:
    movw ya,!zTemp
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
.done:
    ret

; @routine SPC:1C39 PeekJumpOnPass
; WHAT IT DOES: The look-ahead's $F5.
; HOW: As JumpOnPass with zPeekDepth and zPointer. When the pass is another, the three
; bytes are stepped over.
; WAITS: no.
; Entry: X the track, zPointer after the command. Exit: X kept.
PeekJumpOnPass:
    mov.b y,!zPeekDepth
    mov.w a,!vLoopPass+y
    mov y,#$00
    cmp a,(!zPointer)+y
    bne .other_pass
    mov.b y,!zPeekDepth
    mov.w a,!vLoopsLeft+y
    dec a
    bne .jump
    mov a,x
    asl a
    dec a
    dec.b !zPeekDepth
    cbne !zPeekDepth,.jump
    clrc
    adc !zPeekDepth,#$04
.jump:
    mov y,#$01
    jmp PeekJump
.other_pass:
    incw !zPointer
    incw !zPointer
    incw !zPointer
    ret

; @routine SPC:1C64 StartLoop
; WHAT IT DOES: Sequence command $E2: starts a loop: what follows is played again up to
; command $E3.
; HOW: Takes the next slot of the track's ring and keeps there how often to go round
; (the byte plus one; 0 for ever), the first pass, for music tracks alone, and where to
; go back to.
; WAITS: no.
; Entry: X the track, zParam the repeats. Exit: X kept.
StartLoop:
    mov a,x
    asl a
    clrc
    adc a,#$04
    inc.b !zLoopDepth+x
    cbne !zLoopDepth+x,.slot_known
    setc
    sbc a,#$04
    mov.b !zLoopDepth+x,a
.slot_known:
    mov.b y,!zLoopDepth+x
    mov.b a,!zParam
    beq .store_count
    inc a
.store_count:
    mov.w !vLoopsLeft+y,a
    cmp x,#$10
    bcs .store_start
    mov a,#$01
    mov.w !vLoopPass+y,a
.store_start:
    mov a,y
    asl a
    mov y,a
    mov.b a,!zTrackPos+x
    mov.w !vLoopStart+y,a
    mov.b a,!zTrackPos+1+x
    mov.w !vLoopStart+1+y,a
    ret

; @routine SPC:1C94 EndLoop
; WHAT IT DOES: Sequence command $E3: the end of a loop: goes back, or on after the last
; pass.
; HOW: Counts the pass, for music tracks alone. A count of 0 goes back for ever; else
; one less, and at none left the slot is given up and the track goes on.
; WAITS: no.
; Entry: X the track. Exit: X kept.
EndLoop:
    mov.b y,!zLoopDepth+x
    cmp x,#$10
    bcs .count
    mov.w a,!vLoopPass+y
    inc a
    mov.w !vLoopPass+y,a
.count:
    mov.w a,!vLoopsLeft+y
    beq .go_back
    dec a
    bne .store_count
    mov a,x
    asl a
    dec a
    dec.b !zLoopDepth+x
    cbne !zLoopDepth+x,.done
    clrc
    adc a,#$04
    mov.b !zLoopDepth+x,a
    bra .done
.store_count:
    mov.w !vLoopsLeft+y,a
.go_back:
    mov a,y
    asl a
    mov y,a
    mov.w a,!vLoopStart+y
    mov.b !zTrackPos+x,a
    mov.w a,!vLoopStart+1+y
    mov.b !zTrackPos+1+x,a
.done:
    ret

; @routine SPC:1CC9 PeekEndLoop
; WHAT IT DOES: The look-ahead's $E3.
; HOW: As EndLoop, with zPeekDepth and zPointer, and without counting: a look ahead over
; the same loop end twice sees the same count, which is right, since a loop has a note
; in it.
; WAITS: no.
; Entry: X the track. Exit: X kept.
PeekEndLoop:
    mov.b y,!zPeekDepth
    mov.w a,!vLoopsLeft+y
    beq .go_back
    dec a
    bne .go_back
    mov a,x
    asl a
    dec a
    dec.b !zPeekDepth
    cbne !zPeekDepth,.done
    clrc
    adc !zPeekDepth,#$04
    bra .done
.go_back:
    mov a,y
    asl a
    mov y,a
    mov.w a,!vLoopStart+y
    mov.b !zPointer,a
    mov.w a,!vLoopStart+1+y
    mov.b !zPointer+1,a
.done:
    ret

org !AT_JumpAtLevel

; @routine SPC:1CFB JumpAtLevel
; WHAT IT DOES: Sequence command $FA: goes on somewhere else once the game has come to a
; given level, and else plays on.
; HOW: Three bytes: the level, 0 to 15, and the target. The level the S-CPU has set with
; command $88 must be that high; then the track goes to the target plus zSongOffset,
; else the two bytes are stepped over. The highest level asked for is kept for the S-CPU
; to read in port 2.
; WAITS: no.
; Entry: X the track, A the level. Exit: X kept.
JumpAtLevel:
    and a,#$0F
    mov.b !zParam,a
    cmp.b a,!zSongLevelTop
    bcc .compare
    mov.b !zSongLevelTop,a
.compare:
    mov.b a,!zSongLevel
    cmp.b a,!zParam
    bcs .jump
    inc.b !zTrackPos+x
    bne .second_byte
    inc.b !zTrackPos+1+x
.second_byte:
    inc.b !zTrackPos+x
    bne .done
    inc.b !zTrackPos+1+x
    bra .done
.jump:
    call ReadTrackByte
    mov y,a
    call ReadTrackByte
    mov a,y
    mov.b y,!zParam
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
.done:
    ret

; @routine SPC:1D2A PeekJumpAtLevel
; WHAT IT DOES: The look-ahead's $FA.
; HOW: As JumpAtLevel with zPointer, by the level set now, and without keeping the
; highest. The level is compared with all eight bits of the byte.
; WAITS: no.
; Entry: Y 0, zPointer after the command. Exit: X kept.
PeekJumpAtLevel:
    mov a,(!zPointer)+y
    mov.b !zParam,a
    mov.b a,!zSongLevel
    cmp.b a,!zParam
    bcs .jump
    incw !zPointer
    incw !zPointer
    incw !zPointer
    bra .done
.jump:
    inc y
    mov a,(!zPointer)+y
    push a
    inc y
    mov a,(!zPointer)+y
    mov y,a
    pop a
    addw ya,!zSongOffset
    movw !zPointer,ya
.done:
    ret
