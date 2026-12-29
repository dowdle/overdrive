/* help.h - part of main.c: the help, button C. The text is in help.txt. */
#include "help_text.h"
int help_page = -1, topic_at;         /* also for the tests; help_page -1: the list of topics */
static int direct;                    /* opened at a topic: A leads back at once */
static void draw_help(void)
{
    int i;
    if (help_page < 0) {
        page("Help");
        for (i = 0; i < TOPICS; i++) {
            if (i == topic_at)
                print(">", 58, 36 + i * 12, YELLOW);
            print(topic_name[i], 70, 36 + i * 12, i == topic_at ? YELLOW : WHITE);
        }
        print("Up, down: choose   B: read   A: back", -1, 216, LIGHT);
    } else {
        const uint16_t *p = page_at[help_page];
        page(topic_name[p[2]]);
        for (i = 0; i < p[1]; i++) {
            const char *s = help_line[p[0] + i];
            if (s[0] == '=' && s[1] == ' ')
                print(s + 2, 8, 34 + i * 12, CYAN);
            else if (s[0])
                print(s, 8, 34 + i * 12, WHITE);
        }
        add("Page ");
        add_n((uint32_t)help_page + 1);
        add(" of ");
        add_n(PAGES);
        put(-1, 204, GREY);
        print(direct ? "Left, right: turn the page   A: back" : "Left, right: turn the page   A: topics", -1, 216, LIGHT);
    }
}
static void help(int topic)           /* -1: the list of topics, else that one, and A leads back at once */
{
    int fresh = 1, before_mode = mode;
    direct = topic >= 0;
    help_page = -1;
    if (direct) {
        topic_at = topic;
        help_page = topic_page[topic];
    }
    mode = 5;
    for (;;) {
        uint32_t k;
        if (fresh) {
            draw_help();
            show();
            fresh = 0;
        }
        k = keys();
        moved = clicked = 0;
        if (help_page < 0) {
            if (k & JC_PAD_A)
                break;
            if (k & JC_PAD_UP && topic_at) {
                topic_at--;
                fresh = 1;
            } else if (k & JC_PAD_DOWN && topic_at < TOPICS - 1) {
                topic_at++;
                fresh = 1;
            } else if (k & JC_PAD_B) {
                help_page = topic_page[topic_at];
                fresh = 1;
            }
        } else if (k & JC_PAD_A) {
            if (direct)
                break;
            help_page = -1;
            fresh = 1;
        } else if (k & JC_PAD_LEFT && help_page) {
            help_page--;
            fresh = 1;
        } else if (k & (JC_PAD_RIGHT | JC_PAD_B) && help_page < PAGES - 1) {
            help_page++;
            fresh = 1;
        }
        if (help_page >= 0)
            topic_at = page_at[help_page][2];
        if (fresh)
            sfx(snd_tick, LEN_TICK, 0x10000u, 90);
    }
    help_page = -1;
    mode = before_mode;
}
