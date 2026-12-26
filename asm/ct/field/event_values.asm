; Event commands that fetch values for the script: the answer of the last question, the party's leader,
; where an object stands and which way it faces, and any byte of memory.

; @routine C0:653B EventResultFromVariable
; WHAT IT DOES: Event command $19: makes a variable the object's result, as if a question had been answered
; with it.
; HOW: Copies the whole word.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C0653B, $C0653B)
EventResultFromVariable:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    bra EventSetResult

; @routine C0:654E EventResultFromFlags
; WHAT IT DOES: Event command $1C: makes a word of the story's flags the object's result.
; HOW: The command holds a 16-bit offset, so it reaches everything in that bank of work RAM.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = the low byte it was read with;
; c = true.
    %at($C0654E, $C0654E)
EventResultFromFlags:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    iny
    tax
    lda.l story_progress,x

; @routine C0:655C EventSetResult
; WHAT IT DOES: Stores the result of the object at work.
; HOW: Shared end of the two commands before it.
; WAITS: no.
; Entry: a = the value; y = the script position of the last byte used. Exit: x = the next one; c = true.
    %at($C0655C, $C0655C)
EventSetResult:
    ldx.b current_object
    sta.l object_result,x
    sep #$20
    tyx
    inx
    sec
    rts

; @routine C0:6568 EventIfResult
; WHAT IT DOES: Event command $1A: goes on if the object's result is the number given; jumps if not.
; Scripts use it after a question.
; HOW: Number, distance; the distance is counted from the byte that holds it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C06568, $C06568)
EventIfResult:
    ldx.b current_object
    lda.l object_result,x
    iny
    tyx
    cmp.l script_data,x
    bne .L1
    inx
    inx
    sec
    rts
.L1:
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:658F EventGetLeader
; WHAT IT DOES: Event command $20: puts the party's first character into a variable.
; HOW: The character's number, 0 to 6.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C0658F, $C0658F)
EventGetLeader:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l party_members
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:65AA EventGetPlace
; WHAT IT DOES: Event command $21: puts the tile an object stands on into two variables.
; HOW: Object, variable for the column, variable for the row.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C065AA, $C065AA)
EventGetPlace:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x

; @routine C0:65B2 EventStorePlace
; WHAT IT DOES: Puts the tile an object stands on into the two variables a command names.
; HOW: Column and row are read first and kept in scratch memory.
; WAITS: no.
; Entry: a = the object; y = the script position of the byte that named it. Exit: x = the next command's; y
; = its low byte; c = true.
    %at($C065B2, $C065B2)
EventStorePlace:
    tax
    lda.w object_map_column,x
    sta.b field_scratch_word
    lda.w object_map_row,x
    sta.b field_scratch_count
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
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_count
    sta.l event_script_variables,x
    iny
    tyx
    sec
    rts

; @routine C0:65EB EventGetMemberPlace
; WHAT IT DOES: Event command $22: puts the tile one of the party's three members stands on into two
; variables.
; HOW: Twice the member's place in the party, variable for the column, variable for the row. An empty place
; is not noticed: what is then read belongs to no object.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C065EB, $C065EB)
EventGetMemberPlace:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    bra EventStorePlace

; @routine C0:65F8 EventGetFacing
; WHAT IT DOES: Event command $23: puts the way an object faces into a variable.
; HOW: Object, variable. 0 is up, 1 down, 2 left, 3 right.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C065F8, $C065F8)
EventGetFacing:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x

; @routine C0:6600 EventStoreFacing
; WHAT IT DOES: Puts the way an object faces into the variable a command names.
; HOW: By way of scratch memory.
; WAITS: no.
; Entry: a = the object; y = the script position of the byte that named it. Exit: x = the next command's; y
; = its low byte; c = true.
    %at($C06600, $C06600)
EventStoreFacing:
    tax
    lda.w object_facing,x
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

; @routine C0:661F EventGetMemberFacing
; WHAT IT DOES: Event command $24: puts the way one of the party's three members faces into a variable.
; HOW: Twice the member's place in the party, variable. An empty place is not noticed.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C0661F, $C0661F)
EventGetMemberFacing:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    bra EventStoreFacing

; @routine C0:6788 EventSetSpriteTime
; WHAT IT DOES: Event command $47: sets how long the field may take in a frame to draw new poses of
; characters.
; HOW: The byte is the screen line up to which that work goes on.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; y = its low byte; c = true.
    %at($C06788, $C06788)
EventSetSpriteTime:
    iny
    tyx
    lda.l script_data,x
    sta.b pose_line_limit
    bra EventSkipJumpAfterPress

; @routine C0:6792 EventReadByte
; WHAT IT DOES: Event command $48: puts a byte from anywhere in memory into a variable.
; HOW: A 24-bit address, then the variable.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the next one; c = true.
    %at($C06792, $C06792)
EventReadByte:
    jsr.w EventReadAddressAndVariable
    sep #$20
    lda.b [field_source_pointer]
    sta.l event_script_variables,x
    ldx.b field_scratch_word
    inx
    sec
    rts

; @routine C0:67A2 EventReadAddressAndVariable
; WHAT IT DOES: Takes the 24-bit address and the variable that a command to read or write memory names.
; HOW: The address goes to a pointer in the direct page, a byte at a time; the script position of the last
; byte to scratch memory.
; WAITS: no.
; Entry: y = the script position of the command. Exit: twice the variable's number.
    %at($C067A2, $C067A2)
EventReadAddressAndVariable:
    tyx
    inx
    lda.l script_data,x
    sta.b field_source_pointer
    inx
    lda.l script_data,x
    sta.b field_source_pointer_page
    inx
    lda.l script_data,x
    sta.b field_source_pointer_bank
    inx
    lda.l script_data,x
    stx.b field_scratch_word
    rep #$20
    and.w #$00FF
    asl a
    tax
    rts
