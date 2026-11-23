#ifndef BTW_QUEST_H
#define BTW_QUEST_H
#if defined(BTW_QUEST_BUILD) && !defined(BTW_QUEST_EMBEDDED72)
#define QAPI __declspec(dllexport)
#else
#define QAPI
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* All lifecycle/frame calls on engine thread outside DllMain. Needs the
 * supplied exact TES3MP EXE, BTWQuest.esp, and matching server profile.
 * Native transport does not require Spellforge or other BTW submodules. */
QAPI unsigned __cdecl BTWQuest_GetABI(void);
QAPI unsigned __cdecl BTWQuest_GetVersion(void);
/* Optional ABI=1 metadata extension. UTF-8 title indices are 0-based; an
 * out-of-range index returns NULL. Returned strings live until DLL unload. */
QAPI unsigned __cdecl BTWQuest_GetAdventureCount(void);
QAPI const char* __cdecl BTWQuest_GetAdventureDigest(void);
QAPI const char* __cdecl BTWQuest_GetAdventureTitle(unsigned index);
/* NPC catalog extensions, ABI=1. Immutable UTF-8 strings; indices 0-based.
 * A giver may have story-dependent aliases; the Lua catalog is authoritative. */
QAPI unsigned __cdecl BTWQuest_GetGiverCount(void);
QAPI const char* __cdecl BTWQuest_GetGiverRefId(unsigned index);
QAPI const char* __cdecl BTWQuest_GetGiverName(unsigned index);
QAPI const char* __cdecl BTWQuest_GetAdventureGiver(unsigned index);
/* Call on the existing engine/UI thread, in response to a user action.
 * activeOnly=0 previews regional jobs, 1 opens active quests. Taking/reporting
 * requires a native NPC conversation, validated by the server. No key poller. */
QAPI int __cdecl BTWQuest_OpenAdventureBoard(unsigned activeOnly);
QAPI int __cdecl BTWQuest_Initialize(void);
QAPI int __cdecl BTWQuest_Activate(void);
QAPI void __cdecl BTWQuest_Tick(void);
/* bit0 prepared, bit1 hooked, bit2 conflict, bit3 queue overflow,
 * bit4 vanilla fallback, bit5 switched account with retained pending log,
 * bit6 server ready, bit7 durable recovery log error */
QAPI unsigned __cdecl BTWQuest_GetStatus(void);
QAPI unsigned __cdecl BTWQuest_GetPending(void);
/* Local map layer: GUI bound=1, engine view bound=2, visible local=4/global=8,
 * disabled=16, ABI refusal=32, map bounds mismatch=64, missing tooltip ABI=128,
 * unavailable interior projection=256. */
QAPI unsigned __cdecl BTWQuest_GetMapStatus(void);
QAPI unsigned __cdecl BTWQuest_GetMapMarkerCount(void);
/* Local quest-giver overhead layer: initialized1, world2, camera4, visible8,
 * disabled16, ABI refusal32, missing OSG exports64, camera RTTI refusal128,
 * unavailable HUD256, actor scan refusal512. */
/* NIF status: ready1, disabled16, ABI32, OSG exports64, load exception128,
 * attach failure256, unavailable world/scene512. Count is attached instances. */
QAPI unsigned __cdecl BTWQuest_GetNifStatus(void);
QAPI unsigned __cdecl BTWQuest_GetNifMarkerCount(void);
QAPI unsigned __cdecl BTWQuest_GetHeadStatus(void);
QAPI unsigned __cdecl BTWQuest_GetHeadMarkerCount(void);
/* 0.7.1 optional ABI=1 item layer diagnostics. */
QAPI unsigned __cdecl BTWQuest_GetQuestItemCount(void);
QAPI unsigned __cdecl BTWQuest_GetItemStatus(void);
QAPI unsigned __cdecl BTWQuest_GetItemMarkerCount(void);
/* Drop: installed1, submitted2, not ready4, invalid8, pending16, Core-owned32. */
QAPI unsigned __cdecl BTWQuest_GetDropStatus(void);
/* Server-advertised reliably enqueued topic progress. Status bits: initialized1,
 * transport2, waiting4, dialogue8, complete16, invalid cursor32, send failure64,
 * unavailable GUI128. INFO prerequisites remain native to each NPC. */
QAPI unsigned __cdecl BTWQuest_GetTopicCount(void);
QAPI unsigned __cdecl BTWQuest_GetTopicStatus(void);
QAPI unsigned __cdecl BTWQuest_GetTopicsLoaded(void);
/* flags=0 refuses unload with pending events; flags=1 retains them on disk at exit.
 * Return0 ALWAYS means keep DLL loaded; a live hook may still own its page. */
QAPI int __cdecl BTWQuest_Shutdown(unsigned flags);
#ifdef __cplusplus
}
#endif
#endif
