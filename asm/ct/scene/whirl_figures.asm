; The figures that circle in the whirl scene: three characters and a fixed fourth. Each has a record of 22
; bytes with its pose, its angle and distance from the middle of the screen, and where its picture lies.

; @routine 7E:701E SceneFigureDrawSprites
; WHAT IT DOES: Puts a figure of four sprites into the list of sprites for the next picture.
; HOW: The pose's entry gives the offsets of the four sprites: a byte across and a byte down each. The tiles
; are four in a row, two apart, from the figure's own first one. For each sprite two bits go into the list's
; last part: whether it begins left of the screen, and the large size. The original means to move a sprite
; that is off the screen to a place of its own, but the two tests before it let every number pass.
; WAITS: no.
; Entry: pose the offset of the figure's pose in the character's entry, character the offset of the
; character's entry. Exit: the offset behind the last byte read of the pose.
    %ram_at($7E701E, $7E6FAE)
SceneFigureDrawSprites:
    clc
    adc.l figure_layouts_table,x
    clc
    adc.w #$0020
    sta.b figure_list_pointer
    lda.l figure_layouts_table+2,x
    sta.b figure_list_pointer_bank
    ldx.b sprite_list_next
    ldy.w #$0000
    lda.w #$0000
    sta.w sprite_table+2,x
    inc a
    inc a
    sta.w sprite_table+6,x
    inc a
    inc a
    sta.w sprite_table+10,x
    inc a
    inc a
    sta.w sprite_table+14,x
    sep #$20
    lda.b #$04
    sta.b scene_scratch
.L1:
    lda.b [figure_list_pointer],y
    iny
    rep #$20
    and.w #$00FF
    clc
    adc.b sprite_offset_x
    cmp.w #$0100
    bmi .L2
    bcs .L2
    lda.w #$9801
.L2:
    sta.w sprite_table,x
    asl a
    sep #$20
    lda.b (sprite_bits_next)
    ror a
    sec
    ror a
    sta.b (sprite_bits_next)
    lda.b [figure_list_pointer],y
    iny
    clc
    adc.b sprite_offset_y
    sta.w sprite_table+1,x
    inx
    inx
    inx
    inx
    txa
    and.b #$0F
    bne .L3
    rep #$20
    inc.b sprite_bits_next
    sep #$20
.L3:
    dec.b scene_scratch
    bne .L1
    rep #$20
    stx.b sprite_list_next
    rts

; @routine 7E:74DD SceneFigurePoseOffset
; WHAT IT DOES: Turns the number of a pose into its place in a character's list of poses.
; HOW: An entry has 40 bytes.
; WAITS: no.
; Entry: pose its number. Exit: the offset.
    %ram_at($7E74DD, $7E746D)
SceneFigurePoseOffset:
    and.w #$00FF
    asl a
    asl a
    asl a
    sta.b scene_scratch
    asl a
    asl a
    clc
    adc.b scene_scratch
    rts

; @routine 7E:74EB SceneFigureCharacterOffset
; WHAT IT DOES: Turns the number of a character into its place in the table of the characters' pose lists.
; HOW: An entry is an address of 3 bytes.
; WAITS: no.
; Entry: character its number. Exit: the offset.
    %ram_at($7E74EB, $7E747B)
SceneFigureCharacterOffset:
    and.w #$00FF
    sta.b scene_scratch
    asl a
    clc
    adc.b scene_scratch
    rts

; @routine 7E:74F5 SceneFigureStartAll
; WHAT IT DOES: Sets up the four figures of the whirl scene: the three characters that are there, and the
; fourth, which is always character number 6.
; HOW: The place each stood at and its pose come from what the part of the game before left for it: five
; bytes a figure, the squares across and down, the dots across and down, and the pose. Each figure has its
; own piece of video memory and its own sprite tiles and colors. The place is then turned into an angle and a
; distance.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E74F5, $7E7485)
SceneFigureStartAll:
    pea.w $0000
    pld
    rep #$20
    ldx.w #$0000
    sep #$20
    lda.l figures_stood+4
    sta.b player_place_or_figure_pose,x
    sta.b figure_shown_or_drift_y_frames,x
    rep #$20
    lda.l party_members
    sta.b figure_character,x
    jsr.w SceneFigurePickMotion
    lda.w #$0080
    sta.b figure_tiles_at_or_flyer_scale,x
    lda.w #$3000
    sta.b figure_pose_list,x
    lda.w #$3A08
    sta.b figure_tile_or_drift_x_frames,x
    sep #$20
    lda.l figures_stood
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+2
    sta.b figure_x,x
    lda.l figures_stood+1
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+3
    sta.b player_limit_ahead_or_figure_y,x
    rep #$20
    jsr.w SceneFigureToCircle
    txa
    clc
    adc.w #$0016
    tax
    sep #$20
    lda.l figures_stood+9
    sta.b player_place_or_figure_pose,x
    sta.b figure_shown_or_drift_y_frames,x
    rep #$20
    lda.l party_members+1
    sta.b figure_character,x
    jsr.w SceneFigurePickMotion
    lda.w #$0200
    sta.b figure_tiles_at_or_flyer_scale,x
    lda.w #$3000
    sta.b figure_pose_list,x
    lda.w #$3C20
    sta.b figure_tile_or_drift_x_frames,x
    sep #$20
    lda.l figures_stood+5
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+7
    sta.b figure_x,x
    lda.l figures_stood+6
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+8
    sta.b player_limit_ahead_or_figure_y,x
    rep #$20
    jsr.w SceneFigureToCircle
    txa
    clc
    adc.w #$0016
    tax
    sep #$20
    lda.l figures_stood+14
    sta.b player_place_or_figure_pose,x
    sta.b figure_shown_or_drift_y_frames,x
    rep #$20
    lda.l party_members+2
    sta.b figure_character,x
    jsr.w SceneFigurePickMotion
    lda.w #$0280
    sta.b figure_tiles_at_or_flyer_scale,x
    lda.w #$3000
    sta.b figure_pose_list,x
    lda.w #$3E28
    sta.b figure_tile_or_drift_x_frames,x
    sep #$20
    lda.l figures_stood+10
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+12
    sta.b figure_x,x
    lda.l figures_stood+11
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+13
    sta.b player_limit_ahead_or_figure_y,x
    rep #$20
    jsr.w SceneFigureToCircle
    txa
    clc
    adc.w #$0016
    tax
    sep #$20
    lda.l figures_stood+19
    sta.b player_place_or_figure_pose,x
    sta.b figure_shown_or_drift_y_frames,x
    rep #$20
    lda.w #$0006
    sta.b figure_character,x
    jsr.w SceneFigurePickMotion
    lda.w #$1880
    sta.b figure_tiles_at_or_flyer_scale,x
    lda.w #$3000
    sta.b figure_pose_list,x
    lda.w #$3388
    sta.b figure_tile_or_drift_x_frames,x
    sep #$20
    lda.l figures_stood+15
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+17
    sta.b figure_x,x
    lda.l figures_stood+16
    asl a
    asl a
    asl a
    asl a
    ora.l figures_stood+18
    sta.b player_limit_ahead_or_figure_y,x
    rep #$20
    jsr.w SceneFigureToCircle
    sep #$20
    rts

; @routine 7E:762E SceneFigurePickMotion
; WHAT IT DOES: Gives a figure the motion that belongs to its character.
; HOW: A table of one byte a character holds the number of the motion. The number shown is set to another
; one, so that the motion starts from its beginning.
; WAITS: no.
; Entry: character its number (the low three bits count), figure the offset of the record. Exit: nothing.
    %ram_at($7E762E, $7E75BE)
SceneFigurePickMotion:
    phx
    and.w #$0007
    sep #$20
    tax
    lda.l character_whirl_motions,x
    plx
    sta.b figure_motion,x
    inc a
    sta.b player_right_or_figure_motion,x
    rep #$20
    rts

; @routine 7E:7649 SceneFigureToCircle
; WHAT IT DOES: Works out at which angle and how far from the middle of the screen a figure stands.
; HOW: The angle comes from the routine for it. The distance is the root of the sum of the two squares, which
; the picture chip multiplies.
; WAITS: no.
; Entry: figure the offset of the record. Exit: nothing.
    %ram_at($7E7649, $7E75D9)
SceneFigureToCircle:
    phx
    lda.b player_limit_ahead_or_figure_y,x
    and.w #$00FF
    sec
    sbc.w #$0070
    sta.b scene_scratch+4
    tay
    lda.b figure_x,x
    and.w #$00FF
    sec
    sbc.w #$0080
    sta.b scene_scratch+6
    tax
    jsr.w SceneFigureAngle
    plx
    sta.b player_width_or_figure_angle,x
    sep #$20
    lda.b scene_scratch+4
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    sta.w M7A
    stz.w M7A
    sta.w M7B
    sta.w M7B
    ldy.w MPYL
    lda.b scene_scratch+6
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    sta.w M7A
    stz.w M7A
    sta.w M7B
    sta.w M7B
    rep #$21
    tya
    adc.w MPYL
    jsr.w SceneSquareRoot
    lda.b scene_scratch
    sep #$20
    sta.b player_height_or_figure_distance,x
    rep #$20
    rts

; @routine 7E:76A5 SceneFigureCircle
; WHAT IT DOES: Moves the three characters on along their circles, one step a frame.
; HOW: One angle is added to those of all three; the object that leads the scene gives its speed. The third
; figure is done by going on into the routine for one. The fourth figure stays where it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E76A5, $7E7635)
SceneFigureCircle:
    lda.b figures_turned_or_flyer_frames
    clc
    adc.w object_b_work_04
    sta.b figures_turned_or_flyer_frames
    ldx.w #$0000
    jsr.w SceneFigurePlace
    ldx.w #$0016
    jsr.w SceneFigurePlace
    ldx.w #$002C

; @routine 7E:76BC SceneFigurePlace
; WHAT IT DOES: Works out where one figure stands on its circle and which way it looks.
; HOW: The quarter of the circle, taken an eighth further on, picks the way it looks from a table. The
; distance times the cosine and the sine of the angle, added to the middle of the screen, gives the place.
; The carry left by the sine routine (the second half of the circle) is added too.
; WAITS: no.
; Entry: figure the offset of the record. Exit: nothing.
    %ram_at($7E76BC, $7E764C)
SceneFigurePlace:
    lda.b figures_turned_or_flyer_frames
    clc
    adc.b player_width_or_figure_angle,x
    pha
    phx
    clc
    adc.w #$0080
    xba
    and.w #$0003
    tax
    sep #$20
if !JP == 0
    lda.l circle_looks,x
else
    lda.l circle_looks_jp,x
endif
    and.b #$03
    plx
    sta.b scene_work_65,x
    rep #$20
    pla
    phx
    jsr.w SceneCosine
    plx
    sep #$20
    sta.w M7A
    xba
    sta.w M7A
    lda.b player_height_or_figure_distance,x
    sta.w M7B
    sta.w M7B
    lda.w MPYM
    adc.b #$80
    sta.b figure_x,x
    rep #$21
    lda.b figures_turned_or_flyer_frames
    adc.b player_width_or_figure_angle,x
    phx
    jsr.w SceneSine
    plx
    sep #$20
    sta.w M7A
    xba
    sta.w M7A
    lda.b player_height_or_figure_distance,x
    sta.w M7B
    sta.w M7B
    lda.w MPYM
    adc.b #$70
    sta.b player_limit_ahead_or_figure_y,x
    rep #$20
    rts

; @routine 7E:7721 SceneFigureDrawAll
; WHAT IT DOES: Draws the four figures, and gets the picture of one of them ready if its pose has changed.
; HOW: Beginning with the figure whose turn it is, looks for one whose pose is not the one in video memory;
; the first found has its tiles put together in work RAM for the next vertical blank, and the turn passes to
; the next. So no more than one picture a frame is sent. Then puts all four into the sprite list and moves
; their poses on.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the last figure left it, which goes on to the next task.
    %ram_at($7E7721, $7E76B1)
SceneFigureDrawAll:
    lda.w #$FFFF
    sta.b figure_upload_place
    lda.w #$0004
    sta.b figures_left_or_flyer_width
    ldx.b figure_turn_or_roll_fast
.L1:
    sep #$20
    lda.b player_place_or_figure_pose,x
    cmp.b figure_shown_or_drift_y_frames,x
    beq .L2
    sta.b figure_shown_or_drift_y_frames,x
    rep #$20
    phx
    lda.b figure_tiles_at_or_flyer_scale,x
    sta.b figure_upload_place
    lda.b figure_character,x
    jsr.w SceneFigureCharacterOffset
    tay
    lda.b player_place_or_figure_pose,x
    jsr.w SceneFigurePoseOffset
    tyx
    ldy.w #$1C00
    jsr.w SceneFigureBuildPicture
    plx
    jsr.w SceneFigureNextTurn
    bra .L3
.L2:
    rep #$20
    jsr.w SceneFigureNextTurn
    dec.b figures_left_or_flyer_width
    bne .L1
.L3:
    ldx.w #$0000
.L4:
    jsr.w SceneFigureDraw
    jsr.w SceneFigureStepPose
    txa
    clc
    adc.w #$0016
    tax
    cpx.w #$0058
    bne .L4
    rts

; @routine 7E:7774 SceneFigureNextTurn
; WHAT IT DOES: Passes the turn to have its picture looked at to the next figure.
; HOW: Behind the fourth comes the first.
; WAITS: no.
; Entry: figure the offset of the record. Exit: the offset of the next.
    %ram_at($7E7774, $7E7704)
SceneFigureNextTurn:
    pha
    txa
    clc
    adc.w #$0016
    tax
    cmp.w #$0058
    bne .L1
    ldx.w #$0000
.L1:
    stx.b figure_turn_or_roll_fast
    pla
    rts

; @routine 7E:7787 SceneFigureDraw
; WHAT IT DOES: Puts one figure into the sprite list, in the pose whose picture is in video memory.
; HOW: Writes the figure's first tile into the instruction of the drawing routine that loads it, and hands
; over the place.
; WAITS: no.
; Entry: figure the offset of the record. Exit: the Y register as the drawing left it.
    %ram_at($7E7787, $7E7717)
SceneFigureDraw:
    phx
    lda.b figure_tile_or_drift_x_frames,x
    sta.l figure_drawn_tile
    lda.b figure_x,x
    and.w #$00FF
    sta.b sprite_offset_x
    lda.b player_limit_ahead_or_figure_y,x
    and.w #$00FF
    sta.b sprite_offset_y
    lda.b figure_shown_or_drift_y_frames,x
    jsr.w SceneFigurePoseOffset
    pha
    lda.b figure_character,x
    jsr.w SceneFigureCharacterOffset
    tax
    pla
    jsr.w SceneFigureDrawSprites
    plx
    rts

; @routine 7E:77AE SceneFigureStepPose
; WHAT IT DOES: Moves a figure's motion on: when the time of a pose is up, the next pose of the list comes.
; HOW: Two lists run side by side, one of poses and one of their times. $FF ends the poses. The lists start
; again then, and also when the figure has got another motion. When it looks another way the next pose comes
; at once.
; WAITS: no.
; Entry: figure the offset of the record, y a register that is handed on. Exit: y, or the way the figure
; looks when the lists were started again.
    %ram_at($7E77AE, $7E773E)
SceneFigureStepPose:
    sep #$20
    pea.w $00E4
    plb
    lda.b figure_motion,x
    cmp.b player_right_or_figure_motion,x
    bne .L2
    lda.b scene_work_65,x
    cmp.b figure_looks_shown,x
    bne .L1
    dec.b figure_frames_left,x
    bne .L4
.L1:
    lda.b (figure_pose_list,x)
    cmp.b #$FF
    bne .L3
.L2:
    lda.b scene_work_65,x
    sta.b figure_looks_shown,x
    lda.b figure_motion,x
    sta.b player_right_or_figure_motion,x
    jsr.w SceneFigureFindMotion
    lda.b (figure_pose_list,x)
.L3:
    sta.b player_place_or_figure_pose,x
    lda.b (player_hidden_or_figure_times,x)
    sta.b figure_frames_left,x
    rep #$20
    inc.b figure_pose_list,x
    inc.b player_hidden_or_figure_times,x
.L4:
    plb
    rep #$20
    rts

; @routine 7E:77E7 SceneFigureFindMotion
; WHAT IT DOES: Finds the lists of poses and of times of a figure's motion.
; HOW: Two tables with a word a character give the start of its lists. A motion takes four bytes of either.
; The pose list has four parts of the same length, one for each way to look; the length is worked out from
; where the next character's list starts.
; WAITS: no.
; Entry: figure the offset of the record. Exit: the way the figure looks, 0 to 3 (it is left in Y).
    %ram_at($7E77E7, $7E7777)
SceneFigureFindMotion:
    rep #$20
    lda.b figure_character,x
    and.w #$00FF
    asl a
    tay
    lda.w figure_movements_table,y
    sta.b scene_scratch+6
    lda.b figure_motion,x
    and.w #$00FF
    asl a
    asl a
    sta.b scene_scratch+2
    clc
    adc.w figure_durations_table,y
    sta.b player_hidden_or_figure_times,x
    sta.b scene_scratch+4
    lda.w figure_movements_table+2,y
    sec
    sbc.b scene_scratch+6
    lsr a
    sta.b scene_scratch+10
    lsr a
    sta.b scene_scratch+8
    lda.b scene_work_65,x
    and.w #$00FF
    tay
    lda.b scene_scratch+6
    cpy.w #$0000
    beq .L3
    cpy.w #$0001
    beq .L1
    cpy.w #$0002
    beq .L2
    clc
    adc.b scene_scratch+10
.L1:
    clc
    adc.b scene_scratch+8
    bra .L3
.L2:
    clc
    adc.b scene_scratch+10
.L3:
    clc
    adc.b scene_scratch+2
    sta.b figure_pose_list,x
    sep #$20
    rts

; @routine 7E:7868 SceneFigureUpload
; WHAT IT DOES: Sends the picture of the figure whose pose has changed to video memory, if there is one.
; HOW: Two copies of 256 bytes, the upper and the lower half of the tiles; the second goes on in work RAM
; where the first stopped.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7868, $7E77F8)
SceneFigureUpload:
    ldx.b figure_upload_place
    cpx.w #$FFFF
    beq .L1
    stx.w VMADDL
    ldy.w #$1801
    sty.w DMAP7
    ldx.w #$1C00
    stx.w A1T7L
    stz.w A1B7
    ldx.w #$0100
    stx.w DAS7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    rep #$20
    lda.b figure_upload_place
    clc
    adc.w #$0100
    sta.w VMADDL
    sep #$20
    ldx.w #$0100
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
.L1:
    rts
