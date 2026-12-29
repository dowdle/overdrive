/* game.h - the rules of JagSwarm, no Jaguar code. Places are the middle of things, in 1/256 pixel. Angles: 256 = a whole
 * turn, 0 = up, 64 = right, 128 = down. */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#define TALL 224                      /* lines of the screen */
#define LOWEST 198                    /* the ship: below it are the ships in reserve */
#define REST 75                       /* the pause between two waves, before WAVE n is shown */
#define BONUS_REST 230                /* the same after a bonus stage, the result is shown */
#define IS_BONUS(wave) (((wave) & 3) == 3)                                      /* 3, 7, 11 ... */
#define GROUPS 5
#define APART 13                      /* fields between two bugs of a group */
#define GROUP_GAP 12                  /* from the moment a group has settled until the next one comes */
#define SHOT_SPEED 1408               /* 1/256 pixel in each field */
#define BUGS 40
#define SHOTS 9
#define ENEMY_SHOTS 6
#define BEAM_LEFT 24                  /* so many bugs left at most: a queen may open her beam */
#define BEAM_TALL 96
#define BEAM_TIME 200                 /* fields it is open */
#define BLAST_TIME 24
enum { NONE, WAIT, ENTER, HOME, FORM, DIVE, LURE, BEAM, BLAST, FLYBY };             /* what a bug does; LURE: a queen on her way to open her beam; FLYBY: in a bonus stage */
enum { BEETLE, WASP, QUEEN };
enum { P_UP = 1, P_DOWN = 2, P_LEFT = 4, P_RIGHT = 8, P_FIRE = 16 };
enum { E_SHOT = 1, E_HIT = 2, E_KILL = 4, E_DEAD = 8, E_BEAM = 16, E_TAKEN = 32, E_WAVE = 64, E_DIVE = 128, E_LIFE = 256, E_OVER = 512,
       E_FREE = 1024, E_DOUBLE = 2048, E_LOST = 4096, E_PRIZE = 8192, E_PERFECT = 16384,
       E_POWER = 0x8000, E_SHIELD = 0x10000, E_BOSS = 0x20000, E_BOOM = 0x40000 };
enum { C_NONE, C_RISE, C_HELD, C_FREE };          /* a captured ship: in the beam, with its queen, on its way back */
struct bug {
    int x, y, turn;                   /* turn: angle in 1/256 */
    int t;                            /* fields in this state */
    int16_t px, py;                   /* the place in whole pixels */
    uint8_t state, type, hp, col, row, path, mirror, bombs;
};
enum { P_RAPID = 1, P_SPREAD, P_SHIELD, P_SHIP };                              /* what is in a capsule */
#define POWER_TIME 900                /* fields a better gun lasts */
#define IS_BOSS(wave) (((wave) & 3) == 1 && (wave) > 1)                         /* 5, 9, 13 ... */
#define BOSS_DYING 130
struct boss { int hp, full, x, y, t, phase, dip, flash, dying, fire_at, send_at; };       /* there while hp or dying */
struct thing { int x, y, dx, dy, on; };                                        /* on of a shot: 1 + its angle in sixteenths of a turn, + 16 from the double */
struct game {
    struct bug bug[BUGS];
    int score, high, wave, lives, over;           /* lives: with the one that flies; over: fields since the end, 0 = playing */
    int x, y;                         /* the ship; its double flies 16 pixels to the right */
    int dead, safe, gone;             /* fields left: bursting, blinking; gone: captured, nothing bursts */
    int twin, lost, lost_x, lost_y;   /* the double; lost: one of the two bursts */
    int captive, holder, cx, cy, cturn;           /* C_, which queen, where */
    int cool, clock, left, next_dive, extra;
    int rest;                         /* fields until the next wave comes */
    int bonus, hits, prize;           /* bonus: this is a bonus stage; hits in it; what they brought */
    int groups, gap;                  /* groups that have set out so far, GROUPS + 1 = all have settled; fields until the next one does */
    int gun, gun_time, shield;        /* P_RAPID or P_SPREAD and how long still; one hit does no harm */
    int capsule, capx, capy, given;   /* P_ of the one that falls; how many there were in this wave */
    int offers;                       /* beams opened in this wave */
    struct boss boss;
    int events;                       /* E_ bits of this field */
    struct thing shot[SHOTS], bomb[ENEMY_SHOTS];
};
extern struct game g;
extern uint32_t seed;
void game_start(void);
void game_tick(int pad);
int beam_half(int down);              /* half its width, so many pixels below the queen's middle */
int beam_open(const struct bug *b);   /* how much of it is out, 0 to BEAM_TALL */
#endif
