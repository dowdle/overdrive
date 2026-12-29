/* made by build.py */
#define GAMES 3
static const uint32_t game_at[GAMES][6] = {
    { 0x802400u, 0x4000u, 0x3BD38u, 0xF34E0u, 0x1760u, 0x4000u },
    { 0x900000u, 0x4000u, 0x28B10u, 0xA6C40u, 0x1800u, 0x4000u },
    { 0xC00000u, 0x4000u, 0x253E8u, 0x98FA0u, 0x968u, 0x4000u } };
static const char *const game_name[GAMES] = { "JagJongg", "JagJongg: Four Winds", "JagSwarm" };
static const char *const game_text[GAMES] = {
    "Mahjongg solitaire: clear the board pair by pair",
    "Mahjong for four, with lessons for beginners",
    "Shoot the hive, win your ship back, fly two" };
#define LABELS_AT 0xD60000u
#define OVERLAYS_AT 0x9A8000u
#define PW_TOP_AT 0xBD4000u
#define VERSION "Version 1.0.2"
