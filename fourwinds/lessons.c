/* lessons.c - see lessons.h. At most 50 letters in a line, 6 lines. */
#include "lessons.h"

static const struct step tiles[] = {
    { SHOW, 0, { "Mahjong is a game for four players. It works", "like the card game rummy, but with tiles.", "There are 136 of them: 34 pictures, and four", "tiles of each. These are the CHARACTERS,",
        "from 1 to 9. The number is in the corner." }, "c123456789", 0, 0, 0 },
    { SHOW, 0, { "The second suit are the BAMBOOS, 1 to 9.", "Take care: the 1 of bamboos is a bird!" }, "b123456789", 0, 0, 0 },
    { SHOW, 0, { "The third suit are the DOTS, 1 to 9." }, "d123456789", 0, 0, 0 },
    { SHOW, 0, { "The last ones have no numbers:", "four WINDS (east, south, west, north) and", "three DRAGONS (red, green, white).", "The white dragon is just an empty frame." }, "wESWN zRGW", 0, 0, 0 },
    { ASK, 0, { "Let us see: which one is the 1 of bamboos?", "", "Go to it with left and right, then press B.", "Or click it with the mouse." }, 0, "c1 d1 !b1 zW",
        "Yes, the bird. You know all the tiles now.", "Not that one. Look for the bird." } };

static const struct step goal[] = {
    { SHOW, IS_HAND, { "The goal: be the first with a complete hand.", "That is FOUR SETS and ONE PAIR: 14 tiles.", "A set has three tiles. Here you see four sets", "and at the right end the pair." },
        "c234 b666 d789 wEEE zRR", 0, 0, 0 },
    { SHOW, 0, { "There are two kinds of sets.", "Three numbers in a row are a CHOW,", "three equal tiles are a PUNG." }, "c234 b666", 0, 0, 0 },
    { ASK, IS_HAND, { "This hand is complete, but it is not sorted into", "sets. Four sets and a pair are in it.", "Which tile belongs to the pair?" }, 0, "c456 c!8!8 b123 d555 wNNN",
        "Right! The rest is two chows and two pungs.", "That one is part of a set. Look again." } };

static const struct step chow[] = {
    { SHOW, 0, { "A CHOW: three numbers in a row, all of the same", "suit. These three are chows." }, "c123 b567 d789", 0, 0, 0 },
    { SHOW, 0, { "These are NOT chows:", "- the suits are mixed", "- it does not go on from 9 to 1", "- winds and dragons have no order" }, "c4b5d6 d891 wESW", 0, 0, 0 },
    { ASK, 0, { "One of these groups is a chow. Which one?", "Choose any tile of it." }, 0, "b2c34 !d!4!5!6 zRGW c912",
        "Yes: 4, 5, 6 of dots.", "Same suit, and three numbers in a row." },
    { ASK, 0, { "You have the 4 and the 5 of dots.", "Which tile makes a chow with them?", "(Two of the answers are right.)" }, "d45", "!d3 b6 d5 !d6 c3",
        "Yes! 3-4-5 and 4-5-6 are both chows.", "It must be dots, next to the 4 or the 5." } };

static const struct step pung[] = {
    { SHOW, 0, { "A PUNG: three equal tiles.", "Winds and dragons can only make pungs,", "never chows." }, "b777 wSSS zGGG", 0, 0, 0 },
    { SHOW, 0, { "All four equal tiles are a KONG. It counts as one", "set, like a pung. Because it uses up four tiles,", "you get an extra tile when you make one.", "Do not worry: the game asks you when you can." }, "d2222", 0, 0, 0 },
    { ASK, 0, { "You have two east winds.", "Which tile makes a pung with them?" }, "wEE", "wS !wE wN zR", "Right, three east winds: a pung.", "All three tiles must be equal." } };

static const struct step turn[] = {
    { SHOW, 0, { "You begin with 13 tiles, one too few to win.", "When it is your turn you DRAW a tile from the", "wall. Then you THROW one away, face up.", "So you always go back to 13, and bit by bit", "your hand gets better." }, "c234 b55 b789 d13 d67 wN", 0, 0, 0 },
    { ASK, IS_THROW, { "Your turn! You have drawn the tile at the right.", "Now one must go. All the others are sets,", "pairs or neighbors. Which tile is of no use?" }, 0, "c234 b55 b789 d13 d67 !wN d8",
        "Yes. Alone, a wind helps nobody.", "That one has friends. Find the lonely tile." },
    { SHOW, 0, { "After you the player at your RIGHT has a turn,", "then the one across from you, then the one at", "your LEFT, then you again.", "On the screen the three stand in this order,", "from right to left." }, "wESWN", 0, 0, 0 } };

static const struct step claim[] = {
    { SHOW, 0, { "The best part: when somebody throws a tile, you", "may be allowed to TAKE it.", "- for a PUNG or KONG: from any player", "- for a CHOW: only from the player at your left", "- to WIN: from any player" }, "c55", 0, 0, 0 },
    { SHOW, 0, { "A set that you made with a taken tile is laid", "open, everybody can see it. It stays as it is.", "After taking, you throw a tile as usual.", "The players between are skipped!" }, "c555 d678", 0, 0, 0 },
    { ASK, IS_PUNG, { "This is your hand. Somebody throws a tile.", "Which one could you take for a PUNG?" }, "c19 b678 d33 d679 wS zGR", "b8 !d3 d8 wS", "Right, with your two 3 of dots.", "You need two equal ones in your hand." },
    { SHOW, 0, { "Must you take everything? No!", "Take a tile when it brings you closer.", "If it breaks up something better, let it go.", "The game can tell you what it thinks: switch on", "the coach, and ask with button C." }, 0, 0, 0, 0 } };

static const struct step ready[] = {
    { SHOW, 0, { "When only ONE tile is missing you are READY.", "Here are four sets, and half a pair.", "Another red dragon would win." }, "c234 b666 d789 wEEE zR", 0, 0, 0 },
    { ASK, IS_WAIT, { "Three sets, a pair, and the 4 and 5 of dots.", "Which tile makes this hand complete?", "(Two of the answers are right.)" }, "c234 b666 d789 zRR d45", "b4 !d3 d5 !d6", "Yes! Two chances are better than one.", "The 4 and 5 must become a chow." },
    { ASK, IS_WAIT, { "And here? The 6 and the 8 of bamboos", "have a hole between them." }, "c234 d555 d789 c99 b68", "b5 !b7 b9 c9", "Right. Only the 7 fits: a harder wait.", "Which number is between 6 and 8?" } };

static const struct step choose[] = {
    { SHOW, 0, { "What should you throw? Three simple rules:", "1. Single winds and dragons first.", "2. Then tiles without a neighbor.", "3. Keep neighbors, like 4-5, and pairs." }, 0, 0, 0, 0 },
    { ASK, IS_THROW, { "What would you throw here?" }, 0, "c45 c789 b33 b567 d78 d!2 d8", "Yes, no other tile is near the 2 of dots.", "Keep neighbors and pairs. Who is alone?" },
    { SHOW, 0, { "4-5 is better than 1-2: a 3 or a 6 completes it,", "but for 1-2 only the 3 will do.", "That is why 1 and 9 are thrown more often", "than the numbers in the middle." }, "d45 d12", 0, 0, 0 },
    { ASK, IS_THROW, { "One tile too many again. Which one goes?" }, 0, "c123 c55 b45 b678 d34 !zW d4", "Right: a single dragon goes first.", "Three simple rules: what was the first one?" } };

static const struct step win[] = {
    { SHOW, IS_HAND, { "You win with the tile you draw, or with a tile", "that anybody throws. If two could win with it,", "the next one in turn gets it.", "The game tells you when you can win." }, "c345 b222 b678 d456 d99", 0, 0, 0 },
    { ASK, IS_WAIT, { "You are ready. The others throw these tiles.", "With which one do you win?" }, "b111 b456 c678 wNN d56", "d5 d8 !d7 wE", "Mahjong! That is the word for winning.", "5 and 6 of dots: what is missing?" },
    { SHOW, IS_HAND, { "There is one hand without any sets, a famous one:", "THIRTEEN ORPHANS. Each 1 and 9, each wind and", "each dragon, and one of them twice.", "It is very rare. Just enjoy the sight." }, "c19 b19 d19 wESWN zRGWW", 0, 0, 0 },
    { SHOW, 0, { "When the wall is empty and nobody has won,", "the hand ends without a winner.", "EAST deals. If East wins or nobody does, East", "deals again; if not, the next player is East." }, "wE", 0, 0, 0 } };

static const struct step first[] = {
    { PLAY, 0, { "You know enough to play a real hand!", "The coach stays with you: the blue tile is what", "it would throw, and it says why.", "You may do something else, of course.", "If it goes wrong, play another one:", "even good players win only one hand in four." }, 0, 0, 0, 0 } };

#define L(title, s) { title, sizeof s / sizeof s[0], s }
const struct lesson lessons[LESSONS] = {
    L("The tiles", tiles), L("The goal", goal), L("Chow: a row", chow), L("Pung and kong", pung), L("Your turn", turn), L("Taking tiles", claim),
    L("Ready", ready), L("What to throw", choose), L("Winning", win), L("Your first hand", first) };

void read_tiles(const char *s, struct shown *o)
{
    char suit = 'c';
    int ok = 0, gap = 0;
    o->n = 0;
    for (; s && *s; s++) {
        int f;
        if (*s == ' ') { gap = 1; continue; }
        if (*s == '!') { ok = 1; continue; }
        if (*s == 'c' || *s == 'b' || *s == 'd' || *s == 'w' || *s == 'z') { suit = *s; continue; }
        if (suit == 'w')
            f = *s == 'N' ? 27 : *s == 'S' ? 28 : *s == 'E' ? 29 : 30;
        else if (suit == 'z')
            f = *s == 'W' ? 31 : *s == 'G' ? 32 : 33;
        else
            f = (suit == 'c' ? 0 : suit == 'b' ? 9 : 18) + *s - '1';
        if (o->n == SHOWN)
            return;
        o->face[o->n] = (uint8_t)f;
        o->ok[o->n] = (uint8_t)ok;
        o->gap[o->n] = (uint8_t)(gap && o->n > 0);
        o->n++;
        ok = gap = 0;
    }
}
