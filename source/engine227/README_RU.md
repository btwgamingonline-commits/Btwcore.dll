# Нативный исходный порт Spellforge / Brutal, 227

Реальный C++-код для компиляции движка. Не перенос старых двоичных адресов на новый EXE. Новые файлы движка — GPL-3.0-only. Сторонние модели Brutal/DoorPreviews и игровые ресурсы не распространяются.

База: [TES3MP 0.8.1, 68954091c54d0596037c4fb54d2812313b7582a1](https://github.com/TES3MP/TES3MP/tree/68954091c54d0596037c4fb54d2812313b7582a1). Это ветвь OpenMW 0.47, а не стандартный 0.52. `upstream.json` фиксирует исходные и результирующие Git blobs всех 14 файлов (11 изменяемых и три новых). `patches/0001-native-combat-and-movement.patch` полностью воспроизводит изменения, в `overlay/` находятся читаемые новые файлы.

## Применение и сборка

В отдельном checkout:

```bash
git clone https://github.com/TES3MP/TES3MP.git tes3mp-227
git -C tes3mp-227 checkout --detach 68954091c54d0596037c4fb54d2812313b7582a1
python /path/to/Btwcore.dll/source/engine227/apply_overlay.py --check tes3mp-227
python /path/to/Btwcore.dll/source/engine227/apply_overlay.py tes3mp-227
```

Проверка отказывается работать с другим коммитом или изменёнными затрагиваемыми файлами. В кастомном ClassicGrid следует переносить по исходным точкам, сохраняя его GUI, загрузчик Core, контейнер, синхронизацию и авторизацию.

Штатная Win64-сборка закреплённой версии описана в [appveyor.yml](https://github.com/TES3MP/TES3MP/blob/68954091c54d0596037c4fb54d2812313b7582a1/appveyor.yml) и [CI/before_script.msvc.sh](https://github.com/TES3MP/TES3MP/blob/68954091c54d0596037c4fb54d2812313b7582a1/CI/before_script.msvc.sh): MSVC, CMake, соответствующие Boost, Bullet, OSG, MyGUI, SDL2 и другие зависимости. После конфигурации цель в `apps/openmw/CMakeLists.txt` — `tes3mp`, например `cmake --build MSVC2019_64 --config Release --target tes3mp` при штатном скрипте конфигурации. Полная компиляция движка не выполнена в этой среде.

Открытый tree создаёт тестовый TES3MP, а не воспроизводит EXE пользователя. В пользовательской ветке `BTWmp-ClassicGrid.exe` есть сам бинарник и README, но нет кастомного CMake/Visual Studio проекта. Для нового BTW нужно собрать именно его исходный проект и проверить интеграцию Core. Старый хост и серверный допуск не переиспользуются для другого PE.

## Точки вступления

| Файл (`apps/openmw/`) | Изменение |
|---|---|
| `mwinput/actions.hpp`, `bindingsmanager.cpp`, `actionmanager.cpp` | Настраиваемые G (парирование) и Left Alt (спринт), сохранены старые action IDs. |
| `mwmechanics/btwparrypolicy227.hpp`, `btwcombat227.cpp` | Временное окно контакта, состояние оружия, ресурсы, владельцы, спринт/приземление. |
| `mwmechanics/combat.cpp` | Итог реального физического попадания; штатный щит сохраняет приоритет. |
| `mwmechanics/aicombat.cpp` | Реакция активного NPC и запуск обычной контратаки. |
| `mwmechanics/creaturestats.*`, `character.cpp` | Временное состояние, очистка, существующий кадр, движение/падение/анимация. |
| `mwmp/Worldstate.cpp`, `MechanicsHelper.cpp` | Получение серверного разрешения и отображение подтверждённого результата на реплике. |

Парирование рассчитывается одним владельцем обеих сторон контакта; кросс-владельческая арбитрация остаётся следующим расширением. Пакеты Attack, AnimPlay, позиции, параметры, экипировка штатные. Формат протокола 10 не изменялся. Если есть подходящие ресурсы, используется группа `btw_weapon_parry` с `start`/`stop`; иначе штатная реакция блока. Новые KF-ресурсы не поставляются.

После приёмки точного нового хоста и действующей авторизации на тестовом сервере включить `nativeCombat227=true` в `scripts/custom/btwSkills.lua`. `nativeMovement227=true` — отдельно, после согласования скорости с реальной проверкой движения. Оба по умолчанию false: действующий `brutalCombat225` не изменён.

## Тесты

```bash
python tools/test_engine227.py --upstream /path/to/pristine/tes3mp-0.8.1
```

Тесты компилируют производственную политику и адаптер с типизированными игровыми границами, выполняют Lua-функции сервера и сравнивают все четыре установочные копии. `--upstream` дополнительно проверяет чистое применение к точному upstream. Это не проверка полной линковки или игры. См. [результаты](../../docs/TEST_RESULTS_227_RU.md) и [анализ](../../docs/DOOR_AND_ENGINE_227_RU.md).
