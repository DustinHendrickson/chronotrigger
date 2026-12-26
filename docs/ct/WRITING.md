# Writing a routine's C

Every routine is written from a listing of the original and an understanding
of it. `python3 tools/ct/gen.py lots` writes the listings to
`build/ct/lots/NN.txt`: neighbouring routines, both versions merged, about
2,000 instructions a lot. This is how to read them, and the rules the C keeps
when a routine is changed.

## The listing

    struct r_x16_c fn_C03AF1(u16 y);   US C0:3AF1 JP C0:3AF1   42 bytes
      entry A8 X16 D=0100 DB=00, ends rts
      called by fn_C05709 fn_C0595C
      in tbl_C05D6E index 440
            tyx.16
            inx.16
      L4:   ldx.16 #VER($E73F,$E70F)
    us      stx.16 ram_7E22
    jp      stx.16 ram_7DF2
            jsr fn_C03F05    ; (a16,x16) -> a16

- `.8` and `.16` are the width the instruction works at. `us` and `jp` mark
  lines one version alone has; `VER(us,jp)` a number that differs.
- Routines are named by address, places by their names in `config/ct`. A place
  without a name is `ram_61AE` for $7E:61AE, `ram_7F1234` for $7F:1234,
  `sram_6000` for $30:6000 and `rom_C03D09` in the ROM; it needs one. Registers
  have their standard names. Direct page and data bank are already worked in.
  `; dp` marks a direct page place with an index: use `DP(ram_0012, x)`, which
  wraps.
  `; bank 7E` is the data bank a `(pointer)` form uses:
  `rd8(AT(0x7E, rd16(ram_0010)) + y)`. A `[pointer]` form is a 24-bit pointer:
  `rd8(rd24(ram_0012) + y)`.
- After a call: what the callee reads, and what it hands back that somebody
  uses. `(a16,x16) -> a16_c` is `struct r_a16_c fn(u16 a, u16 x)`.
- `runs on into fn_X`: the routine has no return of its own; it ends in
  `return fn_X(...)`. The same for a jump out of the routine.
- `tbl_XXXXXX(index, ...)` is a jump table: one function, whose index is the
  byte offset the original has in X. `jmp_XXXXXX(ptr, ...)` is a jump through
  a pointer in work RAM. `at_fn_XXXXXX` is a routine's own 16-bit address,
  for the pointers the game stores.
- `drop = true` in a result: the routine pulled its caller's return address,
  so its caller returns at once too (after whatever the original pulls).
- `parameter s1`: a register the jumping routine had pushed and this one pulls.
- `parameter stack5`: a byte (or word) the calling routine left on the stack,
  read by the original with `LDA $05,S`. The caller passes what it had pushed
  there. The same name in a result (`struct r_a16_stack3`, or the plain return
  value) is what the routine wrote over it; the caller goes on with that value.

- `page` and `bank`: a routine that works in its caller's direct page or data
  bank takes them as parameters, after the others: `AT(0x00, page + field)`,
  `AT(bank, place)`. `config/ct/pages.csv` and `banks.csv` say which routines.
- `WRITTEN OVER AT RUN TIME`: the game changes this instruction's operand. The C
  reads it from work RAM where the original's instruction stands, and a call
  whose target is written over is `jmp_XXXXXX(rd16(place), ...)`.

### Entered at two widths

Some routines are entered with an 8-bit register by one caller and a 16-bit one
by another: the same bytes do two things. The listing gives them twice, the
second time under `ALSO ENTERED WITH A16 X8, as ...fn_C2464C_a16(...)`, and each
caller names the one it reaches. The C has both functions, the second right
under the first in the same file. There is one header, over the first; its HOW
says what the other width does. Share a static helper where the two are alike.
The width form is behaviour, not a detail: a 16-bit store writes two places.

## The C

    /* The menus' tasks: eight of them take turns, each on a stack of its own. */
    #include "ct.h"

    /*
     * @routine C2:8249 MenuTaskStart
     * WHAT IT DOES: What it is for in the game, in plain words.
     * HOW: The steps that matter, tables used, tricks, original bugs.
     * WAITS: no.
     * Entry: what it is given. Exit: what it hands back.
     */
    void fn_C28249(u16 task, u16 slot)
    {
        ...
    }

1. **One function per routine**, with the prototype the listing gives (types,
   order and return struct exactly). Name the parameters for what they are.
   The function's name is the one in its header; where the listing says
   `fn_XXXXXX`, look for `@routine` with that address.
2. **Header above every routine**, all five parts, first line
   `@routine BB:AAAA Name` with the US address. `Name` is CamelCase, unique,
   and starts with the part of the game (`Field`, `Event`, `Object`, `Map`,
   `Battle`, `BattleGfx`, `Menu`, `Shop`, `Ending`, `World`, `Scene`,
   `System`, `Sound`). A routine that only the Japanese version has
   (`fj_XXXXXX`) is tagged `@routine_jp` with its Japanese address, and header
   and function stand inside `#if JP`. One that only the US version has stands
   inside `#if !JP`. If you cannot tell what something is for, say what
   it does; never guess a purpose as fact.
3. **It reads like C a person wrote.** Locals named for their meaning, `for`
   and `while` loops, `if`/`else`, `switch`, small `static` helpers where a
   thought repeats, `enum` names for numbers that mean something. No register
   file, no step for step copying of instructions, no locals called a, x and y
   for a whole routine, no `goto` where a loop or an early return says it.
4. **It does exactly what the original does.** Same memory at the end, same
   writes to hardware in the same order, same values handed back.
   - Reads and writes keep the original's order and number: one read per
     compare; a place the original reads twice is read twice; a value the
     original keeps in a register is kept in a local.
   - Two reads never share one expression (C does not fix their order). Read
     into locals first.
   - Widths matter. An 8-bit `txa`, `tya` or `lda` leaves A's high byte alone;
     `tax` and `tay` with 16-bit indexes copy all 16 bits of A, high byte
     too (usually zero after `tdc`); an 8-bit `inc` wraps at 256; `inx.8` wraps at
     256. Cast: `(u8)(i + 1)`.
   - Carry crosses instructions: `adc` without `clc` takes the carry of the
     last thing that set it (compare, shift, call). Work out what it is; where it
     is always 0 or 1, say so with the number. `add8`, `add16`, `sub8` and `sub16`
     carry it along.
   - Compares are unsigned with `bcc`/`bcs`; `bmi`/`bpl` test the top bit of the
     result at that width.
   - A 16-bit access is `rd16`/`wr16`. An 8-bit register written with a 16-bit
     store is a `wr16` to it.
   - A return struct field that a path leaves alone gets the value the register
     has there. Unused parameters: `(void)x;`.
5. **The stack is not carried.** Pushes that save are locals; return addresses
   and saved flags vanish. `pha` then `rts`, or `pea`, that jump somewhere are
   calls. A bug that would wreck the machine is described in the header, not
   reproduced.
6. **Versions:** `VER(us, jp)` for a number, `#if JP` / `#else` / `#endif` for
   code. Both must compile and be right.
7. **Waiting** (`WAITS:`): `no`, or what the loop waits for (the vertical
   blank, the sound program, a button). A wait loop is `while (rd8(...) == ...) { }`,
   one read each time round.
8. A brace on every body. Lines up to 110 columns. No em or en dashes.

## Filing

Files go by what the routines do: `src/ct/<part>/<subject>.c`, the parts
being `field`, `btlgfx`, `battle`, `menu`, `world`, `scene`, `system`, `sound`. A
subject is a word or three (`map_scroll.c`, `event_party.c`), never an address
or a number. The listing and `routines.h` are the last word on a signature.

## Names for places

`config/ct/ram` and `config/ct/rom` hold a table for each part and
`common.csv` for what the parts share, one line a place:

    us,type,count,name,meaning
    7E00B0,u8,64,menu_tasks,"8 slots of 8 bytes: state, countdown, routine, stack, step"
    C28292,u16,16,menu_step_tables,"the step table of each menu screen"

`type` is u8, u16, u24, s8, s16 or u32, `count` how many of them. `name` is
lower case with underscores, unique, and says what the place is for. A place
only the Japanese version has is written `JP:` and its Japanese address. Work
RAM means different things in different parts, so each part has its own names.
Jump tables are named in `config/ct/dispatch.csv`. Where an index register holds the
whole address and the operand is only a distance from it, `config/ct/offsets.csv`
says what the assembly counts it from. After a change,
`python3 tools/ct/gen.py` writes the headers and the assembly again.

## Checking

`python3 tools/ct/ccheck.py all` compiles the C for both versions and compares
each routine's calls and places with the listing's. It proves nothing about
behaviour; that is `python3 tools/ct/equiv.py us jp`, which also takes the
identifiers of single routines (`fn_C28249`).
