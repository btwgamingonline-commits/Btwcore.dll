# BTWQuest 0.7.1 item markers: actual binding and Necromancer comparison

The supported image is the supplied BTWmp-Skills-Native.exe, SHA256
84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133.
Its concrete vtable is authoritative; generic upstream declaration order is
not sufficient to derive slots in this custom executable.

| Operation | Actual binding |
| --- | --- |
| Nearby static reference | World::searchPtrViaUniqueIndex, RVA 0x271840, World vtable slot45 |
| Active-world item search | World::searchPtr, RVA 0x2712c0, slot42, activeOnly=true |
| Inventory owner | World::findContainer, RVA 0x275510, slot46 in this EXE |
| NPC inventory | Class vtable0x7bd2c0 slot20 → RVA0x338760 |
| CREA inventory | Class vtable0x7bcd40 slot20 → RVA0x330960 |
| Container inventory | Class vtable0x7cb820 slot20 → RVA0x44b810 |
| Inventory cursor begin/end | RVA0x28eac0 / 0x28eb20; 136-byte native cursor |
| Compare/dereference/increment | RVA0x283160 / 0x28baa0 / 0x28bdc0 |
| CellStore::getCell | RVA0x2bd790; exact mov rax,[rcx+0x20] signature |
| ESM::Cell | Name std::string+0; DATA flags+0x58, x+0x5c, y+0x60 |
| Ptr::getRefData | Existing RVA0x2ad490, LiveCellRef+0x188 |
| RefData | mBaseNode+0; Locals follows+8; deleted+0x58, enabled+0x59, count+0x5c, position+0x60 |
| Test-only UI frame | DragAndDrop::onFrame RVA0x1b83d0, exact six-byte prologue; relay/trampoline have separate Windows unwind entries |

Native signatures and slots are checked against the actual PE by
source/tests/verify_binary.py. It parses the production signature arrays too.
The original RefData node read was correct. Offset+0x120 must not be used as a
scene-node pointer. Production runtime tests contain this regression explicitly.

The item layer reads inventory through native iterators, never through guessed
list-node offsets. Cursor traversal is bounded at8192 entries; no cursor owns a
temporary heap allocation. Index and actor identity are checked before drawing,
and RefData enabled/count/node state is revalidated on each rendered refresh.
The caller supplies the hidden Ptr/iterator return buffer as the second Windows
x64 member-call argument. These bindings are not an ABI for another EXE.

The map and NPC layers retain the existing exact MyGUI hash guard and guarded
OSG matrix export binding from HEAD_MARKERS_ABI.md. No additional rendering
engine, effect manager, particle, NIF or network marker is introduced.

## Actual Necromancer source

Reviewed archive: BTW_Necromancer_RC12_31_resources_sources.zip, especially
BTWNecromancer.c/.h and the loader. necro_publish_marker gets the aim point,
stores gLastPoint, invokes an optional position callback, creates the owner
capability record with BTWNecromancer_SetOwnerMarker, and sends the command.
FilterMarker checks viewer/owner visibility. This source does not provide a
complete world-space visual marker renderer to reuse. The GuiTick diagnostic
label is not a projected world target.

BTWQuest follows the owner-local visibility principle with the actual personal
journal and native HUD projection already implemented in BTWQuest0.7.0. It does
not call the summon command protocol and does not depend on the Necromancer DLL.

## Primary source anchors

TES3MP commit49be5b6405d6ab427e06ed350cf76c715a1f3bdd:

* apps/openmw/mwbase/world.hpp and mwworld/worldimp.cpp — active search,
  searchPtrViaUniqueIndex, findContainer.
* apps/openmw/mwworld/cellstore.cpp/.hpp — searchExact and CellStore::getCell.
* apps/openmw/mwworld/containerstore.hpp — cursor and item-count semantics.
* apps/openmw/mwworld/refdata.hpp — field order; mBaseNode is the first field.
* components/esm/loadcell.hpp — Cell name and DATA layout.
* apps/openmw/mwdialogue/selectwrapper.cpp — Journal/Item filter types,
  compare operators and function index50 = Choice.

https://github.com/TES3MP/TES3MP/tree/49be5b6405d6ab427e06ed350cf76c715a1f3bdd

Reviewed native executable and DLL export/RTTI evidence remain necessary in
addition to source. Windows gameplay/actual frame time has not been tested.
