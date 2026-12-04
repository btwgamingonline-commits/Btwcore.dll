# Local quest-giver markers

Target executable SHA256:
`84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133`.
The ordinary quest host hash guard must succeed before `qhInitialize` is called.

## Runtime binding

The implementation draws actual MyGUI ImageBox children of the existing HUD.
It does not use a screen-coordinate callback that another module must provide.
No Input detour, packet, server broadcast, scene effect, or permanent NPC change
is introduced by the markers.

| Operation | Binding / validation |
|---|---|
| Current world | existing Environment singleton `EXE+0x98a010`, World primary vtable `EXE+0x7b7268` |
| Renderer | World+`0xb60`; checked against the existing native World::spawnEffect instruction sequence at `0x2728c0` and RenderingManager RTTI |
| RenderingManager layout | `RenderingInterface` vptr, two Uniform pointers, IntersectionVisitor ref_ptr, then Viewer ref_ptr at `+0x20`; the existing EffectManager anchor at `+0xe0` is checked at native `0x42260` |
| Camera | Viewer RTTI and its nonvirtual `osg::View` subobject; real exported `osg::View::getCamera()` |
| Camera matrices | real exported const `osg::Camera::getViewMatrix()` / `getProjectionMatrix()`, both `Matrixd&`; copied after memory validation |
| Nearby actors | existing Spellforge adapter: Environment+`0x20`, MechanicsManager RTTI, virtual slot36 `getActorsInRange` |
| Temporary vector release | existing native deallocator `EXE+0x736950`; validates MSVC vector bounds and its large-allocation alignment header |
| Current player | World+`0xb48`, existing native `Player::getPlayerPtr` `0x29ef50`, exact instruction signature checked |
| Position | existing `Ptr::getRefData` `0x2ad490`, `RefData::getPosition` `0x24d560`; the `+0x60` position signature is checked |
| NPC / dead state | existing NPC Class vtable `0x7bd2c0`, CreatureStats getter `0x3387a0`, `isDead` `0x367dd0`; exact getter slot and dead-state instruction signature checked |
| Disabled/deleted state | source layout immediately before the anchored RefData position: deleted+`0x58`, enabled+`0x59`, count+`0x5c`; live base-node required |
| GUI | existing guarded MyGUIEngine.dll SHA and exported Widget methods shared with the map adapter |

OSG module names are read from the verified executable's import directory.
The implementation calls only modules that are already loaded. It checks their
PE image bounds, the required exported symbols, and relevant object RTTI.
It never reads a Camera matrix at a guessed field offset. A missing export or
incompatible RTTI hides markers and sets the diagnostic status instead of calling
an incompatible function.

The camera projection is the row-vector `position * view * projection` used by
TES3MP's RenderingManager::getScreenBounds. It rejects negative clip W, near/far
clipping, off-screen coordinates, invalid floats, and points at the viewport edge.
Markers follow the current RefData position and actor vertical scale, rather than
the catalog's static starting coordinates. No skeleton/bone connection is altered.

## Catalog and integration

Include `head_catalog.h` and define `unsigned qhActorPolicy(unsigned actor)` after
`map_runtime.h`, then include `head_markers.h`. The catalog must provide
`QH_ACTOR_COUNT` and `qhActors[].id`. Policy values are:

| Value | Marker |
|---|---|
| 0 | hidden |
| 1 | neutral quest-character hint; availability is not asserted |
| 2 | available quest, with validated conditions |
| 3 | current quest actor / objective |

Policies belong to the local player's quest state. General classic INFO filters
that have not been evaluated must use the neutral hint, not an availability claim.
Finished custom quests and failed known gates must return0. Anonymous guards are
not substitutes for cataloged individual NPC references.
Actor IDs are ASCII and the generator must sort them case-insensitively; the
runtime performs a binary search. Repeated IDs, if any, must be adjacent.

Call `qhInitialize()` from the existing main-thread initialization, `qhTick()`
from the existing main-frame tick, and `qhDispose()` before `qmDispose()` on shutdown.
The tick refreshes the shared local journal cache at most once a second even when
the map is closed. Reinitialization/shutdown must stay on that same thread.

Required textures, all local transparent PNG20x24:

* `textures/btwquest/giver_hint.png`
* `textures/btwquest/giver_available.png`
* `textures/btwquest/giver_active.png`

`[QuestHead]` configuration defaults:

```ini
Enabled=1
MaxMarkers=32
Distance=4096
RefreshMilliseconds=100
ScanMilliseconds=1000
HeadOffset=148
```

Refresh is clamped to100–1000ms, actor scans to500–5000ms, markers to1–64,
distance to128–8192 game units, and unscaled head offset to64–256 units.
The HUD children never accept mouse or keyboard focus. Widgets are reused and
coordinates/properties are updated only when they change. Hidden HUDs and cell
unloads do not leave a separately owned overlay window behind.

## Diagnostics and validation limits

`qhStatus` is a bitmask: 1 initialized, 2 supported World found, 4 live camera
snapshot valid, 8 at least one marker drawn, 16 disabled in config, 32 native ABI
preflight failed, 64 required OSG export/module missing, 128 live camera/RTTI
binding unavailable, 256 HUD/MyGUI unavailable, 512 actor/vector binding failed.
`qhDrawn` is the number of widgets displayed by the most recent refresh.

`source/tests/test_head_markers.c` exercises perspective projection, OSG matrix
order, viewport scaling, behind-camera/near/far/edge clipping, invalid values and
distance boundaries. These are host-independent T0 checks, not a substitute for
the Windows game test. A gameplay verification must confirm actual exported OSG
getters, actor loading/disable/death, quest-state transitions, resolution/UI scaling,
and cell unload/reload in the supplied client.

Primary source references:

* TES3MP/TES3MP `0.8.1`, commit49be5b6405d6ab427e06ed350cf76c715a1f3bdd:
  `apps/openmw/mwrender/renderingmanager.hpp/.cpp`,
  `apps/openmw/mwworld/worldimp.hpp`, `mwworld/refdata.hpp`, `mwscript/locals.hpp`,
  `apps/openmw/mwmechanics/mechanicsmanagerimp.cpp`, `mwmechanics/actors.cpp`,
  `files/mygui/openmw_hud.layout`.
* OpenSceneGraph `OpenSceneGraph-3.6.5`: `include/osg/View`, `include/osg/Camera`,
  `include/osgViewer/Viewer`, `include/osgViewer/View`.
* MyGUI `MyGUI3.4.0`: `MyGUIEngine/src/MyGUI_Widget.cpp`, supported focus/pick properties.
* Supplied BTWCore RC12.22 source: `source/skills/BTWSkills_native.c`
  (`sf_collect_actors`, `sf_ptr_position`), `source/skills/sf_lightning_runtime22.h`
  (`sf_lightning_abi`), `source/bettercombat/deathfx_runtime.inc`
  (`bd_preflight`, `bd_actor`), `tests/test_spell_bridge_abi.py`,
  `docs/RC12_16_SPELL_BRIDGE_ABI.md`.
