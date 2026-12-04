#ifndef BTW_OBLIVION_DROP_NATIVE_H
#define BTW_OBLIVION_DROP_NATIVE_H
/* TES3MP 0.8.1 / exact BTW Win64 adapter. The including translation unit must
 * include win_min.h first and verify the complete host SHA-256 before prepare.
 * No inventory mutation, ObjectPlace packet or item creation occurs here.
 * All item fields below are untrusted selectors/intent; only the server owns
 * the inventory ledger and transaction. See verify_drop_host.py for evidence. */
#include "quest_drop_ids90.h"
#ifndef MEM_RELEASE
#define MEM_RELEASE 0x8000u
#endif
BOOL VirtualFree(LPVOID, SIZE_T, DWORD);

#define OBL_DROP_STATUS_PREPARED 1u
#define OBL_DROP_STATUS_ACTIVE 2u
#define OBL_DROP_STATUS_CONFLICT 4u
#define OBL_DROP_STATUS_PENDING 8u
#define OBL_DROP_STATUS_SET_OBSERVED 16u
#define OBL_DROP_STATUS_READY_SENT 32u
#define OBL_DROP_ID_MAX 128u
#define OBL_DROP_COMMAND_MAX 512u
#define OBL_DROP_REQUIRED_HOOKS 3u
#define OBL_DROP_HOOK_COUNT 4u
#define OBL_DROP_VECTOR_MAX 65536u
#define OBL_DROP_SUPPRESS_INVENTORY 0x17cau

typedef int (__cdecl *OblDropSendFn)(const char *);
typedef unsigned (__cdecl *OblDropMarkerFn)(void);
typedef int (__cdecl *OblDropReadyFn)(void);
typedef void (*OblDropLogFn)(const char *);
typedef struct {
    union { char small[16]; char *heap; } data;
    uint64_t size, capacity;
} OblDropString;
typedef struct {
    char refId[OBL_DROP_ID_MAX + 1u], soul[OBL_DROP_ID_MAX + 1u];
    int requested, charge;
    unsigned enchantmentBits;
} OblDropSelection;
typedef struct {
    unsigned seq, marker, nonce;
    int observed, observedCount, ackSent, ackTried;
    int canConfirm, serverCount, quantity, submitted, serverEpoch, destroy;
    int requestSent, tracePhase; ULONGLONG lastRequest;
    ULONGLONG lastPoll, lastAck, lastStatus;
    OblDropSelection selection;
} OblDropPending;
typedef struct {
    unsigned rva, stolen;
    unsigned char original[15], patched[15];
    unsigned char *relay, *trampoline;
    int installed;
} OblDropHook;
typedef struct { DWORD BeginAddress, EndAddress, UnwindInfoAddress; } OblDropRuntimeFunction;
typedef unsigned char (WINAPI *OblDropRtlAddFn)(OblDropRuntimeFunction *, DWORD, ULONG_PTR);
typedef unsigned char (WINAPI *OblDropRtlDeleteFn)(OblDropRuntimeFunction *);

_Static_assert(sizeof(OblDropString) == 32, "MSVC std::string ABI");
_Static_assert(sizeof(OblDropRuntimeFunction) == 12, "Win64 RUNTIME_FUNCTION ABI");

static unsigned char *gOblDropHost, *gOblDropPage;
static unsigned gOblDropStatus, gOblDropNextSeq;
static unsigned gOblDropHookCount;
static DWORD gOblDropThread;
static OblDropPending gOblDropPending;
static OblDropHook gOblDropHooks[OBL_DROP_HOOK_COUNT];
static OblDropRuntimeFunction gOblDropUnwind[OBL_DROP_HOOK_COUNT * 2u];
static int gOblDropUnwindRegistered;
static OblDropSendFn gOblDropSend;
static OblDropMarkerFn gOblDropMarker;
static OblDropReadyFn gOblDropReady;
static OblDropLogFn gOblDropLog;
static OblDropRtlDeleteFn gOblDropRtlDelete;
static void (*gOblDropHudOriginal)(void *, void *);
static void (*gOblDropSetOriginal)(void *);
static void (*gOblDropEquipOriginal)(void *);
static void (*gOblDropFrameOriginal)(void *);
static void (*gOblDropFinish)(void *, unsigned char);
/* Optional only for isolated adapter tests. The production module installs
 * this dedicated MyGUI view before activating the interception. */
static void (*gOblDropView)(int phase, int available, int quantity);
static void (*gOblDropViewClose)(void);
static int (*gOblDropViewReady)(void);
static int (*gOblDropInventoryOpen)(void);

static int obl_drop_readable(const void *ptr, size_t size)
{
    uintptr_t begin = (uintptr_t)ptr;
    if (!begin || !size || size > (uintptr_t)-1 - begin) return 0;
    uintptr_t limit = begin + size;
    while (begin < limit) {
        MEMORY_BASIC_INFORMATION info;
        if (!VirtualQuery((const void *)begin, &info, sizeof(info))
            || info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
        uintptr_t end = (uintptr_t)info.BaseAddress + info.RegionSize;
        if (end <= begin) return 0;
        begin = end < limit ? end : limit;
    }
    return 1;
}
static int obl_drop_copy_string(const OblDropString *source, char *out)
{
    if (!obl_drop_readable(source, sizeof(*source)) || source->size > OBL_DROP_ID_MAX
        || source->capacity < source->size) return 0;
    if (source->capacity < 16u && (source->capacity != 15u || source->size > 15u)) return 0;
    const char *data = source->capacity < 16u ? source->data.small : source->data.heap;
    size_t count = (size_t)source->size;
    if (!obl_drop_readable(data, count + 1u) || data[count] != 0) return 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned char c = (unsigned char)data[i];
        if (!c || c < 32u || c == 127u) return 0;
        out[i] = (char)c;
    }
    out[count] = 0;
    return 1;
}
static int obl_drop_id_equal(const char *left, const char *right)
{
    for (;;) {
        unsigned char a = (unsigned char)*left++, b = (unsigned char)*right++;
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + ('a' - 'A'));
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b + ('a' - 'A'));
        if (a != b) return 0;
        if (!a) return 1;
    }
}
static unsigned obl_drop_float_key(unsigned bits)
{
    /* IEEE -0 and +0 compare equal in the native engine and Lua. */
    return (bits & 0x7fffffffu) == 0u ? 0u : bits;
}
static int obl_drop_selection(void *drag, OblDropSelection *out)
{
    if (!out || !obl_drop_readable(drag, 0x60u)) return 0;
    unsigned char *ref = *(unsigned char **)((char *)drag + 0x40);
    if (!obl_drop_readable(ref, 0xe0u)) return 0;
    memset(out, 0, sizeof(*out));
    if (!obl_drop_copy_string((OblDropString *)(ref + 0x28), out->refId)
        || !out->refId[0]
        || !obl_drop_copy_string((OblDropString *)(ref + 0x90), out->soul)) return 0;
    out->requested = *(int *)((char *)drag + 0x58);
    if (out->requested <= 0) out->requested = -1; /* Server-controlled "all". */
    out->charge = *(int *)(ref + 0xd4);
    memcpy(&out->enchantmentBits, ref + 0xdc, 4u);
    out->enchantmentBits = obl_drop_float_key(out->enchantmentBits);
    return 1;
}
static int obl_drop_append(char *out, size_t *used, const char *text)
{
    while (*text) {
        if (*used >= OBL_DROP_COMMAND_MAX) return 0;
        out[(*used)++] = *text++;
    }
    out[*used] = 0; return 1;
}
static int obl_drop_append_number(char *out, size_t *used, unsigned value)
{
    char reversed[11], number[11]; unsigned n = 0;
    do { reversed[n++] = (char)('0' + value % 10u); value /= 10u; } while (value);
    for (unsigned i = 0; i < n; ++i) number[i] = reversed[n - i - 1u];
    number[n] = 0; return obl_drop_append(out, used, number);
}
static int obl_drop_append_signed(char *out, size_t *used, int value)
{
    if (value < 0 && !obl_drop_append(out, used, "-")) return 0;
    unsigned absolute = value < 0 ? 0u - (unsigned)value : (unsigned)value;
    return obl_drop_append_number(out, used, absolute);
}
static int obl_drop_append_base64(char *out, size_t *used, const char *text)
{
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    unsigned accumulator = 0, bits = 0;
    if (!*text) return obl_drop_append(out, used, "-");
    for (; *text; ++text) {
        accumulator = (accumulator << 8) | (unsigned char)*text; bits += 8;
        while (bits >= 6u) {
            bits -= 6u;
            if (*used >= OBL_DROP_COMMAND_MAX) return 0;
            out[(*used)++] = table[(accumulator >> bits) & 63u];
        }
    }
    if (bits) {
        if (*used >= OBL_DROP_COMMAND_MAX) return 0;
        out[(*used)++] = table[(accumulator << (6u - bits)) & 63u];
    }
    out[*used] = 0; return 1;
}
static int obl_drop_command(const OblDropSelection *item, unsigned marker, unsigned seq,
                            char out[OBL_DROP_COMMAND_MAX + 1u])
{
    static const char digits[] = "0123456789abcdef";
    char enchantment[9]; size_t used = 0;
    for (unsigned i = 0; i < 8u; ++i) enchantment[i] = digits[(item->enchantmentBits >> (28u - 4u * i)) & 15u];
    enchantment[8] = 0; out[0] = 0;
    return obl_drop_append(out, &used, "/btwodrop ")
        && obl_drop_append_number(out, &used, marker) && obl_drop_append(out, &used, " ")
        && obl_drop_append_number(out, &used, seq) && obl_drop_append(out, &used, " ")
        && obl_drop_append_signed(out, &used, item->requested) && obl_drop_append(out, &used, " ")
        && obl_drop_append_signed(out, &used, item->charge) && obl_drop_append(out, &used, " ")
        && obl_drop_append(out, &used, enchantment) && obl_drop_append(out, &used, " ")
        && obl_drop_append_base64(out, &used, item->refId) && obl_drop_append(out, &used, " ")
        && obl_drop_append_base64(out, &used, item->soul);
}
static int obl_drop_global_native(const char *name, int *value)
{
    if (!gOblDropHost || !obl_drop_readable(gOblDropHost + 0x98a010u, 8u)) return 0;
    void *environment = *(void **)(gOblDropHost + 0x98a010u);
    if (!obl_drop_readable(environment, 8u)) return 0;
    void *world = *(void **)environment;
    if (!obl_drop_readable(world, 8u) || *(void **)world != gOblDropHost + 0x7b7268u) return 0;
    void **vtable = *(void ***)world;
    if (!obl_drop_readable(vtable, 0x120u)) return 0;
    OblDropString key; size_t size = strlen(name);
    memset(&key, 0, sizeof(key)); key.size = size;
    if (size < 16u) { memcpy(key.data.small, name, size + 1u); key.capacity = 15u; }
    else { key.data.heap = (char *)name; key.capacity = size; }
    if (!((unsigned char (*)(void *, const OblDropString *))vtable[0xf8u / 8u])(world, &key)) return 0;
    *value = ((int (*)(void *, const OblDropString *))vtable[0x118u / 8u])(world, &key);
    return 1;
}
static int (*gOblDropGlobal)(const char *, int *) = obl_drop_global_native;
static void obl_drop_clear_pending(void)
{
    if (gOblDropViewClose) gOblDropViewClose();
    memset(&gOblDropPending, 0, sizeof(gOblDropPending));
    gOblDropStatus &= ~(OBL_DROP_STATUS_PENDING | OBL_DROP_STATUS_SET_OBSERVED | OBL_DROP_STATUS_READY_SENT);
}
static void obl_drop_tick_forced(int force)
{
    OblDropPending *pending = &gOblDropPending;
    if (!pending->seq || GetCurrentThreadId() != gOblDropThread) return;
    ULONGLONG now = GetTickCount64();
    if (!force && now - pending->lastPoll < 250u) return;
    pending->lastPoll = now;
    pending->canConfirm = 0;
    /* A failed GUI never opens a server transaction. Inventory-close must be
     * handled before handshake/retry returns, so a local pending can be
     * discarded without a misleading server "window closed" cancellation. */
    if (!pending->requestSent && gOblDropInventoryOpen && !gOblDropInventoryOpen()) {
        obl_drop_clear_pending(); return;
    }
    if (!gOblDropReady || !gOblDropReady()) {
        if (pending->submitted == 2) { if (gOblDropViewClose) gOblDropViewClose(); }
        else if (gOblDropView) gOblDropView(pending->submitted ? 3 : 1, -1, 0);
        return;
    }
    if (!pending->requestSent) {
        if (gOblDropView) gOblDropView(4, -1, 0);
        if (gOblDropViewReady && !gOblDropViewReady()) return;
        if (!pending->lastRequest || now - pending->lastRequest >= 2000u) {
            char command[OBL_DROP_COMMAND_MAX + 1u];
            pending->lastRequest = now;
            if (obl_drop_command(&pending->selection,pending->marker,pending->seq,command)
                && gOblDropSend && gOblDropSend(command)) {
                pending->requestSent=1;pending->lastStatus=now;
                if (gOblDropLog) gOblDropLog("DROP103: request sent; waiting for server count, disposition and applied inventory.");
            }
        }
        if (!pending->requestSent) return;
    }
    /* The Core marker is only an optional initial correlation value. A late
     * hardware handshake can change it within the SAME authenticated session;
     * therefore only a matching server done (or shutdown) releases pending. */
    int done = 0;
    if (gOblDropGlobal("btw_ob_dropdone", &done) && done > 0 && (unsigned)done == pending->seq) {
        obl_drop_clear_pending(); return;
    }
    /* A read-only reconciliation probe recovers a disconnected marker-0
     * session. It NEVER repeats the drop request, commits or cancels a drop.
     * Request and probe share TES3MP's reliable ordered SYSTEM channel. */
    if (now - pending->lastStatus >= 5000u) {
        char status[96]; size_t used = 0; status[0] = 0;
        pending->lastStatus = now;
        if (obl_drop_append(status, &used, "/btwodropstatus ")
            && obl_drop_append_number(status, &used, pending->seq) && gOblDropSend)
            gOblDropSend(status);
    }
    pending->canConfirm = 0;
    if (gOblDropInventoryOpen && !gOblDropInventoryOpen() && pending->submitted != 2) {
        pending->submitted = 2; /* Inventory closed / disconnect: cancel, never confirm. */
    }
    if (pending->submitted == 2) {
        if (gOblDropViewClose) gOblDropViewClose();
        if (!pending->ackTried || now - pending->lastAck >= 1000u) {
            char command[96]; size_t used = 0; command[0] = 0;
            pending->lastAck = now; pending->ackTried = 1;
            if (obl_drop_append(command, &used, "/btwodropcancel ")
                && obl_drop_append_number(command, &used, pending->seq) && gOblDropSend) gOblDropSend(command);
        }
        return;
    }
    int seq = 0, nonce = 0, count = -1, epoch = 0;
    if (gOblDropView) {
        if (gOblDropGlobal("btw_ob_dropepoch", &epoch) && epoch > 0) {
            if (pending->serverEpoch && pending->serverEpoch != epoch) { obl_drop_clear_pending(); return; }
        }
    }
    if (!gOblDropGlobal("btw_ob_dropseq", &seq) || seq <= 0 || (unsigned)seq != pending->seq
        || !gOblDropGlobal("btw_ob_dropnonce", &nonce) || nonce <= 0
        || !gOblDropGlobal("btw_ob_dropcount", &count) || count < 0) {
        if (gOblDropView) gOblDropView(pending->submitted ? 3 : 1, -1, 0);
        return;
    }
    /* Old globals may still be visible before the first reply on reconnect.
     * Bind the epoch only after the sequence/nonce belong to this request. */
    if (gOblDropView && epoch > 0) pending->serverEpoch = epoch;
    if (pending->nonce != (unsigned)nonce) {
        pending->nonce = (unsigned)nonce; pending->ackSent = pending->ackTried = 0;
        /* A rejected confirmation may receive a fresh count/disposition nonce.
         * Reopen its barrier; an earlier click cannot authorize this revision.
         * A cancellation, however, always stays a cancellation. */
        if (pending->submitted == 1) pending->submitted = 0;
        gOblDropStatus &= ~OBL_DROP_STATUS_READY_SENT;
    }
    pending->serverCount = count;
    int matches = pending->observed && count == pending->observedCount;
    int serverReady = 0;
    if (gOblDropView) {
        int echo = 0, quantity = 0, retry = 0, kind = -1;
        int valid = gOblDropGlobal("btw_ob_dropready", &echo)
            && gOblDropGlobal("btw_ob_dropqty", &quantity)
            && gOblDropGlobal("btw_ob_droperror", &retry)
            && gOblDropGlobal("btw_ob_dropkind", &kind) && (kind==0||kind==1)
            && quantity > 0 && quantity <= count
            && (pending->selection.requested <= 0 || quantity <= pending->selection.requested);
        pending->quantity = valid ? quantity : 0;
        pending->destroy = valid ? kind : 0;
        pending->canConfirm = valid && matches && echo == nonce && !pending->submitted;
        serverReady = valid && echo == nonce;
        int phase=pending->submitted?3:pending->canConfirm?2:!matches?5:6;
        gOblDropView(phase, count, pending->quantity);
        if (gOblDropViewReady && !gOblDropViewReady()) {
            pending->canConfirm=0;
            return;
        }
        if(phase!=pending->tracePhase){pending->tracePhase=phase;
            if(gOblDropLog)gOblDropLog(phase==2?"DROP59 READY: applied count and Lua ready match; Confirm enabled.":phase==5?"DROP59 COUNT: Lua count received; waiting for native inventory correction.":"DROP59 APPLIED: native count matches; waiting for Lua ready echo.");}

    }
    /* A successful local Send only queues a packet. It is NOT the server's
     * Ready response. Retry idempotent ACK until the matching Lua echo arrives;
     * RC58 latched ackSent forever even if a server validator lost that ACK. */
    if (!matches || (pending->ackSent && (!gOblDropView || serverReady)) || pending->submitted) return;
    if (pending->ackTried && now - pending->lastAck < 1000u) return;
    pending->lastAck = now; pending->ackTried = 1;
    char command[96]; size_t used = 0;
    command[0] = 0;
    if (!obl_drop_append(command, &used, "/btwodropready ")
        || !obl_drop_append_number(command, &used, pending->seq)
        || !obl_drop_append(command, &used, " ")
        || !obl_drop_append_number(command, &used, (unsigned)nonce)) return;
    if (gOblDropSend && gOblDropSend(command)) {
        pending->nonce = (unsigned)nonce; pending->ackSent = 1;
        gOblDropStatus |= OBL_DROP_STATUS_READY_SENT;
    }
}
static void obl_drop_tick(void) { obl_drop_tick_forced(0); }
static int obl_drop_answer(int confirm)
{
    if (!gOblDropPending.seq || GetCurrentThreadId() != gOblDropThread) return 0;
    if (!confirm && !gOblDropPending.requestSent) { obl_drop_clear_pending(); return 1; }
    obl_drop_tick_forced(1); /* Revalidate at click, not the previous render. */
    OblDropPending *pending = &gOblDropPending;
    if (!pending->seq || pending->submitted || (confirm && !pending->canConfirm)) return 0;
    char command[96]; size_t used = 0; command[0] = 0;
    if (!obl_drop_append(command, &used, confirm ? "/btwodropconfirm " : "/btwodropcancel ")
        || !obl_drop_append_number(command, &used, pending->seq)
        || (confirm && (!obl_drop_append(command, &used, " ")
            || !obl_drop_append_number(command, &used, pending->nonce)))) return 0;
    if (!gOblDropSend || !gOblDropSend(command)) return 0;
    pending->submitted = confirm ? 1 : 2;
    pending->lastAck = GetTickCount64(); pending->ackTried = 1;
    pending->canConfirm = 0;
    if (confirm) { if (gOblDropView) gOblDropView(3, pending->serverCount, pending->quantity); }
    else if (gOblDropViewClose) gOblDropViewClose();
    return 1;
}
static void obl_drop_observe_inventory(void *localPlayer)
{
    OblDropPending *pending = &gOblDropPending;
    if (!pending->seq) return;
    if (!obl_drop_readable(localPlayer, 0x124u) || (*(int *)((char *)localPlayer + 0x120) != 0 && *(int *)((char *)localPlayer + 0x120) != 1)) return;
    unsigned char *begin = *(unsigned char **)((char *)localPlayer + 0x108);
    unsigned char *end = *(unsigned char **)((char *)localPlayer + 0x110);
    uintptr_t a = (uintptr_t)begin, b = (uintptr_t)end;
    if (b < a || (b - a) % 0x50u || (b - a) / 0x50u > OBL_DROP_VECTOR_MAX) return;
    if (b > a && !obl_drop_readable(begin, b - a)) return;
    unsigned sum = 0, found = 0;
    for (unsigned char *item = begin; (uintptr_t)item < b; item += 0x50u) {
        char refId[OBL_DROP_ID_MAX + 1u], soul[OBL_DROP_ID_MAX + 1u];
        if (!obl_drop_copy_string((OblDropString *)item, refId)) return;
        if (!obl_drop_id_equal(refId, pending->selection.refId)) continue;
        if (*(int *)(item + 0x24) != pending->selection.charge) continue;
        unsigned bits; memcpy(&bits, item + 0x28, 4u);
        if (obl_drop_float_key(bits) != pending->selection.enchantmentBits) continue;
        if (!obl_drop_copy_string((OblDropString *)(item + 0x30), soul)) return;
        if (!obl_drop_id_equal(soul, pending->selection.soul)) continue;
        int count = *(int *)(item + 0x20);
        if (count < 0 || (unsigned)count > 2147483647u - sum) return;
        sum += (unsigned)count; found=1;
    }
    if (*(int *)((char *)localPlayer+0x120)==1 && !found) return; /* unrelated pickup */
    pending->canConfirm=0;
    if (gOblDropView && pending->submitted!=2) gOblDropView(pending->submitted?3:1,-1,0);
    pending->observedCount = (int)sum; pending->observed = 1;
    gOblDropStatus |= OBL_DROP_STATUS_SET_OBSERVED;
    obl_drop_tick_forced(1);
}
static void obl_drop_set_hook(void *self)
{
    gOblDropSetOriginal(self); /* Native addItems (ADD or SET) completes FIRST. */
    if (GetCurrentThreadId() == gOblDropThread) obl_drop_observe_inventory(self);
}
static void obl_drop_equip_hook(void *self)
{
    if (!gOblDropPending.requestSent) {
        gOblDropEquipOriginal(self);
        return;
    }
    /* Restoring equipment during reconciliation may split an inventory stack.
     * Keep this local change out of the authoritative inventory stream. */
    unsigned char *suppress = (unsigned char *)self + OBL_DROP_SUPPRESS_INVENTORY;
    unsigned char previous = *suppress;
    *suppress = 1;
#if defined(_WIN32)
    __try {
        gOblDropEquipOriginal(self);
    } __finally {
        *suppress = previous;
    }
#else
    gOblDropEquipOriginal(self);
    *suppress = previous;
#endif
}
static void obl_drop_frame_hook(void *self)
{
    gOblDropFrameOriginal(self);
    if (gOblDropPending.seq) obl_drop_tick(); /* One branch while idle. */
}
static void obl_drop_hud_hook(void *self, void *sender)
{
    if (!obl_drop_readable(self, 0x288u)) return;
    void *drag = *(void **)((char *)self + 0x280);
    if (!obl_drop_readable(drag, 0x60u)) return;
    if (!*(unsigned char *)drag) { gOblDropHudOriginal(self, sender); return; }
    /* Active world drops are always consumed. There is NO stock fallback on
     * transport failure, invalid memory/metadata, stale state or missing Lua. */
    if (*(int *)((char *)drag + 0x2c) & 2) return; /* Native Flag_Bound restriction. */
    if (GetCurrentThreadId() != gOblDropThread) return;
    obl_drop_tick_forced(1);
    if (gOblDropPending.seq) { gOblDropFinish(drag, 0); return; }
    OblDropSelection selection;
    if (!obl_drop_selection(drag, &selection)) return;
    unsigned marker = gOblDropMarker ? gOblDropMarker() : 0u;
    if (gOblDropNextSeq >= 2147483647u) return; /* No sequence reuse within a process. */
    unsigned seq = gOblDropNextSeq + 1u;
    char command[OBL_DROP_COMMAND_MAX + 1u];
    if (!obl_drop_command(&selection, marker, seq, command)) return;
    gOblDropNextSeq = seq; /* Never reset for reconnects or rejected requests. */
    memset(&gOblDropPending, 0, sizeof(gOblDropPending));
    gOblDropPending.seq = seq; gOblDropPending.marker = marker;
    gOblDropPending.selection = selection;
    /* Classification here is only a caption hint. Every item, including a
     * generated record, uses the same visible count/SET/ACK confirmation.
     * Only the server's matching dropkind authorizes destruction. */
    gOblDropPending.destroy = obl_drop_quest90(selection.refId);
    gOblDropStatus |= OBL_DROP_STATUS_PENDING;
    /* The owned waiting modal exists BEFORE the network request is queued.
     * finish(false) only releases the held drag references; no item is removed. */
    gOblDropFinish(drag, 0);
    if (gOblDropView) gOblDropView(1, -1, 0);
    int viewReady=!gOblDropViewReady || gOblDropViewReady();
    gOblDropPending.requestSent = viewReady && gOblDropReady && gOblDropReady() && gOblDropSend && gOblDropSend(command);
    gOblDropPending.lastRequest = GetTickCount64();
    if (gOblDropLog) gOblDropLog(!viewReady ?
        "DROP64: waiting for visible native GUI; no server request sent, item retained." : gOblDropPending.requestSent ?
        "DROP64: world drop intercepted; native GUI visibility verified, awaiting server count." :
        "DROP59: transport unavailable; confirmation hidden, request retained for retry.");
    gOblDropPending.lastStatus = GetTickCount64();
    if (gOblDropView) gOblDropView(gOblDropPending.requestSent ? 1 : 4, -1, 0);
}

static int obl_drop_displacement(uintptr_t from, uintptr_t to, int *out)
{
    int64_t displacement = (int64_t)to - (int64_t)(from + 5u);
    if (displacement < -2147483647ll - 1ll || displacement > 2147483647ll) return 0;
    *out = (int)displacement; return 1;
}
static void obl_drop_absolute_jump(unsigned char *out, const void *target)
{
    out[0] = 0xff; out[1] = 0x25; memset(out + 2, 0, 4);
    uintptr_t address = (uintptr_t)target; memcpy(out + 6, &address, 8);
}
static int obl_drop_write(unsigned char *address, const unsigned char *bytes, unsigned count)
{
    DWORD previous = 0, unused = 0;
    if (!VirtualProtect(address, count, PAGE_EXECUTE_READWRITE, &previous)) return 0;
    memcpy(address, bytes, count);
    int ok = VirtualProtect(address, count, previous, &unused) != 0;
    if (!FlushInstructionCache(GetCurrentProcess(), address, count)) ok = 0;
    return ok;
}
static int obl_drop_restore_hooks(void)
{
    int ok = 1;
    for (unsigned i = gOblDropHookCount; i; --i) {
        OblDropHook *hook = gOblDropHooks + i - 1u;
        if (!hook->installed) continue;
        if (memcmp(gOblDropHost + hook->rva, hook->patched, hook->stolen)
            || !obl_drop_write(gOblDropHost + hook->rva, hook->original, hook->stolen)) { ok = 0; continue; }
        hook->installed = 0;
    }
    if (!ok) gOblDropStatus |= OBL_DROP_STATUS_CONFLICT;
    return ok;
}
static int obl_drop_release_page(void)
{
    if (gOblDropUnwindRegistered) {
        if (!gOblDropRtlDelete || !gOblDropRtlDelete(gOblDropUnwind)) return 0;
        gOblDropUnwindRegistered = 0;
    }
    if (gOblDropPage && !VirtualFree(gOblDropPage, 0, MEM_RELEASE)) return 0;
    gOblDropPage = 0; return 1;
}
static int obl_drop_validate_host(void)
{
    /* Full 15-byte HUD signature also rejects a competing 14-byte detour. */
    static const unsigned char hud[15] = {0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x68,0x18,0x48,0x89,0x70,0x20};
    static const unsigned char set[6] = {0x40,0x53,0x56,0x57,0x41,0x54};
    static const unsigned char frame[12] = {0x40,0x53,0x48,0x83,0xec,0x20,0x80,0x39,0x00,0x48,0x8b,0xd9};
    static const unsigned char cellRef[8] = {0x48,0x8b,0x01,0x48,0x83,0xc0,0x10,0xc3};
    static const unsigned char refId[5] = {0x48,0x8d,0x41,0x18,0xc3};
    static const unsigned char charge[7] = {0x8b,0x81,0xc4,0x00,0x00,0x00,0xc3};
    static const unsigned char enchant[9] = {0xf3,0x0f,0x10,0x81,0xcc,0x00,0x00,0x00,0xc3};
    static const unsigned char soul[7] = {0x48,0x8d,0x91,0x80,0x00,0x00,0x00};
    static const unsigned char finish[16] = {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0xc6,0x01,0x00};
    const unsigned rvas[] = {0x1418e0u,0x3cfb90u,0x1b83d0u,0x28f4b0u,0x300bf0u,0x300a70u,0x300ae0u,0x300c09u,0x1b8330u};
    const unsigned sizes[] = {sizeof(hud),sizeof(set),sizeof(frame),sizeof(cellRef),sizeof(refId),sizeof(charge),sizeof(enchant),sizeof(soul),sizeof(finish)};
    const unsigned char *signatures[] = {hud,set,frame,cellRef,refId,charge,enchant,soul,finish};
    for (unsigned i = 0; i < sizeof(rvas) / sizeof(rvas[0]); ++i)
        if (!obl_drop_readable(gOblDropHost + rvas[i], sizes[i])
            || memcmp(gOblDropHost + rvas[i], signatures[i], sizes[i])) return 0;
    return 1;
}
static int obl_drop_validate_equip(void)
{
    static const unsigned char entry[] = {
        0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x57,0x41,0x54,0x41,0x55
    };
    /* Verify both sides of the stock inventory packet suppression flag. */
    static const unsigned char set[] = {0xc6,0x83,0xca,0x17,0,0,1};
    static const unsigned char clear[] = {0x40,0x88,0xb3,0xca,0x17,0,0};
    return obl_drop_readable(gOblDropHost + 0x3d5c10u, sizeof(entry))
        && !memcmp(gOblDropHost + 0x3d5c10u, entry, sizeof(entry))
        && obl_drop_readable(gOblDropHost + 0x428d96u, sizeof(set))
        && !memcmp(gOblDropHost + 0x428d96u, set, sizeof(set))
        && obl_drop_readable(gOblDropHost + 0x428dbau, sizeof(clear))
        && !memcmp(gOblDropHost + 0x428dbau, clear, sizeof(clear));
}
static int obl_drop_prepare(void *host, OblDropSendFn send, OblDropMarkerFn marker,
                            OblDropReadyFn ready, OblDropLogFn log)
{
    if (gOblDropStatus & OBL_DROP_STATUS_PREPARED) return 1;
    if (!host || !send || !ready) return 0;
    gOblDropHost = host; gOblDropSend = send; gOblDropMarker = marker;
    gOblDropReady = ready; gOblDropLog = log;
    if (!obl_drop_validate_host()) { if (log) log("DROP: exact host signatures conflict; no patch installed."); return 0; }
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    OblDropRtlAddFn add = (OblDropRtlAddFn)GetProcAddress(kernel, "RtlAddFunctionTable");
    gOblDropRtlDelete = (OblDropRtlDeleteFn)GetProcAddress(kernel, "RtlDeleteFunctionTable");
    if (!add || !gOblDropRtlDelete) return 0;
    memset(gOblDropHooks, 0, sizeof(gOblDropHooks));
    gOblDropHookCount = obl_drop_validate_equip() ? OBL_DROP_HOOK_COUNT : OBL_DROP_REQUIRED_HOOKS;
    gOblDropHooks[0].rva = 0x1418e0u; gOblDropHooks[0].stolen = 7u;
    gOblDropHooks[1].rva = 0x3cfb90u; gOblDropHooks[1].stolen = 6u;
    gOblDropHooks[2].rva = 0x1b83d0u; gOblDropHooks[2].stolen = 6u;
    gOblDropHooks[3].rva = 0x3d5c10u; gOblDropHooks[3].stolen = 7u;
    /* Main executable is <16 MiB; reserve a free page near its ASLR address.
     * All work/allocation happens once on prepare, never the input/frame path. */
    for (uintptr_t delta = 0x1000000u; delta <= 0x40000000u; delta += 0x10000u) {
        uintptr_t hint = (uintptr_t)host + delta;
        if (hint < (uintptr_t)host) break;
        gOblDropPage = VirtualAlloc((void *)hint, 4096u, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (gOblDropPage) break;
    }
    if (!gOblDropPage) return 0;
    void *replacements[OBL_DROP_HOOK_COUNT] = {
        (void *)obl_drop_hud_hook, (void *)obl_drop_set_hook, (void *)obl_drop_frame_hook, (void *)obl_drop_equip_hook
    };
    static const unsigned char unwind[OBL_DROP_HOOK_COUNT][12] = {
        {1,7,2,0,7,0x34,2,0}, /* saved RBX at rsp+16 */
        {1,6,4,0,6,0xc0,4,0x70,3,0x60,2,0x30}, /* push RBX/RSI/RDI/R12 */
        {1,6,2,0,6,0x32,2,0x30}, /* push RBX; sub rsp,32 */
        {1,7,2,0,7,0x34,2,0} /* saved RBX at rsp+16 */
    };
    for (unsigned i = 0; i < gOblDropHookCount; ++i) {
        OblDropHook *hook = gOblDropHooks + i;
        hook->relay = gOblDropPage + i * 64u;
        hook->trampoline = hook->relay + 16u;
        memcpy(hook->original, (unsigned char *)host + hook->rva, hook->stolen);
        obl_drop_absolute_jump(hook->relay, replacements[i]);
        memcpy(hook->trampoline, hook->original, hook->stolen);
        obl_drop_absolute_jump(hook->trampoline + hook->stolen, (unsigned char *)host + hook->rva + hook->stolen);
        int displacement;
        if (!obl_drop_displacement((uintptr_t)host + hook->rva, (uintptr_t)hook->relay, &displacement)) goto fail;
        memset(hook->patched, 0x90, hook->stolen); hook->patched[0] = 0xe9;
        memcpy(hook->patched + 1, &displacement, 4u);
        unsigned offset = i * 64u;
        /* Separate zero-unwind relay and exact-prologue trampoline ranges. */
        hook->relay[44] = 1; hook->relay[45] = 0; hook->relay[46] = 0; hook->relay[47] = 0;
        memcpy(hook->relay + 48u, unwind[i], i==1u?12u:8u);
        gOblDropUnwind[i * 2u] = (OblDropRuntimeFunction){offset,offset + 14u,offset + 44u};
        gOblDropUnwind[i * 2u + 1u] = (OblDropRuntimeFunction){offset + 16u,offset + 16u + hook->stolen + 14u,offset + 48u};
    }
    DWORD previous;
    if (!VirtualProtect(gOblDropPage, 4096u, PAGE_EXECUTE_READ, &previous)
        || !FlushInstructionCache(GetCurrentProcess(), gOblDropPage, 4096u)
        || !add(gOblDropUnwind, gOblDropHookCount * 2u, (ULONG_PTR)gOblDropPage)) goto fail;
    gOblDropUnwindRegistered = 1;
    gOblDropHudOriginal = (void (*)(void *, void *))gOblDropHooks[0].trampoline;
    gOblDropSetOriginal = (void (*)(void *))gOblDropHooks[1].trampoline;
    gOblDropFrameOriginal = (void (*)(void *))gOblDropHooks[2].trampoline;
    gOblDropEquipOriginal = (void (*)(void *))gOblDropHooks[3].trampoline;
    gOblDropFinish = (void (*)(void *, unsigned char))((unsigned char *)host + 0x1b8330u);
    gOblDropStatus |= OBL_DROP_STATUS_PREPARED;
    if (log) log("DROP: prepared HUD interception, inventory SET barrier and idle UI frame bridge.");
    return 1;
fail:
    obl_drop_release_page(); return 0;
}
static int obl_drop_activate(void)
{
    if (gOblDropStatus & OBL_DROP_STATUS_CONFLICT) return 0;
    if (gOblDropStatus & OBL_DROP_STATUS_ACTIVE) return GetCurrentThreadId() == gOblDropThread;
    if (!(gOblDropStatus & OBL_DROP_STATUS_PREPARED) || !obl_drop_validate_host()) return 0;
    /* A later conflict in the optional hook must not disable the drop GUI. */
    if (gOblDropHookCount == OBL_DROP_HOOK_COUNT && !obl_drop_validate_equip())
        gOblDropHookCount = OBL_DROP_REQUIRED_HOOKS;
    gOblDropThread = GetCurrentThreadId();
    for (unsigned i = 0; i < gOblDropHookCount; ++i) {
        OblDropHook *hook = gOblDropHooks + i;
        hook->installed = 1;
        if (!obl_drop_write(gOblDropHost + hook->rva, hook->patched, hook->stolen)) {
            if (!memcmp(gOblDropHost + hook->rva, hook->original, hook->stolen)) hook->installed = 0;
            obl_drop_restore_hooks(); return 0;
        }
    }
    gOblDropStatus |= OBL_DROP_STATUS_ACTIVE;
    if (gOblDropLog) gOblDropLog("DROP: server-authoritative world-drop interception active.");
    return 1;
}
static int obl_drop_shutdown(void)
{
    if (gOblDropStatus & OBL_DROP_STATUS_ACTIVE)
        if (GetCurrentThreadId() != gOblDropThread) return 0;
    if (!obl_drop_restore_hooks() || !obl_drop_release_page()) {
        gOblDropStatus |= OBL_DROP_STATUS_CONFLICT; return 0;
    }
    obl_drop_clear_pending(); gOblDropStatus = 0;
    gOblDropThread = 0; gOblDropHost = 0;
    return 1;
}
static unsigned obl_drop_status(void) { return gOblDropStatus; }
#endif
