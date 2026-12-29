/* lessons.h - the tutorial: small boards with an explanation */
#ifndef LESSONS_H
#define LESSONS_H
#include <stdint.h>
#define LESSON_TILES 12
struct lesson {
    const char *title, *text[4], *done;
    int n;
    uint8_t t[LESSON_TILES][4];       /* x, y, level, face, in drawing order: level, then x + y */
    uint8_t solution[LESSON_TILES];   /* pairs in an order that clears the board */
};
extern const struct lesson lessons[];
extern const int lesson_count;
#endif
