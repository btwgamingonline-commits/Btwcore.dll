# TES3MP 0.8.1 references and exact adapter

Primary sources inspected:

- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/LocalPlayer.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwscript/dialogueextensions.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/dialoguemanagerimp.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/journalimp.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/selectwrapper.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadinfo.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadscpt.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/components/openmw-mp/Packets/Player/PacketPlayerJournal.cpp
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/eventHandler.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/stateHelper.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/clientVariableScopes.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/logicHandler.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/lib/lua/jsonInterface.lua

## Why this is a hybrid

OpJournal and OpSetJournalIndex already update the local MWDialogue journal.
LocalPlayer::sendJournalEntry/sendJournalIndex separately send network metadata.
Replacing these send-only methods preserves local dialogue script execution.
For incomplete/unknown catalog entries, the original methods remain the path.

sendTopic performs localization->wire-ID translation and native send; its hook
calls the original and copies the resulting topicChanges vector. Topic retry is
set-like; journal indices remain an ordered stream and may legitimately decrease.

Common world actions are not retried by this protocol. Script locals attached
to one shared actor remain shared/authority-dependent; journal privacy alone
does not instance that actor, its AI, inventory, enable state or script variables.

## Exact host ABI (RVA, ASLR-relative)

Target EXE SHA256 is in README and host_guard.h. A matching version string alone
does not authorize patches.

| RVA | Site / evidence |
| --- | --- |
| 0x3d3290 | LocalPlayer::sendJournalEntry, reached from OpJournal execute at 0x22b001 |
| 0x3d3590 | LocalPlayer::sendJournalIndex, reached from OpSetJournalIndex at 0x22c236 |
| 0x3d4d50 | LocalPlayer::sendTopic, referenced by literal at 0x7c52c0 |
| 0x198 | LocalPlayer journalChanges vector, item stride0x68, observed in both send methods |
| 0x1d0 | LocalPlayer topicChanges vector, item stride0x20, copied AFTER original translation |
| 0x46e760 | Main::get, reads main pointer at host+0x98ad98 |
| 0x2ad480 | Main::getLocalPlayer |
| 0x3d0b20 | LocalPlayer::isLoggedIn, checks +0x14f0/+0x14ec/+0x17c8 |
| 0x28f4b0,0x300bf0 | Ptr::getCellRef / CellRef::getRefId |
| 0x98a010 | Environment pointer; WorldImp primary vtable 0x7b7268 |
| World vtable0xf8/0x118 | hasGlobal / getGlobalInt for control GLOBs |
| 0x3ca0a0 | getPlayerPacket; chat ID0x8a |
| 0x3da10,0x59c6e0 | string assignment to chatMessage at LocalPlayer+0x14c8; Packet::setPlayer with LocalPlayer+8 |

The exact native chat path was also present in the supplied working BTW Core
adapter; it enqueues a normal TES3MP command and does not invoke a GUI console.

## Hooks and unwind

All hooks install/remove only on the engine thread. First15 bytes are checked
to reject competing detours; only whole first5 bytes are stolen.

- Entry/index steal four pushes: `40 55 53 56 57` (RBP,RBX,RSI,RDI). Their trampoline
  has matching dynamic Win64 unwind records, then tail-jumps to original+5.
- Topic steals `48 89 5c 24 18` (saved RBX at rsp+24), with matching unwind info.
- Near relay pages become RX; no permanent RWX section. RtlAddFunctionTable records
  cover each relay/trampoline. Ownership is checked before restoring original code.
- Native C functions have compiler-generated .pdata. Busy/pending/failed unload
  is reported, never followed by unconditional FreeLibrary in the bridge.

Version 0.2 adds a CRC-protected disk outbox with a random per-install stream,
a per-account recovery namespace and profile binding. WriteFile and
FlushFileBuffers finish before interception. ACK metadata survives reconnects;
server commit uses alternating quest checkpoints with a deep read-back check.
The Lua JSON APIs do not expose fsync, so power-loss durability is not absolute.
World/result-script operations are not part of these metadata transactions.

The exact EXE signatures were checked in the previous 0.1.0 work. The EXE is
not in the newly supplied plugin archive; this run checks the rebuilt PE and
mocked hook/queue behavior, not a new live Windows execution.

## Catalog semantics

TES3 record/subrecord bounds, 12-byte INFO DATA, 52-byte SCPT SCHD, CP1251 strings,
INFO PNAM/NNAM, SCVR+INTV/FLTV, deletion/override records and masters are parsed.
Select rule character1 classifies function/global/local/journal/item/dead and
character4 is the comparison, matching SelectWrapper. Static command/dependency
analysis is conservative and does not execute or rewrite MWScript.

Runtime journal interception requires a closed INFO chain, a textual non-title
entry and a discovered journal writer. This is a structural eligibility filter,
not a proof that the quest's physical world interactions are multiplayer-safe.


## Additional sources inspected for 0.2.0

- https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/cellref.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/components/esm/loadcell.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwscript/transformationextensions.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/processors/player/ProcessorPlayerJournal.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/processors/player/ProcessorPlayerTopic.hpp

FRMR master slots are remapped through each plugin's MAST list, preserving the
origin file and reference index across overrides. MVRF/CNDT preserve a moved
reference's exterior target. CELL header DATA is separate from each reference's
24-byte position DATA. Coordinates are static placements, not server save data.

LocalPlayer::addJournalItems/addTopics consume server metadata through the
journal/dialogue manager. The result scripts in INFO are not replayed by these
processors. sendTopic's normal translation remains in place.

Tests vendor the unmodified dkjson 2.5 from CoreScripts' lib/lua/dkjson.lua;
its MIT notice is included in that file. It is a test dependency only.


## 0.3.0: private quest map overlay

Primary TES3MP 0.8.1 source files inspected for the map layer:

- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwgui/mapwindow.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwgui/mapwindow.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwgui/windowmanagerimp.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwrender/localmap.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwrender/localmap.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwrender/globalmap.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwmp/GUIController.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwbase/environment.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwbase/journal.hpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/apps/openmw/mwdialogue/selectwrapper.cpp
- https://github.com/TES3MP/TES3MP/blob/0.8.1/files/mygui/openmw_map_window.layout

The supported BTW host and MyGUI hashes remain required. The new layer does
not reuse private map RVAs from a different executable. It finds the canonical
WindowManager's MapWindow through bounded RTTI checks and casts the exact
LocalMapBase subobject using MSVC class metadata. The live LocalMap widget is
checked before caching; new parents rebuild only owned glyph widgets.

LocalMapBase ABI offsets: renderer +8, current X/Y +16/+20, interior +24,
ScrollView +32, prefix +48, tile size +84, cell count +88, distance +92.
LocalMap renderer: segment size +100, angle +108, interior +112, bounds +116.
These are guarded MSVC x64 layouts, not a portable API. The renderer dimensions,
interior flag, GUI widget identity and source-derived global image bounds are
checked before coordinate conversion. A mismatch disables the affected layer.

Journal.getJournalIndex is virtual slot 5 in the inspected MSVC layout.
Stock release RTTI and the resolved read-only getter were inspected as separate
ABI evidence (map_stock_abi.json). The stock EXE hash is b885c89ac370748a8d15ed6eed8583a953c1593f69e19916db8c904e6da1a550;
it differs from the supported BTW EXE and is NOT accepted by its hash guard.
The stock MyGUI exports were also checked; no stock binary is included.
No live execution on the exact BTW host was performed in this environment.

Own ImageBox widgets use the ScrollView canvas, stock clipping and tooltips.
MyGUI's UserData base is located by its own RTTI; there is no guessed base offset
for setUserString. No CustomMarkerCollection is mutated, no visited location
is added, no shared map exploration is changed, and no marker network packet
is generated. User notes and other players' markers retain their engine paths.
The original user-provided BTW ui_tree.h supplies the exported MyGUI traversal
ABI and is copied as source/native/map_ui_tree.h.


## 0.4 reviewed script overrides

TES3MP 0.8.1 commit 49be5b6405d6ab427e06ed350cf76c715a1f3bdd was inspected.
`ScriptManager::compile` compiles mScriptText with Compiler::Scanner/FileParser;
`getLocals` derives local types/order from SCTX. loadscpt.cpp accepts empty SCDT.
The new plugin sets SCHD.mScriptDataSize=0 and emits empty SCDT; it targets
TES3MP/OpenMW, not the original Bethesda executable.

- https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwscript/scriptmanagerimp.cpp
- https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/components/esm/loadscpt.cpp
- https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwscript/locals.cpp
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/config.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/scripts/logicHandler.lua
- https://github.com/TES3MP/CoreScripts/blob/0.8.1/data/requiredDataFiles.json

`logicHandler.SendClientScriptSettings` reads config.synchronizedClientScriptIds
each time it sends settings. Removing reviewed scripts at OnServerPostInit
therefore takes effect for subsequent connections. No per-input callback added.
Required plugin list shape follows CoreScripts data/requiredDataFiles.json:
ordered array of filename -> list of hex CRC32 objects.

Actual compiler source hashes and commit are in validation/mwscript_upstream.json.
The standalone harness supplies real plugin IDs, globals and script-member types;
it compiled all 69 patched sources with no errors or warnings. Selected state
transitions are separately tested with a bounded Python frame model. Neither
check executes the engine's NPC/physics/network behavior.


## 0.6 NPC quest runtime

BTWQuestAdventures.esp contains 468 new journals, one native topic restricted by ONAM to 42 real NPC IDs, and 18 new readable BOOK evidence records. It contains no SCPT, NPC_, CELL or existing-record overrides. The previous 69 reviewed script overrides remain byte-identical.

See NPC_DIALOGUE_API.md for inspected TES3MP/CoreScripts 0.8.1 paths. Selecting the topic sends ObjectDialogueChoice before local execution. The validator checks the established DLL/profile handshake, current player object, exact cell/refId/refNum/mpNum, current actor snapshot or verified original point, known death/delete/state and distance. Only this topic is intercepted; vanilla dialogue/services retain their handlers. Further dialogue uses native server ListBox/CustomMessageBox. This is not a rewrite of the entire vanilla dialogue UI.

The DLL includes the expanded catalog and giver metadata, local map rules, and four additional ABI 1 exports: GetGiverCount/GetGiverRefId/GetGiverName/GetAdventureGiver. Existing main-thread lifecycle and chat bridge are unchanged; no new input loop, hook or guessed RVA was added. OpenAdventureBoard is a read-only journal preview; accept/report require NPC context. M.onReady is called after a validated handshake to teach only the new topic.

Server-owned account transactions group document grants, item costs, persistent choices, native journal updates and one-shot rewards. A later chapter can change dialogue/final journal and actual inventory rewards from earlier choices. Document recovery is an explicit NPC action and never a frame timer. Existing account constructor/Windows rename-gap recovery remains in place.

The new books copy only an existing book model/icon reference, have no script, enchantment or skill gain and zero value. Their text is original Russian CP1251 and resource IDs are unique. No additional model/texture dependency is introduced.

Original scripts/books/journal stages and three expansion timelines were checked in the supplied masters. Stage allowlists distinguish successful endpoints and optional merchant buildings; no global clock or base quest completion is written by new stories. Exact source identities and numeric-refnum collision proof are in validation/native_refnum_collisions.json and source/content/lore_gates.json.

All reported native/compiler/model checks are offline evidence. The supported Windows host was not available in this run; no claim of live UI, two-client RakNet or FPS validation is made.

## 0.7 reviewed candidates, topics and local NPC HUD

All 273 deferred temporal candidates now have individual decisions: 167 patched,
106 preserved. Eighteen dependencies add 17 patches and one preserved source.
The combined Simple ESP contains 253 SCPT overrides and 82 pinned INFO overrides;
locals declarations and INFO chain links remain unchanged. The exact TES3MP
0.8.1 compiler checked 360 scripts (including preserved sources) and 34 contextual
INFO wrappers: 394 inputs, zero failures. These are compile checks, not proof of
all shared-world quest branches.

The server advertises 4867 topic IDs through per-player GLOB cursors and bounded
PlayerTopic packets. Native INFO filters remain authoritative. A batch contains
at most 64 topics and 2048 bytes; the session accepts eight requests per second.
The main-thread client pauses this delivery while GM_Dialogue is open and retries
unacknowledged cursors after one second. The generated virtual catalog is not
copied into account files.

The local map catalog has 6383 targets and 15366 journal rules. The head-marker
catalog has 2561 NPC IDs and 14929 personal journal rules. The HUD resolves live
NPC positions, checks loaded/enabled/alive state and uses actual OSG camera
exports; its guarded ABI and validation limits are documented in
`integration/HEAD_MARKERS_ABI.md`. Default actor scans run at 1 Hz and projection
at 10 Hz. Markers create no replicated world objects or input hook. Performance
and actual Windows rendering remain unmeasured.

ABI remains 1; module version is 0x00000700 and the DLL exposes 23 functions.
New diagnostics are GetHeadStatus/GetHeadMarkerCount and
GetTopicCount/GetTopicStatus/GetTopicsLoaded. Host and MyGUI SHA guards remain
unchanged. See the generated manifest, README_RU.md and INTEGRATION_RU.md for the
current profile, complete install set and unresolved shared NPC/cell limitations.

## 0.7.2: actual local Journal and personal pickup adapter

Pinned engine: TES3MP/TES3MP commit `49be5b6405d6ab427e06ed350cf76c715a1f3bdd`.
The provided custom EXE is SHA-256
`84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133`.

| Function | RVA | Evidence |
| --- | --- | --- |
| HUD world click | `0x1418e0` | Pinned HUD.cpp, full prologue and earlier Oblivion native adapter |
| DragAndDrop::finish(bool) | `0x1b8330` | Pinned draganddrop.cpp and full prologue |
| Journal::addEntry | `0x1e24c0` | MWDialogue Journal RTTI, vtable slot 3, MWScript call at `0x22b042` |
| Journal::setJournalIndex | `0x1e3bd0` | Same Journal vtable slot 4, full prologue |
| Journal::getJournalIndex | `0x1e2d80` | Same Journal vtable slot 5; existing marker reader |
| Journal vtable | `0x7b1328` | Type descriptor `0x96c790`, COL `0x81e118` |

MWBase::Journal order is clear, deleting destructor, hasEntry, addEntry,
setJournalIndex, getJournalIndex. addEntry has three timestamp integers after
actor. The native guard intercepts the actual journal function before local
index/finished mutation. LocalPlayer journal-send hooks remain separately
installed for reliable metadata. All six detours have bounded near relays and
registered Win64 unwind records. Stolen prologues are 5/5/5/7/5/6 bytes.

CoreScripts reference is tag `0.8.1`, included under `reference/CoreScripts`
with its MIT license. ContainerWindow::dragItem sends a Container REMOVE/DRAG
request and returns before unilateral transfer. TAKE_ALL is subaction 3.
The personal-copy adapter grants through server Inventory ADD. For mixed
requests, the existing SaveContainers runs with quest actionCount=0 both in
getters and the copied outgoing native store. It never assumes that filtering
the Lua objects table filters the native received list.

Static CellRef metadata XSOL/XCHG/INTV is read from the effective masters. Charge
is preserved as the native integer field, including the shared light union;
enchantment charge is float32 and soul identifiers are decoded losslessly.
No ref number, position or quantity is invented for a missing source.

Inventory/claims and the journal ACK share a verified checkpoint. The store
retains inventory in every generation so a newer journal-only checkpoint
cannot resurrect an older destroyed item after a failed main-account save.
This is event-time persistence, not a per-frame operation.


## 0.7.4 current implementation

See docs/FORMAT_AND_MARKERS_074_RU.md. The default overhead renderer now uses actual NIF scene attachments. The MyGUI overhead implementation above remains only the optional UseNifMarkers=0 fallback. The only installed patch is BTWQuest.esp. Full door routes and dynamic GlobalMap bounds replace the previous incomplete route index and fixed world rectangle.
