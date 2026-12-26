; Event commands that read and write any place in memory, and the one that copies a block out of the script
; itself.

; @routine C0:67C7 EventReadWord
; WHAT IT DOES: Event command $49: puts a word from anywhere in memory into a variable.
; HOW: A 24-bit address, then the variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C067C7, $C067C7)
EventReadWord:
    jsr.w EventReadAddressAndVariable
    lda.b [field_source_pointer]
    sta.l event_script_variables,x
    sep #$20
    ldx.b field_scratch_word
    inx
    sec
    rts

; @routine C0:67D7 EventWriteByte
; WHAT IT DOES: Event command $4A: writes a byte to anywhere in memory.
; HOW: A 24-bit address, then the byte.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C067D7, $C067D7)
EventWriteByte:
    jsr.w EventReadTargetAddress
    lda.l script_data,x
    sta.b [field_target_pointer]
    inx
    sec
    rts

; @routine C0:67E3 EventReadTargetAddress
; WHAT IT DOES: Takes the 24-bit address that a command to write memory names.
; HOW: A byte at a time into a pointer in the direct page.
; WAITS: no.
; Entry: y = the script position of the command. Exit: the position after the address.
    %at($C067E3, $C067E3)
EventReadTargetAddress:
    tyx
    inx
    lda.l script_data,x
    sta.b field_target_pointer
    inx
    lda.l script_data,x
    sta.b field_target_pointer_page
    inx
    lda.l script_data,x
    sta.b field_target_pointer_bank
    inx
    rts

; @routine C0:67FB EventWriteWord
; WHAT IT DOES: Event command $4B: writes a word to anywhere in memory.
; HOW: A 24-bit address, then the word.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C067FB, $C067FB)
EventWriteWord:
    jsr.w EventReadTargetAddress
    rep #$20
    lda.l script_data,x
    sta.b [field_target_pointer]
    sep #$20
    inx
    inx
    sec
    rts

; @routine C0:680C EventWriteVariableByte
; WHAT IT DOES: Event command $4C: writes a variable's low byte to anywhere in memory.
; HOW: A 24-bit address, then the variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C0680C, $C0680C)
EventWriteVariableByte:
    jsr.w EventReadTargetAddress
    lda.l script_data,x
    stx.b field_scratch_word
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b [field_target_pointer]
    ldx.b field_scratch_word
    inx
    sec
    rts

; @routine C0:6829 EventWriteVariableWord
; WHAT IT DOES: Event command $4D: writes a variable to anywhere in memory.
; HOW: A 24-bit address, then the variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C06829, $C06829)
EventWriteVariableWord:
    jsr.w EventReadTargetAddress
    lda.l script_data,x
    stx.b field_scratch_word
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b [field_target_pointer]
    sep #$20
    ldx.b field_scratch_word
    inx
    sec
    rts

; @routine C0:6846 EventCopyBlock
; WHAT IT DOES: Event command $4E: copies the bytes that follow in the script to a place in work RAM.
; Scripts carry colours and the like this way.
; HOW: Target address, its bank, a length, the bytes. The length counts itself too, so it is 2 more than
; the bytes. Only the bank $7E is told from others: anything else means $7F.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position after the bytes; y = the low byte
; of the address after the copy; c = true.
    %at($C06846, $C06846)
EventCopyBlock:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    tay
    sep #$20
    inx
    inx
    lda.l script_data,x
    cmp.b #$7E
    beq .L1
    rep #$20
    inx
    lda.l script_data,x
    dec a
    dec a
    dec a
    sta.b field_scratch_c1
    inx
    inx
    txa
    clc
    adc.w #$2001
    tax
    lda.b field_scratch_c1
    phb
    mvn $7F,$7F
    plb
    txa
    sec
    sbc.w #$2001
    tax
    sep #$20
    sec
    rts
.L1:
    rep #$20
    inx
    lda.l script_data,x
    dec a
    dec a
    dec a
    sta.b field_scratch_c1
    inx
    inx
    txa
    clc
    adc.w #$2001
    tax
    lda.b field_scratch_c1
    phb
    mvn $7E,$7F
    plb
    txa
    sec
    sbc.w #$2001
    tax
    sep #$20
    sec
    rts
