#include "../skills/win_min.h"

BOOL WINAPI VirtualFree(LPVOID, SIZE_T, DWORD);
DWORD WINAPI TlsAlloc(void);
BOOL WINAPI TlsFree(DWORD);
LPVOID WINAPI TlsGetValue(DWORD);
BOOL WINAPI TlsSetValue(DWORD, LPVOID);
#ifndef BTW_CORE_PRIVATE
BOOL WINAPI GetModuleHandleExW(DWORD, const wchar_t *, HMODULE *);
__declspec(dllimport) void BTWSkills_Load(int, void *);
#define ENCHANT226_ENTRY __declspec(dllexport)
#else
#define ENCHANT226_ENTRY
#endif

/* Win64 ClassicGrid 0.8.1. Only the magic notification and the two physical
   packet branches are redirected. Vanilla onHit still handles aggression. */
typedef void (*OnHit)(void *, const void *, float, unsigned char,
                      const void *, const void *, const float *, unsigned char);
typedef void *(*GetAttack)(const void *);
typedef struct {
    unsigned rva;
    unsigned char length;
    unsigned char before[6];
} CallSite;
static const CallSite magicHit = {0x3956f5, 6, {0xff,0x90,0x80,0,0,0}};
static const CallSite npcAttack = {0x33fa0b, 5, {0xe8,0x60,0x00,0x0d,0x00}};
static const CallSite creatureAttack = {0x33490d, 5, {0xe8,0x5e,0xb1,0x0d,0x00}};
static const CallSite *const sites[] = {&magicHit, &npcAttack, &creatureAttack};
static GetAttack getAttack;
static DWORD magicCasterSlot = 0xffffffffu;

static void notifyMagicHit(void *self, const void *target, float damage, unsigned char health,
                           const void *item, const void *caster, const float *pos, unsigned char success)
{
    OnHit onHit = (*(OnHit **)self)[0x80 / sizeof(void *)];
    void *previous = TlsGetValue(magicCasterSlot);
    BOOL scoped = TlsSetValue(magicCasterSlot, (void *)caster);
    __try {
        onHit(self, target, damage, health, item, caster, pos, success);
    } __finally {
        if (scoped)
            TlsSetValue(magicCasterSlot, previous);
    }
}

static void *attackForPhysicalPacket(const void *caster)
{
    if (caster && TlsGetValue(magicCasterSlot) == caster)
        return 0;
    return getAttack(caster);
}

static int matches(const unsigned char *host, const CallSite *site)
{
    const unsigned char *address = host + site->rva;
    MEMORY_BASIC_INFORMATION page;
    return VirtualQuery(address, &page, sizeof(page)) &&
        page.State == MEM_COMMIT && page.AllocationBase == host &&
        !(page.Protect & (PAGE_NOACCESS | PAGE_GUARD)) &&
        (uintptr_t)address + site->length <= (uintptr_t)page.BaseAddress + page.RegionSize &&
        !memcmp(address, site->before, site->length);
}

static unsigned char *reserveRelay(const unsigned char *host)
{
    uintptr_t base = (uintptr_t)host & ~(uintptr_t)0xffff;
    for (uintptr_t distance = 0x10000; distance <= 0x2000000; distance += 0x10000) {
        unsigned char *relay = VirtualAlloc((void *)(base + distance), 4096,
            MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (relay)
            return relay;
    }
    return 0;
}

static void writeRelay(unsigned char *address, const void *destination)
{
    const unsigned char jump[] = {0xff, 0x25, 0, 0, 0, 0};
    memcpy(address, jump, sizeof(jump));
    memcpy(address + sizeof(jump), &destination, sizeof(destination));
}

ENCHANT226_ENTRY int BTWEnchantmentFix_Initialize(HMODULE core)
{
    if (magicCasterSlot != 0xffffffffu)
        return 1;
#ifndef BTW_CORE_PRIVATE
    HMODULE importedCore = 0;
    const DWORD fromAddressUnchanged = 0x04u | 0x02u;
    if (!GetModuleHandleExW(fromAddressUnchanged, (const wchar_t *)&BTWSkills_Load, &importedCore) ||
        importedCore != core)
        return 0;
#else
    (void)core;
#endif

    unsigned char *host = (unsigned char *)GetModuleHandleW(0);
    if (!host)
        return 0;
    for (unsigned i = 0; i < 3; ++i)
        if (!matches(host, sites[i]))
            return 0;

    unsigned char *relay = reserveRelay(host);
    if (!relay)
        return 0;
    writeRelay(relay, notifyMagicHit);
    writeRelay(relay + 16, attackForPhysicalPacket);
    DWORD oldRelay;
    if (!VirtualProtect(relay, 4096, PAGE_EXECUTE_READ, &oldRelay) ||
        !FlushInstructionCache(GetCurrentProcess(), relay, 32))
        goto failed;
    magicCasterSlot = TlsAlloc();
    if (magicCasterSlot == 0xffffffffu)
        goto failed;
    getAttack = (GetAttack)(host + 0x40fa70);

    DWORD protection[3], ignored;
    unsigned unlocked = 0;
    for (; unlocked < 3; ++unlocked)
        if (!VirtualProtect(host + sites[unlocked]->rva, sites[unlocked]->length,
                            PAGE_EXECUTE_READWRITE, protection + unlocked))
            break;
    int installed = unlocked == 3;
    if (installed) {
        for (unsigned i = 0; i < 3; ++i) {
            unsigned char *call = host + sites[i]->rva;
            const unsigned char *entry = relay + (i ? 16 : 0);
            int offset = (int)((intptr_t)entry - (intptr_t)(call + 5));
            unsigned char replacement[] = {0xe8, 0, 0, 0, 0, 0x90};
            memcpy(replacement + 1, &offset, sizeof(offset));
            memcpy(call, replacement, sites[i]->length);
        }
        installed = FlushInstructionCache(GetCurrentProcess(), host + 0x334000, 0x63000);
        if (!installed) {
            for (unsigned i = 0; i < 3; ++i)
                memcpy(host + sites[i]->rva, sites[i]->before, sites[i]->length);
            FlushInstructionCache(GetCurrentProcess(), host + 0x334000, 0x63000);
        }
    }
    while (unlocked) {
        --unlocked;
        VirtualProtect(host + sites[unlocked]->rva, sites[unlocked]->length,
                       protection[unlocked], &ignored);
    }
    if (installed)
        return 1;
    TlsFree(magicCasterSlot);
    magicCasterSlot = 0xffffffffu;
failed:
    VirtualFree(relay, 0, 0x8000u);
    return 0;
}

#ifndef BTW_CORE_PRIVATE
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reason;
    (void)reserved;
    return TRUE;
}
#endif
