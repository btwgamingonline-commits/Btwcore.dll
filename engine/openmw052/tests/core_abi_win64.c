#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include <nameguard/nameguard_host154.h>
#include <oblivion/oblivion_host152.h>
#include <skills/btwcore142.h>

static int scriptGlobal(const char *key, int *value)
{
    *value = 0;
    if (!strcmp(key, "btw_sk_protocol"))
        *value = 6;
    else if (!strcmp(key, "btw_sk_ui"))
        *value = 11;
    else if (!strcmp(key, "btw_sk_current"))
        *value = 7;
    else if (!strcmp(key, "btw_sk_points"))
        *value = 4;
    return 1;
}

static int acceptCommand(const char *command)
{
    return !strcmp(command, "/btwskills sync 42 0 0");
}

static int disconnected(void) { return 0; }
static void inventoryView(int enabled, int count, int max, int selected)
{
    (void)enabled;
    (void)count;
    (void)max;
    (void)selected;
}
static void closeView(void) {}

int wmain(int argc, wchar_t **argv)
{
    if (argc != 2)
        return 2;
    HMODULE library = LoadLibraryExW(argv[1], NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library)
    {
        fprintf(stderr, "Could not load the supplied BTWCore.dll (Windows error %lu)\n", GetLastError());
        return 3;
    }
    void (*dispatch)(int, void *) = (void (*)(int, void *))GetProcAddress(library, "BTWSkills_Load");
    if (!dispatch)
        return 4;

    BtwNameGuardHost154 names = { .size = sizeof(names), .abi = BTW_NAMEGUARD154_ABI };
    dispatch(BTW_NAMEGUARD154_ATTACH, &names);

    BtwOblivionHost152 oblivion = { .size = sizeof(oblivion), .abi = BTW_OBLIVION152_ABI,
        .global = scriptGlobal, .send = acceptCommand, .connected = disconnected, .inventoryOpen = disconnected,
        .view = inventoryView, .closeView = closeView, .viewReady = disconnected };
    dispatch(BTW_OBLIVION152_ATTACH, &oblivion);

    Btw142Bridge forge = { .size = sizeof(forge), .abi = BTW142_ABI, .global = scriptGlobal,
        .send = acceptCommand };
    dispatch(BTW142_ATTACH, &forge);

    Btw142State state = {0};
    Btw142Node node = {0};
    const int valid = names.check && names.shutdown && oblivion.tick && oblivion.shutdown && forge.snapshot
        && forge.node && forge.request && forge.snapshot(&state) && state.current == 7 && state.points == 4
        && forge.node(7, 1, &node) && node.name && node.maxRank > 0 && forge.request(BTW142_SYNC, 42, 0, 0);

    if (oblivion.shutdown)
        oblivion.shutdown();
    if (names.shutdown)
        names.shutdown();
    if (!valid)
    {
        fprintf(stderr, "BTWCore.dll did not provide the expected NameGuard, Oblivion and Spellforge contracts\n");
        return 5;
    }
    puts("BTWCore.dll provided NameGuard, Oblivion, the skill snapshot and the original skill command ABI.");
    return 0;
}
