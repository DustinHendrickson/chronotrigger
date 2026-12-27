/*
 * host.c: runs each routine's original code and its C from the same state and
 * compares what they leave: work RAM, cartridge RAM, every write to a hardware
 * register in order, and the registers a caller reads.
 *
 * The original runs in a 65816 interpreter over the user's ROM. Its stack is
 * kept apart from work RAM (a stack byte nothing reads is not game state). A
 * routine the C calls is, in the first pass, the original again, so each
 * routine stands or falls by itself; in the linked pass it is the C.
 *
 * Hardware reads give values made from the seed, the register and how many
 * times it has been read, the same for both sides; multiplication, division
 * and the work RAM port are worked out. A place read over and over with
 * nothing written changes by itself after a while, as an interrupt would
 * change it.
 *
 * States are first made at random. While some of the routine's instructions
 * have not run, more are bred from the ones that came furthest: for a branch
 * whose other way has not been seen, what the routine read last before it is
 * changed (see breed).
 *
 * What is still left then is behind a call that does not return in time (a main
 * loop, a whole battle). For that the routine is also run with stand-ins for
 * what it calls: on both sides a call only notes the routine, what it is given
 * and all of memory, then changes some places and hands back made-up results,
 * the same on both sides (see stand_in).
 */
#include "host.h"
#include "ops.h"
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

enum { IMG = 0x420000, ROM = 0x400000, MADE = 0x41FF00, WRAM = 0x20000, SRAM = 0x2000, LOGN = 1 << 20 };
static u8 img[IMG];
static u8 wram[WRAM], sram[SRAM], wram0[WRAM], sram0[SRAM], wram1[WRAM], sram1[SRAM];
static u8 isins[IMG];
static u8 seen_ins[IMG];
static u32 seed;
bool linked;

enum { SENT_IN = 0xFFF0, SENT_OUT = 0xFFE0 };     /* where the frames return to */

/* ---- why a run ended ---- */
enum { DONE, WILD, BUDGET, ODD, TRAP, STOPPED, AWAY };
static sigjmp_buf out_of_here;
static int reason;
static u32 where;
static void leave(int why, u32 at)
{
    reason = why;
    where = at;
    siglongjmp(out_of_here, 1);
}

/* ---- the bus ---- */
typedef struct {
    u16 hwcount[0x400];
    u8 last[0x400];
    u16 product, quotient;
    u32 m7, wmadd;
    u8 m7a_lo, m7b_lo;
    u16 m7a;
    u32 nlog, nall, quiet, ring[4], work;
} Bus;
static Bus bus;
static u32 logv[2][LOGN], allv[2][LOGN], allpc[2][LOGN];
static u32 at_ins;             /* the original's instruction being run, 0 in the C */
static int side;
static bool in_asm, longer;
static u32 last_asm;           /* how many writes the original made */
static u32 stop_after;          /* stop at this many writes (routines that never return) */

static u32 mix(u32 a, u32 b)
{
    u32 h = a * 0x9E3779B1u ^ b * 0x85EBCA77u;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; h *= 0x297A2D39u; h ^= h >> 16;
    return h;
}

static int hwslot(u32 off)
{
    if (off >= 0x2100 && off < 0x2200) return (int)(off - 0x2100);
    if (off >= 0x4000 && off < 0x4020) return (int)(off - 0x4000 + 0x100);
    if (off >= 0x4200 && off < 0x4220) return (int)(off - 0x4200 + 0x140);
    if (off >= 0x4300 && off < 0x4380) return (int)(off - 0x4300 + 0x180);
    return -1;
}

static void still(u32 a, u8 *p)
{
    /* a loop that only reads: let the place change, but not before a loop
       that counts a byte down has had the time to end */
    int i;
    for (i = 0; i < 4; i++) {
        if (bus.ring[i] == a) break;
    }
    if (i == 4) {
        bus.ring[bus.quiet & 3] = a;
        if (bus.quiet > 8) bus.quiet = 4;
        bus.quiet++;
        return;
    }
    if (++bus.quiet > 1500) {
        u32 h = mix(seed ^ a, bus.quiet);
        *p = (u8)h;
    }
}

/* what the original looked at last: places (cartridge RAM from $20000) and numbers */
enum { NREAD = 12, NNUM = 6 };
static u32 reads[NREAD], numbers[NNUM], nreads, nnumbers;
static bool tracing;
static void looked(u32 a)
{
    if (tracing) reads[nreads++ % NREAD] = a;
}

static u32 budget_c;
u8 rd8(u32 a)
{
    u32 bank = a >> 16 & 0xFF, off = a & 0xFFFF;
    if (!in_asm && ++bus.work > budget_c) leave(BUDGET, a);
    if ((bank & 0xFE) == 0x7E) {
        u8 *p = &wram[a & 0x1FFFF];
        looked(a & 0x1FFFF);
        still(a & 0x1FFFF, p);
        return *p;
    }
    if (bank >= 0xC0) return img[(a & 0xFFFFFF) - 0xC00000];
    if (off < 0x2000 && !(bank & 0x40)) {
        looked(off);
        still(off, &wram[off]);
        return wram[off];
    }
    if (bank & 0x40 || off >= 0x8000) return img[(bank & 0x3F) << 16 | off];
    if (off >= 0x6000) {
        if ((bank & 0x3F) < 0x30) return 0;
        looked(WRAM + off - 0x6000);
        return sram[off - 0x6000];
    }
    int s = hwslot(off);
    if (s < 0) return 0;
    switch (off) {
    case 0x4214: return (u8)bus.quotient;
    case 0x4215: return (u8)(bus.quotient >> 8);
    case 0x4216: return (u8)bus.product;
    case 0x4217: return (u8)(bus.product >> 8);
    case 0x2134: return (u8)bus.m7;
    case 0x2135: return (u8)(bus.m7 >> 8);
    case 0x2136: return (u8)(bus.m7 >> 16);
    case 0x2180: { u8 v = wram[bus.wmadd & 0x1FFFF]; bus.wmadd++; return v; }
    }
    if (off >= 0x4300) return bus.last[s];
    u32 h = mix(seed ^ off, ++bus.hwcount[s]);
    if (off >= 0x2140 && off < 0x2180 && h & 0x100) return bus.last[(off & 3) + 0x40];
    return (u8)h;
}

void wr8(u32 a, u8 v)
{
    u32 bank = a >> 16 & 0xFF, off = a & 0xFFFF;
    if (!in_asm && ++bus.work > budget_c) leave(BUDGET, a);
    bus.quiet = 0;
    bus.ring[0] = bus.ring[1] = bus.ring[2] = bus.ring[3] = ~0u;
    u32 where_to = a;
    int s = -1;
    if ((bank & 0xFE) == 0x7E) {
        wram[a & 0x1FFFF] = v;
        where_to = a & 0x1FFFF;
    } else if (!(bank & 0x40) && off < 0x2000) {
        wram[off] = v;
        where_to = off;
    } else if (!(bank & 0x40) && off >= 0x6000 && off < 0x8000 && (bank & 0x3F) >= 0x30) {
        sram[off - 0x6000] = v;
    } else {
        if (!(bank & 0x40)) s = hwslot(off);
        if (s >= 0) {
            where_to = off;
            switch (off) {
            case 0x4203: bus.product = (u16)(bus.last[0x142] * v); break;
            case 0x4206: {
                u16 n = (u16)(bus.last[0x144] | bus.last[0x145] << 8);
                bus.quotient = v ? (u16)(n / v) : 0xFFFF;
                bus.product = v ? (u16)(n % v) : n;
                break;
            }
            case 0x211B: bus.m7a = (u16)(v << 8 | bus.m7a_lo); bus.m7a_lo = v; break;
            case 0x211C: bus.m7 = (u32)((s32)(s16)bus.m7a * (s8)v); break;
            case 0x2180: wram[bus.wmadd & 0x1FFFF] = v; bus.wmadd++; break;
            case 0x2181: bus.wmadd = (bus.wmadd & 0x1FF00) | v; break;
            case 0x2182: bus.wmadd = (bus.wmadd & 0x100FF) | (u32)v << 8; break;
            case 0x2183: bus.wmadd = (bus.wmadd & 0xFFFF) | (u32)(v & 1) << 16; break;
            }
            bus.last[s] = v;
        }
        logv[side][bus.nlog++ & (LOGN - 1)] = where_to << 8 ^ v;
    }
    allv[side][bus.nall & (LOGN - 1)] = where_to << 8 ^ v;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
    if (++bus.nall == stop_after) leave(STOPPED, a);
}

/* ---- the 65816 ---- */
/* away: the stack pointer has been set to somewhere in work RAM. */
typedef struct { u16 a, x, y, s, d; u32 pc; u8 db; bool m, xf, c, z, n, v, i, dec, away; u16 base, own_s; } Cpu;
static Cpu cpu;
static u8 stk[0x10000];
static u8 pushed[0x10000];     /* while away: what the code pushed there itself */
static u32 steps, budget;
static const Routine *own;      /* the routine whose coverage counts, or null */
static int depth;
static u16 frame_at[256];                       /* where the stack was before each call that is under way */

static u32 imgoff(u32 pc)
{
    u32 b = pc >> 16;
    if (b == 0x7E || b == 0x7F) {
        for (u32 i = 0; i < nwritten; i++) {        /* code the game writes itself */
            if (written[i].run == pc) return written[i].at;
        }
        return ROM + pc - 0x7E0000;
    }
    if (b >= 0xC0) return pc - 0xC00000;
    return b >= 0x40 || (pc & 0x8000) ? (b & 0x3F) << 16 | (pc & 0xFFFF) : IMG - 8;
}
/* A place in the program that runs from work RAM which a run must leave as it
   is; the instructions the program writes over are not. */
/* Code that the game keeps in work RAM: a routine that writes over part of it finds the rest there. */
static bool finds_code(const Routine *q, const Written *w)
{
    if (q->entry == w->run0) return true;
    for (u32 i = 0; i < q->naddrs; i++) {
        if ((q->addrs[i] & 0x1FFFF) - (w->run0 & 0x1FFFF) < w->n) return true;
    }
    return false;
}
static bool is_fixed(const Routine *q, u32 a)
{
    for (u32 i = 0; i < nwritten; i++) {
        if ((a & 0x1FFFF) - (written[i].run0 & 0x1FFFF) < written[i].n && finds_code(q, &written[i])) return true;
    }
    for (u32 i = 0; i < nvectors; i++) {
        if (vectors[i].at == q->entry && a - vectors[i].ram < 4) return true;
    }
    return q->entry >> 16 == 0x7E && a >= program_at && a < program_at + program_size && !(isins[ROM + a] & 2);
}
/* The same, worked out once for each routine: every state asks for every place. */
static bool fixed_place(const Routine *q, u32 a)
{
    static const Routine *of;
    static bool map[WRAM];
    if (a >= WRAM) return is_fixed(q, a);
    if (of != q) {
        for (u32 i = 0; i < WRAM; i++) map[i] = is_fixed(q, i);
        of = q;
    }
    return map[a];
}
/* An instruction's byte: from work RAM where the game writes over it. */
static u8 code_byte(u32 o)
{
    if (!(isins[o] & 2)) return img[o];
    for (u32 i = 0; i < nwritten; i++) {
        if (o >= written[i].at && o < written[i].at + written[i].n) return rd8(written[i].run0 + o - written[i].at);
    }
    return rd8(0x7E0000 + o - ROM);
}
static void push(u8 v)
{
    if (cpu.away) pushed[cpu.s] = 1;
    stk[cpu.s--] = v;
}
static u8 pull(void)
{
    cpu.s++;
    if (cpu.away && !pushed[cpu.s]) return rd8(cpu.s);      /* a table read with PLA */
    pushed[cpu.s] = 0;
    return stk[cpu.s];
}
/* The stack pointer as the game sees it is always this number: how deep the
   stack is means nothing. Given back, it brings the own stack back. */
enum { STACK_NOW = 0x06B5 };
u16 stack_pointer(void) { return STACK_NOW; }
/* Where the number was stored, for which stack. */
static struct { u32 at; u16 s; } kept_stack[8];
static u32 nkept_stack;
static void put_away(u32 ea)
{
    kept_stack[nkept_stack & 7].at = ea & 0xFFFF;
    kept_stack[nkept_stack++ & 7].s = cpu.own_s;
}
static void set_stack(u16 s)
{
    if (s == STACK_NOW && tracing && nreads > 1) {      /* two stacks were put away, and this is not the one that own_s is: cannot be told apart */
        for (u32 i = 0; i < nkept_stack && i < 8; i++) {
            if (kept_stack[i].at == (reads[(nreads - 2) % NREAD] & 0xFFFF) && kept_stack[i].s != cpu.own_s) leave(ODD, cpu.pc);
        }
    }
    if (s == STACK_NOW && cpu.own_s) { cpu.s = cpu.own_s; cpu.away = false; return; }
    if (!cpu.away) cpu.own_s = cpu.s;
    memset(pushed, 0, sizeof pushed);
    cpu.away = true;
    cpu.s = cpu.base = s;
}
/* What had stopped on another stack goes on: the end of this run, on both sides. */
void resume_stack(u16 pointer)
{
    logv[side][bus.nlog++ & (LOGN - 1)] = 0x57ACu << 16 | pointer;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
    allv[side][bus.nall++ & (LOGN - 1)] = 0x57ACu << 16 | pointer;
    leave(AWAY, pointer);
    __builtin_unreachable();
}
static void push2(u16 v) { push((u8)(v >> 8)); push((u8)v); }
static u16 pull2(void) { u8 l = pull(); return (u16)(l | pull() << 8); }
static u8 getp(void) { return (u8)(cpu.n << 7 | cpu.v << 6 | cpu.m << 5 | cpu.xf << 4 | cpu.dec << 3 | cpu.i << 2 | cpu.z << 1 | cpu.c); }
static void setp(u8 p)
{
    cpu.n = p >> 7; cpu.v = p >> 6 & 1; cpu.m = p >> 5 & 1; cpu.xf = p >> 4 & 1;
    cpu.dec = p >> 3 & 1; cpu.i = p >> 2 & 1; cpu.z = p >> 1 & 1; cpu.c = p & 1;
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
}
static u16 nz(u16 v, bool b8)
{
    if (b8) { v &= 0xFF; cpu.n = v >> 7; } else cpu.n = v >> 15;
    cpu.z = !v;
    return v;
}
static void set_a(u16 v, bool b8) { cpu.a = b8 ? (u16)((cpu.a & 0xFF00) | (v & 0xFF)) : v; }
static void adc(u16 b)
{
    bool b8 = cpu.m;
    u32 mask = b8 ? 0xFF : 0xFFFF, a = cpu.a & mask, top = b8 ? 0x80 : 0x8000, r;
    b &= mask;
    if (cpu.dec) {              /* digit by digit; no routine subtracts this way */
        u32 c = cpu.c;
        r = 0;
        for (int i = 0; i < (b8 ? 8 : 16); i += 4) {
            u32 d = (a >> i & 15) + (b >> i & 15) + c;
            c = d > 9;
            r |= (d + (c ? 6 : 0) & 15) << i;
        }
        r |= c << (b8 ? 8 : 16);
    } else r = a + b + cpu.c;
    cpu.v = (~(a ^ b) & (a ^ r) & top) != 0;
    cpu.c = r > mask;
    set_a(nz((u16)r, b8), b8);
}
static void cmp(u16 a, u16 b, bool b8)
{
    if (b8) { a &= 0xFF; b &= 0xFF; }
    cpu.c = a >= b;
    nz((u16)(a - b), b8);
}

/* Which routine a jump table's index, or a pointer, stands for. One that
   is not in the table goes to one that is, the same for both sides. */
u32 pick(u32 t, u16 key)
{
    const Table *q = &tables[t];
    u32 i;
    if (q->strict && key >> 1 >= q->n) leave(WILD, q->at);
    if (q->pointer) {
        for (i = 0; i < q->n; i++) {
            if ((q->member[i] & 0xFFFF) == key) return i;
        }
        i = key % q->n;
    } else {
        i = (u32)(key >> 1) % q->n;
    }
    while (!q->member[i]) i = (i + 1) % q->n;
    return i;
}

static u32 rs;
static u32 rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static u8 some_byte(const Routine *q);

/* ---- stand-ins ---- */
enum { NTURN = 24, NEVENT = 4096 };
static const Routine *standing;     /* the routine under test, when what it calls is stood in for */
static u32 turn[NTURN], ncalls;     /* changes the made-up results of the first calls */
static bool ended, lost_here;
static struct { u32 at, mem; u16 id, a, x, y; } events[2][NEVENT];
static u32 nevents[2];
static u16 first_id[IMG];
static u8 *for_real;                /* callees that run for real although they could be stood in for */

static u32 memory_now(void)
{
    uint64_t h = 0x9E3779B97F4A7C15u;
    const uint64_t *w = (const uint64_t *)(const void *)wram;
    for (u32 i = 0; i < WRAM / 8; i++) h = (h ^ w[i]) * 0x100000001B3u, h ^= h >> 29;
    w = (const uint64_t *)(const void *)sram;
    for (u32 i = 0; i < SRAM / 8; i++) h = (h ^ w[i]) * 0x100000001B3u, h ^= h >> 29;
    return (u32)(h ^ h >> 32);
}

static u16 some_word(u32 r)
{
    switch (r & 7) {
    case 0: return 0;
    case 1: case 2: return (u16)(r >> 8 & 0x1E);
    case 3: case 4: return some_byte(standing);
    case 5: return (u16)(r >> 8 & 0x7FF);
    case 6: return (u16)(some_byte(standing) | some_byte(standing) << 8);
    default: return (u16)(r >> 8);
    }
}

static void stand_in(const Routine *q, Regs *r)
{
    u32 h = q->entry * 31, id = (u32)(q - routines);
    for (const char *p = q->in2; *p; p++) {
        u32 v = 0;
        switch (*p) {
        case 'A': v = r->a; break;
        case 'X': v = r->x; break;
        case 'Y': v = r->y; break;
        case 'a': v = r->a & 0xFF; break;
        case 'x': v = r->x & 0xFF; break;
        case 'y': v = r->y & 0xFF; break;
        case 'h': v = r->a >> 8; break;
        case 'i': v = r->x >> 8; break;
        case 'j': v = r->y >> 8; break;
        case 'c': v = r->c; break;
        case 'z': v = r->z; break;
        case 'n': v = r->n; break;
        case 'v': v = r->v; break;
        case 'B': v = r->bank; break;
        case 'P': v = r->page; break;
        }
        h = mix(h ^ (u32)*p, v);
    }
    u32 mem = memory_now();
    if (nevents[side] < NEVENT) {
        events[side][nevents[side]].at = bus.nall;
        events[side][nevents[side]].mem = mem;
        events[side][nevents[side]].id = (u16)id;
        events[side][nevents[side]].a = r->a;
        events[side][nevents[side]].x = r->x;
        events[side][nevents[side]++].y = r->y;
    }
    h = mix(h, mem);
    steps += 400;
    logv[side][bus.nlog++ & (LOGN - 1)] = h;
    allv[side][bus.nall & (LOGN - 1)] = h;
    allpc[side][bus.nall & (LOGN - 1)] = in_asm ? at_ins : 0;
    if (q->stand == 2) { bus.nall++; ended = true; leave(STOPPED, q->entry); }
    if (++bus.nall == stop_after) leave(STOPPED, q->entry);
    u32 was = rs, k = ncalls++;
    rs = mix(seed ^ (k < NTURN ? turn[k] : 0), k + 77) | 1;
    bool told = k < NTURN && turn[k] & 1;
    for (u32 i = rnd() >> 7 & 3; i && standing->naddrs; i--) {
        u32 a = standing->addrs[rnd() % standing->naddrs] & 0x1FFFF;
        u8 v = some_byte(standing);
        if (!fixed_place(standing, a)) wram[a] = v;
    }
    for (const char *p = q->out; *p; p++) {
        u32 n = rnd();
        if (told && strchr("AXYaxyh", *p)) {           /* the first result is a given number */
            u16 v = (u16)(turn[k] >> 8);
            told = false;
            if (*p == 'A') r->a = v;
            if (*p == 'X') r->x = v;
            if (*p == 'Y') r->y = v;
            if (*p == 'a') r->a = (u16)((r->a & 0xFF00) | (v & 0xFF));
            if (*p == 'h') r->a = (u16)((r->a & 0xFF) | v << 8);
            if (*p == 'x') r->x = v & 0xFF;
            if (*p == 'y') r->y = v & 0xFF;
            continue;
        }
        switch (*p) {
        case 'A': r->a = some_word(n); break;
        case 'X': r->x = some_word(n); break;
        case 'Y': r->y = some_word(n); break;
        case 'h': r->a = (u16)((r->a & 0xFF) | (some_word(n) & 0xFF00)); break;
        /* an index of which only the high byte is told of keeps its low one */
        case 'i': r->x &= 0xFF; break;
        case 'j': r->y &= 0xFF; break;
        case 'a': r->a = (u16)((r->a & 0xFF00) | some_byte(standing)); break;
        case 'x': r->x = some_byte(standing); break;
        case 'y': r->y = some_byte(standing); break;
        case 'c': r->c = n >> 9 & 1; break;
        case 'z': r->z = n >> 9 & 1; break;
        case 'n': r->n = n >> 9 & 1; break;
        case 'v': r->v = n >> 9 & 1; break;
        }
    }
    bus.quiet = 0;
    rs = was;
}

/* The original is about to run something else than its own: a stand-in for it,
   if it can have one. True if the routine under test has returned. */
static bool real_one, gone_on;      /* in a callee that runs for real; and that by a jump, so for good */
static bool stood_in(u32 pc, u32 o)
{
    u32 id = first_id[o];
    if (!id) return false;
    const Routine *q = &routines[id - 1];
    for (u32 i = id - 1; i < nroutines; i++) {      /* the form with these widths */
        if (routines[i].entry == pc && routines[i].m == cpu.m && routines[i].x == cpu.xf) { q = &routines[i]; break; }
    }
    if (!q->stand || !routines[id - 1].stand || for_real[first_id[imgoff(q->entry)]]) return false;
    u8 back = q->back[cpu.m << 1 | cpu.xf];
    if (back > 3) leave(ODD, pc);
    Regs r;
    memset(&r, 0, sizeof r);
    r.a = cpu.a; r.x = cpu.x; r.y = cpu.y; r.c = cpu.c; r.z = cpu.z; r.n = cpu.n; r.v = cpu.v;
    r.bank = cpu.db; r.page = cpu.d;
    stand_in(q, &r);
    cpu.a = r.a; cpu.x = r.x; cpu.y = r.y; cpu.c = r.c; cpu.z = r.z; cpu.n = r.n; cpu.v = r.v;
    cpu.m = back >> 1; cpu.xf = back & 1;
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
    if (q->dbout >= 0) cpu.db = (u8)q->dbout;
    if (q->dout >= 0) cpu.d = (u16)q->dout;
    u16 to = (u16)(pull2() + 1);
    u32 pb = pc & 0xFF0000;
    if (q->inner == 3) pb = (u32)pull() << 16;
    if (depth > 1) depth--;
    cpu.pc = to == SENT_IN || to == SENT_OUT ? to : pb | to;
    return true;
}

/* Branches of the routine under test whose other way has not run yet, with
   what had been looked at before each. */
typedef struct { u32 reads[NREAD], numbers[NNUM], nreads, nnumbers, ncalls; } Fork;
enum { NFORK = 48 };
static Fork forks[NFORK];
static u32 nforks;
static u8 in_body[IMG];

static void note_fork(void)
{
    Fork *f = &forks[nforks < NFORK ? nforks : mix(steps, nforks) % NFORK];
    nforks++;
    f->nreads = nreads < NREAD ? nreads : NREAD;
    f->nnumbers = nnumbers < NNUM ? nnumbers : NNUM;
    for (u32 i = 0; i < f->nreads; i++) f->reads[i] = reads[(nreads - 1 - i) % NREAD];
    for (u32 i = 0; i < f->nnumbers; i++) f->numbers[i] = numbers[(nnumbers - 1 - i) % NNUM];
    f->ncalls = ncalls;
}

static void fork_at(u32 other)
{
    u32 o = imgoff(other);
    if (in_body[o] && !seen_ins[o]) note_fork();
}

static void low(u32 base, u32 ea)
{
    /* past the 8 KB of work RAM that bank 0 shows: not a state the game has */
    if (!base && hwslot(ea) >= 0) return;       /* the index alone is the address: a register's */
    if (base < 0x2000 && ea >= 0x2000) { lost_here = own && depth == 1; leave(WILD, cpu.pc); }
}

/* An instruction the game writes over holds one of the things it writes there. */
static void check_choice(u32 at)
{
    for (u32 i = 0; i < nchoices; i++) {
        const Choice *ch = &choices[i];
        if (ch->at - at > 1) continue;
        u16 v = (u16)(wram[ch->at] | (ch->bytes == 2 ? wram[ch->at + 1] << 8 : 0));
        u32 k = 0;
        while (k < ch->n && ch->value[k] != v) k++;
        if (k == ch->n) leave(WILD, cpu.pc);
    }
}

static void run(void)
{
    for (;;) {
        u32 pc = cpu.pc, o = imgoff(pc);
        if (standing && own) {
            if (depth == 1 && in_body[o] && !gone_on) real_one = false;
            else if (!real_one) {
                if (stood_in(pc, o)) {
                    if (cpu.pc == SENT_IN || cpu.pc == SENT_OUT) return;
                    continue;
                }
                if (depth == 1 && !first_id[o]) leave(ODD, pc);     /* among bytes that are no routine's */
                real_one = true;
                gone_on = depth == 1;
            }
        }
        if (!(isins[o] & 1)) leave(WILD, pc);
        if (pc >> 16 == 0x7E && (isins[o] | isins[o + 1]) & 2) check_choice(pc & 0xFFFF);
        if (++steps > budget) leave(BUDGET, pc);
        at_ins = pc;
        if (own && depth == 1) seen_ins[o] |= 2;
        u8 op = code_byte(o);
        int mode = op_mode[op], mn = op_mn[op];
        bool idx8 = cpu.xf, mem8 = cpu.m;
        u32 ea = 0, n = op_len[op];
        if (mode == IMMM) n = cpu.m ? 2 : 3;
        if (mode == IMMX) n = cpu.xf ? 2 : 3;
        u32 arg = n == 1 ? 0 : 0;
        for (u32 i = 1; i < n; i++) arg |= (u32)code_byte(o + i) << 8 * (i - 1);
        u32 pb = pc & 0xFF0000, next = pb | ((pc + n) & 0xFFFF), db = (u32)cpu.db << 16;
        cpu.pc = next;
        bool isstk = false;
#define DPA(k) ((u16)(cpu.d + (k)))
        switch (mode) {
        case DP: ea = DPA(arg); break;
        case DPX: ea = DPA(arg + cpu.x); low(DPA(arg), ea); break;
        case DPY: ea = DPA(arg + cpu.y); low(DPA(arg), ea); break;
        case DPI: ea = db | rd16(DPA(arg)); break;
        case DPXI: ea = db | rd16(DPA(arg + cpu.x)); break;
        case DPIY: ea = (db | rd16(DPA(arg))) + cpu.y; break;
        case DPIL: ea = rd24(DPA(arg)); break;
        case DPILY: ea = rd24(DPA(arg)) + cpu.y; break;
        case SR: ea = (u16)(cpu.s + arg); isstk = true; break;
        case SRIY: { u16 q = (u16)(cpu.s + arg); ea = (db | (u32)(stk[q] | stk[(u16)(q + 1)] << 8)) + cpu.y; break; }
        case ABS: ea = db | arg; break;
        case ABSX: ea = (db | arg) + cpu.x; if (!(db & 0x400000)) low(arg, ea & 0xFFFFFF); break;
        case ABSY: ea = (db | arg) + cpu.y; if (!(db & 0x400000)) low(arg, ea & 0xFFFFFF); break;
        case LONG: ea = arg; break;
        case LONGX: ea = arg + cpu.x; if (!(arg >> 16)) low(arg, ea); break;
        case REL: ea = pb | ((next + (u32)(s32)(s8)arg) & 0xFFFF); break;
        case RELL: ea = pb | ((next + arg) & 0xFFFF); break;
        default: break;
        }
        ea &= 0xFFFFFF;
        if (ea == 0x1FFF && !isstk && !(mn == LDX || mn == LDY || mn == STX || mn == STY || mn == CPX || mn == CPY ? idx8 : mem8)) {
            lost_here = own && depth == 1;
            leave(WILD, pc);        /* a word half in the work RAM bank 0 shows, half past it */
        }
        if (tracing && (mode == IMMM || mode == IMMX)) numbers[nnumbers++ % NNUM] = arg;
#define IMMED (mode == IMMM || mode == IMMX || mode == IMM)
#define RD(b8) (IMMED ? (u16)arg : isstk ? (u16)((b8) ? stk[ea] : stk[ea] | stk[(u16)(ea + 1)] << 8) : (u16)((b8) ? rd8(ea) : rd16(ea)))
#define WR(v, b8) do { if (isstk) { stk[ea] = (u8)(v); if (!(b8)) stk[(u16)(ea + 1)] = (u8)((v) >> 8); } else if (b8) wr8(ea, (u8)(v)); else wr16(ea, (u16)(v)); } while (0)
#define BR(t) do { bool go = (t); if (tracing && own && depth == 1) fork_at(go ? next : ea); if (go) cpu.pc = ea; } while (0)
        switch (mn) {
        case LDA: set_a(nz(RD(mem8), mem8), mem8); break;
        case LDX: cpu.x = nz(RD(idx8), idx8); break;
        case LDY: cpu.y = nz(RD(idx8), idx8); break;
        case STA: if (cpu.a == STACK_NOW && !mem8) put_away(ea); WR(cpu.a, mem8); break;
        case STX: if (cpu.x == STACK_NOW && !idx8) put_away(ea); WR(cpu.x, idx8); break;
        case STY: WR(cpu.y, idx8); break;
        case STZ: WR(0, mem8); break;
        case ADC: adc(RD(mem8)); break;
        case SBC: if (cpu.dec) leave(ODD, cpu.pc); adc((u16)~RD(mem8)); break;
        case AND: set_a(nz(cpu.a & RD(mem8), mem8), mem8); break;
        case ORA: set_a(nz(cpu.a | RD(mem8), mem8), mem8); break;
        case EOR: set_a(nz(cpu.a ^ RD(mem8), mem8), mem8); break;
        case CMP: {
            u16 v = RD(mem8);
            if (tracing && !IMMED) { numbers[nnumbers++ % NNUM] = v; numbers[nnumbers++ % NNUM] = mem8 ? cpu.a & 0xFF : cpu.a; }
            cmp(cpu.a, v, mem8);
            break;
        }
        case CPX: cmp(cpu.x, RD(idx8), idx8); break;
        case CPY: cmp(cpu.y, RD(idx8), idx8); break;
        case BIT: {
            u16 v = RD(mem8);
            if (mode != IMMM) { cpu.n = v >> (mem8 ? 7 : 15) & 1; cpu.v = v >> (mem8 ? 6 : 14) & 1; }
            cpu.z = !((mem8 ? v & 0xFF : v) & cpu.a);
            break;
        }
        case TSB: case TRB: {
            u16 v = RD(mem8), a = mem8 ? cpu.a & 0xFF : cpu.a;
            cpu.z = !(v & a);
            v = mn == TSB ? v | a : v & (u16)~a;
            WR(v, mem8);
            break;
        }
        case ASL: case LSR: case ROL: case ROR: case INC: case DEC: {
            u32 v = mode == ACC ? (mem8 ? cpu.a & 0xFF : cpu.a) : RD(mem8), top = mem8 ? 0x80 : 0x8000;
            bool c = cpu.c;
            if (mn == ASL) { cpu.c = (v & top) != 0; v <<= 1; }
            if (mn == ROL) { cpu.c = (v & top) != 0; v = v << 1 | c; }
            if (mn == LSR) { cpu.c = v & 1; v >>= 1; }
            if (mn == ROR) { cpu.c = v & 1; v = v >> 1 | (c ? top : 0); }
            if (mn == INC) v++;
            if (mn == DEC) v--;
            v = nz((u16)v, mem8);
            if (mode == ACC) set_a((u16)v, mem8); else WR(v, mem8);
            break;
        }
        case INX: cpu.x = nz((u16)(cpu.x + 1), idx8); break;
        case INY: cpu.y = nz((u16)(cpu.y + 1), idx8); break;
        case DEX: cpu.x = nz((u16)(cpu.x - 1), idx8); break;
        case DEY: cpu.y = nz((u16)(cpu.y - 1), idx8); break;
        case TAX: cpu.x = nz(cpu.a, idx8); break;
        case TAY: cpu.y = nz(cpu.a, idx8); break;
        case TXA: set_a(nz(cpu.x, mem8), mem8); break;
        case TYA: set_a(nz(cpu.y, mem8), mem8); break;
        case TXY: cpu.y = nz(cpu.x, idx8); break;
        case TYX: cpu.x = nz(cpu.y, idx8); break;
        case TDC: cpu.a = nz(cpu.d, false); break;
        case TCD: cpu.d = nz(cpu.a, false); break;
        case TSC: cpu.own_s = cpu.s; cpu.a = nz(STACK_NOW, false); break;
        case TCS: set_stack(cpu.a); break;
        case TSX: cpu.own_s = cpu.s; cpu.x = nz(STACK_NOW, idx8); break;
        case TXS: set_stack(cpu.x); break;
        case XBA: cpu.a = (u16)(cpu.a >> 8 | cpu.a << 8); nz(cpu.a, true); break;
        case PHA: if (!mem8) push((u8)(cpu.a >> 8)); push((u8)cpu.a); break;
        case PHX: if (!idx8) push((u8)(cpu.x >> 8)); push((u8)cpu.x); break;
        case PHY: if (!idx8) push((u8)(cpu.y >> 8)); push((u8)cpu.y); break;
        case PLA: set_a(nz(mem8 ? pull() : pull2(), mem8), mem8); break;
        case PLX: cpu.x = nz(idx8 ? pull() : pull2(), idx8); break;
        case PLY: cpu.y = nz(idx8 ? pull() : pull2(), idx8); break;
        case PHP: push(getp()); break;
        case PLP: setp(pull()); break;
        case PHB: push(cpu.db); break;
        case PLB: cpu.db = (u8)nz(pull(), true); break;
        case PHK: push((u8)(pc >> 16)); break;
        case PHD: push2(cpu.d); break;
        case PLD: cpu.d = nz(pull2(), false); break;
        case PEA: push2((u16)arg); break;
        case PEI: push2(rd16(DPA(arg))); break;
        case PER: push2((u16)ea); break;
        case CLC: cpu.c = false; break;
        case SEC: cpu.c = true; break;
        case CLV: cpu.v = false; break;
        case CLI: cpu.i = false; break;
        case SEI: cpu.i = true; break;
        case XCE: if (cpu.c) leave(ODD, pc); cpu.c = true; break;    /* only ever to native mode */
        case CLD: cpu.dec = false; break;
        case SED: cpu.dec = true; break;
        case REP: setp((u8)(getp() & ~arg)); break;
        case SEP: setp((u8)(getp() | arg)); break;
        case NOP: case WDM: case WAI: break;
        case BPL: BR(!cpu.n); break;
        case BMI: BR(cpu.n); break;
        case BVC: BR(!cpu.v); break;
        case BVS: BR(cpu.v); break;
        case BCC: BR(!cpu.c); break;
        case BCS: BR(cpu.c); break;
        case BNE: BR(!cpu.z); break;
        case BEQ: BR(cpu.z); break;
        case BRA: case BRL: cpu.pc = ea; break;
        case MVN: case MVP: {
            u32 dst = (arg & 0xFF) << 16, src = (arg >> 8) << 16, code = pc;
            int step = mn == MVN ? 1 : -1;
            if (nwritten && o >= written[0].at && !((dst >> 17) == 0x3F || (dst >> 20) == 3)) leave(WILD, pc);     /* the menu's own: to work or cartridge RAM only */
            do {
                if (code >> 16 == 0x7E && (dst | cpu.y) - code < 3) leave(WILD, pc);    /* over itself: no state of the game's */
                for (u32 i = 0; i < nkept_stack && i < 8; i++) {                        /* nor over the stack put away */
                    if (dst == 0x7E0000 && (u16)(cpu.y - kept_stack[i].at) < 2) leave(WILD, pc);
                }
                wr8(dst | cpu.y, rd8(src | cpu.x));
                cpu.x = (u16)(cpu.x + step); cpu.y = (u16)(cpu.y + step);
                if (idx8) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
                if (++steps > budget) leave(BUDGET, pc);
            } while (cpu.a-- != 0);
            cpu.db = (u8)(dst >> 16);
            break;
        }
        case JMP: case JML: case JSR: case JSL: {
            u32 to;
            int t = -1;
            bool over = isins[o + 1] & 2;       /* its operand is written over: one of those listed */
            const Steps *st = NULL;
            for (u32 i = 0; i < nsteps_at && mode == ABSI; i++) {
                if (steps_at[i].at == pc) st = &steps_at[i];
            }
            if (st) {
                to = rd16(arg);
                if ((to - st->first) % st->step || (to - st->first) / st->step >= st->n) leave(WILD, pc);
                to |= pb;
            } else if (mode == ABS && !over) to = pb | arg;
            else if (mode == LONG && arg < 0x2000) {        /* the jump the game has written there */
                const Vector *ve = vectors;
                while (ve < vectors + nvectors && ve->ram != arg) ve++;
                if (ve == vectors + nvectors) leave(WILD, pc);
                if (rd8(arg) == 0x40) goto rti;
                to = rd24(arg + 1);
                u32 i = 0;
                while (i < ve->n && ve->member[i] != to) i++;
                if (rd8(arg) != 0x5C || i == ve->n) leave(WILD, pc);
                if (first_id[imgoff(to)]) cpu.db = (u8)routines[first_id[imgoff(to)] - 1].db;   /* the bank of what it interrupts */
            }
            else if (mode == LONG) to = arg;
            else {
                for (u32 i = 0; i < ntables; i++) {
                    if (tables[i].at == (mode == ABSXI && !tables[i].pointer ? (pb | arg) : pc)) { t = (int)i; break; }
                }
                if (t < 0) leave(ODD, pc);
                to = tables[t].member[pick((u32)t, mode == ABSXI ? (tables[t].pointer ? rd16((pb | arg) + cpu.x) : cpu.x) : mode == ABS ? (u16)arg : rd16(arg))];
            }
            u16 came = cpu.s;
            if (mn == JSL) { push((u8)(pc >> 16)); push2((u16)(next - 1)); }
            if (mn == JSR) push2((u16)(next - 1));
            if (mn == JSR || mn == JSL) frame_at[++depth & 255] = came;
            cpu.pc = to;
            break;
        }
        rti: mn = RTI;  /* fall through */
        case RTS: case RTL: case RTI: {
            if (cpu.away && !pushed[(u16)(cpu.s + 1)]) resume_stack(cpu.base);
            if (mn == RTI) setp(pull());
            u16 q = pull2();
            if (mn != RTI) q++;
            if (mn != RTS) pb = (u32)pull() << 16;
            if (depth > 1) depth--;
            while (!cpu.away && depth > 1 && cpu.s >= frame_at[depth & 255]) depth--;     /* a call that returned past its caller */
            if (q == SENT_IN || q == SENT_OUT) { cpu.pc = q; return; }
            cpu.pc = pb | q;
            break;
        }
        default: leave(ODD, pc);
        }
    }
}

void poison(Regs *r)
{
    memset(r, 0, sizeof *r);
    r->a = 0x5A5A; r->x = 0x00A5; r->y = 0x003C;
}

static void frame(u8 size, u16 sentinel, u32 bank, u8 p)
{
    /* RTI takes the address as it is, RTS and RTL one less */
    if (size >= 3) push((u8)(bank >> 16));
    push2((u16)(size == 4 ? sentinel : sentinel - 1));
    if (size == 4) push(p);
}

/* Runs the original's routine with these registers, on the bus as it is. */
static void run_asm(const Routine *q, Regs *r)
{
    Cpu keep = cpu;
    bool was = in_asm;
    in_asm = true;
    u16 top = cpu.s;
    int k = 0;
    frame(q->outer, SENT_OUT, q->entry & 0xFF0000, 0x30);
    u16 floor = cpu.s;
    for (int i = q->inner + q->nunder; i > q->inner; i--) push(r->under[i]);
    if (!q->can_drop) frame(q->inner, SENT_IN, q->entry & 0xFF0000, (u8)(q->m << 5 | q->x << 4));
    int np = 0;
    for (int i = 0; i < q->npulls; i++) np += q->pulls[i].kind == PULL_PARAM;
    k = np;
    for (int i = q->npulls - 1; i >= 0; i--) {
        const Pull *u = &q->pulls[i];
        u16 v = u->value;
        if (u->kind == PULL_PARAM) v = r->s[--k];
        if (u->kind == PULL_D && q->npages) v = r->page;
        if (u->kind == PULL_P) v |= (u16)(r->a & 0xC3);
        if (u->size == 2) push2(v); else push((u8)v);
    }
    if (q->can_drop) frame(q->inner, SENT_IN, q->entry & 0xFF0000, 0);
    cpu.a = r->a; cpu.x = r->x; cpu.y = r->y;
    cpu.c = r->c; cpu.z = r->z; cpu.n = r->n; cpu.v = r->v;
    cpu.m = q->m; cpu.xf = q->x; cpu.dec = false; cpu.away = false; cpu.own_s = 0;
    if (cpu.xf) { cpu.x &= 0xFF; cpu.y &= 0xFF; }
    cpu.d = q->npages ? r->page : q->d; cpu.db = strchr(q->in, 'B') ? r->bank : q->db; cpu.pc = q->entry;
    int kd = depth;
    const Routine *ko = own;
    run();
    depth = kd; own = ko;
    r->a = cpu.a; r->x = cpu.x; r->y = cpu.y;
    r->c = cpu.c; r->z = cpu.z; r->n = cpu.n; r->v = cpu.v;
    for (int i = q->inner + 1; i <= q->inner + q->nunder; i++) r->under[i] = stk[(u16)(floor - (q->inner + q->nunder - i))];
    r->drop = cpu.pc == SENT_OUT;
    if (r->drop && !q->can_drop) leave(WILD, q->entry);
    cpu = keep;
    cpu.s = top;
    in_asm = was;
}

/* Whether a stand-in takes the place of what the C calls; in the linked pass too, where real callees lead nowhere. */
u32 c_real;
bool stood_in_for(u32 id)
{
    return !c_real && standing && !in_asm && routines[id].stand && !for_real[first_id[imgoff(routines[id].entry)]];
}

void call_asm(u32 id, Regs *r)
{
    const Routine *ko = own;
    if (stood_in_for(id)) { stand_in(&routines[id], r); return; }
    own = NULL;
    run_asm(&routines[id], r);
    own = ko;
}

/* ---- states ---- */
static u8 some_byte(const Routine *q)
{
    u32 r = rnd();
    switch (r & 7) {
    case 0: return 0;
    case 1: return (u8)(r >> 8 & 3);
    case 2: return (u8)(1u << (r >> 8 & 7));
    case 3: return 0xFF;
    case 4: case 5:
        if (q->nimms) return (u8)(q->imms[(r >> 8) % q->nimms] + ((r >> 24) % 5 == 0 ? 1 : (r >> 24) % 5 == 1 ? -1 : 0));
        return (u8)(r >> 8);
    default: return (u8)(r >> 8);
    }
}

static void make_state(const Routine *q, u32 n, Regs *r)
{
    u32 kind = n % 6;
    rs = mix(q->entry, n) | 1;
    seed = mix(n, q->entry);
    u32 *w = (u32 *)(void *)wram0;
    if (kind == 0) {
        memset(wram0, 0, WRAM);
    } else if (kind == 1) {
        for (u32 i = 0; i < WRAM / 4; i++) w[i] = rnd();
    } else if (kind == 2) {
        for (u32 i = 0; i < WRAM / 4; i++) { u32 v = rnd(); w[i] = v & 0x0F0F0F0F & (v >> 7 & 0x01010101) * 0xFF; }
    } else if (kind == 3) {
        for (u32 i = 0; i < WRAM / 4; i++) w[i] = rnd() & 0x03030303;
    } else {
        u8 d[64];
        for (int i = 0; i < 64; i++) d[i] = some_byte(q);
        for (u32 i = 0; i < WRAM; i += 4) {
            u32 v = rnd();
            wram0[i] = d[v & 63]; wram0[i + 1] = d[v >> 8 & 63]; wram0[i + 2] = d[v >> 16 & 63]; wram0[i + 3] = d[v >> 24 & 63];
        }
    }
    for (u32 i = 0; i < SRAM / 4; i++) ((u32 *)(void *)sram0)[i] = kind ? rnd() : 0;
    if (kind) {
        for (u32 i = 0; i < q->naddrs; i++) {
            if (rnd() & 3) wram0[q->addrs[i] & 0x1FFFF] = some_byte(q);
        }
    }
    if (q->entry >> 16 == 0x7E) {
        for (u32 a = program_at; a < program_at + program_size; a++) {
            if (fixed_place(q, a) || rnd() & 1) wram0[a] = img[ROM + a];
        }
        for (u32 i = 0; i < nchoices; i++) {
            u16 v = choices[i].value[rnd() % choices[i].n];
            wram0[choices[i].at] = (u8)v;
            if (choices[i].bytes == 2) wram0[choices[i].at + 1] = (u8)(v >> 8);
        }
    }
    for (u32 i = 0; i < nwritten; i++) {
        const Written *w = &written[i];
        if ((i && w->run0 == w[-1].run0) || !finds_code(q, w)) continue;
        memcpy(wram0 + (w->run0 & 0x1FFFF), img + w->at - (w->run - w->run0), w->n);
        if (img[w->at] == 0x54) {               /* the menu's block move: it writes the banks in as well */
            static const u8 to[4] = { 0x7E, 0x7E, 0x7F, 0x30 }, from[4] = { 0x7E, 0x30, 0xCC, 0xFF };
            u32 v = rnd();
            wram0[(w->run0 & 0x1FFFF) + 1] = to[v & 3];
            wram0[(w->run0 & 0x1FFFF) + 2] = from[v >> 8 & 3];
        }
    }
    for (u32 i = 0; i < nvectors; i++) {
        u32 at = vectors[i].ram, to = vectors[i].member[rnd() % vectors[i].n];
        if (vectors[i].at != q->entry) continue;
        wram0[at] = rnd() & 15 ? 0x5C : 0x40;
        for (int k = 0; k < 3; k++) wram0[at + 1 + k] = (u8)(to >> 8 * k);
    }
    memset(r, 0, sizeof *r);
    u16 *g[3] = { &r->a, &r->x, &r->y };
    for (int i = 0; i < 3; i++) {
        u32 v = rnd();
        switch (v & 7) {
        case 0: *g[i] = 0; break;
        case 1: *g[i] = (u16)(v >> 8 & 0xF); break;
        case 2: *g[i] = (u16)(v >> 8 & 0x1E); break;
        case 3: case 4: *g[i] = some_byte(q); break;
        case 5: *g[i] = (u16)(v >> 8 & 0x7FF); break;
        case 6: *g[i] = (u16)(v >> 8 & 0xFF); break;
        default: *g[i] = (u16)(v >> 8); break;
        }
    }
    for (int i = 0; i < 8; i++) r->s[i] = (u16)(rnd() & (rnd() & 1 ? 0xFFFF : 0x3F));
    for (int i = 0; i < 16; i++) r->under[i] = (u8)(rnd() & (rnd() & 1 ? 0xFF : 0x1E));
    u32 v = rnd();
    if (q->x) { r->x &= 0xFF; r->y &= 0xFF; }
    static const u8 banks[] = { 0x7E, 0x7E, 0xC2, 0xCC, 0xFF, 0x7E, 0x7F, 0xD1 };
    r->bank = q->nbanks ? q->banks[(v >> 8) % q->nbanks] : banks[v >> 8 & 7];
    if (q->npages) r->page = q->pages[(v >> 12) % q->npages];
    r->c = v & 1; r->z = v >> 1 & 1; r->n = v >> 2 & 1; r->v = v >> 3 & 1;
}

static void lay_down(int which)
{
    memcpy(wram, wram0, WRAM);
    memcpy(sram, sram0, SRAM);
    memset(&bus, 0, sizeof bus);
    memset(bus.ring, 0xFF, sizeof bus.ring);
    side = which;
    cpu.s = 0xF000;
    cpu.away = false;
    steps = 0;
    depth = 1;
}

static void on_trap(int s)
{
    reason = s == SIGALRM || s == SIGVTALRM ? BUDGET : TRAP;
    where = 0;
    siglongjmp(out_of_here, 1);
}

static bool same_regs(const Routine *q, const Regs *a, const Regs *b, char *msg)
{
    if (q->can_drop && a->drop != b->drop) { sprintf(msg, "drop is %d, the C gives %d", a->drop, b->drop); return false; }
    if (a->drop) return true;
    for (const char *p = q->out; *p; p++) {
        u32 u = 0, v = 0;
        switch (*p) {
        case 'A': u = a->a; v = b->a; break;
        case 'X': u = a->x; v = b->x; break;
        case 'Y': u = a->y; v = b->y; break;
        case 'a': u = a->a & 0xFF; v = b->a & 0xFF; break;
        case 'x': u = a->x & 0xFF; v = b->x & 0xFF; break;
        case 'h': u = a->a >> 8; v = b->a >> 8; break;
        case 'i': u = a->x >> 8; v = b->x >> 8; break;
        case 'j': u = a->y >> 8; v = b->y >> 8; break;
        case 'y': u = a->y & 0xFF; v = b->y & 0xFF; break;
        case 'c': u = a->c; v = b->c; break;
        case 'z': u = a->z; v = b->z; break;
        case 'n': u = a->n; v = b->n; break;
        case 'v': u = a->v; v = b->v; break;
        case '3': case '4': case '5': case '6': case '7': case '8': case '9': u = a->under[*p - '0']; v = b->under[*p - '0']; break;
        }
        if (u != v) { sprintf(msg, "%c is %04X, the C gives %04X", *p, u, v); return false; }
    }
    return true;
}

/* A state bred from another: the numbered random one with some bytes changed. */
typedef struct {
    u32 n, npatch, seed, nforks, turn[NTURN];
    struct { u32 at; u8 v; } patch[96];
    Regs in;
    Fork forks[NFORK];
} State;
enum { NSTATE = 48 };
static State kept[NSTATE], bred, now;
static State lost[8];                           /* went wild on the way to something new */
static u32 nlost;
static u32 nkept, fresh;                        /* fresh: instructions the last state ran first */

static void set_byte(const Routine *q, State *t, u32 a, u8 v)
{
    if (fixed_place(q, a)) return;
    for (u32 i = 0; i < t->npatch; i++) {
        if (t->patch[i].at == a) { t->patch[i].v = v; return; }
    }
    u32 i = t->npatch < 96 ? t->npatch++ : rnd() % 96;
    t->patch[i].at = a;
    t->patch[i].v = v;
}

static u16 some_number(const Routine *q, const Fork *f)
{
    u32 r = rnd(), k = r & 15;
    if (k < 8 && f->nnumbers) {
        u16 v = (u16)f->numbers[(r >> 8) % (k < 5 ? 1 : f->nnumbers)];
        return (u16)(v + ((r >> 16) % 3 == 0 ? 0 : (r >> 16) % 3 == 1 ? 1 : -1));
    }
    if (k < 10) return 0;
    if (k == 10) return (u16)(1u << (r >> 8 & 15));
    if (k == 11) return 0xFFFF;
    if (k == 12) return (u16)(r >> 8 & 0x1F);
    if (k == 13) return (u16)(some_byte(q) | some_byte(q) << 8);
    return (u16)(r >> 8);
}

/* Makes `bred` from a kept state. */
static void breed(const Routine *q)
{
    const State *t = nlost && (!nkept || rnd() % 4 == 0) ? &lost[rnd() % (nlost < 8 ? nlost : 8)] : &kept[rnd() & 1 ? nkept - 1 - rnd() % (nkept < 6 ? nkept : 6) : rnd() % nkept];
    bred = *t;
    rs = mix(rs, bred.n) | 1;
    const Fork none = { 0 }, *f = t->nforks ? &t->forks[rnd() % (t->nforks < NFORK ? t->nforks : NFORK)] : &none;
    u32 times = 1 + (rnd() & 1) + (rnd() % 5 == 0 ? 3 : 0);
    while (times--) {
        u32 r = rnd();
        if (standing && f->ncalls && r >> 28 < 5) {        /* another result of one of the last calls */
            u32 k = f->ncalls - 1 - (r >> 8) % (f->ncalls < 4 ? f->ncalls : 4);
            if (k < NTURN) { bred.turn[k] = r & 0x10000 ? rnd() & ~1u : (u32)some_number(q, f) << 8 | 1; continue; }
        }
        if (f->nreads && r % 8 < 6) {
            u32 k = (r >> 8) % (r >> 16 & 1 ? (f->nreads < 3 ? f->nreads : 3) : f->nreads), a = f->reads[k];
            u16 v = some_number(q, f);
            bool pair = (r >> 17 & 1) && k + 1 < f->nreads && f->reads[k + 1] == a - 1;    /* perhaps a word: low byte read first */
            if (pair) { set_byte(q, &bred, a - 1, (u8)v); set_byte(q, &bred, a, (u8)(v >> 8)); }
            else set_byte(q, &bred, a, (u8)v);
        } else if (r % 8 == 6) {
            u16 *g[3] = { &bred.in.a, &bred.in.x, &bred.in.y };
            u32 k = (r >> 8) % 6;
            if (k < 3) { *g[k] = some_number(q, f); if (k && q->x) *g[k] &= 0xFF; }
            else if (k == 3) { bred.in.c = !bred.in.c; }
            else if (k == 4) { bred.in.s[r >> 12 & 7] = some_number(q, f); }
            else bred.in.under[r >> 12 & 15] = (u8)some_number(q, f);
        } else {
            if (r >> 8 & 1) bred.seed = r;
            if (q->naddrs) set_byte(q, &bred, q->addrs[(r >> 9) % q->naddrs] & 0x1FFFF, (u8)some_number(q, f));
        }
    }
}

/* One state through both. 1 the same, 0 different, -1 not a state to test. */
/* mode: FULL, to its return; CUT, its writes in order up to a number, for what
   never returns; EITHER, whichever it does. */
enum { FULL, CUT, EITHER };
static int compare(const Routine *q, const State *t, u32 n, int mode, char *msg)
{
    bool prefix = mode == CUT;
    static Regs in, ra, rc;
    static u32 nlog, nall, nsteps;
    static Bus busa;
    make_state(q, t ? t->n : n, &in);
    if (t) {
        in = t->in;
        seed = t->seed;
        for (u32 i = 0; i < t->npatch; i++) {
            u32 a = t->patch[i].at;
            *(a < WRAM ? &wram0[a] : &sram0[a - WRAM]) = t->patch[i].v;
        }
    }
    for (u32 i = 0; i < nsteps_at; i++) {        /* a pointer into an unrolled loop is always one of its steps */
        const Steps *st = &steps_at[i];
        u16 v = (u16)((wram0[st->pointer] | wram0[st->pointer + 1] << 8) - st->first);
        if (v % st->step || v / st->step >= st->n) {
            v = (u16)(st->first + v % st->n * st->step);
            wram0[st->pointer] = (u8)v;
            wram0[st->pointer + 1] = (u8)(v >> 8);
        }
    }
    for (u32 i = 0; q->entry >> 16 == 0x7E && i < nchoices; i++) {     /* and an instruction written over one of what it can be */
        const Choice *ch = &choices[i];
        u16 v = (u16)(wram0[ch->at] | (ch->bytes == 2 ? wram0[ch->at + 1] << 8 : 0));
        bool one = false;
        for (u32 k = 0; k < ch->n; k++) one |= ch->value[k] == v;
        if (one) continue;
        v = ch->value[v % ch->n];
        wram0[ch->at] = (u8)v;
        if (ch->bytes == 2) wram0[ch->at + 1] = (u8)(v >> 8);
    }
    now.n = t ? t->n : n;
    now.npatch = t ? t->npatch : 0;
    if (t) memcpy(now.patch, t->patch, sizeof now.patch);
    now.seed = seed;
    now.in = in;
    if (t) memcpy(turn, t->turn, sizeof turn); else memset(turn, 0, sizeof turn);
    memcpy(now.turn, turn, sizeof turn);
    nforks = nreads = nnumbers = ncalls = nevents[0] = nevents[1] = nkept_stack = 0;
    ended = lost_here = real_one = gone_on = false;
    tracing = true;
    ra = rc = in;
    stop_after = mode == EITHER ? 1000 : prefix ? 3000 : 0;
    lay_down(0);
    budget = mode == EITHER ? 100000 : prefix ? 400000 : longer ? 6000000 : 150000;
    own = q;
    static bool away;
    away = false;
    if (sigsetjmp(out_of_here, 1)) {
        own = NULL; in_asm = tracing = false;
        if (reason == AWAY) {
            away = true;
        } else if (mode == FULL || (reason != STOPPED && reason != BUDGET)) {
            if (reason == WILD && lost_here) {
                bool new = false;
                for (u32 i = 0; i < q->nbody; i++) new |= seen_ins[q->body[i]] == 2;
                if (new) {
                    nforks = 0;
                    note_fork();
                    now.nforks = 1;
                    now.forks[0] = forks[0];
                    lost[nlost++ % 8] = now;
                }
            }
            return -1 - reason;
        } else {
            prefix = true;
        }
        if (away && mode == CUT) return -1;
        if (away) prefix = false;
    } else {
        run_asm(q, &ra);
        if (prefix) return -1;
    }
    own = NULL; in_asm = tracing = false;
    fresh = 0;
    for (u32 i = 0; i < q->nbody; i++) {        /* what this state ran, kept only now that it counts */
        u8 *p = &seen_ins[q->body[i]];
        if (*p == 2) fresh++;
        if (*p & 2) *p = 1;
    }
    last_asm = bus.nall;
    nlog = bus.nlog; nall = bus.nall; nsteps = steps; busa = bus;
    bool idle = prefix && !standing && reason == BUDGET && !nall && mode == CUT;    /* it turns round and round and writes nothing: so must the C */
    if (prefix && !idle && (standing ? !nall : nall < 20 && busa.nlog < 4)) return -1;
    memcpy(wram1, wram, WRAM);
    memcpy(sram1, sram, SRAM);
    lay_down(1);
    ncalls = c_real = 0;
    ended = false;
    budget = 400000 + nsteps;
    budget_c = longer ? 40000000 : 900000;
    if (prefix) stop_after = idle ? 1 : nall;
    struct itimerval lim = { { 0, 0 }, { 1, 0 } }, z = { { 0, 0 }, { 0, 0 } };
    if (sigsetjmp(out_of_here, 1)) {
        setitimer(ITIMER_VIRTUAL, &z, NULL);
        in_asm = false;
        if (idle && reason == BUDGET && !bus.nall) return 1;
        if (!(prefix && reason == STOPPED) && !(away && reason == AWAY)) {
            static const char *why[] = { "", "goes where the original does not (a wrong argument?)", "does not end", "runs something odd", "crashes", "stops", "goes over to another stack" };
            sprintf(msg, "the C %s at %06X", why[reason], where);
            return 0;
        }
    } else {
        setitimer(ITIMER_VIRTUAL, &lim, NULL);
        q->c(&rc);
        setitimer(ITIMER_VIRTUAL, &z, NULL);
        if (prefix || away) { sprintf(msg, "the C returns, the original goes %s", away ? "over to another stack" : "on"); return 0; }
    }
    if (prefix) {
        for (u32 i = 0; i < nall && i < LOGN; i++) {
            if (allv[0][i] != allv[1][i]) {
                sprintf(msg, "write %u is %06X=%02X, the C's %06X=%02X", i, allv[0][i] >> 8, allv[0][i] & 0xFF, allv[1][i] >> 8, allv[1][i] & 0xFF);
                return 0;
            }
        }
        return 1;
    }
    for (u32 i = 0; i < nlog && i < bus.nlog && i < LOGN; i++) {
        if (logv[0][i] != logv[1][i]) {
            sprintf(msg, "hardware write %u is %06X=%02X, the C's %06X=%02X", i, logv[0][i] >> 8, logv[0][i] & 0xFF, logv[1][i] >> 8, logv[1][i] & 0xFF);
            return 0;
        }
    }
    for (u32 i = 0; i < nall && i < bus.nall && i < LOGN; i++) {
        if (allv[0][i] != allv[1][i]) {
            sprintf(msg, "write %u is %06X=%02X, the C's %06X=%02X", i, allv[0][i] >> 8, allv[0][i] & 0xFF, allv[1][i] >> 8, allv[1][i] & 0xFF);
            return 0;
        }
    }
    if (nall != bus.nall) { sprintf(msg, "%u writes, the C makes %u", nall, bus.nall); return 0; }
    if (nlog != bus.nlog) { sprintf(msg, "%u hardware writes, the C makes %u", nlog, bus.nlog); return 0; }
    if (memcmp(wram, wram1, WRAM)) {
        u32 i = 0, k = 0, f = 0;
        for (; i < WRAM; i++) {
            if (wram[i] != wram1[i]) { if (!k++) f = i; }
        }
        sprintf(msg, "7%c:%04X is %02X, the C leaves %02X (was %02X; %u bytes differ)", f >> 16 ? 'F' : 'E', f & 0xFFFF, wram1[f], wram[f], wram0[f], k);
        return 0;
    }
    if (memcmp(sram, sram1, SRAM)) { sprintf(msg, "cartridge RAM differs"); return 0; }
    return away || same_regs(q, &ra, &rc, msg);
}

/* Keeps the state just compared if it ran something new, or while few are kept. */
static u32 tick;
static void keep(void)
{
    rs = mix(++tick, 5) | 1;        /* laying the state down has set it by the state's number */
    if (fresh) nlost = 0;
    if (!nforks && !fresh) return;
    if (!fresh && nkept >= 12 && rnd() % 24) return;
    u32 i = nkept < NSTATE ? nkept++ : rnd() % (NSTATE - 8);
    kept[i] = now;
    kept[i].nforks = nforks;
    memcpy(kept[i].forks, forks, sizeof forks);
}

/* The two sides differ with stand-ins. Two things can make that no fault of
   the C, and a stand-in cannot tell. The routine called may not use what the
   two hand it differently (the C gives 0 for what does not matter). Or the
   made-up result is one the routine never gives, such as a high byte that is
   always 0. So the last routine called before the difference runs for real from
   now on. True if there is one, and the state is to be looked at again: what
   still differs with all of them real is a fault. */
static u32 nreal;
static bool ask_the_real_one(void)
{
    u32 i = 0;
    while (i < last_asm && i < bus.nall && i < LOGN && allv[0][i] == allv[1][i]) i++;
    for (u32 k = nevents[0] < NEVENT ? nevents[0] : NEVENT; k-- > 0;) {
        u8 *p = &for_real[first_id[imgoff(routines[events[0][k].id].entry)]];
        if (events[0][k].at > i || *p) continue;
        nreal++;
        return *p = 1;
    }
    return false;
}

/* A state through both with stand-ins, again as long as another callee can run
   for real. What a run that differed went through does not count as tested. */
static int compare_standing(const Routine *q, const State *t, u32 n, int mode, char *msg)
{
    static u8 seen[IMG];
    for (u32 i = 0; i < q->nbody; i++) seen[i] = seen_ins[q->body[i]];
    int r = compare(q, t, n, mode, msg);
    while (r == 0 && ask_the_real_one()) {
        for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] = seen[i];
        r = compare(q, t, n, mode, msg);
    }
    return r;
}

/* The first write the two sides do not share, for the message. */
static void first_write(char *msg, u32 na, u32 nb)
{
    u32 i = 0, n = na > nb ? na : nb;
    if (n > LOGN) { return; }
    while (i < na && i < nb && allv[0][i] == allv[1][i]) i++;
    if (i == n) return;
    msg += strlen(msg);
    msg += sprintf(msg, "; first write not shared, number %u:", i);
    for (int s = 0; s < 2; s++) {
        for (u32 k = 0; k < nevents[s] && k < NEVENT; k++) {
            if (events[s][k].at != i) continue;
            msg += sprintf(msg, " [%s calls %s A=%04X X=%04X Y=%04X memory %08X]", s ? "the C" : "the original", routines[events[s][k].id].name,
                           events[s][k].a, events[s][k].x, events[s][k].y, events[s][k].mem);
        }
    }
    if (i < na) msg += sprintf(msg, " %06X=%02X by %06X", allv[0][i] >> 8, allv[0][i] & 0xFF, allpc[0][i]);
    else msg += sprintf(msg, " none");
    if (i < nb) msg += sprintf(msg, ", the C %06X=%02X%s", allv[1][i] >> 8, allv[1][i] & 0xFF, allpc[1][i] ? " in a callee" : "");
    else sprintf(msg, ", the C none");
}

int main(int argc, char **argv)
{
    /* host IMAGE CODEMAP MODE(alone|linked) CASES FIRST STEP [NAME ...] */
    FILE *f = fopen(argv[1], "rb");
    if (!f || fread(img, 1, IMG, f) != IMG) return 2;
    fclose(f);
    f = fopen(argv[2], "rb");
    if (!f || !fread(isins, 1, IMG, f)) return 2;
    fclose(f);
    linked = !strcmp(argv[3], "linked");
    u32 cases = (u32)atoi(argv[4]), first = (u32)atoi(argv[5]), step = (u32)atoi(argv[6]);
    u32 breeds = cases * 8;
    static u8 altstack[1 << 16];
    stack_t ss = { .ss_sp = altstack, .ss_size = sizeof altstack, .ss_flags = 0 };
    sigaltstack(&ss, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_trap;
    sa.sa_flags = SA_ONSTACK | SA_NODEFER;
    int sigs[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGTRAP, SIGABRT, SIGVTALRM };
    for (unsigned i = 0; i < sizeof sigs / sizeof *sigs; i++) sigaction(sigs[i], &sa, NULL);
    for_real = calloc(nroutines + 1, 1);
    if (!for_real) return 2;
    for (u32 i = nroutines; i-- > 0;) first_id[imgoff(routines[i].entry)] = (u16)(i + 1);
    for (u32 id = first; id < nroutines; id += step) {
        const Routine *q = &routines[id];
        if (argc > 7) {
            bool want = false;
            for (int i = 7; i < argc; i++) want |= !strcmp(argv[i], q->name);
            if (!want) continue;
        }
        if (!q->c) { printf("%s none\n", q->name); continue; }
        for (u32 i = 0; i < q->nbody; i++) { seen_ins[q->body[i]] = 0; in_body[q->body[i]] = 1; }
        nkept = nlost = tick = 0;
        memset(for_real, 0, nroutines + 1);
        nreal = 0;
        standing = NULL;
        char msg[600] = "", bad[600] = "";
        u32 good = 0, wrong = 0, not[8] = { 0 }, covered = 0, badcase = 0, n;
        for (n = 0; n < cases; n++) {
            for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
            int r = compare(q, NULL, n, false, msg);
            if (r == 1) { good++; keep(); }
            else if (r == 0) { if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 3) break; }
            else not[-1 - r & 7]++;
            if (n >= 47 && !(n & 15)) {         /* enough once every instruction has run */
                covered = 0;
                for (u32 i = 0; i < q->nbody; i++) covered += seen_ins[q->body[i]] & 1;
                if (covered == q->nbody && good >= 300) break;
                if (!good && !wrong && n >= 190) break;
            }
        }
        bool prefix = false, slow = false;
        if (!good && !wrong && not[BUDGET]) {   /* long ones: few states, more time */
            longer = true;
            for (n = 0; n < 12; n++) {
                int r = compare(q, NULL, n, false, msg);
                if (r == 1) { good++; keep(); }
                else if (r == 0) { if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 1) break; }
                if (n == 5 && !good && !wrong) break;
            }
            slow = good != 0;
            longer = false;
        }
        if (!good && !wrong) {          /* never returns: its writes, in order */
            for (n = 0; n < 24; n++) {
                int r = compare(q, NULL, n, true, msg);
                if (r == 1) { good++; prefix = true; keep(); }
                else if (r == 0) { prefix = true; if (!wrong++) { first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; } if (wrong > 3) break; }
            }
        }
        /* states bred from the ones that came furthest; then, where some never
           return, the same with those compared up to a number of writes */
        u32 last = 0, bredn = 0, lost = 0;
        for (int round = 0; round < 3; round++) {
            int cut = round == 2 ? EITHER : prefix || round ? CUT : FULL;
            if (round == 2) {
                for (n = 0; n < q->nbody && seen_ins[q->body[n]] & 1; n++) {}
                if (n == q->nbody || wrong) break;
                standing = q;
                slow = false;
                nlost = 0;
                for (n = 0; n < 96 && !wrong; n++) {
                    for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                    int r = compare_standing(q, NULL, n, EITHER, msg);
                    if (r == 1) { good++; keep(); }
                    else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; }
                }
                last = bredn;
            }
            if (round == 1) {
                if (prefix || !not[BUDGET] || wrong) continue;
                for (n = 0; n < 24 && !wrong; n++) {
                    for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                    int r = compare(q, NULL, n, true, msg);
                    if (r == 1) { good++; keep(); }
                    else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = n; }
                }
                last = bredn;
            }
            for (u32 end = bredn + breeds, left; nkept + nlost && !wrong && bredn < end; bredn++) {
                if (!(bredn & 63)) {
                    left = 0;
                    for (u32 i = 0; i < q->nbody; i++) left += !(seen_ins[q->body[i]] & 1);
                    if (!left && (round || bredn >= 256)) break;    /* some more: values next to what is compared with */
                }
                if (bredn - last > (slow ? 300 : cut == CUT ? 800 : 3000)) break;
                for (u32 i = 0; i < q->nbody; i++) seen_ins[q->body[i]] &= 1;
                rs = mix(q->entry, 0x10000 + bredn) | 1;
                breed(q);
                longer = slow;
                int r = standing ? compare_standing(q, &bred, 0, cut, msg) : compare(q, &bred, 0, cut, msg);
                longer = false;
                if (r == 1) { good++; if (fresh) last = bredn; keep(); }
                else if (r == 0) { wrong++; first_write(msg, last_asm, bus.nall); strcpy(bad, msg); badcase = 1000000 + bredn; }
                else if (getenv("EQUIV_WHERE") && reason != BUDGET && !lost++) printf("# lost %06X: %d at %06X\n", q->entry, reason, where);
            }
        }
        char stood[64] = "";
        if (standing) sprintf(stood, " with stand-ins, %u real", nreal);
        standing = NULL;
        if (getenv("EQUIV_WHERE")) {
            printf("# where %06X kept %u bred %u last %u:", q->entry, nkept, bredn, last);
            for (u32 i = 0; i < q->nbody; i++) if (!(seen_ins[q->body[i]] & 1)) { printf(" first unseen %06X", q->body[i]); break; }
            for (u32 k = nkept > 6 ? nkept - 6 : 0; k < nkept; k++) {
                printf("\n   state n %u patches %u forks %u", kept[k].n, kept[k].npatch, kept[k].nforks);
                for (u32 j = 0; j < kept[k].nforks && j < 3; j++) {
                    Fork *f = &kept[k].forks[j];
                    printf(" [");
                    for (u32 i = 0; i < f->nreads && i < 5; i++) printf(" %05X", f->reads[i]);
                    printf(" #");
                    for (u32 i = 0; i < f->nnumbers && i < 3; i++) printf(" %X", f->numbers[i]);
                    printf(" ]");
                }
            }
            puts("");
        }
        covered = 0;
        for (u32 i = 0; i < q->nbody; i++) { covered += seen_ins[q->body[i]] & 1; in_body[q->body[i]] = 0; }
        printf("%s %s good %u wrong %u wild %u long %u odd %u covered %u of %u%s%s%s", q->name, wrong ? "FAIL" : good ? "ok" : "untested", good, wrong,
               not[WILD], not[BUDGET], not[ODD], covered, q->nbody, prefix ? " prefix" : "", stood, wrong ? " : " : "\n");
        if (wrong) printf("state %u: %s\n", badcase, bad);
        fflush(stdout);
    }
    return 0;
}
