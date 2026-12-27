/* Runs the add-on against the game's own bytes and the actual V HUD file, which we load without starting it.
 * Build with the image base 0x400000. Arguments: gta_sa.exe and V_HUD_by_DK22Pac.asi. */
#include "map_icons.c"
#include <math.h>

static unsigned char g_space[0x900000];
static int g_failures, g_overview;
static int g_native_runs __asm__("g_native_runs");
static float g_correct = 1.0f / (640.0f * (16.0f / 9.0f) / (4.0f / 3.0f));
static void nothing(void) {}
#define F(a) (*(float *)(uintptr_t)(a))
static void check(const char *what, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); g_failures += !ok; }
/* `section` is the address of the section in memory minus its offset in the file. */
static void read_section(FILE *f, uintptr_t section, uintptr_t at, size_t n) { fseek(f, (long)(at - section), SEEK_SET); if (fread((void *)at, 1, n, f) != n) exit(2); }
static void jump_to(uintptr_t at, void *f) { *(unsigned char *)at = 0xE9; set_branch_target(at, f); }

/* Stands in for the Widescreen Fix hook in the middle of the game's function. ecx is the point. */
static void __attribute__((used)) overview(float *p) __asm__("overview");
static void overview(float *p) { g_native_runs++; if (g_overview) p[0] = F(0xBA67B0) + (p[0] - F(0xBA67B0)) * (480.0f / 448.0f); }
__attribute__((naked)) static void middle(void) {
    __asm__("pushal\n pushl %ecx\n call overview\n addl $4, %esp\n popal\n flds 0xBA67AC\n pushl $0x5834A7\n ret\n");
}
/* V HUD's function from a point in the world to the pause map: the input is in eax and the output in esi. */
static void project(unsigned char *vhud, float wx, float wy, float *out) {
    float in[2] = {wx, wy}; void *f = vhud + 0x1C5D0, *a = in;
    __asm__ volatile("call *%1" : "+a"(a) : "r"(f), "S"(out) : "ecx", "edx", "memory", "cc");
}
static int near_to(float a, float b) { return fabsf(a - b) < 0.6f; }

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    uintptr_t from = (uintptr_t)g_space, to = from + sizeof g_space;
    if (argc < 3 || from > 0x530000 || to < 0xC17050) { printf("bad layout %p\n", (void *)from); return 2; }
    DWORD old;
    VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old);
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    read_section(f, 0x400C00, 0x583000, 0x1000); read_section(f, 0x401800, 0x858000, 0x20000); read_section(f, 0x400C00, GAME_PROCESS_CALL, 5);
    fclose(f);
    *(unsigned char *)(GAME_PROCESS_CALL + 5) = 0xC3;
    set_branch_target(GAME_PROCESS_CALL, (void *)nothing);
    check("the constants of the game are loaded", F(0x859520) == 1.0f / 640 && F(0x858624) == 1.0f);
    unsigned char *vhud = (unsigned char *)LoadLibraryExA(argv[2], NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!vhud) return 2;
    jump_to(RADAR_TO_SCREEN, vhud + VHUD_RADAR_TO_SCREEN);
    jump_to(0x5832F0, vhud + 0x141D0); /* CRadar::LimitRadarPoint, which V HUD also replaces */
    jump_to(0x5834A1, (void *)middle);
    *(float **)0x58338B = &g_correct; *(float **)0x5833A8 = &g_correct; /* as with Widescreen Fix */
    F(0xBAA248) = F(0xBAA24C) = 0; F(0xBA8314) = 3000; F(0xBA8308) = 1; F(0xBA830C) = 0; /* centre, range, cosine and sine */
    *(int *)0xC17044 = 3840; *(int *)0xC17048 = 2160;
    *(unsigned char *)0xBA67A1 = 1;
    float before[2], after[2], zoomed[2], zooms[] = {140, 300, 1000};
    float ox = 426.667f, oy = 224;
    F(0xBA67B0) = ox; F(0xBA67B4) = oy; F(0xBA67AC) = 140;
    float wx = -1500, wy = -900, want = (ox + 140 * wx / 3000) * 3840 * g_correct;
    project(vhud, wx, wy, before);
    printf("      before %.1f %.1f, the map is at %.1f\n", before[0], before[1], want);
    check("without the add-on the icon is too far to the right", before[0] > want + 500);
    install(GetModuleHandleA(NULL));
    ((void (*)(void))GAME_PROCESS_CALL)();
    int placed = 1;
    for (int i = 0; i < 3; i++) {
        F(0xBA67AC) = zooms[i];
        float s = zooms[i] > 140 ? 0.2f : 1; /* stay inside the limit for icons at the edge */
        project(vhud, wx * s, wy * s, after);
        float x = (ox + zooms[i] * wx * s / 3000) * 3840 * g_correct, y = (oy - zooms[i] * wy * s / 3000) * 2160 / 448;
        printf("      zoom %.0f: icon %.1f %.1f, map %.1f %.1f\n", zooms[i], after[0], after[1], x, y);
        placed &= near_to(after[0], x) && near_to(after[1], y);
    }
    check("with it the icon is on its place at every zoom", placed);
    check("the function of the game runs on the pause map", g_native_runs >= 3);
    F(0xBA67AC) = 140; g_overview = 1;
    project(vhud, wx, wy, zoomed);
    check("the correction for the map zoomed out completely is applied", near_to(zoomed[0], (ox + 140 * wx / 3000 * 480 / 448) * 3840 * g_correct));
    g_overview = 0; g_native_runs = 0; *(unsigned char *)0xBA67A1 = 0;
    F(vhud + 0x54F98) = 160; F(vhud + 0x54F9C) = 120; F(vhud + 0x54FA0) = 130; F(vhud + 0x54FA4) = 90; /* place and size of the radar of V HUD */
    float in[2] = {0.5f, 0.25f}, in2[2] = {0.5f, 0.25f}, radar[2], direct[2];
    ((void (*)(float *, float *))RADAR_TO_SCREEN)(radar, in);
    ((void (*)(float *, float *))(void *)(vhud + VHUD_RADAR_TO_SCREEN))(direct, in2);
    check("the radar still uses the function of V HUD", !g_native_runs && !memcmp(radar, direct, sizeof radar));
    unsigned char copy = vhud[0x2A1E];
    fix_map();
    check("a second run or an unknown version changes nothing", vhud[0x2A1E] == copy && g_vhud_radar_to_screen == vhud + VHUD_RADAR_TO_SCREEN);
    printf("%d failures\n", g_failures);
    return g_failures != 0;
}
