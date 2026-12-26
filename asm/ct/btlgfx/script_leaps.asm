; Battle animation scripts: the commands for leaps in an arc, the leap to a point and the dash
; to the point in the air above half of its way, the waits that go with them, and the command
; that remembers a point part of the way to another.

; @routine C1:672E BattleGfxScriptLeapMemory
; WHAT IT DOES: Animation command: the figure leaps in an arc to the remembered point.
; HOW: The arc bends upwards (mark 0); the rest is shared with the arc that bends down.
; WAITS: no; the script stays on the command until the figure is there.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C1672E, $C167B3)
BattleGfxScriptLeapMemory:
    stz.b script_command_mode

; @routine C1:6730 BattleGfxScriptLeapToMemory
; WHAT IT DOES: The leaps to the remembered point: makes it the aim.
; HOW: Copies the remembered point to the script's point and goes on with the leap; the
; command is 2 bytes long.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C16730, $C167B5)
BattleGfxScriptLeapToMemory:
    lda.w script_memory_x
    sta.w script_point_x
    lda.w script_memory_y
    sta.w script_point_y
    lda.b #$02
    sta.b gfx_work_11
    jmp.w BattleGfxScriptLeap

; @routine C1:6743 BattleGfxScriptDipPoint
; WHAT IT DOES: Animation command: the figure goes to a point in an arc that bends downwards.
; HOW: Notes that the height counts downwards (mark 1) and goes on with the leap to a point.
; WAITS: no; the script stays on the command until the figure is there.
; Entry: a, its high byte is handed on; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C16743, $C167C8)
BattleGfxScriptDipPoint:
    lda.b #$01
    sta.b script_command_mode
    jmp.w BattleGfxScriptLeapToPoint

; @routine C1:674A BattleGfxScriptDipMemory
; WHAT IT DOES: Animation command: the figure goes to the remembered point in an arc that bends
; downwards.
; HOW: Notes that the height counts downwards (mark 1) and goes on with the leap to that point.
; WAITS: no; the script stays on the command until the figure is there.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C1674A, $C167CF)
BattleGfxScriptDipMemory:
    lda.b #$01
    sta.b script_command_mode
    jmp.w BattleGfxScriptLeapToMemory

; @routine C1:705A BattleGfxScriptHighLeap
; WHAT IT DOES: Animation command: the figure sets off on a high leap to the point the operand
; names. The script goes on at once.
; HOW: The way and the steps are worked out from where it stands to the point, and with them
; the point in the air above half of the way. The steps are taken times the figure's speed;
; the rise starts at $7FFF and shrinks by a 128th of that a step. The targets together are not
; moved. The figure is not yet marked as moving: the waits further on in the script do that.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C1705A, $C170DF)
BattleGfxScriptHighLeap:
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L4
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_1
    lda.w fighter_x,x
    sta.b way_start_x
    sta.w fighter_from_x,x
    lda.w fighter_y,x
    sta.b way_start_y
    sta.w fighter_from_y,x
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWayPeak
    ldy.b gfx_work_1
    lda.w way_step_x
    sta.b product_factor_word
    lda.w way_step_x+1
    sta.b product_factor_word+1
    lda.w fighter_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_x
    lda.w way_step_y
    sta.b product_factor_word
    lda.w way_step_y+1
    sta.b product_factor_word+1
    lda.w fighter_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_y
    lda.b gfx_work_1
    asl a
    tax
    stz.w fighter_leap_height,x
    stz.w fighter_leap_height+1,x
    ldx.w #$7FFF
    stx.b dividend
    lda.b #$80
    sta.b division_divisor
    jsr.w BattleGfxDivide
    ldy.b gfx_work_1
    lda.w script_point_x
    sta.w fighter_goal_x,y
    lda.w script_point_y
    sta.w fighter_goal_y,y
    lda.b #$01
    sta.w fighter_step_countdown,y
    lda.b #$04
    sta.w fighter_motion,y
    tdc
    sta.w fighter_motion_over,y
    sta.w fighter_leap_part,y
    tya
    asl a
    tay
    asl a
    tax
    rep #$20
    lda.w way_step_x
    sta.w fighter_step_x,y
    lda.w way_step_y
    sta.w fighter_step_y,y
    lda.b division_quotient
    sta.w fighter_gravity,y
    lda.b dividend
    sta.w fighter_rise,x
    sta.w fighter_first_rise,y
    tdc
    stz.w fighter_rise+2,x
    sta.w fighter_moved_x,y
    sta.w fighter_moved_y,y
    stz.w fighter_height,x
    stz.w fighter_height+2,x
    sta.w fighter_falling,y
    sep #$20
    jmp.w .L5
.L3:
    jmp.w .L5
.L4:
    ldx.w script_sprite
    txa
    txy
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.b way_start_y
    sta.w sprite_from_y,y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWayPeak
    ldy.w script_sprite
    lda.w way_step_x
    sta.b product_factor_word
    lda.w way_step_x+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_x
    lda.w way_step_y
    sta.b product_factor_word
    lda.w way_step_y+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_y
    lda.w script_sprite
    asl a
    tax
    stz.w sprite_leap_height,x
    stz.w sprite_leap_height+1,x
    ldx.w #$7FFF
    stx.b dividend
    lda.b #$80
    sta.b division_divisor
    jsr.w BattleGfxDivide
    ldy.w script_sprite
    lda.b way_angle
    sta.w sprite_walk_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.w script_point_x
    sta.w sprite_goal_x,y
    lda.w script_point_y
    sta.w sprite_goal_y,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    lda.b #$04
    sta.w sprite_motion,y
    tdc
    sta.w sprite_motion_over,y
    sta.w sprite_leap_part,y
    tya
    asl a
    tay
    asl a
    tax
    rep #$20
    lda.w way_step_x
    sta.w sprite_step_x,y
    lda.w way_step_y
    sta.w sprite_step_y,y
    lda.b division_quotient
    sta.w sprite_gravity,y
    lda.b dividend
    sta.w sprite_rise,x
    sta.w sprite_first_rise,y
    tdc
    stz.w sprite_rise+2,x
    sta.w sprite_moved_x,y
    sta.w sprite_moved_y,y
    stz.w sprite_height,x
    stz.w sprite_height+2,x
    sta.w sprite_falling,y
    sep #$20
.L5:
    lda.b #$02
    jmp.w BattleGfxScriptAdvance

; @routine C1:720E BattleGfxScriptDashToPeak
; WHAT IT DOES: Animation command: the figure sets off in a straight line to the point in the
; air above half of the way of the last high leap, timed so that both arrive together. The
; script goes on at once.
; HOW: The way, the steps and the number of steps are worked out as for any straight move, then
; the two waits (the leaper's and this one's) are set by the difference. The targets together
; are not moved. For an effect sprite the speed handed to the timing is read with the sprite's
; number doubled, so from the second sprite on it is another one's: the original's slip.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C1720E, $C17293)
BattleGfxScriptDashToPeak:
    lda.w leap_peak_x
    sta.w script_point_x
    lda.w leap_peak_y
    sta.w script_point_y
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L4
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    phx
    jsr.w BattleGfxStartFighterLine
    plx
    stz.w fighter_moving,x
    lda.w fighter_speed,x
    jsr.w BattleGfxLeapTiming
    jmp.w .L7
.L3:
    jmp.w .L7
.L4:
    ldx.w script_sprite
    txa
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    lda.w sprite_y,x
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxWaySteps
    ldy.w script_sprite
    lda.b gfx_work_10
    bne .L5
    lda.b way_length_x
    sta.b dividend
    stz.b dividend+1
    bra .L6
.L5:
    lda.b way_length_y
    sta.b dividend
    stz.b dividend+1
.L6:
    lda.w sprite_speed,y
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w sprite_line_steps,y
    lda.w way_step_x
    sta.b product_factor_word
    lda.w way_step_x+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_x
    lda.w way_step_y
    sta.b product_factor_word
    lda.w way_step_y+1
    sta.b product_factor_word+1
    lda.w sprite_speed,y
    sta.b product_factor_byte
    jsr.w BattleGfxMultiplyWord
    ldx.b word_product
    stx.w way_step_y
    ldy.w script_sprite
    lda.b way_angle
    sta.w sprite_walk_heading,y
    sta.w sprite_heading,y
    tax
    lda.l facing_of_angle,x
    sta.w sprite_facing,y
    lda.w script_point_x
    sta.w sprite_goal_x,y
    lda.w script_point_y
    sta.w sprite_goal_y,y
    lda.b #$01
    sta.w sprite_step_countdown,y
    tdc
    sta.w sprite_motion,y
    sta.w sprite_walked,y
    sta.w sprite_motion_over,y
    tya
    asl a
    tax
    lda.w sprite_x,x
    sta.w sprite_from_x,y
    lda.w sprite_y,x
    sta.w sprite_from_y,y
    rep #$20
    lda.w way_step_x
    sta.w sprite_step_x,x
    lda.w way_step_y
    sta.w sprite_step_y,x
    tdc
    sta.w sprite_moved_x,x
    sta.w sprite_moved_y,x
    sep #$20
    lda.w sprite_speed,x
    jsr.w BattleGfxLeapTiming
.L7:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:7313 BattleGfxLeapTiming
; WHAT IT DOES: Sets the two waits so that the leap and the dash meet at the same time: whoever
; needs fewer frames starts later.
; HOW: The dash's length by its speed is its number of frames. The leap's number less that is
; the dash's wait, and the leaper does not wait; if it would be below 0, the other way about.
; WAITS: no.
; Entry: the speed of the dash. Exit: 0.
    %at($C17313, $C17398)
BattleGfxLeapTiming:
    sta.b division_divisor
    lda.w dash_wait
    sta.b dividend
    stz.b dividend+1
    jsr.w BattleGfxDivide
    ldx.b division_quotient
    stx.w dash_wait
    rep #$20
    sec
    lda.w leap_wait
    sbc.w dash_wait
    bcs .L1
    sec
    lda.w dash_wait
    sbc.w leap_wait
    sta.w leap_wait
    tdc
    sta.w dash_wait
    bra .L2
.L1:
    sta.w dash_wait
    tdc
    sta.w leap_wait
.L2:
    sep #$20
    rts

; @routine C1:7349 BattleGfxScriptLeapWait
; WHAT IT DOES: Animation command: the leaper waits for its moment and then does its high leap;
; the script stays here until it is over.
; HOW: Counts the leaper's wait down one a frame; when it is 0 it goes on with the command that
; lets the figure move.
; WAITS: no; the script itself stays on the command.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C17349, $C173CE)
BattleGfxScriptLeapWait:
    lda.w leap_wait
    ora.w leap_wait+1
    beq BattleGfxScriptMoveUntilDone
    sec
    lda.w leap_wait
    sbc.b #$01
    sta.w leap_wait
    lda.w leap_wait+1
    sbc.b #$00
    sta.w leap_wait+1
    bra BattleGfxScriptLeapStay

; @routine C1:7364 BattleGfxScriptMoveUntilDone
; WHAT IT DOES: Animation command: lets the figure move the way that was set up and keeps the
; script here until the motion reports its end.
; HOW: Marks it as moving each frame. At the end both marks go to 0, so the same command can
; be used again for the next part of the motion. For the targets together it goes on at once.
; WAITS: no; the script itself stays on the command.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C17364, $C173E9)
BattleGfxScriptMoveUntilDone:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    bra .L5
.L1:
    cmp.b #$04
    bne .L2
    bra .L4
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.b #$01
    sta.w fighter_moving,x
    lda.w fighter_motion_over,x
    beq .L3
    stz.w fighter_moving,x
    stz.w fighter_motion_over,x
    bra BattleGfxScriptLeapOver
.L3:
    bra BattleGfxScriptLeapStay
.L4:
    bra BattleGfxScriptLeapOver
.L5:
    ldx.w script_sprite
    lda.b #$01
    sta.w sprite_moving,x
    lda.w sprite_motion_over,x
    beq BattleGfxScriptLeapStay
    stz.w sprite_moving,x
    stz.w sprite_motion_over,x
    bra BattleGfxScriptLeapOver

; @routine C1:73A3 BattleGfxScriptLeapStay
; WHAT IT DOES: The leap is not over: the script stays on the command.
; HOW: Moves the script on by 0.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C173A3, $C17428)
BattleGfxScriptLeapStay:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance

; @routine C1:73A8 BattleGfxScriptLeapOver
; WHAT IT DOES: The motion is over: the script goes on after the command.
; HOW: Moves the script on by the command's 1 byte.
; WAITS: no.
; Entry: a, its high byte is handed on. Exit: a, its high byte 0.
    %at($C173A8, $C1742D)
BattleGfxScriptLeapOver:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:73AD BattleGfxScriptDashWait
; WHAT IT DOES: Animation command: the dashing figure waits for its moment and then dashes; the
; script stays here until it has arrived.
; HOW: Counts the dash's wait down one a frame; when it is 0 the figure is marked as moving
; until the motion reports its end. For the targets together it goes on at once.
; WAITS: no; the script itself stays on the command.
; Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
    %at($C173AD, $C17432)
BattleGfxScriptDashWait:
    lda.w dash_wait
    ora.w dash_wait+1
    beq .L1
    sec
    lda.w dash_wait
    sbc.b #$01
    sta.w dash_wait
    lda.w dash_wait+1
    sbc.b #$00
    sta.w dash_wait+1
    bra .L7
.L1:
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L2
    bra .L6
.L2:
    cmp.b #$04
    bne .L3
    bra .L5
.L3:
    tax
    lda.w action_fighters,x
    tax
    lda.b #$01
    sta.w fighter_moving,x
    lda.w fighter_motion_over,x
    beq .L4
    stz.w fighter_moving,x
    bra .L8
.L4:
    bra .L7
.L5:
    bra .L8
.L6:
    ldx.w script_sprite
    lda.b #$01
    sta.w sprite_moving,x
    lda.w sprite_motion_over,x
    beq .L7
    stz.w sprite_moving,x
    bra .L8
.L7:
    lda.b #$00
    jmp.w BattleGfxScriptAdvance
.L8:
    lda.b #$01
    jmp.w BattleGfxScriptAdvance

; @routine C1:740B BattleGfxScriptRememberWayPoint
; WHAT IT DOES: Animation command: remembers the point that lies so many dots from the figure
; on the way to another point. Operands: how many dots, which point.
; HOW: The point is worked out, then the way from the figure to it. The targets together have
; no single place, and nothing is remembered for them.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
; Exit: a, its high byte 0.
    %at($C1740B, $C17490)
BattleGfxScriptRememberWayPoint:
    iny
    lda.b [anim_script_pointer],y
    pha
    iny
    lda.b [anim_script_pointer],y
    jsr.w BattleGfxScriptPoint
    pla
    sta.b gfx_work_11
    lda.w anim_script_slot
    cmp.b #$08
    bcc .L1
    jmp.w .L4
.L1:
    cmp.b #$04
    bne .L2
    jmp.w .L3
.L2:
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_x,x
    sta.b way_start_x
    lda.w fighter_y,x
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxPointOnWay
.L3:
    bra .L5
.L4:
    lda.w script_sprite
    asl a
    tax
    lda.w sprite_x,x
    sta.b way_start_x
    lda.w sprite_y,x
    sta.b way_start_y
    lda.w script_point_x
    sta.b way_end_x
    lda.w script_point_y
    sta.b way_end_y
    jsr.w BattleGfxPointOnWay
.L5:
    lda.b #$03
    jmp.w BattleGfxScriptAdvance

; @routine C1:7468 BattleGfxPointOnWay
; WHAT IT DOES: Works out and remembers the point a number of dots along a way.
; HOW: The distance is measured along the longer of the two directions; the steps across and
; down are added that many times. If the way is no longer than the distance, 0, 0 is
; remembered. A distance of 0 counts as 256.
; WAITS: no.
; Entry: the way's start and end, and the distance, in the scratch bytes. Exit: a, only its
; high byte counts.
    %at($C17468, $C174ED)
BattleGfxPointOnWay:
    jsr.w BattleGfxWaySteps
    lda.b gfx_work_10
    bne .L1
    lda.b gfx_work_11
    cmp.b way_length_x
    bcs .L2
    bra .L3
.L1:
    lda.b gfx_work_11
    cmp.b way_length_y
    bcc .L3
.L2:
    stz.w script_memory_x
    stz.w script_memory_y
    bra .L5
.L3:
    tdc
    tax
    stx.b gfx_work_1
    stx.b gfx_work_2
.L4:
    rep #$21
    lda.w way_step_x
    adc.b gfx_work_1
    sta.b gfx_work_1
    clc
    lda.w way_step_y
    adc.b gfx_work_2
    sta.b gfx_work_2
    tdc
    sep #$20
    dec.b gfx_work_11
    bne .L4
    clc
    lda.b way_start_x
    adc.b gfx_work_1+1
    sta.w script_memory_x
    clc
    lda.b way_start_y
    adc.b gfx_work_2+1
    sta.w script_memory_y
.L5:
    rts
