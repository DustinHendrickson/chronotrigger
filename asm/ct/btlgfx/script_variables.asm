; The animation scripts' commands that count and add. A script has a row of variables that all its parts
; share, and four numbers it works with; the third and fourth of these are also the place it sets aside.

; @routine C1:58EC BattleGfxScriptSetVariable
; WHAT IT DOES: The script's command that sets a variable.
; HOW: The first operand is the variable, the second the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C158EC, $C15971)
BattleGfxScriptSetVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    iny
    lda.b [anim_script_pointer],y
    sta.w script_variables,x
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:58FE BattleGfxScriptSetFirst
; WHAT IT DOES: The script's command that sets the first of the numbers it works with.
; HOW: The operand is the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C158FE, $C15983)
BattleGfxScriptSetFirst:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_number_1
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:590C BattleGfxScriptSetSecond
; WHAT IT DOES: The script's command that sets the second of the numbers it works with.
; HOW: The operand is the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1590C, $C15991)
BattleGfxScriptSetSecond:
    iny
    lda.b [anim_script_pointer],y
    sta.w script_number_2
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5931 BattleGfxScriptCountUpVariable
; WHAT IT DOES: The script's command that adds 1 to a variable.
; HOW: The operand is the variable.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15931, $C159B6)
BattleGfxScriptCountUpVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    inc.w script_variables,x
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5940 BattleGfxScriptCountUpFirst
; WHAT IT DOES: The script's command that adds 1 to the first number.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15940, $C159C5)
BattleGfxScriptCountUpFirst:
    inc.w script_number_1
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:594B BattleGfxScriptCountUpSecond
; WHAT IT DOES: The script's command that adds 1 to the second number.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1594B, $C159D0)
BattleGfxScriptCountUpSecond:
    inc.w script_number_2
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5956 BattleGfxScriptCountDownVariable
; WHAT IT DOES: The script's command that takes 1 from a variable.
; HOW: The operand is the variable.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15956, $C159DB)
BattleGfxScriptCountDownVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    dec.w script_variables,x
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5965 BattleGfxScriptCountDownFirst
; WHAT IT DOES: The script's command that takes 1 from the first number.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15965, $C159EA)
BattleGfxScriptCountDownFirst:
    dec.w script_number_1
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5970 BattleGfxScriptCountDownSecond
; WHAT IT DOES: The script's command that takes 1 from the second number.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15970, $C159F5)
BattleGfxScriptCountDownSecond:
    dec.w script_number_2
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:597B BattleGfxScriptAddToVariable
; WHAT IT DOES: The script's command that adds a value to a variable.
; HOW: The first operand is the variable, the second the value. The sum goes round at 256.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C1597B, $C15A00)
BattleGfxScriptAddToVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    iny
    clc
    lda.b [anim_script_pointer],y
    adc.w script_variables,x
    sta.w script_variables,x
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:5991 BattleGfxScriptAddToFirst
; WHAT IT DOES: The script's command that adds a value to the first number.
; HOW: The operand is the value.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15991, $C15A16)
BattleGfxScriptAddToFirst:
    iny
    clc
    lda.b [anim_script_pointer],y
    adc.w script_number_1
    sta.w script_number_1
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:59A3 BattleGfxScriptAddVariableToFirst
; WHAT IT DOES: The script's command that adds a variable to the first number.
; HOW: The operand is the variable.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C159A3, $C15A28)
BattleGfxScriptAddVariableToFirst:
    iny
    lda.b [anim_script_pointer],y
    tax
    clc
    lda.w script_variables,x
    adc.w script_number_1
    sta.w script_number_1
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:59E4 BattleGfxScriptCopyVariable
; WHAT IT DOES: The script's command that copies one variable to another.
; HOW: The first operand is where from, the second where to.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C159E4, $C15A69)
BattleGfxScriptCopyVariable:
    iny
    lda.b [anim_script_pointer],y
    tax
    iny
    lda.b [anim_script_pointer],y
    tay
    lda.w script_variables,x
    sta.w script_variables,y
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:59FA BattleGfxScriptKeepFirst
; WHAT IT DOES: The script's command that copies the first number to a variable.
; HOW: The operand is the variable.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C159FA, $C15A7F)
BattleGfxScriptKeepFirst:
    iny
    lda.b [anim_script_pointer],y
    tax
    lda.w script_number_1
    sta.w script_variables,x
    inc.w script_run_on
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:5A70 BattleGfxScriptAddWithin
; WHAT IT DOES: The script's command that adds to a variable or takes away from it, without going past
; 0 or 255.
; HOW: The first operand is the variable, the second the value, from 128 on a negative one.
; WAITS: no.
; Entry: A's high byte, the command's offset. Exit: A's high byte.
    %at($C15A70, $C15AF5)
BattleGfxScriptAddWithin:
    iny
    lda.b [anim_script_pointer],y
    tax
    iny
    lda.b [anim_script_pointer],y
    sta.b gfx_work_1
    bmi .L1
    clc
    adc.w script_variables,x
    bcc .L2
    lda.b #$FF
    bra .L2
.L1:
    clc
    lda.b gfx_work_1
    adc.w script_variables,x
    bcs .L2
    tdc
.L2:
    sta.w script_variables,x
    inc.w script_run_on
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:5A99 BattleGfxScriptSwapSecond
; WHAT IT DOES: The script's command that exchanges the first and the second number.
; HOW: Two commands do this.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15A99, $C15B1E)
BattleGfxScriptSwapSecond:
    lda.w script_number_1
    pha
    lda.w script_number_2
    sta.w script_number_1
    pla
    sta.w script_number_2
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5AAF BattleGfxScriptSwapThird
; WHAT IT DOES: The script's command that exchanges the first number and the third, which is also how
; far across the place set aside is.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15AAF, $C15B34)
BattleGfxScriptSwapThird:
    lda.w script_number_1
    pha
    lda.w script_memory_x
    sta.w script_number_1
    pla
    sta.w script_memory_x
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:5AC5 BattleGfxScriptSwapFourth
; WHAT IT DOES: The script's command that exchanges the first number and the fourth, which is also how
; far down the place set aside is.
; HOW: The command has no operands.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C15AC5, $C15B4A)
BattleGfxScriptSwapFourth:
    lda.w script_number_1
    pha
    lda.w script_memory_y
    sta.w script_number_1
    pla
    sta.w script_memory_y
    inc.w script_run_on
    lda.b #$01
    jmp.w BattleGfxScriptAdvance
