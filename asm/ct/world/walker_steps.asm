; What everybody who walks or flies on the world map needs: the trail the followers walk in, the
; walking and standing pictures, the four tiles at a place, and the next tile in a direction.

; @routine C2:391C WorldTrailFill
; WHAT IT DOES: Fills the trail the followers walk in with the party's place, so that they start out
; together.
; HOW: Sixteen places, x and y in two lists.
; WAITS: no.
; Entry: the party's place. Exit: nothing.
    %at($C2391C, $C2391C)
WorldTrailFill:
    ldy.w #$0010
    ldx.w #$0000
.L1:
    lda.w world_walker_places
    sta.w world_trail_x,x
    lda.w world_walker_places+2
    sta.w world_trail_y,x
    inx
    inx
    dey
    bne .L1
    rts

; @routine C2:3934 WorldTrailAdd
; WHAT IT DOES: The leader's place goes into the trail the followers walk in.
; HOW: The trail is a ring of sixteen places; the index, in bytes, goes on by one place.
; WAITS: no.
; Entry: x: the leader's slot. Exit: nothing.
    %at($C23934, $C23934)
WorldTrailAdd:
    lda.w world_trail_at
    and.w #$00FF
    tay
    lda.w world_object_x,x
    sta.w world_trail_x,y
    lda.w world_object_y,x
    sta.w world_trail_y,y
    iny
    iny
    tya
    and.w #$001F
    sep #$20
    sta.w world_trail_at
    rts

; @routine C2:3953 WorldWalkerShowWalking
; WHAT IT DOES: Gives the running object the picture of a character walking the way it looks.
; HOW: Two moving pictures for each of the four ways, one starting with the left and one with the
; right foot. The sign that somebody is walking falls out when the way is doubled.
; WAITS: no.
; Entry: the character's number at the first scratch place, the slot in work RAM. Exit: the slot.
    %at($C23953, $C23953)
WorldWalkerShowWalking:
    sep #$20
    ldx.b world_current_object
    tdc
    lda.w world_object_way,x
    asl a
    sta.b world_argument_2
    lda.w world_object_foot_or_limit,x
    and.b #$01
    clc
    adc.b world_argument_2
    tax
    lda.l world_walking_pictures,x
    sta.b world_argument_2
    lda.b world_argument_1
    cmp.b #$06
    bne .L1
    clc
    lda.b world_argument_2
    adc.b #$0C
    sta.b world_argument_2
.L1:
    lda.b world_argument_2
    jmp.w WorldSetPicture

; @routine C2:3987 WorldWalkerShowStanding
; WHAT IT DOES: Gives the running object the picture of a character standing, the way it looks.
; HOW: One picture for each of the four ways.
; WAITS: no.
; Entry: the character's number at the first scratch place, the slot in work RAM. Exit: nothing.
    %at($C23987, $C23987)
WorldWalkerShowStanding:
    sep #$20
    ldx.b world_current_object
    tdc
    lda.w world_object_way,x
    and.b #$03
    tax
    lda.l world_standing_pictures,x
    sta.b world_argument_2
    lda.b world_argument_1
    cmp.b #$06
    bne .L1
    clc
    lda.b world_argument_2
    adc.b #$0C
    sta.b world_argument_2
.L1:
    lda.b world_argument_2
    jmp.w WorldSetPicture

; @routine C2:39AE WorldTileIsMarked
; WHAT IT DOES: Says whether the running object stands on a tile with an exit or an event.
; HOW: Bit 2 of both upper tiles at its place must be set.
; WAITS: no.
; Entry: the slot of the running object, its tiles looked up. Exit: carry set if marked.
    %at($C239AE, $C239AE)
WorldTileIsMarked:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    and.w #$0404
    cmp.w #$0404
    sep #$20
    bne .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:39C3 WorldTileBlocksWalking
; WHAT IT DOES: Says whether the tiles looked up last cannot be walked on.
; HOW: Bits 0 and 1 of both upper tiles must be clear for a free way.
; WAITS: no.
; Entry: the slot of the running object, the tiles looked up. Exit: x: the slot; carry set if
; blocked.
    %at($C239C3, $C239C3)
WorldTileBlocksWalking:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    and.w #$0303
    sep #$20
    beq .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:39D5 WorldTilesAtPlace
; WHAT IT DOES: Looks up what the four tiles around a place on the map are like, for the running
; object: may one walk, land or enter there?
; HOW: The place in pixels becomes one in tiles of 8 pixels. The tiles are the column before it and
; its own, in the row above and its own, wrapped at the edges of a map of 192 by 128 tiles. Their
; properties go into four bytes of the object: above left, above right, left, right.
; WAITS: no.
; Entry: the place, x and y, at two scratch words. Exit: the slot; the two words hold tiles now.
    %at($C239D5, $C239D5)
WorldTilesAtPlace:
    rep #$20
    lda.b world_look_x
    lsr a
    lsr a
    lsr a
    sta.b world_look_x
    lda.b world_look_y_or_script_wait
    lsr a
    lsr a
    lsr a
    sta.b world_look_y_or_script_wait
    sep #$20
    ldy.w #$5800
    sty.b world_object_tiles
    lda.b #$7E
    sta.b world_object_x_fraction
    ldy.w #$7000
    sty.b world_tile_kinds_pointer
    lda.b #$7E
    sta.b world_tile_kinds_bank
    ldx.b world_current_object
    rep #$20
    lda.b world_look_x
    dec a
    bpl .L1
    lda.w #$00BF
.L1:
    sta.b world_argument_1
    lda.b world_look_y_or_script_wait
    dec a
    and.w #$007F
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_object_tiles_above,x
    lda.b world_look_x
    sta.b world_argument_1
    rep #$20
    lda.b world_look_y_or_script_wait
    dec a
    and.w #$007F
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_layer_2_x_high,x
    rep #$20
    lda.b world_look_x
    dec a
    bpl .L2
    lda.w #$00BF
.L2:
    sta.b world_argument_1
    lda.b world_look_y_or_script_wait
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_object_member_or_tiles,x
    lda.b world_look_x
    sta.b world_argument_1
    lda.b world_look_y_or_script_wait
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_layer_3_x_high,x
    rts

; @routine C2:3A56 WorldTargetNextTile
; WHAT IT DOES: The running object's target becomes the next tile the way it goes.
; HOW: Its place, plus or minus 8 pixels where the speed is not 0.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: nothing.
    %at($C23A56, $C23A56)
WorldTargetNextTile:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x,x
    sta.w world_object_target_x,x
    lda.w world_object_y,x
    sta.w world_object_target_y,x
    lda.w #$0008
    ldy.w world_object_x_speed,x
    beq .L2
    bpl .L1
    lda.w #$FFF8
.L1:
    clc
    adc.w world_object_target_x,x
    sta.w world_object_target_x,x
.L2:
    lda.w #$0008
    ldy.w world_object_y_speed,x
    beq .L4
    bpl .L3
    lda.w #$FFF8
.L3:
    clc
    adc.w world_object_target_y,x
    sta.w world_object_target_y,x
.L4:
    rts

; @routine C2:3A8F WorldTargetWrap
; WHAT IT DOES: Brings the running object's target back onto the map when it lies past an edge.
; HOW: The map is 1536 pixels wide and 1024 high, and goes round both ways.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: the slot.
    %at($C23A8F, $C23A8F)
WorldTargetWrap:
    ldx.b world_current_object
    lda.w world_object_target_x,x
    bpl .L1
    clc
    adc.w #$0600
    bra .L2
.L1:
    cmp.w #$0600
    bcc .L2
    sbc.w #$0600
.L2:
    sta.w world_object_target_x,x
    lda.w world_object_target_y,x
    and.w #$03FF
    sta.w world_object_target_y,x
    rts

; @routine C2:3ACB WorldPartyTileFromPlace
; WHAT IT DOES: Works out the tile the party stands on.
; HOW: The place in pixels, by eighths; x and y are bytes side by side.
; WAITS: no.
; Entry: the party's place. Exit: nothing.
    %at($C23ACB, $C23ACB)
WorldPartyTileFromPlace:
    rep #$20
    lda.w world_walker_places
    lsr a
    lsr a
    lsr a
    sta.w party_tile_x
    lda.w world_walker_places+2
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.w party_tile_y
    rts
