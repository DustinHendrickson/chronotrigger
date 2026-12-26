; Event commands that set the script's variables and the story's flags, and reckon with them. The variables
; are 256 words; the flags lie at the start of the same bank of work RAM, and the first byte of them is how
; far the story has come.

; @routine C0:68A5 EventSetByte
; WHAT IT DOES: Event command $4F: sets a variable's low byte to a number.
; HOW: Number, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C068A5, $C068A5)
EventSetByte:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l event_script_variables,x
    tyx
    inx
    inx
    sec
    rts

; @routine C0:68C6 EventSetWord
; WHAT IT DOES: Event command $50: sets a variable to a 16-bit number.
; HOW: Number, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C068C6, $C068C6)
EventSetWord:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    inx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.b field_scratch_word
    sta.l event_script_variables,x
    sep #$20
    tyx
    inx
    inx
    inx
    sec
    rts

; @routine C0:68E9 EventCopyByte
; WHAT IT DOES: Event command $51: copies one variable's low byte to another.
; HOW: From, to.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C068E9, $C068E9)
EventCopyByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l event_script_variables,x
    tyx
    inx
    sec
    rts

; @routine C0:6913 EventCopyWord
; WHAT IT DOES: Event command $52: copies one variable to another.
; HOW: From, to.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C06913, $C06913)
EventCopyWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.b field_scratch_word
    sta.l event_script_variables,x
    sep #$20
    tyx
    inx
    sec
    rts

; @routine C0:693D EventGetFlagByte
; WHAT IT DOES: Event command $53: puts a byte of the story's flags into a variable.
; HOW: 16-bit offset, variable. The offset reaches everything in that bank of work RAM.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C0693D, $C0693D)
EventGetFlagByte:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    tax
    lda.l story_progress,x
    sta.b field_scratch_word
    iny
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l event_script_variables,x
    tyx
    inx
    sec
    rts

; @routine C0:6964 EventGetFlagWord
; WHAT IT DOES: Event command $54: puts a word of the story's flags into a variable.
; HOW: 16-bit offset, variable. The offset reaches everything in that bank of work RAM.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C06964, $C06964)
EventGetFlagWord:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    tax
    lda.l story_progress,x
    sta.b field_scratch_word
    iny
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.b field_scratch_word
    sta.l event_script_variables,x
    sep #$20
    tyx
    inx
    sec
    rts

; @routine C0:698B EventGetStory
; WHAT IT DOES: Event command $55: puts how far the story has come into a variable.
; HOW: One byte.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C0698B, $C0698B)
EventGetStory:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l story_progress
    sta.l event_script_variables,x
    tyx
    inx
    sec
    rts

; @routine C0:69A6 EventSetFlagByte
; WHAT IT DOES: Event command $56: sets a byte of the story's flags to a number.
; HOW: Number, 16-bit offset.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C069A6, $C069A6)
EventSetFlagByte:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    rep #$20
    lda.l script_data,x
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l story_progress,x
    iny
    iny
    iny
    tyx
    sec
    rts

; @routine C0:69C4 EventPutFlagByte
; WHAT IT DOES: Event command $58: writes a variable's low byte to the story's flags.
; HOW: Variable, 16-bit offset.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C069C4, $C069C4)
EventPutFlagByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l story_progress,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:69EB EventPutFlagWord
; WHAT IT DOES: Event command $59: writes a variable to the story's flags.
; HOW: Variable, 16-bit offset.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C069EB, $C069EB)
EventPutFlagWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    tax
    lda.b field_scratch_word
    sta.l story_progress,x
    sep #$20
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6A12 EventSetStory
; WHAT IT DOES: Event command $5A: sets how far the story has come.
; HOW: One byte.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte of the last
; position that register held; c = true.
    %at($C06A12, $C06A12)
EventSetStory:
    iny
    tyx
    lda.l script_data,x
    sta.l story_progress
    inx
    sec
    rts

; @routine C0:6A1F EventAddNumber
; WHAT IT DOES: Event command $5B: adds a number to a variable's low byte.
; HOW: Number, variable. The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06A1F, $C06A1F)
EventAddNumber:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    clc
    adc.b field_scratch_word
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6A45 EventAddByte
; WHAT IT DOES: Event command $5D: adds one variable's low byte to another's.
; HOW: What to add, what to add it to.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06A45, $C06A45)
EventAddByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    clc
    adc.b field_scratch_word
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6A74 EventAddWord
; WHAT IT DOES: Event command $5E: adds one variable to another.
; HOW: What to add, what to add it to.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06A74, $C06A74)
EventAddWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    clc
    adc.b field_scratch_word
    sta.l event_script_variables,x
    sep #$20
    iny
    tyx
    sec
    rts

; @routine C0:6AA3 EventSubtractNumber
; WHAT IT DOES: Event command $5F: takes a number away from a variable's low byte.
; HOW: Number, variable. The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06AA3, $C06AA3)
EventSubtractNumber:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sec
    sbc.b field_scratch_word
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6AC9 EventSubtractWord
; WHAT IT DOES: Event command $60: takes a 16-bit number away from a variable.
; HOW: Number, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06AC9, $C06AC9)
EventSubtractWord:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    inx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sec
    sbc.b field_scratch_word
    sta.l event_script_variables,x
    sep #$20
    iny
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6AF1 EventSubtractByte
; WHAT IT DOES: Event command $61: takes one variable's low byte away from another's.
; HOW: What to take away, what to take it from.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06AF1, $C06AF1)
EventSubtractByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sec
    sbc.b field_scratch_word
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6B20 EventSetBit
; WHAT IT DOES: Event command $63: sets one bit of a variable.
; HOW: Number of the bit, variable. A table gives the bit.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06B20, $C06B20)
EventSetBit:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w bit_masks,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ora.b field_scratch_word
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6B4B EventClearBit
; WHAT IT DOES: Event command $64: clears one bit of a variable.
; HOW: Number of the bit, variable. A table gives the seven bits to keep.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06B4B, $C06B4B)
EventClearBit:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.w bit_clear_table,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    and.b field_scratch_word
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6B76 EventSetFlag
; WHAT IT DOES: Event command $65: sets one of the story's flags.
; HOW: Number of the bit, number of the byte. A table gives the bit. The bit's number has its top bit set
; for the second 256 bytes of flags; that bit is moved down with two turns through the carry, whose first
; value does not matter.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06B76, $C06B76)
EventSetFlag:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    sta.b field_scratch_count
    and.b #$0F
    tax
    lda.w bit_masks,x
    sta.b field_scratch_word
    lda.b field_scratch_count
    rol a
    rol a
    and.b #$01
    xba
    iny
    tyx
    lda.l script_data,x
    tax
    lda.l story_progress,x
    ora.b field_scratch_word
    sta.l story_progress,x
    iny
    tyx
    sec
    rts

; @routine C0:6BA4 EventClearFlag
; WHAT IT DOES: Event command $66: clears one of the story's flags.
; HOW: Number of the bit, number of the byte. A table gives the seven bits to keep. The bit's number has
; its top bit set for the second 256 bytes of flags; that bit is moved down with two turns through the
; carry, whose first value does not matter.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06BA4, $C06BA4)
EventClearFlag:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    sta.b field_scratch_count
    and.b #$0F
    tax
    lda.w bit_clear_table,x
    sta.b field_scratch_word
    lda.b field_scratch_count
    rol a
    rol a
    and.b #$01
    xba
    iny
    tyx
    lda.l script_data,x
    tax
    lda.l story_progress,x
    and.b field_scratch_word
    sta.l story_progress,x
    iny
    tyx
    sec
    rts

; @routine C0:6BD2 EventAndNumber
; WHAT IT DOES: Event command $67: keeps only the given bits of a variable's low byte.
; HOW: Bits to keep, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06BD2, $C06BD2)
EventAndNumber:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    and.b field_scratch_word
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6BF7 EventOrNumber
; WHAT IT DOES: Event command $69: sets the given bits of a variable's low byte.
; HOW: Bits, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06BF7, $C06BF7)
EventOrNumber:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ora.b field_scratch_word
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6C1C EventXorNumber
; WHAT IT DOES: Event command $6B: turns the given bits of a variable's low byte round.
; HOW: Bits, variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06C1C, $C06C1C)
EventXorNumber:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    eor.b field_scratch_word
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6C41 EventShiftRight
; WHAT IT DOES: Event command $6F: moves the bits of a variable's low byte down.
; HOW: How many places, variable. The count is run down in scratch memory; 0 would mean 256 places and
; leaves 0.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06C41, $C06C41)
EventShiftRight:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
.L1:
    lsr a
    dec.b field_scratch_word
    bne .L1
    sta.l event_script_variables,x
    iny
    iny
    tyx
    sec
    rts

; @routine C0:6C69 EventIncrementByte
; WHAT IT DOES: Event command $71: adds 1 to a variable's low byte.
; HOW: The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06C69, $C06C69)
EventIncrementByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    inc a
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6C85 EventIncrementWord
; WHAT IT DOES: Event command $72: adds 1 to a variable.
; HOW: The whole word.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06C85, $C06C85)
EventIncrementWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    inc a
    sta.l event_script_variables,x
    sep #$20
    iny
    tyx
    sec
    rts

; @routine C0:6CA1 EventDecrementByte
; WHAT IT DOES: Event command $73: takes 1 from a variable's low byte.
; HOW: The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06CA1, $C06CA1)
EventDecrementByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    dec a
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6CBD EventSetByteToOne
; WHAT IT DOES: Event command $75: sets a variable's low byte to 1.
; HOW: The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06CBD, $C06CBD)
EventSetByteToOne:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b #$01
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6CD6 EventSetWordToOne
; WHAT IT DOES: Event command $76: sets a variable to 1.
; HOW: The whole word.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06CD6, $C06CD6)
EventSetWordToOne:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.w #$0001
    sta.l event_script_variables,x
    sep #$20
    iny
    tyx
    sec
    rts

; @routine C0:6CF0 EventSetByteToZero
; WHAT IT DOES: Event command $77: sets a variable's low byte to 0.
; HOW: The high byte does not change.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06CF0, $C06CF0)
EventSetByteToZero:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b #$00
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:6D09 EventRandom
; WHAT IT DOES: Event command $7F: puts a random number, 0 to 255, into a variable's low byte.
; HOW: A counter goes on by one and picks the next byte of a table of 256.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06D09, $C06D09)
EventRandom:
    tdc
    xba
    lda.b field_random_index
    inc a
    sta.b field_random_index
    tax
    lda.w random_numbers,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts
