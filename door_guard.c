/* AppRecipes.DoorGuard.asi 1.0.0: CJ is never outdoors while the game thinks he is in a room, in GTA San Andreas 1.0 US.
 *
 * A door that leads into another area sets the number of the visible area and then moves CJ into the room. When something moves
 * him out again, the game still shows only that area, so he stands in an empty world that he cannot leave.
 *
 * Dynamic Locomotion does this. While he climbs or vaults, it sets his position in every frame, from the wall where he started,
 * and it does not notice that a door moved him. We end the climb when a door starts to move him.
 *
 * For every other cause, we compare his position with both sides of the door that he used, after each frame:
 * - Outdoors just after the door moved him: we put him in the room.
 * - Outdoors later, also after loading a save: we show the outdoors again, with the steps of the game after CJ dies.
 * - Falling out of the room: we load the room and put him back at its door. After three times we put him outside.
 *
 * AppRecipes.DoorGuard.log, next to the .asi, contains each time that we did something. */

#include <windows.h>
#include "plugin_log.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef DOOR_TEST
#define GAME_PROCESS_CALL 0x53E981u                    /* in Idle: call CGame::Process */
#define PLAYER (*(uint8_t *const volatile *)0xB7CD98u)
#define AREA (*(volatile int *)0xB72914u)              /* CGame::currArea, 0 outdoors */
#define DOOR_STATE (*(const volatile int *)0x96A7CCu)  /* not 0 while a door moves CJ */
#define DOOR_COUNT (*(volatile int *)0x96A7C4u)        /* CEntryExitManager::ms_entryExitStackPosn */
#define DOORS ((Door *const volatile *)0x96A720u)      /* CEntryExitManager::ms_entryExitStack */
#define IN_CUTSCENE (*(const volatile uint8_t *)0xB5F851u)
#define GAME_TIME (*(const volatile uint32_t *)0xB7CB84u)
#define HIDE_OTHER_AREAS(area) ((void(__cdecl *)(int))0x4094B0u)(area)       /* CStreaming::RemoveBuildingsNotInArea */
#define STOP_ROOM_COLOURS() ((void(__cdecl *)(int))0x55FF20u)(0)              /* as a door that leads outdoors does */
#define LOAD_SCENE(point) ((void(__cdecl *)(const Vec *))0x40EB70u)(point)
#define LOAD_MODELS() ((void(__cdecl *)(int))0x40EA10u)(0)
#define TELEPORT(ped, p) (*(void(__thiscall **)(void *, Vec, int))(*(uint8_t **)(ped) + 0x38))(ped, p, 0)
#endif

#define PED_MATRIX(ped) (*(uint8_t **)((ped) + 0x14))
#define PED_AREA(ped) (*((ped) + 0x2F))
#define PED_SPEED_UP(ped) (*(const float *)((ped) + 0x4C))
#define PED_FLAGS(ped) (*(const uint32_t *)((ped) + 0x46C))
#define PED_IN_VEHICLE 0x100
#define PED_DOOR(ped) (*(struct Door **)((ped) + 0x78C))

typedef struct { float x, y, z; } Vec;
typedef struct Door {
    char name[8];
    float rectangle[6];
    Vec place;            /* 0x20: where someone comes out on this side */
    float heading;
    uint16_t flags;
    uint8_t area, rest[5];
    struct Door *other;   /* 0x38: the other side */
} Door;
_Static_assert(offsetof(Door, place) == 0x20 && offsetof(Door, area) == 0x32 && offsetof(Door, other) == 0x38, "CEntryExit");

#define FAR_FROM_ROOM 300.0f  /* metres */
#define NEAR_DOOR 1500.0f     /* he can have walked for a while */
#define FALLEN 60.0f
#define JUST_NOW 3000u        /* ms after a door moved him */
#define FRAMES_TO_WAIT 30     /* a script can move him first and change the area a little later */
#define MOST_RETURNS 3

/* Dynamic Locomotion */
#define MOVEMENT "DynamicLocomotion.asi"
#define MOVEMENT_BUILD 0x6B126B4Fu
#define CLIMB_STATE 0x634DCu  /* int, 0 when he does not jump, climb or land */

typedef void(__cdecl *Function)(void);
static Function g_process;
static volatile int *g_climb;
static uint32_t g_moved_at;
static int g_moving, g_moved, g_wrong_frames, g_returns;
static const Door *g_room;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static float distance(Vec a, Vec b) { return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

/* The two sides of the door through which he came into this area. Return 0 when they are not known. */
static int sides(uint8_t *ped, const Door **outside, const Door **inside) {
    int count = DOOR_COUNT;
    const Door *door = count > 0 && count <= 20 ? DOORS[count - 1] : PED_DOOR(ped);
    if (!door || !door->other) return 0;
    *outside = door->area ? door->other : door;
    *inside = door->area ? door : door->other;
    return !(*outside)->area && (*inside)->area == AREA;
}

static void show_outdoors(uint8_t *ped) {
    AREA = 0;
    PED_AREA(ped) = 0;
    PED_DOOR(ped) = NULL;
    DOOR_COUNT = 0;
    STOP_ROOM_COLOURS();
    HIDE_OTHER_AREAS(0);
}

static void check(void) {
    uint8_t *ped = PLAYER;
    const Door *outside, *inside;
    if (!ped || !PED_MATRIX(ped) || !AREA || DOOR_STATE || IN_CUTSCENE || (PED_FLAGS(ped) & PED_IN_VEHICLE) || !sides(ped, &outside, &inside)) {
        g_wrong_frames = 0;
        return;
    }
    if (inside != g_room) { g_room = inside; g_returns = 0; }
    Vec at = *(const Vec *)(PED_MATRIX(ped) + 0x30);
    if (at.z < inside->place.z - FALLEN && hypotf(at.x - inside->place.x, at.y - inside->place.y) < FAR_FROM_ROOM && PED_SPEED_UP(ped) < -0.1f &&
        distance(at, outside->place) > FAR_FROM_ROOM) {
        g_wrong_frames = 0;
        if (g_returns++ < MOST_RETURNS) {
            log_line("CJ fell out of the room of %.8s, at %.1f %.1f %.1f. Loading it and putting him back.", inside->name, at.x, at.y, at.z);
            LOAD_SCENE(&inside->place);
            LOAD_MODELS();
            TELEPORT(ped, inside->place);
        } else {
            log_line("The room of %.8s has no floor. Putting CJ outside.", inside->name);
            show_outdoors(ped);
            LOAD_SCENE(&outside->place);
            TELEPORT(ped, outside->place);
        }
        return;
    }
    if (distance(at, inside->place) < FAR_FROM_ROOM || distance(at, outside->place) > NEAR_DOOR) { g_wrong_frames = 0; return; }
    if (g_moved && GAME_TIME - g_moved_at < JUST_NOW && g_returns < MOST_RETURNS) {
        g_returns++;
        log_line("Something moved CJ out of the room of %.8s, to %.1f %.1f %.1f. Putting him in the room.", inside->name, at.x, at.y, at.z);
        TELEPORT(ped, inside->place);
        return;
    }
    if (++g_wrong_frames < FRAMES_TO_WAIT) return;
    g_wrong_frames = 0;
    log_line("CJ is outdoors at %.1f %.1f %.1f, but the game shows area %d of %.8s. Showing the outdoors.", at.x, at.y, at.z, AREA, inside->name);
    show_outdoors(ped);
}

static void before_frame(void) {
    int moving = DOOR_STATE != 0;
    if (moving && g_climb && *g_climb) {
        log_line("A door moves CJ while he climbs or jumps (state %d). Ending that first.", *g_climb);
        *g_climb = 0; /* as Dynamic Locomotion does when it has no clip */
    }
    if (moving) g_moving = 1;
}

static void after_frame(void) {
    if (g_moving && !DOOR_STATE) {
        g_moving = 0;
        g_moved = 1;
        g_moved_at = GAME_TIME;
        g_room = NULL;
    }
    check();
}

static void find_climb(uint8_t *module) {
    /* cmp dword [state], 0 in the update of the mod */
    static const uint8_t COMPARE[] = {0x83, 0x3D};
    if (!module) return;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(module + ((const IMAGE_DOS_HEADER *)module)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == MOVEMENT_BUILD && !memcmp(module + 0xB818, COMPARE, 2) &&
        *(uint32_t *)(module + 0xB81A) == (uint32_t)(uintptr_t)(module + CLIMB_STATE))
        g_climb = (volatile int *)(module + CLIMB_STATE);
    else
        log_line("Dynamic Locomotion is another build, so we do not end its climbs.");
}

#ifndef DOOR_TEST
static void process_hook(void) {
    static int started;
    if (!started) { started = 1; find_climb((uint8_t *)GetModuleHandleA(MOVEMENT)); }
    before_frame();
    g_process();
    after_frame();
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH), protection;
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        uint8_t *code = (uint8_t *)GAME_PROCESS_CALL;
        if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) {
            log_line("The call to CGame::Process is not where we expect it: off.");
            return TRUE;
        }
        int32_t *offset = (int32_t *)(code + 1);
        g_process = (Function)(uintptr_t)(code + 5 + *offset);
        *offset = (int32_t)((uint8_t *)(void *)process_hook - (code + 5));
        VirtualProtect(code, 5, protection, &protection);
        FlushInstructionCache(GetCurrentProcess(), code, 5);
        log_line("1.0.0 on.");
    }
    return TRUE;
}
#endif
