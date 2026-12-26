; How the enemies move about the field while nobody acts: standing, coming closer, circling somebody,
; pacing around a spot. An angle is a byte: 0 right, $40 down, $80 left, $C0 up.

; @routine C1:3714 BattleGfxEnemiesWander
; WHAT IT DOES: Lets the enemies move of their own accord while nobody acts.
; HOW: For each of the eight enemies that has a way of moving, a countdown; when it runs out it is set
; again and the enemy takes its next step. Nothing moves while the menus hold time still.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C13714, $C13799)
BattleGfxEnemiesWander:
    lda.w battle_waits
    bne .L3
    tdc
    tax
    stx.b wandering_enemy
.L1:
    ldx.b wandering_enemy
    lda.w enemy_walk_kinds,x
    beq .L2
    dec.w enemy_walk_countdowns,x
    bne .L2
    lda.w enemy_walk_pauses,x
    sta.w enemy_walk_countdowns,x
    jsr.w BattleGfxEnemyStep
.L2:
    inc.b wandering_enemy
    lda.b wandering_enemy
    cmp.b #$08
    bne .L1
.L3:
    rts

; @routine C1:373B BattleGfxEnemyStep
; WHAT IT DOES: One enemy's next step, by the way it moves.
; HOW: Takes over whom the battle's program wants it to watch, then looks up which of nine routines
; goes with its way of moving. Ways with the top bit set do nothing.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1373B, $C137C0)
BattleGfxEnemyStep:
    ldx.b wandering_enemy
    lda.w enemies_present,x
    beq .L2
    lda.w enemy_wanted_targets,x
    cmp.w enemy_walk_targets,x
    beq .L1
    sta.w enemy_walk_targets,x
.L1:
    lda.w enemy_walk_kinds,x
    bmi .L2
    sta.w enemy_move_kind
    tax
    lda.l enemy_move_routines,x
    asl a
    tax
    jsr.w (BattleGfxEnemyMove,x)
.L2:
    rts

; @routine C1:3772 BattleGfxEnemyStand
; WHAT IT DOES: An enemy that stands still. If it had stopped by the fighter it watches and that one
; has moved since, it goes back to its old way of moving.
; HOW: Compares the fighter's place with the one remembered when the enemy stopped.
; WAITS: no.
; Entry: A's high byte. Exit: nothing.
    %at($C13772, $C137F7)
BattleGfxEnemyStand:
    ldx.b wandering_enemy
    lda.w enemy_stands_watching,x
    beq .L2
    stz.w pace_middle_kept,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    cmp.w watched_place_x,x
    bne .L1
    lda.w fighter_y,y
    cmp.w watched_place_y,x
    beq .L2
.L1:
    lda.w enemy_kept_moves,x
    sta.w enemy_wanted_moves,x
    stz.w enemy_stands_watching,x
.L2:
    rts

; @routine C1:379A BattleGfxEnemyComeCloser
; WHAT IT DOES: An enemy that walks up to the fighter it watches and stops within reach.
; HOW: Turns towards the fighter, or keeps the way it had been turned aside to. Three ways of moving
; differ in how near is near enough; a fourth that is sent here stops at once. If a wall or another
; fighter is in front it turns to one of the four straight ways and goes on from there next time. The
; last of the three goes through what only walkers are stopped by.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C1379A, $C1381F)
BattleGfxEnemyComeCloser:
    ldx.b wandering_enemy
    stz.w pace_middle_kept,x
    lda.w enemy_turned_aside,x
    beq .L1
    lda.w enemy_heading,x
    sta.b way_angle
    bra .L2
.L1:
    lda.w fighter_x+3,x
    sta.b way_start_x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.b way_start_y
    sta.w enemy_walk_start_y,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.b way_end_x
    lda.w fighter_y,y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
.L2:
    lda.b #$08
    sta.b byte_factor_2
    ldx.b wandering_enemy
    lda.b way_angle
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.w box_middle_x,y
    lda.w fighter_y,y
    sta.w box_middle_y,y
    txa
    clc
    adc.b #$03
    tax
    lda.w fighter_x,x
    sta.w box_middle_x,x
    lda.w fighter_y,x
    sta.w box_middle_y,x
    lda.w enemy_move_kind
    dec a
    bne .L3
    jsr.w BattleGfxIsWithin32
    bra .L5
.L3:
    dec a
    bne .L4
    jsr.w BattleGfxIsWithin64
    bra .L5
.L4:
    dec a
    bne .L6
    jsr.w BattleGfxIsWithin4
.L5:
    lda.w too_far_mark
    bmi .L7
.L6:
    ldx.b wandering_enemy
    inc.w enemy_stands_watching,x
    lda.w enemy_wanted_moves,x
    sta.w enemy_kept_moves,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.w watched_place_x,x
    lda.w fighter_y,y
    sta.w watched_place_y,x
    stz.w enemy_walks,x
    bra .L11
.L7:
    ldx.b wandering_enemy
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    lda.w enemy_move_kind
    cmp.b #$03
    bne .L8
    lda.b #$01
    sta.w ground_free_mark
.L8:
    jsr.w BattleGfxTouchesObstacle
    bmi .L9
    lda.w enemy_move_kind
    cmp.b #$03
    beq .L10
    jsr.w BattleGfxTouchesFighter
    bpl .L10
.L9:
    ldx.b wandering_enemy
    clc
    lda.b way_angle
    adc.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b way_angle
    lda.b way_angle
    sta.w enemy_heading,x
    inc.w enemy_turned_aside,x
    stz.w enemy_walks,x
    bra .L11
.L10:
    ldx.b wandering_enemy
    stz.w enemy_turned_aside,x
    lda.b #$01
    sta.w enemy_walks,x
.L11:
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:38BF BattleGfxEnemyCharge
; WHAT IT DOES: An enemy that walks straight at the fighter it watches until something is in the way,
; and stops there.
; HOW: Turns towards the fighter each time and takes a step if the ground in front is free. After a
; step the working place is left three too high, because the look for other fighters has already
; added the party's three to the number that is counted on from.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C138BF, $C13944)
BattleGfxEnemyCharge:
    ldx.b wandering_enemy
    stz.w pace_middle_kept,x
    lda.w fighter_x+3,x
    sta.b way_start_x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.b way_start_y
    sta.w enemy_walk_start_y,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.b way_end_x
    lda.w fighter_y,y
    sta.b way_end_y
    lda.b #$08
    sta.b byte_factor_2
    jsr.w BattleGfxAngleBetween
    ldx.b wandering_enemy
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.b #$01
    sta.w enemy_walks,x
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    jsr.w BattleGfxTouchesObstacle
    bmi .L1
    jsr.w BattleGfxTouchesFighter
    bpl .L2
.L1:
    ldx.b wandering_enemy
    inc.w enemy_stands_watching,x
    lda.w enemy_wanted_moves,x
    sta.w enemy_kept_moves,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.w watched_place_x,x
    lda.w fighter_y,y
    sta.w watched_place_y,x
    stz.w enemy_walks,x
.L2:
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:3959 BattleGfxEnemyComeAbreast
; WHAT IT DOES: An enemy that walks only up and down, or only left and right, until it is level with
; the fighter it watches.
; HOW: One of the two ways of moving compares heights, the other sides. The enemy stops when both are
; in the same strip of 32 dots, or when something is in the way.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C13959, $C139DE)
BattleGfxEnemyComeAbreast:
    ldx.b wandering_enemy
    stz.w pace_middle_kept,x
    lda.w fighter_x+3,x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.w enemy_walk_start_y,x
    lda.w enemy_walk_targets,x
    tay
    lda.w enemy_move_kind
    cmp.b #$08
    bne .L2
    lda.w fighter_y,y
    cmp.w fighter_y+3,x
    bcs .L1
    lda.b #$C0
    bra .L4
.L1:
    lda.b #$40
    bra .L4
.L2:
    lda.w fighter_x,y
    cmp.w fighter_x+3,x
    bcs .L3
    lda.b #$80
    bra .L4
.L3:
    tdc
.L4:
    sta.b way_angle
    lda.b #$08
    sta.b byte_factor_2
    ldx.b wandering_enemy
    lda.b way_angle
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.b #$01
    sta.w enemy_walks,x
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    jsr.w BattleGfxTouchesObstacle
    bmi .L6
    jsr.w BattleGfxTouchesFighter
    bmi .L6
    ldx.b wandering_enemy
    lda.w enemy_walk_targets,x
    tay
    lda.w enemy_move_kind
    cmp.b #$08
    bne .L5
    lda.w fighter_y,y
    jsr.w BattleGfxOver32
    sta.b gfx_work_1
    lda.w fighter_y+3,x
    jsr.w BattleGfxOver32
    cmp.b gfx_work_1
    beq .L6
    bra .L7
.L5:
    lda.w fighter_x,y
    jsr.w BattleGfxOver32
    sta.b gfx_work_1
    lda.w fighter_x+3,x
    jsr.w BattleGfxOver32
    cmp.b gfx_work_1
    bne .L7
.L6:
    ldx.b wandering_enemy
    inc.w enemy_stands_watching,x
    lda.w enemy_wanted_moves,x
    sta.w enemy_kept_moves,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.w watched_place_x,x
    lda.w fighter_y,y
    sta.w watched_place_y,x
    stz.w enemy_walks,x
.L7:
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:3A3D BattleGfxEnemyKeepDistance
; WHAT IT DOES: An enemy that walks to a spot at a set distance from the fighter it watches. One way of
; moving stops there; the other has the spot twice as far off and never stops for having reached it.
; HOW: The spot lies on the line between the two. The rest is as in coming closer: a step at a time, and
; a turn to one of the four straight ways where something is in front.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C13A3D, $C13AC2)
BattleGfxEnemyKeepDistance:
    ldx.b wandering_enemy
    stz.w pace_middle_kept,x
    lda.w enemy_turned_aside,x
    beq .L1
    lda.w enemy_heading,x
    sta.b way_angle
    jmp.w .L7
.L1:
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b way_start_y
    lda.w fighter_x+3,x
    sta.b way_end_x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.b way_end_y
    sta.w enemy_walk_start_y,x
    lda.b #$40
    sta.b byte_factor_2
    lda.w enemy_move_kind
    cmp.b #$10
    bne .L2
    lda.b #$80
    sta.b byte_factor_2
.L2:
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxSineTimes
    clc
    adc.b way_start_y
    ldx.b wandering_enemy
    sta.b gfx_work_2
    sta.w enemy_spot_y,x
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    clc
    adc.b way_start_x
    ldx.b wandering_enemy
    sta.b gfx_work_1
    sta.w enemy_spot_x,x
    ldx.b wandering_enemy
    sec
    lda.w fighter_x+3,x
    sbc.b gfx_work_1
    tdc
    sbc.b #$00
    sta.b gfx_work_1+1
    lda.w fighter_y+3,x
    sbc.b gfx_work_2
    tdc
    sbc.b #$00
    sta.b gfx_work_2+1
    lda.b way_angle
    jsr.w BattleGfxOver64
    sta.b gfx_work_3
    and.b #$02
    bne .L4
    lda.b gfx_work_3
    bne .L3
    lda.b gfx_work_1+1
    beq .L6
    lda.b gfx_work_2+1
    beq .L6
    bra .L7
.L3:
    lda.b gfx_work_1+1
    bmi .L6
    lda.b gfx_work_2+1
    beq .L6
    bra .L7
.L4:
    lda.b gfx_work_3
    and.b #$01
    bne .L5
    lda.b gfx_work_1+1
    bmi .L6
    lda.b gfx_work_2+1
    bmi .L6
    bra .L7
.L5:
    lda.b gfx_work_1+1
    beq .L6
    lda.b gfx_work_2+1
    beq .L7
.L6:
    clc
    lda.b way_angle
    adc.b #$80
    sta.b way_angle
.L7:
    lda.b #$08
    sta.b byte_factor_2
    ldx.b wandering_enemy
    lda.b way_angle
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.w enemy_move_kind
    cmp.b #$10
    beq .L8
    ldy.w #$000B
    lda.w enemy_spot_y,x
    sta.w box_middle_y,y
    lda.w enemy_spot_x,x
    sta.w box_middle_x,y
    txa
    clc
    adc.b #$03
    tax
    jsr.w BattleGfxIsWithin4Again
    lda.w too_far_mark
    bmi .L8
    ldx.b wandering_enemy
    inc.w enemy_stands_watching,x
    lda.w enemy_wanted_moves,x
    sta.w enemy_kept_moves,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.w watched_place_x,x
    lda.w fighter_y,y
    sta.w watched_place_y,x
    stz.w enemy_walks,x
    bra .L11
.L8:
    ldx.b wandering_enemy
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    jsr.w BattleGfxTouchesObstacle
    bmi .L9
    lda.w enemy_move_kind
    cmp.b #$03
    beq .L10
    jsr.w BattleGfxTouchesFighter
    bpl .L10
.L9:
    ldx.b wandering_enemy
    clc
    lda.b way_angle
    adc.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b way_angle
    lda.b way_angle
    sta.w enemy_heading,x
    inc.w enemy_turned_aside,x
    stz.w enemy_walks,x
    bra .L11
.L10:
    ldx.b wandering_enemy
    stz.w enemy_turned_aside,x
    lda.b #$01
    sta.w enemy_walks,x
.L11:
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:3BC2 BattleGfxEnemyOrbit
; WHAT IT DOES: An enemy that goes to a circle round the fighter it watches and then walks round him.
; HOW: Off the circle it makes for the nearest spot of it, a step at a time. On it, it aims each time
; at a point a sixteenth of a turn further on, and goes the other way round when something is in front.
; One of the three ways of moving has a circle twice as wide; one does not walk up to the circle but
; stands until the fighter comes that near; one goes through others and over what stops walkers.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C13BC2, $C13C47)
BattleGfxEnemyOrbit:
    ldx.b wandering_enemy
    stz.w pace_middle_kept,x
    lda.w enemy_turned_aside,x
    beq .L1
    lda.w enemy_heading,x
    sta.b way_angle
    jmp.w .L7
.L1:
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b way_start_y
    lda.w fighter_x+3,x
    sta.b way_end_x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.b way_end_y
    sta.w enemy_walk_start_y,x
    lda.b #$20
    sta.w orbit_radius
    lda.w enemy_move_kind
    cmp.b #$0E
    bne .L2
    asl.w orbit_radius
.L2:
    lda.w orbit_radius
    sta.b byte_factor_2
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxSineTimes
    clc
    adc.b way_start_y
    ldx.b wandering_enemy
    sta.b gfx_work_2
    sta.w enemy_spot_y,x
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    clc
    adc.b way_start_x
    ldx.b wandering_enemy
    sta.b gfx_work_1
    sta.w enemy_spot_x,x
    ldx.b wandering_enemy
    sec
    lda.w fighter_x+3,x
    sbc.b gfx_work_1
    tdc
    sbc.b #$00
    sta.b gfx_work_1+1
    lda.w fighter_y+3,x
    sbc.b gfx_work_2
    tdc
    sbc.b #$00
    sta.b gfx_work_2+1
    lda.b way_angle
    jsr.w BattleGfxOver64
    sta.b gfx_work_3
    and.b #$02
    bne .L4
    lda.b gfx_work_3
    bne .L3
    lda.b gfx_work_1+1
    beq .L6
    lda.b gfx_work_2+1
    beq .L6
    bra .L7
.L3:
    lda.b gfx_work_1+1
    bmi .L6
    lda.b gfx_work_2+1
    beq .L6
    bra .L7
.L4:
    lda.b gfx_work_3
    and.b #$01
    bne .L5
    lda.b gfx_work_1+1
    bmi .L6
    lda.b gfx_work_2+1
    bmi .L6
    bra .L7
.L5:
    lda.b gfx_work_1+1
    beq .L6
    lda.b gfx_work_2+1
    beq .L7
.L6:
    clc
    lda.b way_angle
    adc.b #$80
    sta.b way_angle
.L7:
    lda.b #$08
    sta.b byte_factor_2
    ldx.b wandering_enemy
    lda.b way_angle
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    ldy.w #$000B
    lda.w enemy_spot_y,x
    sta.w box_middle_y,y
    lda.w enemy_spot_x,x
    sta.w box_middle_x,y
    txa
    clc
    adc.b #$03
    tax
    jsr.w BattleGfxIsWithin16
    lda.w too_far_mark
    bmi .L8
    jmp.w .L14
.L8:
    ldx.b wandering_enemy
    lda.w enemy_move_kind
    cmp.b #$0D
    bne .L9
    stz.w enemy_walks,x
    bra .L13
.L9:
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    lda.w enemy_move_kind
    cmp.b #$0F
    bne .L10
    lda.b #$01
    sta.w ground_free_mark
.L10:
    jsr.w BattleGfxTouchesObstacle
    bmi .L11
    lda.w enemy_move_kind
    cmp.b #$0F
    beq .L12
    jsr.w BattleGfxTouchesFighter
    bpl .L12
.L11:
    ldx.b wandering_enemy
    clc
    lda.b way_angle
    adc.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b way_angle
    lda.b way_angle
    sta.w enemy_heading,x
    inc.w enemy_turned_aside,x
    stz.w enemy_walks,x
    bra .L13
.L12:
    ldx.b wandering_enemy
    stz.w enemy_turned_aside,x
    lda.b #$01
    sta.w enemy_walks,x
.L13:
    inx
    inx
    inx
    stx.b gfx_work_1
    rts
.L14:
    ldx.b wandering_enemy
    stz.w enemy_turned_aside,x
    lda.w enemy_walk_targets,x
    tay
    lda.w fighter_x,y
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b way_start_y
    lda.w fighter_x+3,x
    sta.b way_end_x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.b way_end_y
    sta.w enemy_walk_start_y,x
    jsr.w BattleGfxAngleBetween
    pha
    ldx.b wandering_enemy
    lda.w orbit_turns_back,x
    bne .L15
    lda.b #$10
    bra .L16
.L15:
    lda.b #$F0
.L16:
    clc
    adc.b way_angle
    sta.b way_angle
    lda.w orbit_radius
    sta.b byte_factor_2
    lda.b way_angle
    jsr.w BattleGfxSineTimes
    ldx.b wandering_enemy
    clc
    adc.w fighter_y,y
    sta.b way_end_y
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.b wandering_enemy
    clc
    adc.w fighter_x,y
    sta.b way_end_x
    lda.w fighter_x+3,x
    sta.b way_start_x
    lda.w fighter_y+3,x
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    pla
    clc
    adc.b #$80
    cmp.b way_angle
    bne .L17
    inc.b way_angle
    lda.w orbit_radius
    cmp.b #$20
    bne .L17
    inc.b way_angle
.L17:
    lda.b #$08
    sta.b byte_factor_2
    ldx.b wandering_enemy
    lda.b way_angle
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    ldx.b wandering_enemy
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    lda.w enemy_move_kind
    cmp.b #$0F
    bne .L18
    lda.b #$01
    sta.w ground_free_mark
.L18:
    jsr.w BattleGfxTouchesObstacle
    bmi .L19
    lda.w enemy_move_kind
    cmp.b #$0F
    beq .L20
    jsr.w BattleGfxTouchesFighter
    bpl .L20
.L19:
    ldx.b wandering_enemy
    lda.w orbit_turns_back,x
    eor.b #$01
    sta.w orbit_turns_back,x
    bra .L21
.L20:
    ldx.b wandering_enemy
    lda.b #$01
    sta.w enemy_walks,x
.L21:
    jmp.w .L13

; @routine C1:3E33 BattleGfxEnemyPaceRound
; WHAT IT DOES: An enemy that walks round and round the place where it began, whoever is near.
; HOW: The first time it keeps a middle point sixteen dots below itself and starts at the top. Then it
; aims each time at the point of an oval, wider than high, a sixteenth of a turn further on. When
; something is in front it turns back and skips a good part of the oval. One of the three ways of
; moving has a small oval; one goes through others and over what stops walkers.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C13E33, $C13EB8)
BattleGfxEnemyPaceRound:
    ldx.b wandering_enemy
    lda.w fighter_x+3,x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.w enemy_walk_start_y,x
    lda.w pace_middle_kept,x
    bne .L1
    inc.w pace_middle_kept,x
    clc
    lda.w fighter_y+3,x
    adc.b #$10
    sta.w pace_middle_y,x
    lda.w fighter_x+3,x
    sta.w pace_middle_x,x
    lda.b #$C0
    sta.w pace_angle,x
    stz.w pace_turns_back,x
.L1:
    lda.w pace_turns_back,x
    bne .L2
    lda.b #$10
    bra .L3
.L2:
    lda.b #$F0
.L3:
    clc
    adc.w pace_angle,x
    sta.w pace_angle,x
    sta.b way_angle
    lda.b #$20
    sta.w pace_radius
    lda.w enemy_move_kind
    cmp.b #$0A
    bne .L4
    lsr.w pace_radius
.L4:
    lda.w pace_radius
    sta.b byte_factor_2
    lda.b way_angle
    jsr.w BattleGfxSineTimes
    ldx.b wandering_enemy
    clc
    adc.w pace_middle_y,x
    sta.b way_end_y
    clc
    lda.w pace_radius
    adc.b #$20
    sta.b byte_factor_2
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    ldx.b wandering_enemy
    clc
    adc.w pace_middle_x,x
    sta.b way_end_x
    lda.w fighter_x+3,x
    sta.b way_start_x
    lda.w fighter_y+3,x
    sta.b way_start_y
    lda.b #$08
    sta.b byte_factor_2
    jsr.w BattleGfxAngleBetween
    ldx.b wandering_enemy
    sta.w enemy_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    ldx.b wandering_enemy
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    lda.w enemy_move_kind
    cmp.b #$0C
    bne .L5
    lda.b #$01
    sta.w ground_free_mark
.L5:
    jsr.w BattleGfxTouchesObstacle
    bmi .L6
    lda.w enemy_move_kind
    cmp.b #$0C
    beq .L10
    jsr.w BattleGfxTouchesFighter
    bpl .L10
.L6:
    lda.b #$58
    sta.b gfx_work_2
    lda.w enemy_move_kind
    cmp.b #$0A
    bne .L7
    lda.b #$30
    sta.b gfx_work_2
.L7:
    ldx.b wandering_enemy
    lda.w pace_turns_back,x
    bne .L8
    sec
    lda.w pace_angle,x
    sbc.b gfx_work_2
    bra .L9
.L8:
    clc
    lda.w pace_angle,x
    adc.b gfx_work_2
.L9:
    sta.w pace_angle,x
    lda.w pace_turns_back,x
    eor.b #$01
    sta.w pace_turns_back,x
    bra .L11
.L10:
    ldx.b wandering_enemy
    lda.b #$01
    sta.w enemy_walks,x
.L11:
    ldx.b wandering_enemy
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:3F5A BattleGfxEnemyGoStraight
; WHAT IT DOES: An enemy that walks one fixed way, one of eight, and stops when something is in front.
; HOW: The way of moving gives the angle; for the four slanting ones it also says which way the enemy
; is to look.
; WAITS: no.
; Entry: A's high byte. Exit: A's high byte.
    %at($C13F5A, $C13FDF)
BattleGfxEnemyGoStraight:
    ldx.b wandering_enemy
    lda.w fighter_x+3,x
    sta.w enemy_walk_start_x,x
    lda.w fighter_y+3,x
    sta.w enemy_walk_start_y,x
    lda.b #$FF
    sta.b gfx_work_1
    lda.w enemy_move_kind
    cmp.b #$11
    bne .L1
    lda.b #$C0
    bra .L8
.L1:
    cmp.b #$12
    bne .L2
    lda.b #$40
    bra .L8
.L2:
    cmp.b #$13
    bne .L3
    tdc
    bra .L8
.L3:
    cmp.b #$14
    bne .L4
    lda.b #$80
    bra .L8
.L4:
    cmp.b #$15
    bne .L5
    lda.b #$03
    sta.b gfx_work_1
    lda.b #$20
    bra .L8
.L5:
    cmp.b #$16
    bne .L6
    lda.b #$01
    sta.b gfx_work_1
    lda.b #$60
    bra .L8
.L6:
    cmp.b #$17
    bne .L7
    lda.b #$02
    sta.b gfx_work_1
    lda.b #$A0
    bra .L8
.L7:
    stz.b gfx_work_1
    lda.b #$E0
    bra .L8
.L8:
    sta.w enemy_heading,x
    sta.b way_angle
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.b gfx_work_1
    bmi .L9
    sta.w fighter_facing+3,x
.L9:
    lda.b #$08
    sta.b byte_factor_2
    lda.b way_angle
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    ldx.b wandering_enemy
    lda.b #$01
    sta.w enemy_walks,x
    clc
    lda.w fighter_y+3,x
    adc.b gfx_work_10
    sta.w box_middle_y+3,x
    clc
    lda.w fighter_x+3,x
    adc.b gfx_work_11
    sta.w box_middle_x+3,x
    inx
    inx
    inx
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    jsr.w BattleGfxTouchesObstacle
    bmi .L10
    jsr.w BattleGfxTouchesFighter
    bpl .L11
.L10:
    ldx.b wandering_enemy
    stz.w enemy_walks,x
    inc.w enemy_stands_watching,x
.L11:
    ldx.b wandering_enemy
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; @routine C1:4021 BattleGfxEnemyGoToMiddle
; WHAT IT DOES: An enemy that walks towards the middle of the field, whatever is in the way.
; HOW: The middle is the fixed point 128 across, 112 down. Nothing is looked at in front.
; WAITS: no.
; Entry: nothing. Exit: A's high byte.
    %at($C14021, $C140A6)
BattleGfxEnemyGoToMiddle:
    ldx.b wandering_enemy
    lda.w fighter_x+3,x
    sta.w enemy_walk_start_x,x
    sta.b way_start_x
    lda.w fighter_y+3,x
    sta.w enemy_walk_start_y,x
    sta.b way_start_y
    lda.b #$80
    sta.b way_end_x
    lda.b #$70
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    ldx.b wandering_enemy
    sta.w enemy_heading,x
    tax
    lda.l facing_of_angle,x
    ldx.b wandering_enemy
    sta.w fighter_facing+3,x
    lda.b #$01
    sta.w enemy_walks,x
    inx
    inx
    inx
    stx.b gfx_work_1
    rts

; The jump table of BattleGfxEnemyStep.
    %at($C13760, $C137E5)
BattleGfxEnemyMove:
    dw lo16(BattleGfxEnemyStand)
    dw lo16(BattleGfxEnemyComeCloser)
    dw lo16(BattleGfxEnemyCharge)
    dw lo16(BattleGfxEnemyComeAbreast)
    dw lo16(BattleGfxEnemyKeepDistance)
    dw lo16(BattleGfxEnemyOrbit)
    dw lo16(BattleGfxEnemyPaceRound)
    dw lo16(BattleGfxEnemyGoStraight)
    dw lo16(BattleGfxEnemyGoToMiddle)
