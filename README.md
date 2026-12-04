# Morrowind BTW · BTWCore 227 (исходники)

Продолжение полного проекта `btwcore-226-hotfix-engine`. Версия новой Core в исходниках — 3.6.107 (RC12.107). Исправлены время и доставка камерного эффекта DoorPreview для проверенного ClassicGrid. Рядом с DLL добавлен **порт исходников TES3MP 0.8.1**: оружейное парирование, NPC-контратаки, спринт и реакция на приземление. Старый EXE не превращается в новый автоматически.

- [source/](source/) — единая BTWCore, включая исправления аукциона, Boosty/Gift, DoorPreview и EnchantmentFix 226.
- [source/engine227/](source/engine227/) — C++-патч к точному официальному коммиту, новые файлы, манифест и инструкция сборки.
- [scripts/custom/](scripts/custom/) и [server_install/](server_install/) — серверные модули; четыре копии `btwSkills.lua` одинаковы. Новые нативные разрешения отключены до приёмки.
- [Анализ дверей и боевых механик](docs/DOOR_AND_ENGINE_227_RU.md) · [Фактические тесты](docs/TEST_RESULTS_227_RU.md) · [Сборка](BUILD_RU.md).
- [Порт Brutal 0.52](docs/OPENMW_052_BRUTAL_PORT_RU.md) · [Исправления 226](docs/HOTFIX_226_RU.md).

Исторические бинарники и архивы в `client/` не являются 227. Хэш ClassicGrid и допуски сервера не обновлялись. [ci/core227.yml](ci/core227.yml) — рецепт Win64-кандидата единой DLL без публикации допуска. Новый EXE, скелетный ragdoll и клинч пока не готовы.
