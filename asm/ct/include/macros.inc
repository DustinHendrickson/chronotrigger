; macros.inc: placement and shared helpers for both versions.
;
; !JP is 1 when Chrono Trigger (Japan) is built, 0 for Chrono Trigger
; (USA). Operand sizes are always written out (.b .w .l), so a name
; stands for its whole 24-bit address and the operand takes the part it needs.

includeonce

; %at(us, jp): the code that follows lies at this CPU address.
macro at(us, jp)
    base off
    if !JP
        org <jp>
    else
        org <us>
    endif
endmacro

; %ram_at(us, jp): the same for the scene program, which runs from work RAM.
; It is assembled in a bank of its own past the cartridge's last (the build
; packs it into C3:1313) and its labels are the addresses it runs at.
macro ram_at(us, jp)
    if !JP
        org <jp>-$3E0000
        base <jp>
    else
        org <us>-$3E0000
        base <us>
    endif
endmacro

; %made_at(us, jp, run us, run jp): code the game writes into work RAM itself. No ROM byte
; comes from it; it is assembled past the end, for its label.
macro made_at(us, jp, runus, runjp)
    if !JP
        org <jp>
        base <runjp>
    else
        org <us>
        base <runus>
    endif
endmacro

; ver(us, jp): a number that differs between the versions.
function ver(us, jp) = select(!JP, jp, us)
; bank0(name): a work RAM place through its mirror in bank 0.
function bank0(name) = name&$FFFF
; lo16(name): the 16-bit part of an address, as the game stores pointers.
function lo16(name) = name&$FFFF
; mirror(name, bank): a work RAM place through its mirror in another low bank.
function mirror(name, bank) = (bank<<16)|(name&$FFFF)
