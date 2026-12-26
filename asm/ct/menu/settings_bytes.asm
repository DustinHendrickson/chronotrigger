; The player's settings between the three bytes that are saved and the bytes the screens work with.

; @routine C2:92F4 MenuUnpackSettings
; WHAT IT DOES: Spreads the settings out of the saved bytes, one to a byte.
; HOW: Eleven bytes from $0D86 are cleared. The first saved byte holds five switches and a number of three
; bits, the second two switches and two numbers of three bits, the third a number of two bits.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C292F4, $C292F1)
MenuUnpackSettings:
    php
    rep #$30
    stz.w setting_1
    ldx.w #$0D86
    ldy.w #$0D88
    lda.w #$0009
    mvn $7E,$7E
    sep #$20
    lda.w game_settings
    asl a
    rol.w setting_10
    asl a
    rol.w setting_4
    asl a
    rol.w setting_cursors_kept
    asl a
    rol.w setting_2
    asl a
    rol.w setting_1
    lda.w game_settings
    and.b #$07
    sta.w setting_6
    lda.w game_settings+1
    and.b #$07
    sta.w window_design_chosen
    lda.w game_settings+1
    lsr a
    lsr a
    lsr a
    and.b #$07
    sta.w setting_11
    lda.w game_settings+1
    asl a
    rol.w setting_9
    asl a
    rol.w setting_8
    lda.w game_settings+2
    and.b #$03
    sta.w setting_5
    plp
    rts

; @routine C2:934F MenuPackSettings
; WHAT IT DOES: Puts the settings together into the bytes that are saved.
; HOW: The reverse of spreading them out: the switches are shifted into $00 from the top, then the numbers
; are added.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2934F, $C2934C)
MenuPackSettings:
    php
    sep #$20
    stz.b menu_work
    lda.w setting_1
    lsr a
    ror.b menu_work
    lda.w setting_2
    lsr a
    ror.b menu_work
    lda.w setting_cursors_kept
    lsr a
    ror.b menu_work
    lda.w setting_4
    lsr a
    ror.b menu_work
    lda.w setting_10
    lsr a
    ror.b menu_work
    lda.w setting_6
    and.b #$07
    ora.b menu_work
    sta.w game_settings
    stz.b menu_work
    lda.w setting_8
    lsr a
    ror.b menu_work
    lda.w setting_9
    lsr a
    ror.b menu_work
    lda.w setting_11
    and.b #$07
    asl a
    asl a
    asl a
    tsb.b menu_work
    lda.w window_design_chosen
    and.b #$07
    ora.b menu_work
    sta.w game_settings+1
    lda.w setting_5
    and.b #$03
    sta.w game_settings+2
    plp
    rts
