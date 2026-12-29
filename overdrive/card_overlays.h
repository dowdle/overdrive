/* made by tools/overlays.py */
#define OVL_W 224
#define OVL_H 172
#define OVL_SIZE 39040u
#define OVERLAYS 9
static const char *const overlay_text[OVERLAYS][2] = {
    { "A: doors, use   B: attack", "C + left, right: step aside" },
    { "A: claw, doors   B: bite   C: tail", "Option + left, right: step aside" },
    { "A: doors   B: attack   Option: invisible", "C + left, right: step aside" },
    { "A: forward   B: fire   C: brake, back", "Option: next weapon" },
    { "A: faster   B: fire   C: use, step aside", "Option: menu" },
    { "A: faster   B: fire   C: brake", "Option: next weapon   A+C + down: reverse" },
    { "A + up, down: walk   B: fire", "C: look around faster   Option: change hands" },
    { "A: bomb   B: fire   C: special weapon", "Option: next special weapon" },
    { "A: faster   B: fire   C: open, step aside", "Option: next weapon" } };
/* the label each belongs to */
static const uint8_t overlay_label[OVERLAYS] = { 1, 1, 1, 15, 17, 26, 30, 57, 62 };
