/* Tests the icon list with a copy of the list of the game. */
#include <stdio.h>
#include <stdint.h>
static int fake_add(int type, float x, float y, float z, int colour, int display, const char *name);
static void fake_sprite(int handle, int sprite);
#define ICON_TEST
#define TRACES g_traces
#define ADD_ICON fake_add
#define SET_SPRITE fake_sprite
struct Any; static void *g_list;
#define g_traces ((Trace *)g_list)
#include "map_icons.c"
static Trace list[ICONS]; static int failed, added, seen_in_save;
static int fake_add(int type, float x, float y, float z, int colour, int display, const char *name) {
    (void)type; (void)colour; (void)display; (void)name; added++;
    for (int i = 0; i < ICONS; i++) if (!(list[i].flags & IN_USE)) { list[i].flags = IN_USE | 4; list[i].x = x; list[i].y = y; list[i].z = z; list[i].sprite = 0; return ++list[i].counter << 16 | i; }
    return -1; }
static void fake_sprite(int handle, int sprite) { list[handle & 0xFFFF].sprite = (uint8_t)sprite; }
static uint8_t __cdecl fake_save(void) { seen_in_save = 0; for (int i = 0; i < ICONS; i++) seen_in_save += list[i].flags & IN_USE && list[i].sprite == 7; return 1; }
static void check(int ok, const char *what) { printf("%s  %s\n", ok ? "ok    " : "FAILED", what); failed += !ok; }
static int shown(void) { int n = 0; for (int i = 0; i < ICONS; i++) n += list[i].flags & IN_USE && list[i].sprite == 7; return n; }
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    g_list = list; g_save = fake_save; snprintf(g_log, sizeof g_log, "%s.log", argv[1]);
    FILE *f = fopen(argv[1], "w"); fputs("[Icons]\nIcon1=7, -2140.5, -2350.0, 30.6\nIcon2=nonsense\nIcon3=14,1,2,3\n", f); fclose(f);
    read_icons(argv[1]); check(g_count == 2 && g_icons[0].x == -2140.5f && g_icons[1].sprite == 14, "reads the icons and skips a bad line");
    for (int i = 0; i < 5; i++) { list[i].flags = IN_USE; list[i].sprite = 6; }
    for (int i = 0; i < 100; i++) show_icons();
    check(shown() == 1 && added == 2, "each icon is added once");
    check(save_hook() == 1 && seen_in_save == 0 && shown() == 1, "a save does not have the icon, and it is still there afterwards");
    memset(list, 0, sizeof list); list[5].flags = IN_USE; list[5].sprite = 9; list[5].x = 4;
    show_icons(); show_icons(); check(shown() == 1 && list[5].sprite == 9 && added == 4, "after a load it comes back, and other icons stay");
    for (int i = 0; i < ICONS; i++) { list[i].flags = IN_USE; list[i].sprite = 1; }
    show_icons(); save_hook(); int all = 1; for (int i = 0; i < ICONS; i++) all &= list[i].flags == IN_USE && list[i].sprite == 1;
    check(all, "with a full list nothing changes");
    printf("%d failed\n", failed); return failed;
}
