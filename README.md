# Morrowind BTW · BTWCore 227 (исходники)

## Ветка BTW Engine 228

В этой ветке полное закреплённое дерево TES3MP 0.8.1 импортировано в [`engine/tes3mp`](engine/tes3mp/), а проверенный нативный патч 227 наложен отдельным коммитом. Корень основной DLL и старый эталонный EXE сохранены. См. [исходный проект движка](engine/README_RU.md), [сопоставление старых снимков](engine/SOURCE_PROVENANCE_228_RU.md) и [точки переноса ragdoll](engine/RAGDOLL_PORT_MAP_228_RU.md). Новая контрольная сборка upstream не считается двоично совместимой заменой ClassicGrid.

Продолжение полного проекта `btwcore-226-hotfix-engine`. Версия новой Core в исходниках — 3.6.107 (RC12.107). Исправлены время и доставка камерного эффекта DoorPreview для проверенного ClassicGrid. Рядом с DLL добавлен **порт исходников TES3MP 0.8.1**: оружейное парирование, NPC-контратаки, спринт и реакция на приземление. Старый EXE не превращается в новый автоматически.

- [source/](source/) — единая BTWCore, включая исправления аукциона, Boosty/Gift, DoorPreview и EnchantmentFix 226.
- [source/engine227/](source/engine227/) — C++-патч к точному официальному коммиту, новые файлы, манифест и инструкция сборки.
- [scripts/custom/](scripts/custom/) и [server_install/](server_install/) — серверные модули; четыре копии `btwSkills.lua` одинаковы. Новые нативные разрешения отключены до приёмки.
- [Анализ дверей и боевых механик](docs/DOOR_AND_ENGINE_227_RU.md) · [Фактические тесты](docs/TEST_RESULTS_227_RU.md) · [Сборка](BUILD_RU.md).
- [Порт Brutal 0.52](docs/OPENMW_052_BRUTAL_PORT_RU.md) · [Исправления 226](docs/HOTFIX_226_RU.md).

**Настоящая единая Win64 DLL 227 собрана**: [успешная сборка и архив кандидата](https://github.com/btwgamingonline-commits/Btwcore.dll/actions/runs/47397690100). Исторические бинарники/архивы в `client/` не являются 227; используйте артефакт с паспортами 107. Хэш ClassicGrid и допуски сервера не обновлялись. Игровой прогон, новый кастомный EXE, скелетный ragdoll и клинч пока не готовы.
