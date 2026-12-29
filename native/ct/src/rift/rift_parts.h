/* rift_parts.h: what the rift's own files share. */
#ifndef CT_RIFT_PARTS_H
#define CT_RIFT_PARTS_H

#include "arena/arena_parts.h"
#include "rift/rift.h"

/* ---- the map (rift_map.c) ---- */

enum { RIFT_ACTS = 4, RIFT_COLUMNS = 6, RIFT_ROWS = 10, BOSS_ROW = RIFT_ROWS - 1, BOSS_COLUMN = RIFT_COLUMNS / 2 };
typedef enum NodeKind {
    NODE_NONE, NODE_BATTLE, NODE_ELITE, NODE_BOSS, NODE_SHOP, NODE_EVENT, NODE_SHRINE, NODE_CAMP, NODE_CHEST, NODE_KINDS
} NodeKind;
typedef struct RiftMap {
    u8 kinds[RIFT_ROWS][RIFT_COLUMNS];  /* by the step and the lane */
    u8 ways[RIFT_ROWS][RIFT_COLUMNS];   /* to which lanes of the next step, a bit for each */
} RiftMap;
unsigned rift_step_count(const RiftMap *map, unsigned row);      /* nodes; of the boss's step not to be asked */
enum { MAP_SEEN = 6 };                  /* steps in view */
unsigned rift_first_seen(void);
enum { NODE_WIDE = 11 };
void rift_node_at(unsigned row, unsigned column, int *x, int *y);      /* its picture on the page (rift_screen.c) */
void rift_make_map(RiftMap *map, u32 seed);
void rift_fit_path(const RiftMap *map, u8 *path, unsigned rows_done);
bool rift_can_reach(const RiftMap *map, unsigned row, unsigned from, unsigned to);      /* from that row to the next */

/* ---- what a run finds (rift_cards.c) ---- */

enum { OWN_SKILLS = 8, NO_COLUMN = 0xFF };

typedef enum Power {
    POWER_BREATH, POWER_SPRING, POWER_EDGE, POWER_SKIN, POWER_GOLD, POWER_STUDY, POWER_GIANTS, POWER_CRYSTALS,
    POWER_FRIEND, POWER_SANDS, POWER_WARD, POWER_EYE, POWERS
} Power;
typedef enum CardKind { CARD_NONE, CARD_FIGURE, CARD_SKILL, CARD_POWER, CARD_ITEM } CardKind;
typedef enum RiftFigure {
    FIGURE_POWER, FIGURE_MAGIC, FIGURE_SPEED, FIGURE_STAMINA, FIGURE_HIT, FIGURE_EVADE, FIGURE_WARD, FIGURE_LIFE,
    FIGURE_MIND, RIFT_FIGURES
} RiftFigure;
typedef struct RiftCard { u8 kind, value, amount, who; bool rare; } RiftCard;  /* `value` a RiftFigure, technique, Power, item */
enum { MOST_CARDS = 4, CARD_TOP = 34, CARD_HIGH = 92 };
void rift_card_places(int x[MOST_CARDS], int wide[MOST_CARDS]);        /* on the page (rift_finds.c) */
typedef enum CardSort { CARDS_ANY, CARDS_FINE, CARDS_SKILLS, CARDS_ITEMS } CardSort;
void rift_deal(CardSort sort);          /* rift.cards */
void rift_take(const RiftCard *card);
void rift_raise(Character *who, RiftFigure figure, int amount);
bool rift_learn(u8 character, u8 technique);    /* false: he has it or one of the same name, or no place for it */
void rift_drop_twins(void);
bool rift_knows(u8 character, u8 technique);   /* it or one of the same name */
typedef struct SkillText { const char *name, *does; u8 grade; } SkillText;     /* 1 to 3: how late it comes */
extern const SkillText skill_texts[1 + CHARACTERS * 8];
typedef struct PowerText { const char *name, *does; } PowerText;
extern const PowerText power_texts[POWERS];
typedef struct TraitText { const char *name, *does, *brief; } TraitText;       /* over two lines, and on one */
extern const TraitText trait_texts[CHARACTERS];
void rift_trait_begins(Fighter *fighter);
unsigned rift_trait_skill(u8 character, u8 technique);          /* in 100 (rift_traits.c) */
enum { TRAIT_LINE = OWN_SKILLS };       /* of PAGE_MEMBERS, behind the skills */
extern const char *const figure_names[RIFT_FIGURES];
extern const char *const rift_names[CHARACTERS];

/* ---- what happens on the way (rift_events.c) ---- */

enum { EVENT_CHOICES = 3 };
typedef enum Deed {
    DOES_NONE, DOES_HEAL, DOES_HURT,    /* in hundredths of the most, everybody */
    DOES_MONEY,                         /* more the farther it is; below 0 it is taken */
    DOES_CRYSTALS, DOES_LEVEL, DOES_LIFE,       /* hundredths of the most hit points, for good */
    DOES_CARDS, DOES_POWER, DOES_FIGHT, DOES_FIGURE     /* everybody's `amount` of one by chance */
} Deed;
typedef struct Outcome { const char *says; u8 deed; s8 amount; u8 deed_2; s8 amount_2; } Outcome;
typedef struct EventChoice { const char *label; u8 odds; Outcome good, bad; } EventChoice;     /* in 100 */
typedef struct RiftEvent { const char *title, *says; EventChoice choices[EVENT_CHOICES]; } RiftEvent;
extern const RiftEvent rift_events[];
unsigned rift_event_drawn(void);
u32 rift_event_money(int amount);
/* What follows from the choice: `rift.event_says` says it, and `rift.follows` is NODE_SHRINE for cards or NODE_ELITE for a
   fight. */
void rift_event_choose(unsigned choice);

/* ---- what stays (rift_gifts.c) ---- */

typedef enum Gift {
    GIFT_VITALITY, GIFT_MIGHT, GIFT_MIND, GIFT_GUARD, GIFT_SWIFTNESS, GIFT_PURSE, GIFT_SUPPLIES, GIFT_START, GIFT_REDRAW,
    GIFT_INSIGHT, GIFT_PROSPECTOR, GIFT_PHOENIX, GIFTS
} Gift;
enum { UNLOCK_SLOT = CHARACTERS - 1, UNLOCK_GIFTS = CHARACTERS, UNLOCKS = UNLOCK_GIFTS + GIFTS };      /* the lines */
enum { UNLOCKS_SEEN = 5 };             /* rows in view */
unsigned rift_unlock_line(unsigned row);         /* which line stands in a row of the page */
bool rift_unlock_open(unsigned line);           /* false: a place in the party is to be bought before */
const char *rift_unlock_name(unsigned line);
const char *rift_unlock_does(unsigned line);
void rift_unlock_steps(unsigned line, unsigned *have, unsigned *most);
u32 rift_unlock_price(unsigned line);   /* of the next step; 0 when there is none */
bool rift_unlock(unsigned line);        /* false: too few crystals, not open, or nothing more to have */
unsigned rift_gift(Gift gift);
bool rift_owned(u8 character);
unsigned rift_party_places(void);
const char *rift_no_room(void);          /* why a friend cannot come, when all the places are taken */
const char *rift_still_locked(void);     /* and what a friend who is not there yet needs */
u32 rift_crystals_earned(void);
unsigned rift_skill_now(u8 number);      /* in 100 (rift_scale.c) */
u32 rift_experience(void);               /* what a battle brings (rift_scale.c) */
u32 rift_money(u32 arena_brings);         /* by the run as it is */
void rift_make_team(void);              /* `game`, by rift.team and the gifts */

/* ---- the run ---- */

typedef struct RiftRun {
    u32 seed;
    u8 act, rows_done;                  /* of this act; the next node is in row `rows_done` */
    u8 path[RIFT_ROWS];                 /* the columns that were gone through */
    u8 skills[CHARACTERS][OWN_SKILLS];
    u32 powers;                         /* bits */
    u16 nodes, battles, elites;
    u8 bosses, redraws, returns;        /* how often the team still rises again */
    u16 crystals;                       /* found besides */
    u32 events_seen;                    /* bits */
} RiftRun;

typedef enum RiftPage {
    PAGE_LOBBY, PAGE_UNLOCKS, PAGE_TEAM, PAGE_MAP, PAGE_MORE, PAGE_MEMBERS, PAGE_FIGHT, PAGE_FOUGHT, PAGE_CARDS, PAGE_EVENT,
    PAGE_TOLD, PAGE_CAMP, PAGE_SHOP, PAGE_WEAR, PAGE_RETURN, PAGE_END, PAGE_HELP
} RiftPage;
typedef enum LobbyChoice { RIFT_GO_ON, RIFT_NEW, RIFT_CRYSTALS, RIFT_HELP, RIFT_LEAVE, RIFT_LOBBY_LINES } LobbyChoice;
/* On the map, behind the lanes: what is always there to choose. */
typedef enum MapChoice { MAP_PARTY = RIFT_COLUMNS, MAP_SKILLS, MAP_MORE, MAP_LINES } MapChoice;
typedef enum MoreChoice { MORE_BACK, MORE_HELP, MORE_SAVE, MORE_GIVE_UP, MORE_LINES } MoreChoice;
typedef enum CampChoice { CAMP_REST, CAMP_TRAIN, CAMP_STUDY, CAMP_PARTY, CAMP_LINES } CampChoice;
typedef enum ShopChoice { SHOP_GOODS, SHOP_CARDS, SHOP_HEAL, SHOP_PARTY, SHOP_LEAVE, SHOP_LINES } ShopChoice;

typedef struct Rift {
    bool on;
    u8 help_from;                       /* RiftPage: where the help was asked for */
    u8 page, chosen, top;               /* the first line in view, of a list that is longer than its window */
    bool sure;
    const char *says;                   /* at the foot, until the hand moves */
    u16 turns;
    u8 team[PARTY], picked;
    RiftRun run;
    RiftMap map;
    u8 node;                            /* NodeKind: the one that they are at */
    u8 column;
    u32 chance;                         /* goes on within a node: the same again when that is done again */
    RiftCard cards[MOST_CARDS];
    u8 card_count, deals_left;          /* the choices that come after this one, at the start */
    CardSort sort;
    u8 event, follows;
    const char *event_says;
    char told[2][32];                   /* and what that did */
    u8 told_deed[2];                    /* Deed */
    bool told_good[2];
    u8 told_lines;
    u8 member;                          /* whose page is seen */
    u8 ahead;                           /* how many steps farther than usual the map is seen */
    u8 found;                           /* gear that somebody could put on now */
    bool cards_bought, won;
    u32 paid;                           /* crystals, at the end */
} Rift;
extern Rift rift;

unsigned rift_draw_below(unsigned below);       /* by chance */
bool rift_has(Power power);
unsigned rift_members(void);
u32 rift_heal_price(void);
u32 rift_cards_price(void);
void rift_heal(unsigned percent);       /* everybody; the fallen too */
void rift_level_up(void);
bool rift_can_wear(const Character *who, u8 item);
bool rift_better_there(void);           /* gear in the bag is stronger than what somebody wears */
u8 rift_wearer(unsigned n);             /* the place of the nth who can put on rift.found; PARTY: nobody more */
void rift_put_on(Character *who, u8 item);
void rift_peek(unsigned column, ArenaWave *wave);       /* who waits at a node of the next step */
unsigned rift_lines(void);              /* of the page */
bool rift_line_there(unsigned line);
bool rift_shows_first(void);            /* by touch: the first one shows what the line is, the second chooses it */
enum { TEAM_GO = CHARACTERS };          /* the line behind the characters */
unsigned rift_line_redraw(void);        /* the lines behind the cards */
unsigned rift_line_nothing(void);
bool rift_picked(u8 character);
bool rift_choice_can(unsigned choice);  /* of the event: there is money enough */

#endif
