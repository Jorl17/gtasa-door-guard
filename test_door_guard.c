/* Tests door_guard.c with the door of the trailer in Angel Pine, as it was in the memory of the game when CJ was stuck, and with the
 * real DynamicLocomotion.asi, loaded without running it: test_door_guard <DynamicLocomotion.asi> */
#include <stdint.h>
#include <stdio.h>
#include <windows.h>
static uint8_t ped[0x800], matrix[0x40], *player = ped, cutscene;
static int area, door_state, door_count, hidden = -1, colours, scenes, teleports;
static uint32_t time_ms;
static struct Door *stack[20];
#define DOOR_TEST
#define PLAYER player
#define AREA area
#define DOOR_STATE door_state
#define DOOR_COUNT door_count
#define DOORS stack
#define IN_CUTSCENE cutscene
#define GAME_TIME time_ms
#define HIDE_OTHER_AREAS(a) (hidden = (a))
#define STOP_ROOM_COLOURS() (colours++)
#define LOAD_SCENE(p) ((void)(p), scenes++)
#define LOAD_MODELS() ((void)0)
#define TELEPORT(p, v) (*(Vec *)(matrix + 0x30) = (v), teleports++)
#include "door_guard.c"

static int failed;
static void test(int ok, const char *what) { printf("%s  %s\n", ok ? "ok    " : "FAILED", what); failed += !ok; }
static Door out = {.name = "E_CAMPI", .place = {-2043.99f, -2524.37f, 31.07f}, .area = 0}, in = {.name = "E_CAMPI", .place = {0.36f, -3.17f, 999.43f}, .area = 2};
#define AT (*(Vec *)(matrix + 0x30))
static Vec wall = {-2045, -2525, 30.9f};
static volatile int *climb; static int fake_climb;
/* One frame of the game: the door finishes when its state is 3, and then a climb sets the position. */
static void frame(int climbs) {
    before_frame();
    if (door_state) {
        if (door_state++ == 3) { door_state = 0; area = 2; PED_AREA(ped) = 2; stack[0] = &out; door_count = 1; PED_DOOR(ped) = &out; AT = in.place; }
    }
    if (climbs && (climb ? *climb : 1)) AT = wall;
    after_frame();
    time_ms += 20;
}
static void outdoors(void) {
    area = 0; door_count = 0; PED_DOOR(ped) = NULL; door_state = 0; AT = wall; teleports = scenes = 0; hidden = -1; PED_AREA(ped) = 0;
    g_moved = g_moving = g_wrong_frames = g_returns = 0; g_room = NULL; *(float *)(ped + 0x4C) = 0; time_ms += 60000;
}
static int in_room(void) { return area == 2 && distance(AT, in.place) < 5; }
static int is_outside(void) { return area == 0 && PED_AREA(ped) == 0 && door_count == 0 && !PED_DOOR(ped) && hidden == 0; }

int main(int argc, char **argv) {
    strcpy(g_log, "test_door_guard.log");
    PED_MATRIX(ped) = matrix; out.other = &in; in.other = &out;
    uint8_t *module = argc > 1 ? (uint8_t *)LoadLibraryExA(argv[1], NULL, DONT_RESOLVE_DLL_REFERENCES) : NULL;
    find_climb(module);
    test(module && g_climb == (volatile int *)(module + CLIMB_STATE), "the real Dynamic Locomotion");

    g_climb = NULL; outdoors(); door_state = 1;
    for (int i = 0; i < 3; i++) { door_state = i + 1; if (i < 2) continue; before_frame(); door_state = 0; area = 2; stack[0] = &out; door_count = 1; AT = in.place; AT = wall; }
    test(area == 2 && distance(AT, wall) < 1, "without us: outdoors, but in area 2, as in the stuck game");

    outdoors(); climb = g_climb = &fake_climb; fake_climb = 6; door_state = 1;
    for (int i = 0; i < 100; i++) frame(1);
    test(in_room() && teleports == 0, "a door during a climb: the climb ends and he is in the room");

    outdoors(); climb = NULL; g_climb = NULL; door_state = 1;
    for (int i = 0; i < 4; i++) frame(i == 2);
    for (int i = 0; i < 100; i++) frame(0);
    test(in_room() && teleports == 1, "another mod moves him once: he is put back in the room at once");

    outdoors(); door_state = 1;
    for (int i = 0; i < 400; i++) frame(1);
    test(is_outside(), "a mod that keeps moving him: the outdoors are shown");

    outdoors(); area = 2; PED_AREA(ped) = 2; stack[0] = &out; door_count = 1; PED_DOOR(ped) = &out; AT = (Vec){-2042.03f, -2534.35f, 30.61f};
    for (int i = 0; i < 40; i++) frame(0);
    test(is_outside() && teleports == 0 && distance(AT, (Vec){-2042.03f, -2534.35f, 30.61f}) < 0.1f, "the stuck save of slot 8: the outdoors are shown, and he stays there");

    outdoors(); area = 2; stack[0] = &out; door_count = 1; AT = (Vec){0.4f, -3, 930}; *(float *)(ped + 0x4C) = -0.8f;
    frame(0);
    test(in_room() && scenes == 1, "falling out of the room: it is loaded and he is back");
    for (int i = 0; i < 10 && area; i++) { AT = (Vec){0.4f, -3, 930}; frame(0); }
    test(is_outside() && distance(AT, out.place) < 0.1f && scenes == 4, "a room that has no floor: outside after three times");

    outdoors(); area = 2; stack[0] = &out; door_count = 1; AT = (Vec){2.5f, 5, 999.4f};
    for (int i = 0; i < 500; i++) frame(0);
    test(area == 2 && teleports == 0, "walking in the room changes nothing");
    outdoors(); area = 2; stack[0] = &out; door_count = 1; cutscene = 1;
    for (int i = 0; i < 500; i++) frame(0);
    test(area == 2 && teleports == 0, "a cutscene changes nothing"); cutscene = 0;
    outdoors(); area = 5;
    for (int i = 0; i < 500; i++) frame(0);
    test(area == 5 && teleports == 0, "a room that a script opened without a door changes nothing");
    outdoors(); area = 2; stack[0] = &out; door_count = 1; frame(0); area = 0; for (int i = 0; i < 50; i++) frame(0);
    test(teleports == 0 && hidden == -1, "a script that moves him and changes the area a frame later changes nothing");
    printf("%d failed\n", failed);
    return failed;
}
