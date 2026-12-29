/* collection.h - for a game that may be in a collection cartridge (overdrive): * and # held for 3 seconds, or Pause and Option for 2 as in
 * the games from the card, lead to the menu of the games, from everywhere; a short press leads to the game's own title, that is the game's business. The start code of the collection
 * at $802000 loads the menu again; the mark in front of the first program says that it is there. Call collection_tick() in every field. */
#ifndef COLLECTION_H
#define COLLECTION_H
#include <stdint.h>
#define COLLECTION_MARK 0x434F4C4Cu
static int in_collection(void) { return *(volatile uint32_t *)0x8023F0u == COLLECTION_MARK; }
#define COLLECTION_SECOND (jc_pal() ? 50u : 60u)       /* in fields */
static int jc_pal(void) { return !(*(volatile uint16_t *)0xF14002u & 16); }
/* * and # on one pad, read directly. A mouse in that port moves the same line for up, *, 0 and #: that is not meant. */
#define COLLECTION_HELD(p) ((((p) & (JC_PAD_STAR | JC_PAD_HASH | JC_PAD_UP | JC_PAD_0)) == (JC_PAD_STAR | JC_PAD_HASH) ? 1 : 0) | \
    (((p) & (JC_PAD_PAUSE | JC_PAD_OPTION | JC_PAD_A | JC_PAD_B | JC_PAD_C)) == (JC_PAD_PAUSE | JC_PAD_OPTION) ? 2 : 0))   /* 2: Pause and Option; the buttons of a mouse are A, B, C, too */
#define COLLECTION_GAP 15u            /* fields without them that do not count as letting go: buttons bounce */
/* ready 0: something is still being saved; that is waited for, but not for ever. Result 1: Pause and Option are down for a second: the
 * game goes to its title now, as after * and #, so that it saves what is to be saved */
static int collection_tick(int held_now, int ready)
{
    static uint32_t since, seen;      /* the fields in which both went down and were last seen; since 0: they are not down */
    static int let_go, which;
    uint32_t now = jc_fields() | 1;
    if (held_now) {
        if (!since)
            since = now;
        seen = now;
        which = held_now;
    } else if (!since || now - seen > COLLECTION_GAP) {
        since = 0;
        let_go = 1;
    }
    if (!since || !let_go || !in_collection())
        return 0;
    if (now - since >= COLLECTION_SECOND * (which & 2 ? 2u : 3u) + (ready ? 0u : 120u)) {
        *(volatile uint32_t *)0x3FE8u = 0x4B454550u;                   /* gd_keep() of gamedrive.h */
        ((void (*)(void))0x802000u)();
    }
    return which & 2 && now - since >= COLLECTION_SECOND;
}
#endif
