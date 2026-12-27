/* AppRecipes.MapIcons.asi 1.0.0: icons on the map and the radar for shops that Rockstar Games did not make, in GTA San Andreas 1.0 US.
 *
 * The icons are in the INI file next to this add-on, one per line:
 *     [Icons]
 *     Icon1=7, -2140.5, -2350.0, 30.6
 * The first number is the icon of the game (7 is the barber), and then the position. As with the other shops, the radar shows an icon
 * only when it is near.
 *
 * The game writes its icons to the save file. We hide ours during that, so a save stays the same as without this add-on. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GAME_PROCESS_CALL 0x53E981u /* in Idle: call CGame::Process */
#define SAVE_CALL 0x5D1520u         /* in CGenericGameStorage::DoWorkSave: call CRadar::Save */
#define TYPE_COORD 4
#define COLOUR_THREAT 5
#define SHOW_BLIP_ONLY 2
#define ICONS 175
#define IN_USE 2
#define MOST_ICONS 32

typedef void(__cdecl *Function)(void);
typedef uint8_t(__cdecl *Save)(void);
typedef struct { /* CRadar::tRadarTrace */
    uint32_t colour, entity;
    float x, y, z;
    uint16_t counter, pad;
    float sphere;
    uint16_t size, pad2;
    void *entry;
    uint8_t sprite, flags, more, pad3;
} Trace;
_Static_assert(sizeof(Trace) == 0x28, "the size of an icon in the game");

#ifndef ICON_TEST
#define TRACES ((Trace *)0xBA86F0u)
#define ADD_ICON ((int(__cdecl *)(int, float, float, float, int, int, const char *))0x583920u) /* CRadar::SetShortRangeCoordBlip */
#define SET_SPRITE ((void(__cdecl *)(int, int))0x583D70u)                                     /* CRadar::SetBlipSprite */
#endif

typedef struct { int sprite, place; float x, y, z; } Icon;
static Icon g_icons[MOST_ICONS];
static int g_count;
static char g_log[MAX_PATH];
static Save g_save;

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static void read_icons(const char *path) {
    char key[16], line[128];
    for (int i = 1; i <= MOST_ICONS; i++) {
        Icon icon = {.place = -1};
        snprintf(key, sizeof key, "Icon%d", i);
        if (!GetPrivateProfileStringA("Icons", key, "", line, sizeof line, path)) continue;
        if (sscanf(line, "%d , %f , %f , %f", &icon.sprite, &icon.x, &icon.y, &icon.z) == 4 && icon.sprite > 0 && icon.sprite < 64) g_icons[g_count++] = icon;
        else log_line("We cannot read %s=%s", key, line);
    }
}

/* Loading a save or starting a new game removes every icon, and the place in the list can then be used for another one. */
static Trace *our_trace(const Icon *icon) {
    if (icon->place < 0) return NULL;
    Trace *t = &TRACES[icon->place];
    return t->flags & IN_USE && t->sprite == icon->sprite && t->x == icon->x && t->y == icon->y ? t : NULL;
}

static void show_icons(void) {
    for (int i = 0; i < g_count; i++) {
        Icon *icon = &g_icons[i];
        if (our_trace(icon)) continue;
        int handle = ADD_ICON(TYPE_COORD, icon->x, icon->y, icon->z, COLOUR_THREAT, SHOW_BLIP_ONLY, "CODE");
        icon->place = handle == -1 || (handle & 0xFFFF) >= ICONS ? -1 : handle & 0xFFFF;
        if (icon->place >= 0) SET_SPRITE(handle, icon->sprite);
    }
}

static uint8_t __cdecl save_hook(void) {
    for (int i = 0; i < g_count; i++) {
        Trace *t = our_trace(&g_icons[i]);
        if (t) t->flags &= ~IN_USE;
        else g_icons[i].place = -1;
    }
    uint8_t result = g_save();
    for (int i = 0; i < g_count; i++)
        if (g_icons[i].place >= 0) TRACES[g_icons[i].place].flags |= IN_USE;
    return result;
}

#ifndef ICON_TEST
static Function g_process;

static void *replace_call(uint8_t *code, void *target) {
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

static void process_hook(void) {
    g_process();
    show_icons();
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        char ini[MAX_PATH];
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".ini");
        strcpy(ini, g_log);
        strcpy(dot, ".log");
        read_icons(ini);
        if (!g_count) return TRUE;
        /* Without the change to saving, our icons would be in the save, so we add none. */
        g_save = (Save)replace_call((uint8_t *)SAVE_CALL, (void *)save_hook);
        if (g_save) g_process = (Function)replace_call((uint8_t *)GAME_PROCESS_CALL, (void *)process_hook);
        log_line(g_process ? "1.0.0 on, icons: %d." : "This is not the game version that we expect: off, icons: %d.", g_count);
    }
    return TRUE;
}
#endif
