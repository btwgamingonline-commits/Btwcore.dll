# Primary source references

The client adapter targets TES3MP 0.8.1 / OpenMW 0.47.0,
commit `49be5b6405d6ab427e06ed350cf76c715a1f3bdd`.

- [Native item names, models, tooltips](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwworld/class.hpp)
- [ManualRef](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwworld/manualref.hpp)
- [Weapon tooltip fields](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwclass/weapon.cpp)
- [Native inventory preview texture binding](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwgui/inventorywindow.cpp)
- [MyGUI OSG texture wrapper](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/components/myguiplatform/myguitexture.hpp)
- [Native chat send](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwmp/GUI/GUIChat.cpp)
- [GUI modes and lifetime](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwgui/windowmanagerimp.cpp)

Server API was checked against CoreScripts branch 0.8.1,
commit `3e397a11eaf7d0d4ff08df4bb9925e67748b4db8`:

- [Player inventory and generated-record links](https://github.com/TES3MP/CoreScripts/blob/3e397a11eaf7d0d4ff08df4bb9925e67748b4db8/scripts/player/base.lua)
- [Player JSON persistence](https://github.com/TES3MP/CoreScripts/blob/3e397a11eaf7d0d4ff08df4bb9925e67748b4db8/scripts/player/json.lua)
- [RecordStore links and loading enchantment dependencies](https://github.com/TES3MP/CoreScripts/blob/3e397a11eaf7d0d4ff08df4bb9925e67748b4db8/scripts/recordstore/base.lua)
- [Cell saved-data structure](https://github.com/TES3MP/CoreScripts/blob/3e397a11eaf7d0d4ff08df4bb9925e67748b4db8/scripts/cell/base.lua)

The original user-provided TradeHouse and quest JSON are preserved in `legacy/`.
No original game EXE, model, proprietary item texture, or player account is
redistributed in this package.


## Синхронизация ABI 2

Точки проверены в pinned TES3MP:

- [ProcessorPlayerInventory](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwmp/processors/player/ProcessorPlayerInventory.hpp) — подавление echo, применение SET.
- [LocalPlayer](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/apps/openmw/mwmp/LocalPlayer.cpp) — setInventory/addItems и обработка неизвестных записей.
- [PacketChatMessage](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/components/openmw-mp/Packets/Player/PacketChatMessage.cpp) — CHANNEL_SYSTEM по умолчанию.
- [PacketPlayerInventory](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/components/openmw-mp/Packets/Player/PacketPlayerInventory.cpp) — сериализация всех элементов, включая нулевой служебный элемент.
- [PacketRecordDynamic](https://github.com/TES3MP/TES3MP/blob/49be5b6405d6ab427e06ed350cf76c715a1f3bdd/components/openmw-mp/Packets/Worldstate/PacketRecordDynamic.cpp) — отдельный CHANNEL_WORLDSTATE.

Два исходных файла обработчиков включены в tests/fixtures для проверки фактической
модифицированной логики; лицензия upstream находится в docs/TES3MP_LICENSE.txt.
