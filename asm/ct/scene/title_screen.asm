; The title: a large picture that swings like a pendulum and comes to rest, the title's sprites that wheel
; into place, and the ground that waves below.

; @routine 7E:5978 SceneTitleSetUp
; WHAT IT DOES: Sets up the title: pictures, maps, colours, the starting places of everything that moves, the
; screen's layers, and the music.
; HOW: Packed pictures are unpacked and sent one after the other. The object's script is run once. The five
; sliding groups all start at one place and have a goal each, in sixteenths of a dot.
; WAITS: until the sound program reports the music's first cue.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5978, $7E5978)
SceneTitleSetUp:
    jsr.w SceneUnpackToHighRam
    lda.b #$80
    sta.w VMAIN
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #$0048
    jsr.w SceneUnpack
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #$0045
    jsr.w SceneUnpack
    ldx.w #$5000
    stx.w VMADDL
    jsl SceneSendUnpacked
    ldx.w #$0000
    stx.w VMADDL
    ldy.w #$00A0
    jsr.w SceneSendDotTiles
    ldx.w #$004E
    jsr.w SceneUnpack
    ldx.w #$6400
    stx.w VMADDL
    jsl SceneSendUnpacked
    ldx.w #$004B
    jsr.w SceneUnpack
    ldx.w #$6000
    stx.w VMADDL
    jsr.w SceneSendTilesAndMap
    stz.w unpack_target_high+1
    sta.w VMAIN
    lda.b #$09
    sta.w DMAP7
    ldx.w #$6480
    stx.w VMADDL
    ldx.w #$0F00
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$2000
    stx.w unpack_target
    ldx.w #$0051
    jsr.w SceneUnpack
    jsr.w SceneCopyColours
    rep #$20
    phd
    lda.w #$5B05
    sta.w object_a_script
    phb
    jsr.w SceneObjectA
    plb
    pld
    lda.w #$0670
    sta.b whirl_wave_angle+1
    lda.w #$0770
    sta.b figure_character
    lda.w #$0860
    sta.b figure_x
    lda.w #$09A0
    sta.b figure_tiles_at_or_flyer_scale
    lda.w #$0A90
    sta.b figure_tile_or_drift_x_frames
    lda.w #$05A0
    sta.b scene_work_46
    sta.b player_screen_y_or_roll_line
    sta.b scene_work_4a
    sta.b scene_work_4c
    sta.b scene_work_4e
    ldx.w #$00F8
    stx.b player_push_left+1
    lda.w #$00D8
    sta.b figure_frames_left
    lda.w #$0082
    sta.b names_column
    lda.w #$14C8
    sta.b figure_looks_shown
    lda.w #$0200
    sta.b rival_screen_x_or_sway_strength+1
    lda.w #$FFFF
    sta.l text_colour_sent
    sta.l text_colour_kept
    lda.w #$2100
    tcd
    sep #$20
    lda.b #$07
    sta.b BGMODE
    lda.b #$80
    sta.b M7SEL
    ldx.w #$1001
    stx.b TM
    ldx.w #$6065
    stx.b BG1SC
    lda.b #$70
    sta.b BG3SC
    lda.b #$55
    sta.b BG12NBA
    ldx.w #$2102
    stx.b CGWSEL
    lda.b #$20
    sta.b M7X
    lda.b #$00
    sta.b M7X
    lda.b #$C0
    sta.b M7Y
    lda.b #$FF
    sta.b M7Y
    lda.b #$40
    sta.b BG2HOFS
    lda.b #$FF
    sta.b BG2HOFS
    lda.b #$0F
    sta.w screen_brightness
    ldx.w #$0101
    stx.w scene_fade_frames
    jsl FieldClearPaletteSlotsEntry
    lda.b #$30
    jsr.w SceneStartMusic
.L1:
    lda.w APUIO3
    and.b #$0F
    beq .L1
    rts

; @routine 7E:5B99 SceneTitleLeaveByButton
; WHAT IT DOES: A frame task: any button ends the title.
; HOW: Not while one of two locks is set. The music fades out in a task of its own, and unless L or R is held
; down with the button a mark is left for the part of the game that comes next. The task ends itself.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
    %ram_at($7E5B99, $7E5B8D)
SceneTitleLeaveByButton:
    lda.b rival_screen_y_or_sway_x+1
    bne .L2
    lda.b rival_speed_or_sway_y+1
    bne .L2
    lda.b pad_buttons
    beq .L2
    sep #$20
    inc.b rival_speed_or_sway_y+1
    ldx.w #$34AB
    jsr.w SceneAddFrameTask
    lda.b pad_buttons
    bit.b #$30
    bne .L1
    lda.b #$01
    sta.l title_left_by_button
.L1:
    jmp.w SceneEndFrameTask
.L2:
    rts

; @routine 7E:5BBF SceneTitleCalmWaves
; WHAT IT DOES: A frame task: lets the title's waves grow lower, and ends itself when they are flat.
; HOW: Every 32 frames their height falls by one.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
    %ram_at($7E5BBF, $7E5BB3)
SceneTitleCalmWaves:
    lda.b frame_count
    and.w #$001F
    bne .L1
    dec.w horizon_line_or_title_wave
    bne .L1
    jmp.w SceneEndFrameTask
.L1:
    rts

; @routine 7E:5BCF SceneTitleSwing
; WHAT IT DOES: A frame task: swings the title's large picture like a pendulum, a little less far each time,
; and works out its matrix.
; HOW: The cosine of an angle that grows by 7 a frame, times a width that falls by one a frame and stops at
; 1, is added to half a turn. Cosine and sine of that times the picture's size are the matrix. The picture's
; scroll down is what a division of 65536 by the size gives, less 256.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5BCF, $7E5BC3)
SceneTitleSwing:
    lda.b figure_looks_shown
    clc
    adc.w #$0007
    sta.b figure_looks_shown
    jsr.w SceneCosine
    php
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b scene_scratch
    lda.b rival_screen_x_or_sway_strength+1
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    lsr a
    lsr a
    plp
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    clc
    adc.w #$0200
    sta.b scene_scratch+14
    jsr.w SceneCosine
    sta.b scene_scratch
    lda.w view_size
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    inc a
    sta.b figure_shown_or_drift_y_frames
    sta.b figure_pose_list
    lda.b scene_scratch+14
    jsr.w SceneSine
    php
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b scene_scratch
    lda.w view_size
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b drift_depth_frames
    eor.w #$FFFF
    inc a
    sta.b figure_motion
    stz.b scene_scratch
    stz.b scene_scratch+6
    lda.w #$0001
    sta.b scene_scratch+2
    lda.w view_size
    sta.b scene_scratch+4
    jsr.w SceneDivideLong
    lda.b scene_scratch+8
    sec
    sbc.w #$0100
    sta.w view_scroll_y
    dec.b rival_screen_x_or_sway_strength+1
    bne .L5
    inc.b rival_screen_x_or_sway_strength+1
.L5:
    rts

; @routine 7E:5C57 SceneTitleShowPicture
; WHAT IT DOES: Puts the title's swinging picture on the screen: its matrix and its place.
; HOW: The numbers go out a byte at a time.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5C57, $7E5C4B)
SceneTitleShowPicture:
    lda.b figure_shown_or_drift_y_frames
    sta.w M7A
    lda.b player_width_or_figure_angle
    sta.w M7A
    lda.b drift_depth_frames
    sta.w M7B
    lda.b player_height_or_figure_distance
    sta.w M7B
    lda.b figure_motion
    sta.w M7C
    lda.b player_right_or_figure_motion
    sta.w M7C
    lda.b figure_pose_list
    sta.w M7D
    lda.b player_foot
    sta.w M7D
    lda.w view_scroll_x
    sta.w BG1HOFS
    lda.w view_scroll_x+1
    sta.w BG1HOFS
    lda.w view_scroll_y
    sta.w BG1VOFS
    lda.w view_scroll_y+1
    sta.w BG1VOFS
    rts

; @routine 7E:5C98 SceneTitleWheelIn
; WHAT IT DOES: A frame task: brings the title's sprites round an arc to the place where they stay, and then
; ends itself.
; HOW: The angle falls by two a frame. Across is the cosine times 216, down the sine times 195. At the end
; the layers shown change, the object's next script starts and the sprites stand at fixed places.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
    %ram_at($7E5C98, $7E5C8C)
SceneTitleWheelIn:
    lda.b player_push_left+1
    dec a
    dec a
    cmp.w #$0070
    bpl .L1
    lda.w #$0013
    sta.w TM
    lda.w #ver($5B51,$5B45)
    sta.w object_a_script
    lda.w #$0038
    sta.b figure_frames_left
    lda.w #$003A
    sta.b names_column
    jmp.w SceneEndFrameTask
.L1:
    sta.b player_push_left+1
    jsr.w SceneCosine
    php
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b scene_scratch
    lda.w #$00D8
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    plp
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    adc.w #$FFE0
    sta.b figure_frames_left
    lda.b player_push_left+1
    jsr.w SceneSine
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b scene_scratch
    lda.w #$00C3
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    bpl .L5
    eor.w #$FFFF
    inc a
.L5:
    adc.w #$FFC0
    sta.b names_column
    rts

; @routine 7E:5D01 SceneTitleDrawEmblem
; WHAT IT DOES: A frame task: draws the title's largest group of sprites in two halves, one 64 lines below
; the other.
; HOW: Both from the place that the arc task moves.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E5D01, $7E5CF5)
SceneTitleDrawEmblem:
    lda.b figure_frames_left
    sta.b sprite_offset_x
    lda.b names_column
    sta.b sprite_offset_y
    lda.w #ver($603F,$6008)
    jsl SceneDrawParts
    lda.b names_column
    clc
    adc.w #$0040
    sta.b sprite_offset_y
    lda.w #ver($60BC,$6085)
    jsl SceneDrawParts
    rts

; @routine 7E:5D20 SceneTitleDrawLine
; WHAT IT DOES: A frame task: draws a group of the title's sprites at a fixed place in the picture's middle.
; HOW: Hands their description to the sprite routine.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E5D20, $7E5D14)
SceneTitleDrawLine:
    lda.w #$0064
    sta.b sprite_offset_y
    lda.w #$003A
    sta.b sprite_offset_x
    lda.w #ver($61B4,$617D)
    jsl SceneDrawParts
    rts

; @routine 7E:5D32 SceneTitleDrawLateLine
; WHAT IT DOES: A frame task that differs by version. The US one draws a block of large sprites near the
; screen's foot for a time and then ends itself; 60 frames before that it lets the buttons end the title. The
; Japanese one slides in the five groups of sprites.
; HOW: The US version counts its frames down. The Japanese version is what the US version has in a routine of
; its own.
; WAITS: no.
; Entry: s1 the task's place in the list. Exit: y the next free place in the sprite list; drop when the task
; ended.
    %ram_at($7E5D32, $7E5D3A)
SceneTitleDrawLateLine:
    lda.w #ver($0090,$0052)
if !JP == 0
    sta.b sprite_offset_x
    lda.w #$00B0
    sta.b sprite_offset_y
    lda.w #$61D9
    jsl SceneDrawLargeParts
    dec.b rival_gain_or_light_point_x+1
    bne .L1
    jmp.w SceneEndFrameTask
.L1:
    lda.b rival_gain_or_light_point_x+1
    cmp.w #$003C
    bne .L2
    ldx.w #$5B99
    jsr.w SceneAddFrameTask
    sep #$20
    stz.w reset_by_buttons_off
.L2:
    rts
else
    sta.b sprite_offset_y
    ldx.w #$0000
.J1:
    lda.w scene_work_46,x
    clc
    adc.l title_group_speeds,x
    cmp.w whirl_wave_angle+1,x
    bmi .J2
    lda.w whirl_wave_angle+1,x
.J2:
    sta.w scene_work_46,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b sprite_offset_x
    lda.l title_group_sprites,x
    phx
    jsl SceneDrawParts
    plx
    inx
    inx
    cpx.w #$000A
    bne .J1
    rts
endif

if !JP == 0
; @routine 7E:5D71 SceneTitleSlideGroups
; WHAT IT DOES: A frame task: slides five groups of sprites in from the left to their places.
; HOW: Each has its own speed and its own goal, in sixteenths of a dot.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E5D71, $7E5D71)
SceneTitleSlideGroups:
    lda.w #$0052
    sta.b sprite_offset_y
    ldx.w #$0000
.L1:
    lda.w scene_work_46,x
    clc
    adc.l title_group_speeds,x
    cmp.w whirl_wave_angle+1,x
    bmi .L2
    lda.w whirl_wave_angle+1,x
.L2:
    sta.w scene_work_46,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$00FF
    sta.b sprite_offset_x
    lda.l title_group_sprites,x
    phx
    jsl SceneDrawParts
    plx
    inx
    inx
    cpx.w #$000A
    bne .L1
    rts
endif

; @routine 7E:5DA7 SceneTitleShowWaves
; WHAT IT DOES: Called by the object's script: changes the title's screen to the layers whose columns can
; wave.
; HOW: Screen mode 2, whose third layer moves each column up and down, and no mosaic. The object's scroll
; down is set too.
; WAITS: no.
; Entry: page the calling object's page. Exit: nothing.
    %ram_at($7E5DA7, $7E5D70)
SceneTitleShowWaves:
    lda.w #$0002
    sta.l BGMODE
    lda.w #$FFB9
    sta.b view_scroll_y
    rts

; @routine 7E:5DB4 SceneTitleColoursOne
; WHAT IT DOES: Called by the object's script: starts a slow change of 16 of the title's colours.
; HOW: Fills the first of the game's colour effects.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5DB4, $7E5D7D)
SceneTitleColoursOne:
    sep #$20
    pea.w $7E00
    plb
    lda.b #$50
    sta.w colour_effect_kind
    lda.b #$C0
    sta.w colour_effect_first
    lda.b #$10
    sta.w colour_effect_count
    lda.b #$04
    sta.w colour_effect_speed
    stz.w colour_effect_state
    lda.b #$01
    sta.w colour_effect_wait
    lda.b #$00
    sta.w colour_effect_step
    lda.b #$00
    sta.w colour_effect_from
    lda.b #$FF
    sta.w colour_effect_to
    plb
    rep #$20
    rts

; @routine 7E:5DE9 SceneTitleColoursTwo
; WHAT IT DOES: Called by the object's script: starts a change of 11 of the title's colours the other way.
; HOW: Fills the first of the game's colour effects.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5DE9, $7E5DB2)
SceneTitleColoursTwo:
    sep #$20
    pea.w $7E00
    plb
    lda.b #$40
    sta.w colour_effect_kind
    lda.b #$B0
    sta.w colour_effect_first
    lda.b #$0B
    sta.w colour_effect_count
    lda.b #$02
    sta.w colour_effect_speed
    stz.w colour_effect_state
    lda.b #$01
    sta.w colour_effect_wait
    lda.b #$03
    sta.w colour_effect_step
    lda.b #$80
    sta.w colour_effect_from
    lda.b #$00
    sta.w colour_effect_to
    plb
    rep #$20
    rts

; @routine 7E:5E1E SceneTitleDrawFoot
; WHAT IT DOES: A frame task: draws two groups of sprites side by side at the title's foot.
; HOW: Hands their descriptions to the sprite routine.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E5E1E, $7E5DE7)
SceneTitleDrawFoot:
    lda.w #$00D0
    sta.b sprite_offset_y
    lda.w #$0078
    sta.b sprite_offset_x
    lda.w #ver($6186,$614F)
    jsl SceneDrawParts
    lda.w #$00B8
    sta.b sprite_offset_x
    lda.w #ver($61A7,$6170)
    jsl SceneDrawParts
    rts

; @routine 7E:5FFE SceneTitleWaves
; WHAT IT DOES: A frame task: lets waves run through the title's picture from the middle to the right.
; HOW: Each column takes over the height of the one to its left, and the middle one gets a new height from
; the sine of the frame count, times the waves' size.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5FFE, $7E5FC7)
SceneTitleWaves:
    ldx.w #$007C
.L1:
    lda.w scene_buffer_one,x
    sta.w scene_buffer_one+2,x
    dex
    dex
    cpx.w #$003E
    bne .L1
    lda.b frame_count
    asl a
    asl a
    asl a
    asl a
    jsr.w SceneSine
    php
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b scene_scratch
    lda.w horizon_line_or_title_wave
    sta.b scene_scratch+2
    jsr.w SceneMultiply
    lda.b scene_scratch+5
    plp
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sec
    sbc.w #$004A
    and.w #$03FF
    ora.w #$2000
    sta.w scene_buffer_one+64
    rts

; @routine 7E:6212 SceneTitleSendWaves
; WHAT IT DOES: Sends the heights of the title's columns to the picture memory, and sets the third layer's
; scroll.
; HOW: 128 bytes go to the map the screen mode takes its column heights from.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6212, $7E61A2)
SceneTitleSendWaves:
    ldx.w #$7000
    stx.w VMADDL
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$0C00
    stx.w A1T7L
    lda.b #$00
    sta.w A1B7
    ldx.w #$0080
    stx.w DAS7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    lda.w scene_work_44
    sta.w BG3HOFS
    lda.w scene_work_44+1
    sta.w BG3HOFS
    rts
