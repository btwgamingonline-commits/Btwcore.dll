/* Exercise the actual native adapter with a fake exact host and mocked OS/UI.
 * Build from the module source directory without Windows:
 * gcc -I. -O2 -fshort-wchar -Wno-attributes
 * -Wno-builtin-declaration-mismatch tests/test_drop_native.c -o test_drop_native */
#include "win_min.h"
int printf(const char *, ...);
void exit(int);
#include "../drop_native.h"

#define CHECK(condition) do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); exit(1); } } while (0)
typedef struct { const unsigned char *base; size_t count; } Region;
static Region regions[24]; static unsigned regionCount;
static unsigned char executable[0xa00000], page[4096], hud[0x300], drag[0x60], reference[0xe0];
static unsigned char player[OBL_DROP_SUPPRESS_INVENTORY + 1u], items[0x50 * 3];
static unsigned threadId = 7, currentMarker, coreReady = 1;
static ULONGLONG clockTime = 10000;
static int sendSuccess = 1, sends, finishes, badDeletes, hudCalls, setCalls, frameCalls;
static int equipCalls, inventoryEchoes, reenterEquip;
static int allocations, frees, unwindAdds, unwindDeletes, protectedCalls, failProtectAt;
static int globalReads, seqGlobal, nonceGlobal, countGlobal, doneGlobal, globalsAvailable = 1;
static char sent[16][513];
static int sawOriginalBeforeObserve;

static void allow(const void *base, size_t size)
{
    /* Static fixture strings are reused by repeated production GUI cycles.
     * Register each readable region once; this is the VirtualQuery double. */
    for (unsigned i = 0; i < regionCount; ++i)
        if (regions[i].base == base && regions[i].count >= size) return;
    CHECK(regionCount < sizeof(regions) / sizeof(regions[0]));
    regions[regionCount++] = (Region){base,size};
}
SIZE_T VirtualQuery(LPCVOID ptr, MEMORY_BASIC_INFORMATION *out, SIZE_T size)
{
    (void)size;
    uintptr_t address = (uintptr_t)ptr;
    for (unsigned i = 0; i < regionCount; ++i) {
        uintptr_t base = (uintptr_t)regions[i].base;
        if (address >= base && address - base < regions[i].count) {
            memset(out, 0, sizeof(*out)); out->BaseAddress = (void *)base;
            out->RegionSize = regions[i].count; out->State = MEM_COMMIT; out->Protect = PAGE_READWRITE;
            return sizeof(*out);
        }
    }
    return 0;
}
BOOL VirtualProtect(LPVOID ptr, SIZE_T size, DWORD protection, DWORD *old)
{
    (void)ptr; (void)size; (void)protection;
    ++protectedCalls; *old = PAGE_EXECUTE_READ;
    return protectedCalls != failProtectAt;
}
LPVOID VirtualAlloc(LPVOID hint, SIZE_T size, DWORD flags, DWORD protection)
{
    (void)hint; (void)flags; CHECK(size == sizeof(page)); CHECK(protection == PAGE_READWRITE);
    ++allocations; memset(page, 0, sizeof(page)); return page;
}
BOOL VirtualFree(LPVOID ptr, SIZE_T size, DWORD flags)
{
    CHECK(ptr == page && !size && flags == MEM_RELEASE); ++frees; return 1;
}
HANDLE GetCurrentProcess(void) { return (void *)1; }
BOOL FlushInstructionCache(HANDLE process, LPCVOID ptr, SIZE_T size)
{ (void)process; (void)ptr; (void)size; return 1; }
DWORD GetCurrentThreadId(void) { return threadId; }
ULONGLONG GetTickCount64(void) { return clockTime; }
static unsigned char WINAPI mock_add(OblDropRuntimeFunction *functions, DWORD count, ULONG_PTR base)
{
    CHECK(count == gOblDropHookCount * 2u && base == (ULONG_PTR)page); ++unwindAdds;
    for (unsigned i = 0; i < count; ++i) {
        CHECK(functions[i].BeginAddress < functions[i].EndAddress);
        if (i) CHECK(functions[i - 1].EndAddress <= functions[i].BeginAddress);
        CHECK(page[functions[i].UnwindInfoAddress] == 1);
    }
    return 1;
}
static unsigned char WINAPI mock_delete(OblDropRuntimeFunction *functions)
{ CHECK(functions == gOblDropUnwind); ++unwindDeletes; return 1; }
HMODULE GetModuleHandleW(const wchar_t *name) { (void)name; return (void *)1; }
FARPROC GetProcAddress(HMODULE module, const char *name)
{
    (void)module;
    if (!strcmp(name, "RtlAddFunctionTable")) return (FARPROC)mock_add;
    if (!strcmp(name, "RtlDeleteFunctionTable")) return (FARPROC)mock_delete;
    return 0;
}
static int send_command(const char *command)
{
    CHECK(strlen(command) <= 512u);
    if (!sendSuccess) return 0;
    CHECK(sends < 16); memcpy(sent[sends++], command, strlen(command) + 1u); return 1;
}
static unsigned marker(void) { return currentMarker; }
static int ready(void) { return coreReady; }
static void log_message(const char *text) { (void)text; }
static void finish_drag(void *object, unsigned char deleteItems)
{
    CHECK(object == drag); ++finishes; if (deleteItems) ++badDeletes;
    *(unsigned char *)object = 0;
}
static void original_hud(void *self, void *sender) { (void)sender; CHECK(self == hud); ++hudCalls; }
static void original_set(void *self) { CHECK(self == player); ++setCalls; sawOriginalBeforeObserve = 1; }
static void original_equip(void *self)
{
    CHECK(self == player);
    ++equipCalls;
    if (!player[OBL_DROP_SUPPRESS_INVENTORY]) inventoryEchoes += 2;
    if (reenterEquip) {
        reenterEquip = 0;
        obl_drop_equip_hook(self);
        CHECK(player[OBL_DROP_SUPPRESS_INVENTORY] == 1);
    }
}
static void original_frame(void *self) { CHECK(self == drag); ++frameCalls; }
static int global(const char *name, int *out)
{
    ++globalReads;
    if (!globalsAvailable) return 0;
    if (!strcmp(name, "btw_ob_dropseq")) *out = seqGlobal;
    else if (!strcmp(name, "btw_ob_dropnonce")) *out = nonceGlobal;
    else if (!strcmp(name, "btw_ob_dropcount")) *out = countGlobal;
    else if (!strcmp(name, "btw_ob_dropdone")) *out = doneGlobal;
    else { CHECK(0); return 0; }
    return 1;
}
static void string(OblDropString *out, const char *text)
{
    size_t size = strlen(text); memset(out, 0, sizeof(*out)); out->size = size;
    if (size < 16u) { memcpy(out->data.small, text, size + 1u); out->capacity = 15u; }
    else { out->data.heap = (char *)text; out->capacity = size; allow(text, size + 1u); }
}
static void native_item(unsigned char *item, const char *id, int count, int charge, unsigned bits, const char *soul)
{
    memset(item, 0, 0x50u); string((OblDropString *)item, id);
    *(int *)(item + 0x20) = count; *(int *)(item + 0x24) = charge;
    memcpy(item + 0x28, &bits, 4u); string((OblDropString *)(item + 0x30), soul);
}
static void fixture(void)
{
    memset(hud, 0, sizeof(hud)); memset(drag, 0, sizeof(drag)); memset(reference, 0, sizeof(reference));
    memset(player, 0, sizeof(player)); memset(items, 0, sizeof(items));
    *(void **)(hud + 0x280) = drag; *(void **)(drag + 0x40) = reference;
    string((OblDropString *)(reference + 0x28), "potion_test");
    string((OblDropString *)(reference + 0x90), "");
    *(int *)(reference + 0xd4) = -1; *(unsigned *)(reference + 0xdc) = 0xbf800000u;
    *(int *)(drag + 0x58) = 2000000000;
    *(void **)(player + 0x108) = items; *(void **)(player + 0x110) = items + 0x50;
    native_item(items, "POTION_TEST", 2, -1, 0xbf800000u, "");
    seqGlobal = nonceGlobal = doneGlobal = 0; countGlobal = -1; globalsAvailable = 1;
    sends = finishes = hudCalls = setCalls = frameCalls = globalReads = badDeletes = 0;
    equipCalls = inventoryEchoes = reenterEquip = 0;
    sawOriginalBeforeObserve = 0; sendSuccess = 1; currentMarker = 0; coreReady = 1;
    obl_drop_clear_pending();
    gOblDropHudOriginal = original_hud; gOblDropSetOriginal = original_set;
    gOblDropEquipOriginal = original_equip;
    gOblDropFrameOriginal = original_frame; gOblDropFinish = finish_drag; gOblDropGlobal = global;
}
static void click_drop(void) { *drag = 1; obl_drop_hud_hook(hud, 0); }
static void complete(void)
{
    doneGlobal = (int)gOblDropPending.seq; clockTime += 250;
    obl_drop_tick(); CHECK(!gOblDropPending.seq);
}
static void host_fixture(void)
{
    static const unsigned char hudSig[] = {0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x68,0x18,0x48,0x89,0x70,0x20};
    static const unsigned char setSig[] = {0x40,0x53,0x56,0x57,0x41,0x54};
    static const unsigned char frameSig[] = {0x40,0x53,0x48,0x83,0xec,0x20,0x80,0x39,0,0x48,0x8b,0xd9};
    static const unsigned char cellSig[] = {0x48,0x8b,0x01,0x48,0x83,0xc0,0x10,0xc3};
    static const unsigned char idSig[] = {0x48,0x8d,0x41,0x18,0xc3};
    static const unsigned char chargeSig[] = {0x8b,0x81,0xc4,0,0,0,0xc3};
    static const unsigned char enchantSig[] = {0xf3,0x0f,0x10,0x81,0xcc,0,0,0,0xc3};
    static const unsigned char soulSig[] = {0x48,0x8d,0x91,0x80,0,0,0};
    static const unsigned char finishSig[] = {0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0xc6,1,0};
    static const unsigned char equipSig[] = {0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x57,0x41,0x54,0x41,0x55};
    static const unsigned char suppressSig[] = {0xc6,0x83,0xca,0x17,0,0,1};
    static const unsigned char unsuppressSig[] = {0x40,0x88,0xb3,0xca,0x17,0,0};
    memset(executable, 0xcc, sizeof(executable));
    memcpy(executable + 0x1418e0, hudSig, sizeof(hudSig)); memcpy(executable + 0x3cfb90, setSig, sizeof(setSig));
    memcpy(executable + 0x1b83d0, frameSig, sizeof(frameSig)); memcpy(executable + 0x28f4b0, cellSig, sizeof(cellSig));
    memcpy(executable + 0x300bf0, idSig, sizeof(idSig)); memcpy(executable + 0x300a70, chargeSig, sizeof(chargeSig));
    memcpy(executable + 0x300ae0, enchantSig, sizeof(enchantSig)); memcpy(executable + 0x300c09, soulSig, sizeof(soulSig));
    memcpy(executable + 0x1b8330, finishSig, sizeof(finishSig));
    memcpy(executable + 0x3d5c10, equipSig, sizeof(equipSig));
    memcpy(executable + 0x428d96, suppressSig, sizeof(suppressSig));
    memcpy(executable + 0x428dba, unsuppressSig, sizeof(unsuppressSig));
}
int main(void)
{
    allow(executable, sizeof(executable)); allow(page, sizeof(page)); allow(hud, sizeof(hud)); allow(drag, sizeof(drag));
    allow(reference, sizeof(reference)); allow(player, sizeof(player)); allow(items, sizeof(items));
    host_fixture(); executable[0x1418e0] = 0xe9;
    CHECK(!obl_drop_prepare(executable, send_command, marker, ready, log_message)); CHECK(!allocations);
    host_fixture();
    CHECK(obl_drop_prepare(executable, send_command, marker, ready, log_message)); CHECK(unwindAdds == 1);
    CHECK(obl_drop_activate()); CHECK(gOblDropStatus & OBL_DROP_STATUS_ACTIVE);
    CHECK(gOblDropHookCount == OBL_DROP_HOOK_COUNT);
    for (unsigned i = 0; i < gOblDropHookCount; ++i) {
        OblDropHook *hook = gOblDropHooks + i;
        CHECK(executable[hook->rva] == 0xe9);
        CHECK(!memcmp(hook->trampoline, hook->original, hook->stolen));
        CHECK(hook->trampoline[hook->stolen] == 0xff && hook->trampoline[hook->stolen + 1] == 0x25);
    }
    fixture(); obl_drop_hud_hook(hud, 0); CHECK(hudCalls == 1 && !sends && !finishes);
    obl_drop_equip_hook(player);
    CHECK(equipCalls == 1 && inventoryEchoes == 2);
    int readsBefore = globalReads;
    for (int i = 0; i < 100000; ++i) obl_drop_frame_hook(drag);
    CHECK(frameCalls == 100000 && globalReads == readsBefore && allocations == 1);

    click_drop(); CHECK(sends == 1 && finishes == 1 && hudCalls == 1 && !badDeletes && !*drag);
    CHECK(strstr(sent[0], " 2000000000 -1 bf800000 cG90aW9uX3Rlc3Q -") != 0);
    CHECK(*(int *)(drag + 0x58) == 2000000000 && gOblDropPending.seq);
    seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 44; countGlobal = 2;
    clockTime += 1000; obl_drop_tick(); CHECK(sends == 1); /* Globals alone never acknowledge. */
    obl_drop_set_hook(player); CHECK(sawOriginalBeforeObserve && setCalls == 1 && sends == 2);
    reenterEquip = 1;
    obl_drop_equip_hook(player);
    CHECK(equipCalls == 3 && inventoryEchoes == 2 && !player[OBL_DROP_SUPPRESS_INVENTORY]);
    player[OBL_DROP_SUPPRESS_INVENTORY] = 1;
    obl_drop_equip_hook(player);
    CHECK(equipCalls == 4 && inventoryEchoes == 2 && player[OBL_DROP_SUPPRESS_INVENTORY] == 1);
    player[OBL_DROP_SUPPRESS_INVENTORY] = 0;
    CHECK(strstr(sent[1], "/btwodropready ") == sent[1] && strstr(sent[1], " 44") != 0);
    CHECK(gOblDropPending.observedCount == 2 && gOblDropPending.ackSent);
    click_drop(); CHECK(sends == 2 && finishes == 2 && !*drag); /* No duplicate intent while pending. */
    complete(); CHECK(!badDeletes);
    obl_drop_equip_hook(player);
    CHECK(equipCalls == 5 && inventoryEchoes == 4 && !player[OBL_DROP_SUPPRESS_INVENTORY]);

    fixture(); click_drop(); CHECK(sends == 1);
    obl_drop_set_hook(player); CHECK(gOblDropPending.observed && sends == 1);
    seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 9; countGlobal = 999;
    clockTime += 250; obl_drop_tick(); CHECK(sends == 1); /* Reordered wrong snapshot. */
    countGlobal = 2; clockTime += 250; obl_drop_tick(); CHECK(sends == 2);
    complete();

    fixture(); click_drop(); seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 5; countGlobal = 5;
    *(void **)(player + 0x110) = items + 0xf0;
    native_item(items, "potion_test", 111, 7, 0xbf800000u, "");
    native_item(items + 0x50, "potion_test", 2, -1, 0xbf800000u, "");
    native_item(items + 0xa0, "potion_test", 3, -1, 0xbf800000u, "");
    obl_drop_set_hook(player); CHECK(sends == 2 && gOblDropPending.observedCount == 5); complete();

    fixture(); click_drop(); seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 5; countGlobal = 2;
    *(int *)(player + 0x120) = 2; obl_drop_set_hook(player); CHECK(!gOblDropPending.observed && sends == 1);
    *(int *)(player + 0x120) = 0;
    *(int *)(items + 0x20) = -1; obl_drop_set_hook(player); CHECK(!gOblDropPending.observed && sends == 1);
    *(void **)(player + 0x110) = items + 0xa0;
    native_item(items, "potion_test", 2147483647, -1, 0xbf800000u, "");
    native_item(items + 0x50, "potion_test", 1, -1, 0xbf800000u, "");
    obl_drop_set_hook(player); CHECK(!gOblDropPending.observed && sends == 1); complete();

    fixture(); sendSuccess = 0; click_drop(); CHECK(!sends && finishes==1 && !*drag && gOblDropPending.seq && !hudCalls);
    sendSuccess=1; clockTime+=2000; obl_drop_tick(); CHECK(gOblDropPending.requestSent && sends==1);
    complete();
    fixture(); coreReady = 0; click_drop(); CHECK(!sends && finishes==1 && !*drag && !hudCalls && gOblDropPending.seq);
    fixture(); *(int *)(drag + 0x2c) = 2;
    click_drop(); CHECK(!sends && !finishes && *drag && !hudCalls); /* Conjured/bound item. */
    fixture(); ((OblDropString *)(reference + 0x28))->size = 129;
    click_drop(); CHECK(!sends && !finishes && *drag && !hudCalls);
    fixture(); *(int *)(drag + 0x58) = -2147483647 - 1;
    click_drop(); CHECK(strstr(sent[0], " -1 -1 bf800000 ") != 0); complete();

    fixture(); click_drop(); unsigned priorSeq = gOblDropPending.seq;
    currentMarker = 123; clockTime += 250; obl_drop_tick(); CHECK(gOblDropPending.seq == priorSeq && sends == 1);
    clockTime += 4750; obl_drop_tick(); CHECK(gOblDropPending.seq == priorSeq && sends == 2);
    CHECK(strstr(sent[1], "/btwodropstatus ") == sent[1]);
    complete(); click_drop(); CHECK(gOblDropPending.seq > priorSeq); complete();
    fixture(); click_drop(); seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 3; countGlobal = 2;
    sendSuccess = 0; obl_drop_set_hook(player); CHECK(sends == 1 && !gOblDropPending.ackSent);
    sendSuccess = 1; clockTime += 250; obl_drop_tick(); CHECK(sends == 1);
    clockTime += 750; obl_drop_tick(); CHECK(sends == 2 && gOblDropPending.ackSent); complete();

    fixture(); click_drop(); countGlobal = 0; seqGlobal = (int)gOblDropPending.seq; nonceGlobal = 2;
    *(void **)(player + 0x110) = items; obl_drop_set_hook(player);
    CHECK(sends == 2 && gOblDropPending.observedCount == 0); complete();
    CHECK(!badDeletes);

    fixture(); click_drop(); unsigned reconnectSeq = gOblDropPending.seq;
    globalsAvailable = 0; clockTime += 60000; obl_drop_tick();
    CHECK(gOblDropPending.seq == reconnectSeq && sends == 2);
    CHECK(strstr(sent[1], "/btwodropstatus ") == sent[1]); /* No timeout and no second drop intent. */
    globalsAvailable = 1; doneGlobal = (int)reconnectSeq; clockTime += 250; obl_drop_tick();
    CHECK(!gOblDropPending.seq && sends == 2); /* Reconnected marker-0 server has no old pending. */
    fixture(); click_drop(); sendSuccess = 0; clockTime += 5000; obl_drop_tick(); CHECK(sends == 1);
    sendSuccess = 1; clockTime += 250; obl_drop_tick(); CHECK(sends == 1);
    clockTime += 4750; obl_drop_tick(); CHECK(sends == 2 && strstr(sent[1], "/btwodropstatus ") == sent[1]);
    complete();

    OblDropSelection longItem; memset(&longItem, 0, sizeof(longItem));
    memset(longItem.refId, 'R', 128); memset(longItem.soul, 'S', 128);
    longItem.requested = 2147483647; longItem.charge = -2147483647 - 1; longItem.enchantmentBits = 0xbf800000u;
    char command[513]; CHECK(obl_drop_command(&longItem, 2147483647u, 2147483647u, command));
    CHECK(strlen(command) < 512u); CHECK(obl_drop_float_key(0x80000000u) == 0);
    const char *plain[] = {"f","fo","foo","foob","fooba","foobar"};
    const char *encoded[] = {"Zg","Zm8","Zm9v","Zm9vYg","Zm9vYmE","Zm9vYmFy"};
    for (unsigned i = 0; i < 6u; ++i) {
        size_t used = 0; command[0] = 0; CHECK(obl_drop_append_base64(command, &used, plain[i]));
        CHECK(!strcmp(command, encoded[i]));
    }

    fixture(); gOblDropNextSeq = 2147483647u;
    click_drop(); CHECK(!sends && !finishes && *drag && !gOblDropPending.seq && !hudCalls);

    threadId = 99; CHECK(!obl_drop_shutdown() && !frees); threadId = 7;
    unsigned char saved = executable[0x1418e0]; executable[0x1418e0] = 0xcc;
    CHECK(!obl_drop_shutdown() && !frees && (obl_drop_status() & OBL_DROP_STATUS_CONFLICT));
    CHECK(!obl_drop_activate());
    executable[0x1418e0] = saved;
    CHECK(obl_drop_shutdown() && frees == 1 && unwindDeletes == 1);
    CHECK(!gOblDropStatus && !gOblDropPage);
    gOblDropHost = executable;
    CHECK(obl_drop_validate_host());
    failProtectAt = protectedCalls + 3;
    CHECK(obl_drop_prepare(executable, send_command, marker, ready, log_message));
    CHECK(!obl_drop_activate()); /* First target patched; restore-protection failure must roll back. */
    CHECK(obl_drop_validate_host()); CHECK(obl_drop_shutdown());
    CHECK(frees == 2 && unwindDeletes == 2);
    failProtectAt = protectedCalls + 1;
    CHECK(!obl_drop_prepare(executable, send_command, marker, ready, log_message));
    CHECK(frees == 3 && !gOblDropPage && !gOblDropStatus);
    executable[0x428d96] = 0xcc;
    CHECK(obl_drop_prepare(executable, send_command, marker, ready, log_message));
    CHECK(gOblDropHookCount == OBL_DROP_REQUIRED_HOOKS && obl_drop_activate());
    CHECK(executable[0x3d5c10] == 0x48 && obl_drop_shutdown());
    printf("PASS: drop GUI protocol, equipment without inventory echoes, idle equipment, unwind and rollback.\n");
    return 0;
}
