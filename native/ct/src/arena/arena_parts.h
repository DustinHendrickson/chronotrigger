/* arena_parts.h: what the arena's own files share. */
#ifndef CT_ARENA_PARTS_H
#define CT_ARENA_PARTS_H

#include "arena/arena.h"

typedef enum ArenaPage {
    ARENA_LOBBY,                        /* go on with a run, begin one, or leave */
    ARENA_TEAM,                         /* three of the seven */
    ARENA_HUB,                          /* between two waves */
    ARENA_FIGHT,                        /* the wave is about to begin */
    ARENA_FOUGHT,                       /* its battle runs or has just ended */
    ARENA_OVER,                         /* the team was beaten */
    ARENA_HELP                          /* how to play */
} ArenaPage;

enum { ARENA_ENEMIES = 6, BOSS_EVERY = 5 };
typedef struct ArenaWave {
    u8 kinds[ARENA_ENEMIES], count;
    bool boss;
} ArenaWave;

typedef struct Arena {
    bool on;
    bool shows;                         /* the page's window is up */
    bool asks_for_menu;
    bool sure;                          /* a new run was chosen over an old one, once */
    bool new_best, won;                 /* the last wave */
    u8 page;                            /* ArenaPage */
    u8 chosen;                          /* the line the hand is on */
    u8 says;                            /* ArenaWord: at the foot, instead of what the line is */
    u8 team[PARTY], picked;
    u16 wave;                           /* the one that comes next, or runs; from 1 on */
    u16 turns;                          /* since the page came up */
    u32 seed;                           /* of the run: which enemies come */
    u32 prize;                          /* what the last wave brought beside its spoils */
    ArenaWave enemies;                  /* the wave's */
} Arena;
extern Arena arena;

typedef enum LobbyLine { LOBBY_GO_ON, LOBBY_NEW, LOBBY_HELP, LOBBY_LEAVE, LOBBY_LINES } LobbyLine;
typedef enum HubLine { HUB_FIGHT, HUB_SHOP, HUB_MENU, HUB_REST, HUB_LEAVE, HUB_LINES } HubLine;
enum { TEAM_BEGIN = CHARACTERS, TEAM_LINES };
typedef enum ArenaWord { ARENA_SAYS_NOTHING, ARENA_SAYS_SURE, ARENA_SAYS_NO_MONEY, ARENA_SAYS_RESTED, ARENA_SAYS_FULL,
                         ARENA_SAYS_THREE, ARENA_SAYS_WON } ArenaWord;
bool arena_line_there(unsigned line);   /* of the present page */
bool arena_is_picked(u8 character);

/* The course, for the rift too (arena.c). */
typedef enum ArenaResult { ARENA_FIGHTS_ON, ARENA_WON, ARENA_LOST } ArenaResult;
Arrival arena_go_to(ArenaPage page);    /* the place that is entered next, made ready for a page */
void arena_show_page(ArenaPage page);   /* leaves for it */
void arena_run_fight(void);             /* each turn, until the battle begins */
ArenaResult arena_battle_result(void);  /* asked until it is over */
void arena_open_shop(void);
void arena_sound(void);

/* The waves (arena_waves.c). */
u8 arena_draw_kind(u32 *chance, unsigned level);        /* an enemy of about that level */
void arena_peek(ArenaWave *wave);       /* who comes next */
u8 arena_draw_light_kind(u32 *chance, unsigned level);
bool arena_heavy(u8 kind);              /* one of him is enough */
u8 arena_kind_at(const u8 kinds[2], unsigned at);
unsigned arena_points_meant(unsigned level);    /* all the hit points of a wave of three members together */
unsigned arena_chance(u32 *chance, unsigned below);
void arena_make_wave(void);             /* arena.enemies, by the run and the wave: always the same */
unsigned arena_wave_level(void);        /* how strong the wave's enemies are meant to be */
u32 arena_prize(void);
u32 arena_income(unsigned wave);         /* what an ordinary wave brings in, the prize with it */
u32 arena_rest_price(void);

/* The start of a run (arena_team.c). */
void arena_make_characters(u8 level);   /* a new game with all seven as they begin, none of them there yet */
void arena_make_team(void);             /* and the three of the arena */

typedef struct ArenaPlace { u16 place; u8 x, y; } ArenaPlace;   /* where the leader stands */
ArenaPlace arena_place(void);           /* by the wave (arena_script.c) */
void arena_make_script(void);

#endif
